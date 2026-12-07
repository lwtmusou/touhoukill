#include "generaloverview.h"
#include "SkinBank.h"
#include "client.h"
#include "clientstruct.h"
#include "engine.h"
#include "settings.h"
#include "ui_generaloverview.h"
#include "util.h"

#include <QAbstractButton>
#include <QClipboard>
#include <QCommandLinkButton>
#include <QFontMetrics>
#include <QFrame>
#include <QGroupBox>
#include <QHash>
#include <QHeaderView>
#include <QMessageBox>
#include <QRadioButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QTimer>
#include <QToolButton>
#include <QVector>

// The identity cards measure 200x281 while the hegemony cards measure 208x291, so the photo
// label gets one slot large enough for both; sizing the label to the pixmap instead made the
// whole panel reflow every time the mode was switched
static const QSize CARD_SLOT(208, 291);

// Hegemony always keeps a head and a deputy; identity mode gains one only with dual generals on
static bool hasDeputySlot()
{
    return isHegemonyGameMode(ServerInfo.GameMode) || ServerInfo.Enable2ndGeneral;
}

static QLayout *HLay(QWidget *left, QWidget *right)
{
    QHBoxLayout *layout = new QHBoxLayout;
    layout->addWidget(left);
    layout->addWidget(right);
    return layout;
}

GeneralSearch::GeneralSearch(GeneralOverview *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Search general"));

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(createInfoTab());
    layout->addLayout(createButtonLayout());
    setLayout(layout);

    // The overview refreshes by itself while the conditions change, so the dialog never has to be
    // dismissed to see the result; a short delay keeps typing from re-rendering on every key
    refresh_timer = new QTimer(this);
    refresh_timer->setSingleShot(true);
    refresh_timer->setInterval(250);
    connect(refresh_timer, SIGNAL(timeout()), this, SLOT(emitSearch()));

    connect(this, SIGNAL(search(bool, QString, QStringList, QStringList, int, int, QStringList)), parent,
            SLOT(startSearch(bool, QString, QStringList, QStringList, int, int, QStringList)));
    connect(parent, SIGNAL(searchFinished(int)), this, SLOT(setResultCount(int)));
}

QWidget *GeneralSearch::createInfoTab()
{
    QVBoxLayout *layout = new QVBoxLayout;

    QLabel *keyword_label = new QLabel(tr("Keyword"));
    keyword_label->setToolTip(tr("<font color=#FFFF33>Part of a name, title, romaji, alias or pinyin is "
                                 "enough. '?' and '*' are available as wildcards.</font>"));
    keyword_edit = new QLineEdit;
    keyword_edit->setClearButtonEnabled(true);
    keyword_edit->setPlaceholderText(tr("Name, title, romaji, alias or pinyin"));
    layout->addLayout(HLay(keyword_label, keyword_edit));

    more_button = new QToolButton;
    more_button->setText(tr("More options"));
    more_button->setCheckable(true);
    more_button->setChecked(false);
    more_button->setArrowType(Qt::RightArrow);
    more_button->setAutoRaise(true);
    more_button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    QHBoxLayout *more_row = new QHBoxLayout;
    more_row->addWidget(more_button);
    more_row->addStretch();
    layout->addLayout(more_row);

    // The conditions that are rarely needed hide behind the toggle so the dialog stays short
    more_panel = new QWidget;
    QVBoxLayout *more_layout = new QVBoxLayout(more_panel);
    more_layout->setContentsMargins(24, 0, 0, 0);
    more_layout->setSpacing(6);

    include_hidden_checkbox = new QCheckBox;
    include_hidden_checkbox->setText(tr("Include hidden generals"));
    include_hidden_checkbox->setChecked(true);
    more_layout->addWidget(include_hidden_checkbox);

    gender_buttons = new QButtonGroup;
    gender_buttons->setExclusive(false);

    QCheckBox *male = new QCheckBox;
    male->setObjectName("male");
    male->setText(tr("Male"));
    male->setChecked(false);

    QCheckBox *female = new QCheckBox;
    female->setObjectName("female");
    female->setText(tr("Female"));
    female->setChecked(false);

    QCheckBox *genderless = new QCheckBox;
    genderless->setObjectName("nogender");
    genderless->setText(tr("NoGender"));
    genderless->setChecked(false);

    gender_buttons->addButton(male);
    gender_buttons->addButton(female);
    gender_buttons->addButton(genderless);

    QHBoxLayout *gender_row = new QHBoxLayout;
    gender_row->addWidget(new QLabel(tr("Gender")));
    gender_row->addSpacing(6);
    gender_row->addWidget(male);
    gender_row->addWidget(female);
    gender_row->addWidget(genderless);
    gender_row->addStretch();
    more_layout->addLayout(gender_row);

    maxhp_lower_spinbox = new QSpinBox;
    maxhp_lower_spinbox->setRange(0, 10);
    maxhp_upper_spinbox = new QSpinBox;
    maxhp_upper_spinbox->setRange(0, 10);

    QHBoxLayout *maxhp_row = new QHBoxLayout;
    maxhp_row->addWidget(new QLabel(tr("MaxHp")));
    maxhp_row->addSpacing(6);
    maxhp_row->addWidget(maxhp_lower_spinbox);
    maxhp_row->addWidget(new QLabel("-"));
    maxhp_row->addWidget(maxhp_upper_spinbox);
    QLabel *maxhp_hint = new QLabel(tr("0 means unlimited"));
    maxhp_hint->setEnabled(false);
    maxhp_row->addWidget(maxhp_hint);
    maxhp_row->addStretch();
    more_layout->addLayout(maxhp_row);

    more_panel->setVisible(false);
    layout->addWidget(more_panel);
    connect(more_button, SIGNAL(toggled(bool)), this, SLOT(onMoreToggled(bool)));

    kingdom_buttons = new QButtonGroup;
    kingdom_buttons->setExclusive(false);

    select_all_kingdoms_button = new QPushButton(tr("Select All"));
    connect(select_all_kingdoms_button, SIGNAL(clicked()), this, SLOT(selectAllKingdoms()));
    unselect_all_kingdoms_button = new QPushButton(tr("Unselect All"));
    connect(unselect_all_kingdoms_button, SIGNAL(clicked()), this, SLOT(unselectAllKingdoms()));
    layout->addWidget(createSectionHeader(tr("Kingdoms"), select_all_kingdoms_button, unselect_all_kingdoms_button));

    QGridLayout *kingdom_layout = new QGridLayout;
    kingdom_layout->setContentsMargins(12, 0, 0, 0);

    int i = 0;
    foreach (QString kingdom, Sanguosha->getKingdoms()) {
        QCheckBox *checkbox = new QCheckBox;
        checkbox->setObjectName(kingdom);
        checkbox->setIcon(QIcon(QString("image/kingdom/icon/%1.png").arg(kingdom)));
        // A bare icon cannot be told apart, so the translated name sits right next to it
        checkbox->setText(Sanguosha->translate(kingdom));
        checkbox->setChecked(false);

        kingdom_buttons->addButton(checkbox);

        kingdom_layout->addWidget(checkbox, i / 5, i % 5);
        i++;
    }
    layout->addLayout(kingdom_layout);

    package_buttons = new QButtonGroup;
    package_buttons->setExclusive(false);

    select_all_button = new QPushButton(tr("Select All"));
    connect(select_all_button, SIGNAL(clicked()), this, SLOT(selectAllPackages()));
    unselect_all_button = new QPushButton(tr("Unselect All"));
    connect(unselect_all_button, SIGNAL(clicked()), this, SLOT(unselectAllPackages()));
    layout->addWidget(createSectionHeader(tr("Packages"), select_all_button, unselect_all_button));

    // Three dozen packages laid out at once would make the dialog taller than the screen, so the
    // grid scrolls inside a fixed box instead
    QWidget *package_container = new QWidget;
    QGridLayout *packages_layout = new QGridLayout(package_container);
    packages_layout->setContentsMargins(12, 0, 0, 0);

    QStringList extensions = Sanguosha->getExtensions();
    i = 0;
    foreach (QString extension, extensions) {
        const Package *package = Sanguosha->findChild<const Package *>(extension);
        if (package == nullptr || package->getType() != Package::GeneralPack)
            continue;
        QCheckBox *checkbox = new QCheckBox;
        checkbox->setObjectName(extension);
        checkbox->setText(Sanguosha->translate(extension));
        checkbox->setChecked(false);

        package_buttons->addButton(checkbox);

        packages_layout->addWidget(checkbox, i / 2, i % 2);
        i++;
    }

    QScrollArea *package_scroll = new QScrollArea;
    package_scroll->setWidgetResizable(true);
    package_scroll->setFrameShape(QFrame::NoFrame);
    package_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    package_scroll->setFixedHeight(110);
    package_scroll->setWidget(package_container);
    layout->addWidget(package_scroll);

    // Every condition below re-filters as soon as it changes
    connect(keyword_edit, SIGNAL(textChanged(QString)), this, SLOT(scheduleSearch()));
    connect(gender_buttons, SIGNAL(buttonToggled(QAbstractButton *, bool)), this, SLOT(scheduleSearch()));
    connect(kingdom_buttons, SIGNAL(buttonToggled(QAbstractButton *, bool)), this, SLOT(scheduleSearch()));
    connect(package_buttons, SIGNAL(buttonToggled(QAbstractButton *, bool)), this, SLOT(scheduleSearch()));
    connect(include_hidden_checkbox, SIGNAL(toggled(bool)), this, SLOT(scheduleSearch()));
    connect(maxhp_lower_spinbox, SIGNAL(valueChanged(int)), this, SLOT(scheduleSearch()));
    connect(maxhp_upper_spinbox, SIGNAL(valueChanged(int)), this, SLOT(scheduleSearch()));

    QWidget *widget = new QWidget;
    widget->setLayout(layout);
    return widget;
}

QWidget *GeneralSearch::createSectionHeader(const QString &title, QPushButton *select_all, QPushButton *unselect_all)
{
    QLabel *label = new QLabel(title);
    QFont bold_font = label->font();
    bold_font.setBold(true);
    label->setFont(bold_font);

    QHBoxLayout *row = new QHBoxLayout;
    row->setContentsMargins(0, 2, 0, 0);
    row->addWidget(label);
    row->addStretch();
    foreach (QPushButton *button, QList<QPushButton *>() << select_all << unselect_all) {
        if (button == nullptr)
            continue;
        button->setMinimumWidth(64);
        row->addWidget(button);
    }

    QWidget *widget = new QWidget;
    widget->setLayout(row);
    return widget;
}

QLayout *GeneralSearch::createButtonLayout()
{
    QHBoxLayout *button_layout = new QHBoxLayout;

    result_label = new QLabel;
    button_layout->addWidget(result_label);
    button_layout->addStretch();

    QPushButton *clear_button = new QPushButton(tr("Clear"));
    clear_button->setMinimumWidth(80);
    QPushButton *ok_button = new QPushButton(tr("OK"));
    ok_button->setMinimumWidth(80);
    ok_button->setDefault(true);

    button_layout->addWidget(clear_button);
    button_layout->addWidget(ok_button);

    connect(ok_button, SIGNAL(clicked()), this, SLOT(accept()));
    connect(clear_button, SIGNAL(clicked()), this, SLOT(clearAll()));

    return button_layout;
}

void GeneralSearch::accept()
{
    emitSearch();
    QDialog::accept();
}

void GeneralSearch::emitSearch()
{
    if (suppress_search)
        return;
    refresh_timer->stop();

    QStringList genders;
    foreach (QAbstractButton *button, gender_buttons->buttons()) {
        if (button->isChecked())
            genders << button->objectName();
    }
    QStringList kingdoms;
    foreach (QAbstractButton *button, kingdom_buttons->buttons()) {
        if (button->isChecked())
            kingdoms << button->objectName();
    }
    int lower = maxhp_lower_spinbox->value();
    int upper = qMax(lower, maxhp_upper_spinbox->value());
    QStringList packages;
    foreach (QAbstractButton *button, package_buttons->buttons()) {
        if (button->isChecked())
            packages << button->objectName();
    }
    emit search(include_hidden_checkbox->isChecked(), keyword_edit->text(), genders, kingdoms, lower, upper, packages);
}

void GeneralSearch::scheduleSearch()
{
    if (suppress_search)
        return;
    refresh_timer->start();
}

void GeneralSearch::onMoreToggled(bool checked)
{
    more_button->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
    more_panel->setVisible(checked);

    // Hiding a widget never shrinks a top-level window on its own, and both the size hint and the
    // minimum size stay cached until the posted layout request is handled; fitting after that
    // request keeps expanding and collapsing symmetrical
    QTimer::singleShot(0, this, SLOT(fitToContents()));
}

void GeneralSearch::fitToContents()
{
    layout()->activate();
    resize(width(), sizeHint().height());
}

void GeneralSearch::setResultCount(int count)
{
    result_label->setText(tr("Search results: %1").arg(count));
}

void GeneralSearch::clearAll()
{
    resetFields();
    emitSearch();
}

void GeneralSearch::resetFields()
{
    suppress_search = true;
    if (refresh_timer != nullptr)
        refresh_timer->stop();
    keyword_edit->clear();
    include_hidden_checkbox->setChecked(true);
    foreach (QAbstractButton *button, gender_buttons->buttons())
        button->setChecked(false);
    foreach (QAbstractButton *button, kingdom_buttons->buttons())
        button->setChecked(false);
    maxhp_lower_spinbox->setValue(0);
    maxhp_upper_spinbox->setValue(0);
    foreach (QAbstractButton *button, package_buttons->buttons())
        button->setChecked(false);
    suppress_search = false;
}

void GeneralSearch::selectAllKingdoms()
{
    foreach (QAbstractButton *button, kingdom_buttons->buttons())
        button->setChecked(true);
}

void GeneralSearch::unselectAllKingdoms()
{
    foreach (QAbstractButton *button, kingdom_buttons->buttons())
        button->setChecked(false);
}

void GeneralSearch::selectAllPackages()
{
    foreach (QAbstractButton *button, package_buttons->buttons())
        button->setChecked(true);
}

void GeneralSearch::unselectAllPackages()
{
    foreach (QAbstractButton *button, package_buttons->buttons())
        button->setChecked(false);
}

static GeneralOverview *Overview;

GeneralOverview *GeneralOverview::getInstance(QWidget *main_window)
{
    if (Overview == nullptr)
        Overview = new GeneralOverview(main_window);

    return Overview;
}

GeneralOverview::GeneralOverview(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::GeneralOverview)
{
    ui->setupUi(this);
    ui->tableWidget->setSortingEnabled(false);

    // The row-number column grew a digit wider once the list passed 99 entries, which pushed
    // every other column sideways as soon as the mode changed; pin it to four digits
    ui->tableWidget->verticalHeader()->setFixedWidth(QFontMetrics(ui->tableWidget->font()).width("0000") + 8);

    // Column widths are only defaults: the header stays draggable and a freshly started game
    // starts from these numbers again. Setting them here (rather than per render) means dragging
    // a divider is not undone by the next mode switch.
    ui->tableWidget->setColumnWidth(0, 115);
    ui->tableWidget->setColumnWidth(1, 110);
    ui->tableWidget->setColumnWidth(2, 40);
    ui->tableWidget->setColumnWidth(3, 60);
    // A couple of pixels short of the viewport on purpose, so the default layout does not pop
    // a horizontal scrollbar before anyone has dragged a divider
    ui->tableWidget->setColumnWidth(4, 80);

    ui->generalPhoto->setFixedSize(CARD_SLOT);
    ui->generalPhoto->setAlignment(Qt::AlignCenter);

    // The table sits inside a vertical layout now, which does not ask for horizontal space on its
    // own; give the left column the stretch so the table keeps filling the dialog
    ui->horizontalLayout_2->setStretch(0, 1);
    connect(ui->normalModeRadio, SIGNAL(toggled(bool)), this, SLOT(onModeToggled(bool)));
    connect(ui->hegemonyModeRadio, SIGNAL(toggled(bool)), this, SLOT(onModeToggled(bool)));

    origin_window_title = windowTitle();

    button_layout = new QVBoxLayout;

    QGroupBox *group_box = new QGroupBox;
    group_box->setTitle(tr("Effects"));
    group_box->setLayout(button_layout);
    ui->scrollArea->setWidget(group_box);
    ui->skillTextEdit->setProperty("description", true);
    // Whether the two buttons may be shown depends on the room we are looking at, so the wiring
    // is unconditional and only the visibility is decided per show (see updateCheatButtons)
    connect(ui->changeGeneralButton, SIGNAL(clicked()), this, SLOT(askTransfiguration()));
    connect(ui->changeGeneral2Button, SIGNAL(clicked()), this, SLOT(askTransfiguration()));
    updateCheatButtons();
    connect(ui->changeHeroSkinButton, SIGNAL(clicked()), this, SLOT(askChangeSkin()));

    general_search = new GeneralSearch(this);
    connect(ui->searchButton, SIGNAL(clicked()), general_search, SLOT(show()));
    ui->returnButton->hide();
    connect(ui->returnButton, SIGNAL(clicked()), this, SLOT(fillAllGenerals()));
}

void GeneralOverview::fillGenerals(const QList<const General *> &generals, bool init)
{
    QList<const General *> copy_generals;
    foreach (const General *general, generals) {
        if (!general->isTotallyHidden())
            copy_generals.append(general);
    }
    if (init) {
        total_generals = copy_generals;
        hegemony_page = ServerInfo.DuringGame && isHegemonyGameMode(ServerInfo.GameMode);
        ui->normalModeRadio->blockSignals(true);
        ui->hegemonyModeRadio->blockSignals(true);
        ui->hegemonyModeRadio->setChecked(hegemony_page);
        ui->normalModeRadio->setChecked(!hegemony_page);
        ui->normalModeRadio->blockSignals(false);
        ui->hegemonyModeRadio->blockSignals(false);
        refreshByMode();
        return;
    }

    renderGenerals(copy_generals);
}

QList<const General *> GeneralOverview::generalsInCurrentMode() const
{
    QList<const General *> result;
    foreach (const General *general, total_generals) {
        if (isHegemonyPackage(general->getPackage()) == hegemony_page)
            result << general;
    }
    return result;
}

void GeneralOverview::refreshByMode()
{
    // Switching the mode drops the filter, so the dialog must not keep conditions that no longer
    // apply to the list on screen
    if (general_search != nullptr)
        general_search->resetFields();
    ui->returnButton->hide();
    setWindowTitle(origin_window_title);
    all_generals = generalsInCurrentMode();
    renderGenerals(all_generals);
}

void GeneralOverview::onModeToggled(bool)
{
    if (total_generals.isEmpty())
        return;
    const bool hegemony = ui->hegemonyModeRadio->isChecked();
    if (hegemony == hegemony_page)
        return;
    hegemony_page = hegemony;
    refreshByMode();
}

void GeneralOverview::renderGenerals(const QList<const General *> &generals)
{
    // Always report the listed amount, so the search dialog shows the same number the table holds
    emit searchFinished(generals.size());
    ui->tableWidget->clearContents();
    ui->tableWidget->setRowCount(generals.length());
    ui->tableWidget->setIconSize(QSize(20, 20));
    QIcon lord_icon("image/system/roles/lord.png");

    for (int i = 0; i < generals.length(); i++) {
        const General *general = generals[i];
        QString general_name = general->objectName();
        QString name;
        QString kingdom;
        QString gender;
        QString max_hp;
        QString package;

        //we show full name here, since long name cannot be  displayed clearly on carditem
        name = Sanguosha->translate("!" + general->objectName());
        if (name.startsWith("!"))
            name = Sanguosha->translate(general->objectName());
        kingdom = Sanguosha->translate(general->getKingdom());
        //gender = general->isMale() ? tr("Male") : (general->isFemale() ? tr("Female") : tr("NoGender"));

        max_hp = QString::number(general->getMaxHp());
        if (general->objectName().endsWith("hegemony"))
            max_hp = QString::number(double(general->getMaxHp()) / 2);

        package = Sanguosha->translate(general->getPackage());

        QString nickname = Sanguosha->translate("#" + general_name);
        if (nickname.startsWith("#") && general_name.contains("_"))
            nickname = Sanguosha->translate("#" + general_name.split("_").first());
        QTableWidgetItem *nickname_item = nullptr;
        if (!nickname.startsWith("#"))
            nickname_item = new QTableWidgetItem(nickname);
        else
            nickname_item = new QTableWidgetItem(Sanguosha->translate("UnknowNick"));
        nickname_item->setData(Qt::UserRole, general_name);
        nickname_item->setTextAlignment(Qt::AlignCenter);

        if (Sanguosha->isGeneralHidden(general_name)) {
            nickname_item->setBackgroundColor(Qt::gray);
            nickname_item->setToolTip(tr("<font color=#FFFF33>This general is hidden</font>"));
        }

        QTableWidgetItem *name_item = new QTableWidgetItem(name);
        name_item->setTextAlignment(Qt::AlignCenter);
        name_item->setData(Qt::UserRole, general_name);
        if (general->isLord()) {
            name_item->setIcon(lord_icon);
            name_item->setTextAlignment(Qt::AlignCenter);
        }

        if (Sanguosha->isGeneralHidden(general_name)) {
            name_item->setBackgroundColor(Qt::gray);
            name_item->setToolTip(tr("<font color=#FFFF33>This general is hidden</font>"));
        }

        QTableWidgetItem *kingdom_item = new QTableWidgetItem(kingdom);
        kingdom_item->setTextAlignment(Qt::AlignCenter);

        //QTableWidgetItem *gender_item = new QTableWidgetItem(gender);
        //gender_item->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *max_hp_item = new QTableWidgetItem(max_hp);
        max_hp_item->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *package_item = new QTableWidgetItem(package);
        package_item->setTextAlignment(Qt::AlignCenter);

        if (Config.value("LuaPackages", QString()).toString().split("+").contains(general->getPackage())) {
            //package_item->setBackgroundColor(QColor(0x66, 0xCC, 0xFF));
            package_item->setToolTip(tr("<font color=#FFFF33>This is an Lua extension</font>"));
        }
        //add color for touhou kingdoms and packages.
        QColor kingdomColor = Sanguosha->getKingdomColor(general->getKingdom());
        package_item->setBackgroundColor(kingdomColor);
        kingdom_item->setBackgroundColor(kingdomColor);
        if ((11 * kingdomColor.blue() + 30 * kingdomColor.red() + 59 * kingdomColor.green()) / 100 <= 0x7f) {
            QBrush b = package_item->foreground();
            b.setColor(Qt::white);
            package_item->setForeground(b);
            QBrush b2 = kingdom_item->foreground();
            b2.setColor(Qt::white);
            kingdom_item->setForeground(b2);
        }

        ui->tableWidget->setItem(i, 0, nickname_item);
        ui->tableWidget->setItem(i, 1, name_item);
        ui->tableWidget->setItem(i, 2, kingdom_item);
        ui->tableWidget->setItem(i, 3, max_hp_item);
        ui->tableWidget->setItem(i, 4, package_item);
    }
    //original width
    //ui->tableWidget->setColumnWidth(0, 80);
    //ui->tableWidget->setColumnWidth(1, 95);
    //ui->tableWidget->setColumnWidth(2, 40);
    //ui->tableWidget->setColumnWidth(3, 50);
    //ui->tableWidget->setColumnWidth(3, 60);
    //ui->tableWidget->setColumnWidth(4, 85);

    if (generals.isEmpty())
        return;
    ui->tableWidget->setCurrentItem(ui->tableWidget->item(0, 0));
}

void GeneralOverview::showGeneralCard(const QPixmap &pixmap)
{
    QPixmap shown = pixmap;
    if (shown.width() > CARD_SLOT.width() || shown.height() > CARD_SLOT.height())
        shown = shown.scaled(CARD_SLOT, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    ui->generalPhoto->setPixmap(shown);
}

void GeneralOverview::resetButtons()
{
    QLayoutItem *child = nullptr;
    while ((child = button_layout->takeAt(0)) != nullptr) {
        QWidget *widget = child->widget();
        if (widget != nullptr)
            delete widget;
    }
}

GeneralOverview::~GeneralOverview()
{
    delete ui;
}

bool GeneralOverview::hasSkin(const QString &general_name)
{
    QString unique_general = general_name;
    if (unique_general.endsWith("_hegemony"))
        unique_general = unique_general.replace("_hegemony", "");
    int skin_index = Config.value(QString("HeroSkin/%1").arg(unique_general), 0).toInt();
    if (skin_index == 0) {
        Config.beginGroup("HeroSkin");
        Config.setValue(unique_general, 1);
        Config.endGroup();
        QPixmap pixmap = G_ROOM_SKIN.getCardMainPixmap(unique_general);
        Config.beginGroup("HeroSkin");
        Config.remove(unique_general);
        Config.endGroup();
        if (pixmap.width() <= 1 && pixmap.height() <= 1)
            return false;
    }
    return true;
}

QString GeneralOverview::getIllustratorInfo(const QString &general_name)
{
    QString unique_general = general_name;
    if (general_name.endsWith("_hegemony")) {
        unique_general = unique_general.replace("_hegemony", "");
    }
    int skin_index = Config.value(QString("HeroSkin/%1").arg(unique_general), 0).toInt();
    QString suffix = (skin_index > 0) ? QString("_%1").arg(skin_index) : QString();
    QString key = (general_name.endsWith("_hegemony") && skin_index == 0) ? general_name : unique_general;
    QString illustrator_text = Sanguosha->translate(QString("illustrator:%1%2").arg(key).arg(suffix));
    if (!illustrator_text.startsWith("illustrator:"))
        return illustrator_text;
    else {
        illustrator_text = Sanguosha->translate("illustrator:" + unique_general);
        if (!illustrator_text.startsWith("illustrator:"))
            return illustrator_text;
        else
            return tr("Unknown");
    }
}

QString GeneralOverview::getOriginInfo(const QString &general_name)
{
    QString unique_general = general_name;
    if (unique_general.endsWith("_hegemony"))
        unique_general = unique_general.replace("_hegemony", "");
    int skin_index = Config.value(QString("HeroSkin/%1").arg(unique_general), 0).toInt();
    QString suffix = (skin_index > 0) ? QString("_%1").arg(skin_index) : QString();
    QString key = (general_name.endsWith("_hegemony") && skin_index == 0) ? general_name : unique_general;
    QString illustrator_text = Sanguosha->translate(QString("origin:%1%2").arg(key).arg(suffix));
    if (!illustrator_text.startsWith("origin:"))
        return illustrator_text;
    else {
        illustrator_text = Sanguosha->translate("origin:" + unique_general);
        if (!illustrator_text.startsWith("origin:"))
            return illustrator_text;
        else
            return tr("Unknown");
    }
}

void GeneralOverview::addLines(const Skill *skill)
{
    QString skill_name = Sanguosha->translate(skill->objectName());
    QStringList sources = skill->getSources();

    if (sources.isEmpty()) {
        QCommandLinkButton *button = new QCommandLinkButton(skill_name);

        button->setEnabled(false);
        button_layout->addWidget(button);
    } else {
        QRegExp rx(".+/(\\w+\\d?).ogg");
        for (int i = 0; i < sources.length(); i++) {
            const QString &source = sources[i];
            if (!rx.exactMatch(source))
                continue;

            QString button_text = skill_name;
            if (sources.length() != 1)
                button_text.append(QString(" (%1)").arg(i + 1));

            QCommandLinkButton *button = new QCommandLinkButton(button_text);
            button->setObjectName(source);
            button_layout->addWidget(button);

            QString filename = rx.capturedTexts().at(1);
            QString skill_line = Sanguosha->translate("$" + filename);
            button->setDescription(skill_line);

            connect(button, SIGNAL(clicked()), this, SLOT(playAudioEffect()));

            addCopyAction(button);
        }
    }
}

void GeneralOverview::addCopyAction(QCommandLinkButton *button)
{
    QAction *action = new QAction(button);
    action->setData(button->description());
    button->addAction(action);
    action->setText(tr("Copy lines"));
    button->setContextMenuPolicy(Qt::ActionsContextMenu);

    connect(action, SIGNAL(triggered()), this, SLOT(copyLines()));
}

void GeneralOverview::copyLines()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (action != nullptr) {
        QClipboard *clipboard = QApplication::clipboard();
        clipboard->setText(action->data().toString());
    }
}

void GeneralOverview::on_tableWidget_itemSelectionChanged()
{
    int row = ui->tableWidget->currentRow();
    QTableWidgetItem *first_item = (row >= 0) ? ui->tableWidget->item(row, 0) : nullptr;
    if (first_item == nullptr)
        return;
    QString general_name = first_item->data(Qt::UserRole).toString();
    const General *general = Sanguosha->getGeneral(general_name);
    showGeneralCard(G_ROOM_SKIN.getCardMainPixmap(general->objectName()));
    ui->changeHeroSkinButton->setVisible(hasSkin(general_name));

    QList<const Skill *> skills = general->getVisibleSkillList();
    foreach (QString skill_name, general->getRelatedSkillNames()) {
        const Skill *skill = Sanguosha->getSkill(skill_name);
        if ((skill != nullptr) && skill->isVisible())
            skills << skill;
    }

    ui->skillTextEdit->clear();

    resetButtons();

    foreach (const Skill *skill, skills)
        addLines(skill);

    QString last_word = Sanguosha->translate("~" + general->objectName());
    if (last_word.startsWith("~") && general->objectName().contains("_"))
        last_word = Sanguosha->translate(("~") + general->objectName().split("_").first());

    if (!last_word.startsWith("~")) {
        QCommandLinkButton *death_button = new QCommandLinkButton(tr("Death"), last_word);
        button_layout->addWidget(death_button);

        connect(death_button, SIGNAL(clicked()), general, SLOT(lastWord()));

        addCopyAction(death_button);
    }

    QString designer_text = Sanguosha->translate("designer:" + general->objectName());
    if (!designer_text.startsWith("designer:"))
        ui->designerLineEdit->setText(designer_text);
    else
        ui->designerLineEdit->setText(tr("TouhouSatsu Design Team"));

    QString cv_text = Sanguosha->translate("cv:" + general->objectName());
    if (cv_text.startsWith("cv:"))
        cv_text = Sanguosha->translate("cv:" + general->objectName().split("_").first());
    if (!cv_text.startsWith("cv:"))
        ui->cvLineEdit->setText(cv_text);
    else
        ui->cvLineEdit->setText(tr("Temporarily None"));

    if (!general->objectName().endsWith("hegemony")) {
        ui->companionLineEdit->hide();
        ui->companionLabel->hide();
    } else {
        QString companions_text = general->getCompanions();
        if (companions_text.isEmpty())
            ui->companionLineEdit->clear(); //->setText(tr("None"));
        else
            ui->companionLineEdit->setText(companions_text);
        ui->companionLineEdit->show();
        ui->companionLabel->show();
    }

    ui->illustratorLineEdit->setText(getIllustratorInfo(general->objectName()));
    ui->originLineEdit->setText(getOriginInfo(general->objectName()));

    button_layout->addStretch();
    ui->skillTextEdit->append(general->getSkillDescription(true, false));
    updateChangeButtons(general);
}

void GeneralOverview::updateCheatButtons()
{
    // The dialog is a singleton, so it can be built from the main menu before any room exists.
    // Deciding this once in the constructor left the buttons hidden for the rest of the run;
    // it has to be re-asked every time the dialog comes up.
    const bool available = ServerInfo.DuringGame && ServerInfo.EnableCheat;
    ui->changeGeneralButton->setVisible(available);
    ui->changeGeneral2Button->setVisible(available && hasDeputySlot());
}

void GeneralOverview::updateChangeButtons(const General *general)
{
    if (general == nullptr) {
        ui->changeGeneralButton->setEnabled(false);
        ui->changeGeneral2Button->setEnabled(false);
        return;
    }
    // Both buttons have to be refreshed together: applyTransfiguration() locks the one that was
    // used, and before this the deputy button never got unlocked again, so it stayed greyed out
    // for the rest of the session after a single replacement
    ui->changeGeneralButton->setEnabled((Self != nullptr) && (Self->getGeneralName() != general->objectName()));
    ui->changeGeneral2Button->setEnabled((Self != nullptr) && (Self->getGeneral2Name() != general->objectName()));
}

void GeneralOverview::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    updateCheatButtons();
    // Reopening the overview is a fresh start, so a button left disabled by the last replacement
    // must be usable again
    const General *general = nullptr;
    const int row = ui->tableWidget->currentRow();
    if (row >= 0) {
        QTableWidgetItem *item = ui->tableWidget->item(row, 0);
        if (item != nullptr)
            general = Sanguosha->getGeneral(item->data(Qt::UserRole).toString());
    }
    updateChangeButtons(general);
}

void GeneralOverview::playAudioEffect()
{
    QObject *button = sender();
    if (button != nullptr) {
        QString source = button->objectName();
        if (!source.isEmpty())
            Sanguosha->playAudioEffect(source);
    }
}

void GeneralOverview::askTransfiguration()
{
    QPushButton *button = qobject_cast<QPushButton *>(sender());
    bool isSecondaryHero = ((button != nullptr) && button->objectName() == ui->changeGeneral2Button->objectName());
    // The button already names the slot, so asking again here would be the same question twice
    applyTransfiguration(isSecondaryHero, true);
}

bool GeneralOverview::askGeneralSlot(bool &isSecondaryHero)
{
    QMessageBox box(this);
    box.setWindowTitle(tr("Transfigure"));
    box.setText(tr("Replace the head general or the deputy general?"));
    QPushButton *head_button = box.addButton(tr("Head general"), QMessageBox::AcceptRole);
    QPushButton *deputy_button = box.addButton(tr("Deputy general"), QMessageBox::AcceptRole);
    box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() == head_button) {
        isSecondaryHero = false;
        return true;
    }
    if (box.clickedButton() == deputy_button) {
        isSecondaryHero = true;
        return true;
    }
    return false;
}

void GeneralOverview::applyTransfiguration(bool isSecondaryHero, bool slot_known)
{
    if (!ServerInfo.EnableCheat || Self == nullptr)
        return;
    int row = ui->tableWidget->currentRow();
    if (row < 0)
        return;
    QTableWidgetItem *first_item = ui->tableWidget->item(row, 0);
    if (first_item == nullptr)
        return;
    QString general_name = first_item->data(Qt::UserRole).toString();
    const General *general = Sanguosha->getGeneral(general_name);
    if (general == nullptr)
        return;

    // A general of the other mode carries that mode's rules, so it may not be pulled over here
    if (isHegemonyPackage(general->getPackage()) != isHegemonyGameMode(ServerInfo.GameMode)) {
        QMessageBox::warning(this, tr("Warning"), tr("This general belongs to the other mode and cannot be used here"));
        return;
    }

    // Two slots means the slot must be chosen before the request goes out; a single-general
    // table only ever replaces the head. The button path knows its slot already, so only the
    // double click has a question to ask.
    if (!slot_known && hasDeputySlot() && !askGeneralSlot(isSecondaryHero))
        return;

    // A second click on the same row and the same slot within a second is a repeated click rather
    // than a new request; sending it twice would reset the seat's hp and skills a second time
    const QString swap_key = general_name + (isSecondaryHero ? "#2" : "#1");
    if (last_swap_general == swap_key && last_swap_clock.isValid() && last_swap_clock.elapsed() < 1000)
        return;
    last_swap_general = swap_key;
    last_swap_clock.restart();

    ClientInstance->requestCheatChangeGeneral(general_name, isSecondaryHero);
}

void GeneralOverview::on_tableWidget_itemDoubleClicked(QTableWidgetItem * /*unused*/)
{
    if (ServerInfo.EnableCheat && (Self != nullptr))
        applyTransfiguration(false, false);
}

void GeneralOverview::askChangeSkin()
{
    int row = ui->tableWidget->currentRow();
    QString general_name = ui->tableWidget->item(row, 0)->data(Qt::UserRole).toString();
    QString unique_general = general_name;
    if (unique_general.endsWith("_hegemony"))
        unique_general = unique_general.replace("_hegemony", "");
    int n = Config.value(QString("HeroSkin/%1").arg(unique_general), 0).toInt();
    n++;
    Config.beginGroup("HeroSkin");
    Config.setValue(unique_general, n);
    Config.endGroup();
    QPixmap pixmap = G_ROOM_SKIN.getCardMainPixmap(unique_general);
    if (pixmap.width() <= 1 && pixmap.height() <= 1) {
        Config.beginGroup("HeroSkin");
        Config.remove(unique_general);
        Config.endGroup();
        if (n > 1) {
            if (general_name.endsWith("_hegemony"))
                pixmap = G_ROOM_SKIN.getCardMainPixmap(general_name);

            if (pixmap.width() <= 1 && pixmap.height() <= 1)
                pixmap = G_ROOM_SKIN.getCardMainPixmap(unique_general);
        } else
            return;
    }
    showGeneralCard(pixmap);
    ui->illustratorLineEdit->setText(getIllustratorInfo(general_name)); //unique_general
    ui->originLineEdit->setText(getOriginInfo(general_name)); //unique_general
}

// A term matches when it is contained in the text, so an incomplete name still finds the general;
// "?" and "*" keep their wildcard meaning, which then has to cover the whole text
static bool matchesSearchTerm(const QString &term, const QString &text)
{
    if (term.isEmpty())
        return true;
    if (text.isEmpty())
        return false;
    if (term.contains('?') || term.contains('*'))
        return QRegExp(term, Qt::CaseInsensitive, QRegExp::Wildcard).exactMatch(text);
    return text.contains(term, Qt::CaseInsensitive);
}

static bool matchesAnySearchTerm(const QString &term, const QStringList &candidates)
{
    foreach (const QString &candidate, candidates) {
        if (matchesSearchTerm(term, candidate))
            return true;
    }
    return false;
}

// ==== Pinyin search ========================================================
// Same rule as the wiki tool: inside a run of Chinese characters a query matches from any
// character on, either covering the readings as a whole spelling or through their initials,
// and a query that only begins a reading counts too (search while typing). A character with
// several readings matches through any of them.

static QStringList pinyinReadings(QChar character)
{
    static QHash<QChar, QStringList> cache;
    QHash<QChar, QStringList>::const_iterator found = cache.constFind(character);
    if (found != cache.constEnd())
        return found.value();

    QStringList readings;
    const QString key = QString("py:") + character;
    const QString value = Sanguosha->translate(key);
    if (value != key) {
        foreach (const QString &reading, value.split(" ", QString::SkipEmptyParts))
            readings << reading;
    }
    cache.insert(character, readings);
    return readings;
}

struct PinyinOverride
{
    QString word;
    QVector<QStringList> readings;
};

static QList<PinyinOverride> pinyinOverrides()
{
    static QList<PinyinOverride> overrides;
    static bool loaded = false;
    if (loaded)
        return overrides;
    loaded = true;

    const QString raw = Sanguosha->translate("pyovr");
    if (raw == "pyovr")
        return overrides;
    foreach (const QString &entry, raw.split(";", QString::SkipEmptyParts)) {
        const int bar = entry.indexOf('|');
        if (bar <= 0)
            continue;
        PinyinOverride item;
        item.word = entry.left(bar);
        foreach (const QString &group, entry.mid(bar + 1).split(",", QString::SkipEmptyParts)) {
            QStringList readings;
            foreach (const QString &reading, group.split("/", QString::SkipEmptyParts))
                readings << reading;
            item.readings << readings;
        }
        if (item.readings.size() == item.word.length())
            overrides << item;
    }
    return overrides;
}

static QVector<QVector<QStringList> > pinyinRuns(const QString &text, bool use_overrides)
{
    const QList<PinyinOverride> overrides = use_overrides ? pinyinOverrides() : QList<PinyinOverride>();
    QVector<QVector<QStringList> > runs;
    QVector<QStringList> current;

    int i = 0;
    while (i < text.length()) {
        bool consumed = false;
        foreach (const PinyinOverride &item, overrides) {
            if (i + item.word.length() <= text.length() && text.midRef(i).startsWith(item.word)) {
                for (int k = 0; k < item.readings.size(); k++)
                    current << item.readings.at(k);
                i += item.word.length();
                consumed = true;
                break;
            }
        }
        if (consumed)
            continue;

        const QStringList readings = pinyinReadings(text.at(i));
        if (readings.isEmpty()) {
            if (!current.isEmpty()) {
                runs << current;
                current.clear();
            }
        } else
            current << readings;
        i++;
    }
    if (!current.isEmpty())
        runs << current;
    return runs;
}

static bool pinyinSpellingMatch(const QVector<QStringList> &run, int start, const QString &query, int position)
{
    if (position >= query.length())
        return true;
    if (start >= run.size())
        return false;

    const QStringList readings = run.at(start);
    const QString rest = query.mid(position);
    foreach (const QString &reading, readings) {
        if (query.midRef(position).startsWith(reading)
            && pinyinSpellingMatch(run, start + 1, query, position + reading.length()))
            return true;
        if (reading.startsWith(rest))
            return true;
    }
    return false;
}

static bool pinyinInitialMatch(const QVector<QStringList> &run, int start, const QString &query, int position)
{
    if (position >= query.length())
        return true;
    if (start >= run.size())
        return false;

    const QStringList readings = run.at(start);
    foreach (const QString &reading, readings) {
        if (!reading.isEmpty() && reading.at(0) == query.at(position)
            && pinyinInitialMatch(run, start + 1, query, position + 1))
            return true;
    }
    return false;
}

static bool pinyinMatches(const QString &text, const QString &query, bool use_overrides)
{
    if (text.isEmpty() || query.isEmpty())
        return false;
    const QVector<QVector<QStringList> > runs = pinyinRuns(text, use_overrides);
    for (int i = 0; i < runs.size(); i++) {
        const QVector<QStringList> &run = runs.at(i);
        for (int start = 0; start < run.size(); start++) {
            if (pinyinSpellingMatch(run, start, query, 0) || pinyinInitialMatch(run, start, query, 0))
                return true;
        }
    }
    return false;
}

// Pinyin only makes sense for plain latin input; anything else is matched as text
static bool isLatinQuery(const QString &query)
{
    if (query.isEmpty())
        return false;
    foreach (const QChar &character, query) {
        if (character.unicode() > 0x7f)
            return false;
    }
    return true;
}

// Aliases collected from moegirl / THBWiki; empty when the lang file does not carry the general
static QString generalAliases(const QString &general_name)
{
    const QString key = QString("alias:") + general_name;
    const QString value = Sanguosha->translate(key);
    return value == key ? QString() : value;
}

void GeneralOverview::startSearch(bool include_hidden, const QString &keyword, const QStringList &genders, const QStringList &kingdoms, int lower, int upper,
                                  const QStringList &packages)
{
    const bool no_condition = keyword.isEmpty() && genders.isEmpty() && kingdoms.isEmpty()
        && packages.isEmpty() && lower == 0 && upper == 0;
    if (no_condition) {
        fillAllGenerals();
        return;
    }

    QList<const General *> generals;
    foreach (const General *general, all_generals) {
        if (general->isTotallyHidden())
            continue;
        QString general_name = general->objectName();
        if (!include_hidden && Sanguosha->isGeneralHidden(general_name))
            continue;
        const QString aliases = generalAliases(general_name);

        if (!keyword.isEmpty()) {
            // One box answers every spelling the player may know: the title, the short and the full
            // name shown in game, the romaji object name, and the aliases collected from the wikis
            QStringList candidates;
            QString g_nickname = Sanguosha->translate("#" + general_name);
            if (!g_nickname.startsWith("#"))
                candidates << g_nickname;
            if (general_name.contains("_")) {
                QString short_nickname = Sanguosha->translate("#" + general_name.split("_").first());
                if (!short_nickname.startsWith("#"))
                    candidates << short_nickname;
            }
            QString short_name = Sanguosha->translate(general_name);
            if (short_name != general_name)
                candidates << short_name;
            QString full_name = Sanguosha->translate("!" + general_name);
            if (!full_name.startsWith("!"))
                candidates << full_name;
            // The object name is the romaji spelling, which is what an English search types
            candidates << general_name << QString(general_name).replace("_", " ");
            if (!aliases.isEmpty())
                candidates << aliases;

            bool matched = matchesAnySearchTerm(keyword, candidates);
            if (!matched && isLatinQuery(keyword)) {
                matched = pinyinMatches(short_name, keyword, true);
                if (!matched && !aliases.isEmpty())
                    matched = pinyinMatches(aliases, keyword, false);
            }
            if (!matched)
                continue;
        }
        if (!genders.isEmpty()) {
            if (general->isMale() && !genders.contains("male"))
                continue;
            if (general->isFemale() && !genders.contains("female"))
                continue;
            if (general->isNeuter() && !genders.contains("nogender"))
                continue;
        }
        if (!kingdoms.isEmpty() && !kingdoms.contains(general->getKingdom()))
            continue;
        if ((lower != 0 || upper != 0) && (general->getMaxHp() < lower || general->getMaxHp() > upper))
            continue;
        if (!packages.isEmpty() && !packages.contains(general->getPackage()))
            continue;
        generals << general;
    }
    // An empty result keeps the filtered state instead of popping a warning, so the conditions
    // that just failed are still there to be corrected
    ui->returnButton->show();
    setWindowTitle(origin_window_title + " - " + tr("Search results"));
    fillGenerals(generals, false);
}

void GeneralOverview::fillAllGenerals()
{
    if (general_search != nullptr)
        general_search->resetFields();
    ui->returnButton->hide();
    setWindowTitle(origin_window_title);
    fillGenerals(all_generals, false);
}
