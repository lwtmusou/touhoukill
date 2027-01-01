#include "server.h"
#include "SkinBank.h"
#include "aitest.h"
#include "aitestdialog.h"
#include "choosegeneraldialog.h"
#include "engine.h"
#include "nativesocket.h"
#include "protocol.h"
#include "room.h"
#include "settings.h"
#include "teamsharedialog.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHostInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QResizeEvent>
#include <QStyle>
#include <QStyleOptionGroupBox>
#include <QVBoxLayout>

using namespace QSanProtocol;

static QLayout *HLay(QWidget *left, QWidget *right)
{
    QHBoxLayout *layout = new QHBoxLayout;
    layout->addWidget(left);
    layout->addWidget(right);
    return layout;
}

ServerDialog::ServerDialog(QWidget *parent)
    : QDialog(parent)
    , second_general_forced(false)
    , user_second_general(false)
{
    setWindowTitle(tr("Start server"));

    QTabWidget *tab_widget = new QTabWidget;
    tab_widget->addTab(createBasicTab(), tr("Basic"));
    tab_widget->addTab(createPackageTab(), tr("Game Package Selection"));
    tab_widget->addTab(createAdvancedTab(), tr("Advanced"));
    tab_widget->addTab(createMiscTab(), tr("Miscellaneous"));

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(tab_widget);
    layout->addLayout(createButtonLayout());
    setLayout(layout);

    setMinimumWidth(300);
}

QWidget *ServerDialog::createBasicTab()
{
    server_name_edit = new QLineEdit;
    server_name_edit->setText(Config.ServerName);

    timeout_spinbox = new QSpinBox;
    timeout_spinbox->setMinimum(5);
    timeout_spinbox->setMaximum(60);
    timeout_spinbox->setValue(Config.OperationTimeout);
    timeout_spinbox->setSuffix(tr(" seconds"));
    nolimit_checkbox = new QCheckBox(tr("No limit"));
    nolimit_checkbox->setChecked(Config.OperationNoLimit);
    connect(nolimit_checkbox, SIGNAL(toggled(bool)), timeout_spinbox, SLOT(setDisabled(bool)));

    // add 1v1 banlist edit button
    QPushButton *edit_button = new QPushButton(tr("Banlist ..."));
    edit_button->setFixedWidth(100);
    connect(edit_button, SIGNAL(clicked()), this, SLOT(edit1v1Banlist()));

    QFormLayout *form_layout = new QFormLayout;
    form_layout->addRow(tr("Server name"), server_name_edit);
    QHBoxLayout *lay = new QHBoxLayout;
    lay->addWidget(timeout_spinbox);
    lay->addWidget(nolimit_checkbox);
    lay->addWidget(edit_button);
    form_layout->addRow(tr("Operation timeout"), lay);
    form_layout->addRow(createGameModeBox());

    QWidget *widget = new QWidget;
    widget->setLayout(form_layout);
    return widget;
}

// Group box that keeps its tools on the title bar, to the right of the caption.
// Living outside the layout means they never eat into the room reserved for the
// check boxes, and the caption row would be empty space anyway.
class TitleToolsGroupBox : public QGroupBox
{
public:
    explicit TitleToolsGroupBox(const QString &title, QWidget *parent = nullptr)
        : QGroupBox(title, parent)
    {
    }

    void addTitleTools(QWidget *tools)
    {
        title_tools = tools;
        tools->setParent(this);
        tools->raise();
        tools->show();
        repositionTitleTools();
    }

protected:
    void resizeEvent(QResizeEvent *event)
    {
        QGroupBox::resizeEvent(event);
        repositionTitleTools();
    }

private:
    void repositionTitleTools()
    {
        if (title_tools == nullptr)
            return;

        QStyleOptionGroupBox option;
        initStyleOption(&option);
        const QRect caption = style()->subControlRect(QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxLabel, this);
        const QSize hint = title_tools->sizeHint();
        const int top = qMax(0, caption.center().y() - hint.height() / 2);
        title_tools->setGeometry(width() - hint.width() - 8, top, hint.width(), hint.height());
    }

    QWidget *title_tools = nullptr;
};

static QWidget *createPackageTools(QGroupBox *box)
{
    QWidget *tools = new QWidget;
    QHBoxLayout *tools_layout = new QHBoxLayout(tools);
    tools_layout->setContentsMargins(0, 0, 0, 0);
    tools_layout->setSpacing(4);

    QPushButton *select_all = new QPushButton(ServerDialog::tr("Select all"));
    select_all->setToolTip(ServerDialog::tr("Check every package in this group"));
    QPushButton *invert = new QPushButton(ServerDialog::tr("Invert selection"));
    invert->setToolTip(ServerDialog::tr("Flip every package in this group"));

    tools_layout->addWidget(select_all);
    tools_layout->addWidget(invert);

    QObject::connect(select_all, &QPushButton::clicked, box, [box]() {
        foreach (QCheckBox *cb, box->findChildren<QCheckBox *>())
            if (cb->isEnabled())
                cb->setChecked(true);
    });
    QObject::connect(invert, &QPushButton::clicked, box, [box]() {
        foreach (QCheckBox *cb, box->findChildren<QCheckBox *>())
            if (cb->isEnabled())
                cb->setChecked(!cb->isChecked());
    });

    return tools;
}

QWidget *ServerDialog::createPackageTab()
{
    disable_lua_checkbox = new QCheckBox(tr("Disable Lua"));
    disable_lua_checkbox->setChecked(Config.DisableLua);
    disable_lua_checkbox->setToolTip(tr("<font color=#FFFF33>The setting takes effect after reboot</font>"));

    extension_group = new QButtonGroup;
    extension_group->setExclusive(false);

    QStringList extensions = Sanguosha->getExtensions();
    QSet<QString> ban_packages = Config.BanPackages.toSet();

    TitleToolsGroupBox *box1 = new TitleToolsGroupBox(tr("General package"));
    TitleToolsGroupBox *box2 = new TitleToolsGroupBox(tr("Card package"));

    QGridLayout *layout1 = new QGridLayout;
    QGridLayout *layout2 = new QGridLayout;
    box1->setLayout(layout1);
    box2->setLayout(layout2);

    box1->addTitleTools(createPackageTools(box1));
    box2->addTitleTools(createPackageTools(box2));

    QList<QCheckBox *> card_package_boxes;
    QCheckBox *test_card_box = nullptr;

    int i = 0;
    int j = 0;
    int row = 0;
    int column = 0;
    foreach (const QString &extension, extensions) {
        const Package *package = Sanguosha->findChild<const Package *>(extension);
        if (package == nullptr)
            continue;

        bool forbid_package = Config.value("ForbidPackages").toStringList().contains(extension);
        QCheckBox *checkbox = new QCheckBox;
        checkbox->setObjectName(extension);
        checkbox->setText(Sanguosha->translate(extension));
        checkbox->setChecked(!ban_packages.contains(extension) && !forbid_package);
        checkbox->setEnabled(!forbid_package);

        extension_group->addButton(checkbox);

        switch (package->getType()) {
        case Package::GeneralPack: {
            if (extension == "standard" || extension == "test")
                continue;
            row = i / 5;
            column = i % 5;
            i++;

            layout1->addWidget(checkbox, row, column + 1);
            break;
        }
        case Package::CardPack: {
            row = j / 5;
            column = j % 5;
            j++;

            layout2->addWidget(checkbox, row, column + 1);
            if (extension == "test_cards")
                test_card_box = checkbox;
            else
                card_package_boxes << checkbox;
            break;
        }
        default:
            break;
        }
    }

    if (test_card_box != nullptr) {
        const QStringList forbidden_packages = Config.value("ForbidPackages").toStringList();
        auto apply_test_exclusive = [test_card_box, card_package_boxes, forbidden_packages](bool test_checked,
                                                                                           bool record_selection) {
            if (test_checked) {
                // Remember what was selected before the test pack replaced it, so unchecking the
                // test pack restores the player's card packs instead of leaving everything empty.
                if (record_selection && !test_card_box->property("hasSavedSelection").toBool()) {
                    foreach (QCheckBox *checkbox, card_package_boxes)
                        checkbox->setProperty("savedChecked", checkbox->isChecked());
                    test_card_box->setProperty("hasSavedSelection", true);
                }
                foreach (QCheckBox *checkbox, card_package_boxes) {
                    if (checkbox->isChecked())
                        checkbox->setChecked(false);
                    if (!forbidden_packages.contains(checkbox->objectName()))
                        checkbox->setEnabled(false);
                }
            } else {
                const bool has_saved = test_card_box->property("hasSavedSelection").toBool();
                foreach (QCheckBox *checkbox, card_package_boxes) {
                    const bool forbidden = forbidden_packages.contains(checkbox->objectName());
                    if (!forbidden)
                        checkbox->setEnabled(true);
                    if (has_saved)
                        checkbox->setChecked(checkbox->property("savedChecked").toBool());
                    else if (!forbidden)
                        checkbox->setChecked(true);
                }
                test_card_box->setProperty("hasSavedSelection", false);
            }
        };
        QObject::connect(test_card_box, &QCheckBox::toggled, this,
                         [apply_test_exclusive](bool test_checked) { apply_test_exclusive(test_checked, true); });
        apply_test_exclusive(test_card_box->isChecked(), false);
    }

    QWidget *widget = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(disable_lua_checkbox);
    layout->addWidget(box1);
    layout->addWidget(box2);

    widget->setLayout(layout);
    return widget;
}

QWidget *ServerDialog::createAdvancedTab()
{
    QVBoxLayout *layout = new QVBoxLayout;

    random_seat_checkbox = new QCheckBox(tr("Arrange the seats randomly"));
    random_seat_checkbox->setChecked(Config.RandomSeat);

    assign_latest_general_checkbox = new QCheckBox(tr("Assign Latest General"));
    assign_latest_general_checkbox->setChecked(Config.AssignLatestGeneral);

    enable_cheat_checkbox = new QCheckBox(tr("Enable cheat"));
    enable_cheat_checkbox->setToolTip(tr("<font color=#FFFF33>This option enables the cheat menu</font>"));
    enable_cheat_checkbox->setChecked(Config.EnableCheat);

    free_choose_checkbox = new QCheckBox(tr("Choose generals and cards freely"));
    free_choose_checkbox->setChecked(Config.FreeChoose);
    free_choose_checkbox->setVisible(Config.EnableCheat);

    free_assign_checkbox = new QCheckBox(tr("Assign role and seat freely"));
    free_assign_checkbox->setChecked(Config.value("FreeAssign").toBool());
    free_assign_checkbox->setVisible(Config.EnableCheat);

    free_assign_self_checkbox = new QCheckBox(tr("Assign only your own role"));
    free_assign_self_checkbox->setChecked(Config.FreeAssignSelf);
    free_assign_self_checkbox->setEnabled(free_assign_checkbox->isChecked());
    free_assign_self_checkbox->setVisible(Config.EnableCheat);

    connect(enable_cheat_checkbox, SIGNAL(toggled(bool)), free_choose_checkbox, SLOT(setVisible(bool)));
    connect(enable_cheat_checkbox, SIGNAL(toggled(bool)), free_assign_checkbox, SLOT(setVisible(bool)));
    connect(enable_cheat_checkbox, SIGNAL(toggled(bool)), free_assign_self_checkbox, SLOT(setVisible(bool)));
    connect(free_assign_checkbox, SIGNAL(toggled(bool)), free_assign_self_checkbox, SLOT(setEnabled(bool)));

    pile_swapping_label = new QLabel(tr("Pile-swapping limitation"));
    pile_swapping_label->setToolTip(tr("<font color=#FFFF33>-1 means no limitations</font>"));
    pile_swapping_spinbox = new QSpinBox;
    pile_swapping_spinbox->setRange(-1, 15);
    pile_swapping_spinbox->setValue(Config.value("PileSwappingLimitation", 5).toInt());

    without_lordskill_checkbox = new QCheckBox(tr("Without Lordskill"));
    without_lordskill_checkbox->setChecked(Config.value("WithoutLordskill", false).toBool());

    sp_convert_checkbox = new QCheckBox(tr("Enable SP Convert"));
    sp_convert_checkbox->setChecked(Config.value("EnableSPConvert", true).toBool());

    maxchoice_spinbox = new QSpinBox;
    maxchoice_spinbox->setRange(3, 10);
    maxchoice_spinbox->setValue(Config.value("MaxChoice", 6).toInt());

    godlimit_label = new QLabel(tr("Upperlimit for gods"));
    godlimit_label->setToolTip(tr("<font color=#FFFF33>-1 means that all gods may appear in your general chosen dialog!</font>"));
    godlimit_spinbox = new QSpinBox;
    godlimit_spinbox->setRange(-1, 8);
    godlimit_spinbox->setValue(Config.value("GodLimit", 1).toInt());

    lord_maxchoice_label = new QLabel(tr("Upperlimit for lord"));
    lord_maxchoice_label->setToolTip(tr("<font color=#FFFF33>-1 means that all lords are available</font>"));
    lord_maxchoice_spinbox = new QSpinBox;
    lord_maxchoice_spinbox->setRange(-1, 10);
    lord_maxchoice_spinbox->setValue(Config.value("LordMaxChoice", 6).toInt());

    nonlord_maxchoice_spinbox = new QSpinBox;
    nonlord_maxchoice_spinbox->setRange(0, 10);
    nonlord_maxchoice_spinbox->setValue(Config.value("NonLordMaxChoice", 6).toInt());

    landlord_maxchoice_spinbox = new QSpinBox;
    landlord_maxchoice_spinbox->setRange(0, 10);
    landlord_maxchoice_spinbox->setValue(Config.value("LandlordMaxChoice", 8).toInt());

    peasant_maxchoice_spinbox = new QSpinBox;
    peasant_maxchoice_spinbox->setRange(0, 10);
    peasant_maxchoice_spinbox->setValue(Config.value("PeasantMaxChoice", 5).toInt());

    forbid_same_ip_checkbox = new QCheckBox(tr("Forbid same IP with multiple connection"));
    forbid_same_ip_checkbox->setChecked(Config.ForbidSIMC);

    disable_chat_checkbox = new QCheckBox(tr("Disable chat"));
    disable_chat_checkbox->setChecked(Config.DisableChat);

    second_general_checkbox = new QCheckBox(tr("Enable second general"));
    second_general_checkbox->setToolTip(tr("Every player picks two generals; their skills are combined. "
                                           "Hegemony always uses two generals and cannot be switched off."));
    second_general_checkbox->setChecked(Config.Enable2ndGeneral);

    second_general_button = new QPushButton(tr("Second general settings..."));
    second_general_max_hp_scheme = Config.MaxHpScheme;
    second_general_scheme0_subtraction = Config.Scheme0Subtraction;
    second_general_prevent_awaken_below3 = Config.PreventAwakenBelow3;
    second_general_banned_pairs = Config.value("Banlist/SecondGeneralPairs").toStringList();

    record_omniscient_checkbox = new QCheckBox(tr("Record omniscient information"));
    record_omniscient_checkbox->setToolTip(tr("<font color=#FFFF33>Replays will contain every player's hand cards and roles. "
                                              "Use them for local review only and do not share them.</font>"));
    record_omniscient_checkbox->setChecked(Config.value("RecordOmniscient", true).toBool());

    address_edit = new QLineEdit;
    address_edit->setText(Config.Address);
    address_edit->setPlaceholderText(tr("Public IP or domain"));

    QPushButton *detect_button = new QPushButton(tr("Detect my WAN IP"));
    connect(detect_button, SIGNAL(clicked()), this, SLOT(onDetectButtonClicked()));

    port_edit = new QLineEdit;
    port_edit->setText(QString::number(Config.ServerPort));
    port_edit->setValidator(new QIntValidator(1, 9999, port_edit));

    layout->addWidget(forbid_same_ip_checkbox);
    layout->addWidget(disable_chat_checkbox);
    layout->addWidget(record_omniscient_checkbox);
    // The check boxes in a row split its width evenly, so this row is two cells:
    // the second one holds "Enable second general" and its button, keeping the
    // check box on the same vertical line as "Assign Latest General" above.
    QWidget *second_general_group = new QWidget;
    QHBoxLayout *second_general_layout = new QHBoxLayout(second_general_group);
    second_general_layout->setContentsMargins(0, 0, 0, 0);
    second_general_layout->setSpacing(6);
    second_general_layout->addWidget(second_general_checkbox);
    second_general_layout->addWidget(second_general_button);
    second_general_layout->addStretch();

    QHBoxLayout *toggle_row = new QHBoxLayout;
    toggle_row->addWidget(enable_cheat_checkbox, 1);
    toggle_row->addWidget(second_general_group, 1);

    layout->addLayout(HLay(random_seat_checkbox, assign_latest_general_checkbox));
    layout->addLayout(toggle_row);
    layout->addWidget(free_choose_checkbox);
    layout->addLayout(HLay(free_assign_checkbox, free_assign_self_checkbox));
    layout->addLayout(HLay(pile_swapping_label, pile_swapping_spinbox));
    layout->addLayout(HLay(without_lordskill_checkbox, sp_convert_checkbox));
    layout->addLayout(HLay(new QLabel(tr("Upperlimit for general")), maxchoice_spinbox));
    layout->addLayout(HLay(godlimit_label, godlimit_spinbox));
    layout->addLayout(HLay(lord_maxchoice_label, lord_maxchoice_spinbox));
    layout->addLayout(HLay(new QLabel(tr("Upperlimit for non-lord")), nonlord_maxchoice_spinbox));
    layout->addLayout(HLay(new QLabel(tr("Upperlimit for landlord")), landlord_maxchoice_spinbox));
    layout->addLayout(HLay(new QLabel(tr("Upperlimit for peasant")), peasant_maxchoice_spinbox));
    layout->addLayout(HLay(new QLabel(tr("Address")), address_edit));
    layout->addWidget(detect_button);
    layout->addLayout(HLay(new QLabel(tr("Port")), port_edit));
    layout->addStretch();

    QWidget *widget = new QWidget;
    widget->setLayout(layout);

    // Hegemony always fields two generals, so the switch is locked on there. Its max HP
    // rule is fixed at sum minus 3, so the settings dialog is locked too.
    // Starting in hegemony means the stored value is the forced one, not the player's own
    // choice, so it is not carried over as his preference.
    second_general_forced = isHegemonyGameMode(Config.GameMode);
    user_second_general = second_general_forced ? false : Config.Enable2ndGeneral;
    if (second_general_forced) {
        second_general_checkbox->setChecked(true);
        second_general_checkbox->setEnabled(false);
        second_general_button->setEnabled(false);
    }
    connect(second_general_button, SIGNAL(clicked()), this, SLOT(editSecondGeneralSettings()));
    connect(second_general_checkbox, SIGNAL(toggled(bool)), this, SLOT(updateSecondGeneralLimits()));
    updateSecondGeneralLimits();

    return widget;
}

void ServerDialog::editSecondGeneralSettings()
{
    const QString mode = mode_group->checkedButton()->objectName();
    SecondGeneralDialog dialog(this, second_general_max_hp_scheme, second_general_scheme0_subtraction,
                               second_general_prevent_awaken_below3, second_general_banned_pairs, !isHegemonyGameMode(mode));
    if (dialog.exec() == QDialog::Accepted) {
        second_general_max_hp_scheme = dialog.maxHpScheme();
        second_general_scheme0_subtraction = dialog.scheme0Subtraction();
        second_general_prevent_awaken_below3 = dialog.preventAwakenBelow3();
        second_general_banned_pairs = dialog.bannedPairs();
    }
}

SecondGeneralDialog::SecondGeneralDialog(QWidget *parent, int scheme, int subtraction, bool prevent, const QStringList &pairs, bool pairs_editable)
    : QDialog(parent)
    , m_scheme(scheme)
    , m_subtraction(subtraction)
    , m_prevent(prevent)
    , m_pairs(pairs)
{
    setWindowTitle(tr("Second general settings"));

    QLabel *scheme_label = new QLabel(tr("Max HP scheme"));
    scheme_label->setToolTip(tr("How the max HP of a two-general player is derived from the pair."));

    scheme_ComboBox = new QComboBox;
    scheme_ComboBox->addItem(tr("Sum - X"));
    scheme_ComboBox->addItem(tr("Minimum"));
    scheme_ComboBox->addItem(tr("Maximum"));
    scheme_ComboBox->addItem(tr("Average"));
    scheme_ComboBox->setItemData(0, tr("Add both max HP, then subtract X. Example: 4 and 3 give 7 - X."), Qt::ToolTipRole);
    scheme_ComboBox->setItemData(1, tr("Use the lower max HP of the two. Example: 4 and 3 give 3."), Qt::ToolTipRole);
    scheme_ComboBox->setItemData(2, tr("Use the higher max HP of the two. Example: 4 and 3 give 4."), Qt::ToolTipRole);
    scheme_ComboBox->setItemData(3, tr("Use the average of the two max HP, rounded down. Example: 4 and 3 give 3."), Qt::ToolTipRole);
    scheme_ComboBox->setCurrentIndex(qBound(0, m_scheme, 3));

    subtraction_label = new QLabel(tr("Amount to subtract"));
    subtraction_label->setToolTip(tr("The X above, from -5 to 12. 0 adds both values directly, a negative value adds even more."));
    subtraction_spinbox = new QSpinBox;
    subtraction_spinbox->setRange(-5, 12);
    subtraction_spinbox->setValue(m_subtraction);
    subtraction_spinbox->setToolTip(subtraction_label->toolTip());

    prevent_awaken_below3_checkbox = new QCheckBox(tr("Awaken does not lower max HP"));
    prevent_awaken_below3_checkbox->setToolTip(tr("With max HP 3 or less, an awaken skill no longer lowers it."));
    prevent_awaken_below3_checkbox->setChecked(m_prevent);

    QPushButton *pairs_button = new QPushButton(tr("Banned pairs..."));
    // Hegemony has its own faction rule, so the pair ban only applies outside it
    pairs_button->setEnabled(pairs_editable);
    QPushButton *ok = new QPushButton(tr("OK"));
    QPushButton *cancel = new QPushButton(tr("Cancel"));
    connect(pairs_button, SIGNAL(clicked()), this, SLOT(editPairs()));
    connect(ok, SIGNAL(clicked()), this, SLOT(accept()));
    connect(cancel, SIGNAL(clicked()), this, SLOT(reject()));
    connect(scheme_ComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updateVisibility()));

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addLayout(HLay(scheme_label, scheme_ComboBox));
    layout->addLayout(HLay(subtraction_label, subtraction_spinbox));
    layout->addWidget(prevent_awaken_below3_checkbox);
    layout->addWidget(pairs_button);
    layout->addStretch();

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(ok);
    buttons->addWidget(cancel);
    layout->addLayout(buttons);
    setLayout(layout);
    setMinimumWidth(380);

    connect(this, SIGNAL(accepted()), this, SLOT(save()));
    updateVisibility();
}

void SecondGeneralDialog::updateVisibility()
{
    // Scheme 0 is the only one with a parameter
    const int scheme = scheme_ComboBox->currentIndex();
    const bool scheme0 = (scheme == 0);
    subtraction_label->setVisible(scheme0);
    subtraction_spinbox->setVisible(scheme0);
    // The popup shows a tooltip per item; this one covers the closed combo box
    scheme_ComboBox->setToolTip(scheme_ComboBox->itemData(scheme, Qt::ToolTipRole).toString());
}

void SecondGeneralDialog::save()
{
    m_scheme = scheme_ComboBox->currentIndex();
    m_subtraction = subtraction_spinbox->value();
    m_prevent = prevent_awaken_below3_checkbox->isChecked();
}

void SecondGeneralDialog::editPairs()
{
    SecondGeneralPairDialog dialog(this, m_pairs);
    if (dialog.exec() == QDialog::Accepted)
        m_pairs = dialog.pairs();
}

SecondGeneralPairDialog::SecondGeneralPairDialog(QWidget *parent, const QStringList &pairs)
    : QDialog(parent)
    , m_pairs(pairs)
{
    setWindowTitle(tr("Banned general pairs"));

    list = new QListWidget;
    list->setSelectionMode(QAbstractItemView::SingleSelection);

    QPushButton *add = new QPushButton(tr("Add ..."));
    QPushButton *remove = new QPushButton(tr("Remove"));
    QPushButton *clear = new QPushButton(tr("Clear"));
    QPushButton *ok = new QPushButton(tr("OK"));
    QPushButton *cancel = new QPushButton(tr("Cancel"));

    connect(add, SIGNAL(clicked()), this, SLOT(addPair()));
    connect(remove, SIGNAL(clicked()), this, SLOT(removePair()));
    connect(clear, SIGNAL(clicked()), this, SLOT(clearPairs()));
    connect(ok, SIGNAL(clicked()), this, SLOT(accept()));
    connect(cancel, SIGNAL(clicked()), this, SLOT(reject()));

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(add);
    buttons->addWidget(remove);
    buttons->addWidget(clear);
    buttons->addStretch();
    buttons->addWidget(ok);
    buttons->addWidget(cancel);

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(list);
    layout->addLayout(buttons);
    setLayout(layout);
    setMinimumSize(420, 380);

    refresh();
}

void SecondGeneralPairDialog::refresh()
{
    list->clear();
    foreach (const QString &pair, m_pairs) {
        QStringList names = pair.split("+");
        if (names.length() != 2)
            continue;
        QString text = QString("%1 + %2").arg(Sanguosha->translate(names.first())).arg(Sanguosha->translate(names.last()));
        QListWidgetItem *item = new QListWidgetItem(text, list);
        item->setData(Qt::UserRole, pair);
    }
}

void SecondGeneralPairDialog::addPair()
{
    FreeChooseDialog *chooser = new FreeChooseDialog(this, true);
    connect(chooser, SIGNAL(pair_chosen(QString,QString)), this, SLOT(onPairChosen(QString,QString)));
    connect(chooser, SIGNAL(general_chosen(QString)), this, SLOT(onSingleChosen(QString)));
    chooser->exec();
}

void SecondGeneralPairDialog::onSingleChosen(const QString &)
{
    QMessageBox::information(this, tr("Banned general pairs"), tr("Please select two generals."));
}

void SecondGeneralPairDialog::onPairChosen(const QString &first, const QString &second)
{
    if (first.isEmpty() || second.isEmpty() || first == second)
        return;

    // Sort the names so a pair has a single canonical form
    QString a = first, b = second;
    if (a > b)
        qSwap(a, b);
    const QString key = a + "+" + b;
    if (!m_pairs.contains(key)) {
        m_pairs << key;
        refresh();
    }
}

void SecondGeneralPairDialog::removePair()
{
    QListWidgetItem *item = list->currentItem();
    if (item == nullptr)
        return;
    m_pairs.removeOne(item->data(Qt::UserRole).toString());
    delete item;
}

void SecondGeneralPairDialog::clearPairs()
{
    m_pairs.clear();
    refresh();
}

QWidget *ServerDialog::createMiscTab()
{
    game_start_spinbox = new QSpinBox;
    game_start_spinbox->setRange(0, 10);
    game_start_spinbox->setValue(Config.CountDownSeconds);
    game_start_spinbox->setSuffix(tr(" seconds"));

    nullification_spinbox = new QSpinBox;
    nullification_spinbox->setRange(5, 15);
    nullification_spinbox->setValue(Config.NullificationCountDown);
    nullification_spinbox->setSuffix(tr(" seconds"));

    minimize_dialog_checkbox = new QCheckBox(tr("Minimize the dialog when server runs"));
    minimize_dialog_checkbox->setChecked(Config.EnableMinimizeDialog);

    surrender_at_death_checkbox = new QCheckBox(tr("Surrender at the time of Death"));
    surrender_at_death_checkbox->setChecked(Config.SurrenderAtDeath);

    luck_card_label = new QLabel(tr("Upperlimit for use time of luck card"));
    luck_card_spinbox = new QSpinBox;
    luck_card_spinbox->setRange(0, 3);
    luck_card_spinbox->setValue(Config.LuckCardLimitation);

    QGroupBox *ai_groupbox = new QGroupBox(tr("Artificial intelligence"));
    ai_groupbox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QVBoxLayout *layout = new QVBoxLayout;

    ai_enable_checkbox = new QCheckBox(tr("Enable AI"));
    ai_enable_checkbox->setChecked(Config.EnableAI);

    ai_delay_spinbox = new QSpinBox;
    ai_delay_spinbox->setMinimum(0);
    ai_delay_spinbox->setMaximum(5000);
    ai_delay_spinbox->setValue(Config.OriginAIDelay);
    ai_delay_spinbox->setSuffix(tr(" millisecond"));

    ai_delay_altered_checkbox = new QCheckBox(tr("Alter AI Delay After Death"));
    ai_delay_altered_checkbox->setChecked(Config.AlterAIDelayAD);

    ai_delay_ad_spinbox = new QSpinBox;
    ai_delay_ad_spinbox->setMinimum(0);
    ai_delay_ad_spinbox->setMaximum(5000);
    ai_delay_ad_spinbox->setValue(Config.AIDelayAD);
    ai_delay_ad_spinbox->setSuffix(tr(" millisecond"));
    ai_delay_ad_spinbox->setEnabled(ai_delay_altered_checkbox->isChecked());
    connect(ai_delay_altered_checkbox, SIGNAL(toggled(bool)), ai_delay_ad_spinbox, SLOT(setEnabled(bool)));

    ai_prohibit_blind_attack_checkbox = new QCheckBox(tr("Prohibit Blind Attack"));
    ai_prohibit_blind_attack_checkbox->setToolTip(tr("<font color=#FFFF33>ai will not blindly attack,if this is checked</font>"));
    ai_prohibit_blind_attack_checkbox->setChecked(Config.AIProhibitBlindAttack);

    limit_robot_checkbox = new QCheckBox(tr("Limit AI"));
    limit_robot_checkbox->setToolTip(tr("<font color=#FFFF33>Prohibit add AI when the player num is less than 4 and there is no more than a half of them are human</font>"));
    limit_robot_checkbox->setChecked(Config.LimitRobot);

    layout->addWidget(ai_enable_checkbox);
    layout->addLayout(HLay(new QLabel(tr("AI delay")), ai_delay_spinbox));
    layout->addWidget(ai_delay_altered_checkbox);
    layout->addLayout(HLay(new QLabel(tr("AI delay After Death")), ai_delay_ad_spinbox));
    layout->addWidget(ai_prohibit_blind_attack_checkbox);
    layout->addWidget(limit_robot_checkbox);

    ai_groupbox->setLayout(layout);

    QVBoxLayout *tablayout = new QVBoxLayout;
    tablayout->addLayout(HLay(new QLabel(tr("Game start count down")), game_start_spinbox));
    tablayout->addLayout(HLay(new QLabel(tr("Nullification count down")), nullification_spinbox));
    tablayout->addWidget(minimize_dialog_checkbox);
    tablayout->addWidget(surrender_at_death_checkbox);
    tablayout->addLayout(HLay(luck_card_label, luck_card_spinbox));
    tablayout->addWidget(luck_card_spinbox);
    tablayout->addWidget(ai_groupbox);
    tablayout->addStretch();

    QWidget *widget = new QWidget;
    widget->setLayout(tablayout);
    return widget;
}

void BanlistDialog::switchTo(int item)
{
    this->item = item;
    list = lists.at(item);
}

BanlistDialog::BanlistDialog(QWidget *parent, bool view)
    : QDialog(parent)
{
    setWindowTitle(tr("Select generals that are excluded"));

    if (ban_list.isEmpty())
        ban_list << "Roles"
                 << "HulaoPass"
                 << "03_1v2"
                 << "04_2v2";
    QVBoxLayout *layout = new QVBoxLayout;

    QTabWidget *tab = new QTabWidget;
    layout->addWidget(tab);
    connect(tab, SIGNAL(currentChanged(int)), this, SLOT(switchTo(int)));

    foreach (const QString &item, ban_list) {
        QWidget *apage = new QWidget;

        list = new QListWidget;
        list->setObjectName(item);

        QStringList banlist = Config.value(QString("Banlist/%1").arg(item)).toStringList();
        foreach (const QString &name, banlist)
            addGeneral(name);

        lists << list;

        QVBoxLayout *vlay = new QVBoxLayout;
        vlay->addWidget(list);
        apage->setLayout(vlay);

        tab->addTab(apage, Sanguosha->translate(item));
    }

    QPushButton *add = new QPushButton(tr("Add ..."));
    QPushButton *remove = new QPushButton(tr("Remove"));
    QPushButton *clear = new QPushButton(tr("Clear"));
    QPushButton *ok = new QPushButton(tr("OK"));

    connect(ok, SIGNAL(clicked()), this, SLOT(accept()));
    connect(this, SIGNAL(accepted()), this, SLOT(saveAll()));
    connect(remove, SIGNAL(clicked()), this, SLOT(doRemoveButton()));
    connect(add, SIGNAL(clicked()), this, SLOT(doAddButton()));
    connect(clear, SIGNAL(clicked()), this, SLOT(doClearButton()));

    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addStretch();
    if (!view) {
        hlayout->addWidget(add);
        hlayout->addWidget(remove);
        hlayout->addWidget(clear);
        list = lists.first();
    }

    hlayout->addWidget(ok);
    layout->addLayout(hlayout);

    setLayout(layout);

    foreach (QListWidget *alist, lists) {
        alist->setViewMode(QListView::IconMode);
        alist->setDragDropMode(QListView::NoDragDrop);
    }
}

void BanlistDialog::addGeneral(const QString &name)
{
    QIcon icon(G_ROOM_SKIN.getGeneralPixmap(name, QSanRoomSkin::S_GENERAL_ICON_SIZE_TINY, false));
    QString text = Sanguosha->translate(name);
    QListWidgetItem *item = new QListWidgetItem(icon, text, list);
    item->setSizeHint(QSize(60, 60));
    item->setData(Qt::UserRole, name);
}

void BanlistDialog::doAddButton()
{
    FreeChooseDialog *chooser = new FreeChooseDialog(this, false);
    connect(chooser, SIGNAL(general_chosen(QString)), this, SLOT(addGeneral(QString)));
    chooser->exec();
}

void BanlistDialog::doRemoveButton()
{
    int row = list->currentRow();
    if (row != -1)
        delete list->takeItem(row);
}

void BanlistDialog::doClearButton()
{
    list->clear();
}

void BanlistDialog::save()
{
    QSet<QString> banset;

    for (int i = 0; i < list->count(); i++)
        banset << list->item(i)->data(Qt::UserRole).toString();

    QStringList banlist = banset.toList();
    Config.setValue(QString("Banlist/%1").arg(ban_list.at(item)), QVariant::fromValue(banlist));
}

void BanlistDialog::saveAll()
{
    for (int i = 0; i < lists.length(); i++) {
        switchTo(i);
        save();
    }
}

void ServerDialog::edit1v1Banlist()
{
    BanlistDialog *dialog = new BanlistDialog(this);
    dialog->exec();
}

QGroupBox *ServerDialog::create1v1Box()
{
    QGroupBox *box = new QGroupBox(tr("1v1 options"));
    box->setEnabled(Config.GameMode == "02_1v1");
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QVBoxLayout *vlayout = new QVBoxLayout;

    QComboBox *officialComboBox = new QComboBox;
    officialComboBox->addItem(tr("Classical"), "Classical");
    officialComboBox->addItem("2013", "2013");
    officialComboBox->addItem("OL", "OL");

    official_1v1_ComboBox = officialComboBox;

    QString rule = Config.value("1v1/Rule", "2013").toString();
    if (rule == "2013")
        officialComboBox->setCurrentIndex(1);
    else if (rule == "OL")
        officialComboBox->setCurrentIndex(2);

    vlayout->addLayout(HLay(new QLabel(tr("Rule option")), official_1v1_ComboBox));

    box->setLayout(vlayout);

    return box;
}

QGroupBox *ServerDialog::create3v3Box()
{
    QGroupBox *box = new QGroupBox(tr("3v3 options"));
    box->setEnabled(Config.GameMode == "06_3v3");
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QVBoxLayout *vlayout = new QVBoxLayout;

    QRadioButton *extend = new QRadioButton(tr("Extension mode"));
    QPushButton *extend_edit_button = new QPushButton(tr("General selection ..."));
    extend_edit_button->setEnabled(false);
    connect(extend, SIGNAL(toggled(bool)), extend_edit_button, SLOT(setEnabled(bool)));
    connect(extend_edit_button, SIGNAL(clicked()), this, SLOT(select3v3Generals()));

    exclude_disaster_checkbox = new QCheckBox(tr("Exclude disasters"));
    exclude_disaster_checkbox->setChecked(Config.value("3v3/ExcludeDisasters", true).toBool());

    QComboBox *roleChooseComboBox = new QComboBox;
    roleChooseComboBox->addItem(tr("Normal"), "Normal");
    roleChooseComboBox->addItem(tr("Random"), "Random");
    roleChooseComboBox->addItem(tr("All roles"), "AllRoles");

    role_choose_ComboBox = roleChooseComboBox;

    QString scheme = Config.value("3v3/RoleChoose", "Normal").toString();
    if (scheme == "Random")
        roleChooseComboBox->setCurrentIndex(1);
    else if (scheme == "AllRoles")
        roleChooseComboBox->setCurrentIndex(2);

    vlayout->addLayout(HLay(extend, extend_edit_button));
    vlayout->addWidget(exclude_disaster_checkbox);
    vlayout->addLayout(HLay(new QLabel(tr("Role choose")), role_choose_ComboBox));
    box->setLayout(vlayout);

    extend->setChecked(true);

    return box;
}

QGroupBox *ServerDialog::createXModeBox()
{
    QGroupBox *box = new QGroupBox(tr("XMode options"));
    box->setEnabled(Config.GameMode == "06_XMode");
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QComboBox *roleChooseComboBox = new QComboBox;
    roleChooseComboBox->addItem(tr("Normal"), "Normal");
    roleChooseComboBox->addItem(tr("Random"), "Random");
    roleChooseComboBox->addItem(tr("All roles"), "AllRoles");

    role_choose_xmode_ComboBox = roleChooseComboBox;

    QString scheme = Config.value("XMode/RoleChooseX", "Normal").toString();
    if (scheme == "Random")
        roleChooseComboBox->setCurrentIndex(1);
    else if (scheme == "AllRoles")
        roleChooseComboBox->setCurrentIndex(2);

    box->setLayout(HLay(new QLabel(tr("Role choose")), role_choose_xmode_ComboBox));
    return box;
}

QGroupBox *ServerDialog::createHegemonyBox()
{
    QGroupBox *box = new QGroupBox(tr("Hegemony options"));
    box->setEnabled(isHegemonyGameMode(Config.GameMode));
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QComboBox *firstshow = new QComboBox;
    firstshow->addItem(tr("Not Used"), "None");
    firstshow->addItem(tr("Instant"), "Instant");
    firstshow->addItem(tr("Postponed"), "Postponed");
    hegemony_first_show = firstshow;
    if (Config.HegemonyFirstShowReward == "Instant")
        firstshow->setCurrentIndex(1);
    else if (Config.HegemonyFirstShowReward == "Postponed")
        firstshow->setCurrentIndex(2);

    QComboBox *companion = new QComboBox;
    companion->addItem(tr("Instant"), "Instant");
    companion->addItem(tr("Postponed"), "Postponed");
    hegemony_companion = companion;
    if (Config.HegemonyCompanionReward == "Postponed")
        companion->setCurrentIndex(1);

    QComboBox *halfhpdraw = new QComboBox;
    halfhpdraw->addItem(tr("Instant"), "Instant");
    halfhpdraw->addItem(tr("Postponed"), "Postponed");
    hegemony_half_hp_draw = halfhpdraw;
    if (Config.HegemonyHalfHpReward == "Postponed")
        halfhpdraw->setCurrentIndex(1);

    QComboBox *careeristkill = new QComboBox;
    careeristkill->addItem(tr("As Usual"), "AsUsual");
    careeristkill->addItem(tr("Always draw 3"), "AlwaysDraw3");
    hegemony_careerist_kill = careeristkill;
    if (Config.HegemonyCareeristKillReward == "AlwaysDraw3")
        careeristkill->setCurrentIndex(1);

    QFormLayout *l = new QFormLayout;
    l->addRow(tr("First Show Reward"), firstshow);
    l->addRow(tr("Companion Reward"), companion);
    l->addRow(tr("Half HP Draw Reward"), halfhpdraw);
    l->addRow(tr("Careerist Kill Reward"), careeristkill);

    box->setLayout(l);
    return box;
}

QGroupBox *ServerDialog::createRoleBox()
{
    QGroupBox *box = new QGroupBox(tr("Role options"));
    box->setEnabled(isNormalGameMode(Config.GameMode));
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QComboBox *rule_mode = new QComboBox;
    rule_mode->addItem(tr("Regular"), "classic");
    rule_mode->addItem(tr("Reform Mode"), "reform");
    int mode_index = rule_mode->findData(Config.RoleRuleMode);
    rule_mode->setCurrentIndex(mode_index >= 0 ? mode_index : 0);
    role_rule_mode = rule_mode;

    QPushButton *rule_setup = new QPushButton(tr("Reform rules..."));
    rule_setup->setObjectName(QStringLiteral("roleRuleSetupButton"));

    QSpinBox *royalist = new QSpinBox;
    royalist->setMinimum(0);
    royalist->setMaximum(3);
    role_renegade_win_loyalist_num = royalist;
    royalist->setValue(Config.RoleRenegadeWinLoyalistNum);

    QSpinBox *rebel = new QSpinBox;
    rebel->setMinimum(0);
    rebel->setMaximum(4);
    role_renegade_win_rebel_num = rebel;
    rebel->setValue(Config.RoleRenegadeWinRebelNum);

    QCheckBox *renegade_win = new QCheckBox(tr("Renegade win condition"));
    renegade_win->setChecked(Config.RoleRuleRenegadeWin);
    role_rule_renegade_win = renegade_win;

    QLabel *loyalist_kill_title = new QLabel(tr("Reward for killing a loyalist"));

    QCheckBox *loyalist_draw = new QCheckBox(tr("Draw cards"));
    loyalist_draw->setChecked(Config.RoleRuleLoyalistDraw);
    role_rule_loyalist_draw = loyalist_draw;

    QSpinBox *loyalist_draw_num = new QSpinBox;
    loyalist_draw_num->setRange(1, 10);
    loyalist_draw_num->setValue(Config.RoleRuleLoyalistDrawNum);
    role_rule_loyalist_draw_num = loyalist_draw_num;

    QCheckBox *loyalist_recover = new QCheckBox(tr("Recover HP"));
    loyalist_recover->setChecked(Config.RoleRuleLoyalistRecover);
    role_rule_loyalist_recover = loyalist_recover;

    QSpinBox *loyalist_recover_num = new QSpinBox;
    loyalist_recover_num->setRange(1, 10);
    loyalist_recover_num->setValue(Config.RoleRuleLoyalistRecoverNum);
    role_rule_loyalist_recover_num = loyalist_recover_num;

    QCheckBox *renegade_kill = new QCheckBox(tr("Killer loses HP for killing a renegade"));
    renegade_kill->setChecked(Config.RoleRuleRenegadeKill);
    role_rule_renegade_kill = renegade_kill;

    QSpinBox *renegade_kill_hp = new QSpinBox;
    renegade_kill_hp->setRange(1, 10);
    renegade_kill_hp->setValue(Config.RoleRuleRenegadeKillLoseHp);
    role_rule_renegade_kill_hp = renegade_kill_hp;

    QCheckBox *lord_enhance = new QCheckBox(tr("Lord enhancement"));
    lord_enhance->setChecked(Config.RoleRuleLordEnhance);
    role_rule_lord_enhance = lord_enhance;

    QCheckBox *rear_initial_draw = new QCheckBox(tr("Rear-seat initial hand cards"));
    rear_initial_draw->setChecked(Config.RoleRuleRearInitialDraw);
    rear_initial_draw->setToolTip(tr("Only takes effect in Reform Mode with at least 4 players"));
    role_rule_rear_initial_draw = rear_initial_draw;

    QSpinBox *initial_draw_last1 = new QSpinBox;
    QSpinBox *initial_draw_last2 = new QSpinBox;
    QSpinBox *initial_draw_last3 = new QSpinBox;
    QSpinBox *initial_draw_last4 = new QSpinBox;
    const int initial_draw_values[4] = {Config.RoleInitialDrawLast1, Config.RoleInitialDrawLast2,
                                        Config.RoleInitialDrawLast3, Config.RoleInitialDrawLast4};
    QSpinBox *initial_draw_spins[4] = {initial_draw_last1, initial_draw_last2, initial_draw_last3, initial_draw_last4};
    for (int i = 0; i < 4; i++) {
        initial_draw_spins[i]->setRange(0, 10);
        initial_draw_spins[i]->setValue(initial_draw_values[i]);
    }
    role_initial_draw_last1 = initial_draw_last1;
    role_initial_draw_last2 = initial_draw_last2;
    role_initial_draw_last3 = initial_draw_last3;
    role_initial_draw_last4 = initial_draw_last4;

    QDialog *dialog = new QDialog(this);
    dialog->setObjectName(QStringLiteral("roleRuleDialog"));
    dialog->setWindowTitle(tr("Reform rules"));
    dialog->setMinimumWidth(460);

    const auto make_title = [](QWidget *widget) {
        QFont font = widget->font();
        font.setBold(true);
        widget->setFont(font);
    };

    // All numeric boxes share one width and right-aligned values, so columns line up across rows
    QSpinBox *rule_spins[] = {royalist, rebel, loyalist_draw_num, loyalist_recover_num, renegade_kill_hp,
                              initial_draw_last1, initial_draw_last2, initial_draw_last3, initial_draw_last4};
    for (QSpinBox *spin : rule_spins) {
        spin->setFixedWidth(64);
        spin->setAlignment(Qt::AlignRight);
    }

    QVBoxLayout *dialog_layout = new QVBoxLayout;
    dialog_layout->setContentsMargins(18, 16, 18, 14);
    dialog_layout->setSpacing(10);

    // 1. Renegade win condition
    make_title(renegade_win);
    dialog_layout->addWidget(renegade_win);

    QGridLayout *renegade_layout = new QGridLayout;
    renegade_layout->setContentsMargins(24, 0, 0, 0);
    renegade_layout->setHorizontalSpacing(8);
    renegade_layout->setVerticalSpacing(6);
    renegade_layout->addWidget(new QLabel(tr("Renegade Win with at Most Numbers of Royalists")), 0, 0);
    renegade_layout->addWidget(royalist, 0, 1);
    renegade_layout->addWidget(new QLabel(tr("Renegade Win with at Most Numbers of Rebels")), 1, 0);
    renegade_layout->addWidget(rebel, 1, 1);
    renegade_layout->setColumnStretch(2, 1);
    dialog_layout->addLayout(renegade_layout);

    // 2. Rewards for killing a loyalist; each reward is an independent option and the two
    //    are alternatives, not both
    make_title(loyalist_kill_title);
    dialog_layout->addWidget(loyalist_kill_title);

    QLabel *loyalist_or = new QLabel(tr("Or"));
    QVBoxLayout *kill_layout = new QVBoxLayout;
    kill_layout->setContentsMargins(24, 0, 0, 0);
    kill_layout->setSpacing(6);

    QHBoxLayout *kill_rewards = new QHBoxLayout;
    kill_rewards->setSpacing(6);
    kill_rewards->addWidget(loyalist_draw);
    kill_rewards->addWidget(loyalist_draw_num);
    kill_rewards->addSpacing(6);
    kill_rewards->addWidget(loyalist_or);
    kill_rewards->addSpacing(6);
    kill_rewards->addWidget(loyalist_recover);
    kill_rewards->addWidget(loyalist_recover_num);
    kill_rewards->addStretch();
    kill_layout->addLayout(kill_rewards);
    dialog_layout->addLayout(kill_layout);

    // 3. Penalty for killing a renegade
    QLabel *renegade_kill_title = new QLabel(tr("Reward for killing a renegade"));
    make_title(renegade_kill_title);
    dialog_layout->addWidget(renegade_kill_title);

    QHBoxLayout *renegade_kill_layout = new QHBoxLayout;
    renegade_kill_layout->setContentsMargins(24, 0, 0, 0);
    renegade_kill_layout->setSpacing(6);
    renegade_kill_layout->addWidget(renegade_kill);
    renegade_kill_layout->addWidget(renegade_kill_hp);
    renegade_kill_layout->addStretch();
    dialog_layout->addLayout(renegade_kill_layout);

    // 4. Lord enhancement
    make_title(lord_enhance);
    dialog_layout->addWidget(lord_enhance);

    QVBoxLayout *lord_layout = new QVBoxLayout;
    lord_layout->setContentsMargins(24, 0, 0, 0);
    lord_layout->setSpacing(6);
    QLabel *lord_enhance_hint = new QLabel(tr("In the first round the lord gains the skill \"Destiny\": after taking damage, you may draw 1 card, and the lord is not a legal target of delayed tricks."));
    lord_enhance_hint->setWordWrap(true);
    lord_layout->addWidget(lord_enhance_hint);
    dialog_layout->addLayout(lord_layout);

    // 5. Rear-seat initial hand cards (independent of the boxes above)
    make_title(rear_initial_draw);
    dialog_layout->addWidget(rear_initial_draw);

    QGridLayout *initial_draw_layout = new QGridLayout;
    initial_draw_layout->setContentsMargins(24, 0, 0, 0);
    initial_draw_layout->setHorizontalSpacing(8);
    initial_draw_layout->setVerticalSpacing(6);
    const QString seat_labels[4] = {tr("Last seat"), tr("2nd from last"), tr("3rd from last"), tr("4th from last")};
    for (int i = 0; i < 4; i++) {
        QLabel *seat_label = new QLabel(seat_labels[i]);
        seat_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        const int row = i / 2;
        // pairs at columns (0,1) and (3,4); column 2 is the gap between them
        const int col = (i % 2) * 3;
        initial_draw_layout->addWidget(seat_label, row, col);
        initial_draw_layout->addWidget(initial_draw_spins[i], row, col + 1);
    }
    initial_draw_layout->setColumnMinimumWidth(2, 22);
    initial_draw_layout->setColumnStretch(5, 1);
    dialog_layout->addLayout(initial_draw_layout);

    dialog_layout->addSpacing(4);

    QHBoxLayout *dialog_buttons = new QHBoxLayout;
    dialog_buttons->addStretch();
    QPushButton *close_button = new QPushButton(tr("Close"));
    close_button->setMinimumWidth(80);
    connect(close_button, &QPushButton::clicked, dialog, &QDialog::accept);
    dialog_buttons->addWidget(close_button);
    dialog_layout->addLayout(dialog_buttons);

    dialog->setLayout(dialog_layout);

    connect(rule_setup, &QPushButton::clicked, this, [dialog]() { dialog->exec(); });

    auto update_rule_ui = [=]() {
        const bool reform = (rule_mode->currentData().toString() == "reform");
        rule_setup->setEnabled(reform);
        if (!reform) {
            royalist->setValue(0);
            rebel->setValue(0);
            initial_draw_last1->setValue(6);
            initial_draw_last2->setValue(6);
            initial_draw_last3->setValue(5);
            initial_draw_last4->setValue(5);
            loyalist_draw_num->setValue(2);
            loyalist_recover_num->setValue(1);
            renegade_kill_hp->setValue(1);
        }
        const bool win_enabled = reform && renegade_win->isChecked();
        royalist->setEnabled(win_enabled);
        rebel->setEnabled(win_enabled);
        const bool kill_enabled = reform;
        loyalist_or->setEnabled(kill_enabled);
        loyalist_draw->setEnabled(kill_enabled);
        loyalist_recover->setEnabled(kill_enabled);
        loyalist_draw_num->setEnabled(kill_enabled && loyalist_draw->isChecked());
        loyalist_recover_num->setEnabled(kill_enabled && loyalist_recover->isChecked());
        renegade_kill_hp->setEnabled(reform && renegade_kill->isChecked());
        const bool rear_enabled = reform && rear_initial_draw->isChecked();
        initial_draw_last1->setEnabled(rear_enabled);
        initial_draw_last2->setEnabled(rear_enabled);
        initial_draw_last3->setEnabled(rear_enabled);
        initial_draw_last4->setEnabled(rear_enabled);
    };
    connect(rule_mode, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [update_rule_ui](int) { update_rule_ui(); });
    connect(renegade_win, &QCheckBox::toggled, this, [update_rule_ui](bool) { update_rule_ui(); });
    connect(loyalist_draw, &QCheckBox::toggled, this, [update_rule_ui](bool) { update_rule_ui(); });
    connect(loyalist_recover, &QCheckBox::toggled, this, [update_rule_ui](bool) { update_rule_ui(); });
    connect(renegade_kill, &QCheckBox::toggled, this, [update_rule_ui](bool) { update_rule_ui(); });
    connect(rear_initial_draw, &QCheckBox::toggled, this, [update_rule_ui](bool) { update_rule_ui(); });
    update_rule_ui();

    QWidget *mode_widget = new QWidget;
    QHBoxLayout *mode_layout = new QHBoxLayout(mode_widget);
    mode_layout->setContentsMargins(0, 0, 0, 0);
    mode_layout->addWidget(rule_mode);
    mode_layout->addWidget(rule_setup);
    QFormLayout *top = new QFormLayout;
    top->addRow(tr("Rule mode"), mode_widget);

    QVBoxLayout *box_layout = new QVBoxLayout;
    box_layout->addLayout(top);
    box->setLayout(box_layout);
    return box;
}

QGroupBox *ServerDialog::createGameModeBox()
{
    QGroupBox *mode_box = new QGroupBox(tr("Game mode"));
    mode_group = new QButtonGroup;

    QObjectList item_list;

    // normal modes
    QMap<QString, QString> modes = Sanguosha->getAvailableModes();
    QStringList keys = modes.keys();
    keys.removeOne("03_1v2");
    keys.removeOne("04_2v2");
    keys.insert(14, "04_2v2");
    keys.insert(14, "03_1v2");

    foreach (const QString &key, keys) {
        QRadioButton *button = new QRadioButton(modes.value(key));
        button->setObjectName(key);
        mode_group->addButton(button);

        if (key == Config.GameMode)
            button->setChecked(true);

        connect(button, SIGNAL(toggled(bool)), this, SLOT(checkCurrentBtnIsHegemonyMode(bool)));
        connect(button, SIGNAL(toggled(bool)), this, SLOT(checkCurrentBtnIsRoleMode(bool)));

        if (key == "02_1v1") {
            QGroupBox *box = create1v1Box();
            connect(button, SIGNAL(toggled(bool)), box, SLOT(setEnabled(bool)));

            item_list << button << box;
        } else if (key == "06_3v3") {
            QGroupBox *box = create3v3Box();
            connect(button, SIGNAL(toggled(bool)), box, SLOT(setEnabled(bool)));

            item_list << button << box;
        } else if (key == "06_XMode") {
            QGroupBox *box = createXModeBox();
            connect(button, SIGNAL(toggled(bool)), box, SLOT(setEnabled(bool)));

            item_list << button << box;
        } else if (key == "hegemony_10") {
            hegemonyBox = createHegemonyBox();

            item_list << button << hegemonyBox;
        } else if (key == "10pz") {
            roleBox = createRoleBox();

            item_list << button << roleBox;
        } else if (key == "03_1v2" || key == "04_2v2") {
            // Team sharing is decided before the room exists, so the switch sits
            // next to the mode instead of inside the room panel. Same row layout
            // as the custom test mode below: the button keeps its left edge aligned
            // with the text of the other modes.
            QWidget *row = new QWidget;
            QHBoxLayout *h = new QHBoxLayout(row);
            h->setContentsMargins(0, 0, 0, 0);
            h->setSpacing(8);
            QPushButton *setup_button = new QPushButton(tr("Setup..."), row);
            setup_button->setFixedHeight(22);
            const QString shared_mode = key;
            connect(setup_button, &QPushButton::clicked, this, [this, shared_mode]() {
                TeamShareDialog dialog(shared_mode, this);
                dialog.exec();
            });
            h->addWidget(button, 0, Qt::AlignVCenter);
            h->addWidget(setup_button, 0, Qt::AlignVCenter);
            h->addStretch();

            item_list << row;
        } else if (key == "aitest") {
            // Selecting this mode reads the scene file used last time, so there is no need to click "Setup..." first
            const QString scene = Config.value("AITest/Scene", QString()).toString();
            if (!AITest::instance()->isLoaded() && !scene.isEmpty() && QFileInfo(scene).exists())
                AITest::instance()->load(scene);

            // The radio button and "Setup..." share a row: the button sits right of the text, its left edge aligned with the other modes
            QWidget *row = new QWidget;
            QHBoxLayout *h = new QHBoxLayout(row);
            h->setContentsMargins(0, 0, 0, 0);
            h->setSpacing(8);
            QPushButton *setup_button = new QPushButton(tr("Setup..."), row);
            setup_button->setFixedHeight(22);
            connect(setup_button, &QPushButton::clicked, this, [this]() {
                AITestDialog *dialog = AITestDialog::getInstance(this);
                // The table splits the general column only while double generals are on, and
                // the check box is the state that will be written to Config on OK
                dialog->setDoubleGeneral(second_general_checkbox->isChecked());
                QStringList banned_card_packages;
                if (extension_group != nullptr) {
                    foreach (QAbstractButton *button, extension_group->buttons()) {
                        if (!button->isChecked())
                            banned_card_packages << button->objectName();
                    }
                }
                dialog->setCardPackageBanList(banned_card_packages);
                dialog->exec();
            });
            h->addWidget(button, 0, Qt::AlignVCenter);
            h->addWidget(setup_button, 0, Qt::AlignVCenter);
            h->addStretch();

            item_list << row;
        } else {
            item_list << button;
        }
    }

    QVBoxLayout *left = new QVBoxLayout;
    QVBoxLayout *right = new QVBoxLayout;

    for (int i = 0; i < item_list.length(); i++) {
        QObject *item = item_list.at(i);
        QVBoxLayout *side = i < 15 ? left : right;

        if (item->isWidgetType()) {
            QWidget *widget = qobject_cast<QWidget *>(item);
            side->addWidget(widget);
        } else {
            QLayout *item_layout = qobject_cast<QLayout *>(item);
            side->addLayout(item_layout);
        }
    }

    left->addStretch();
    right->addStretch();

    QHBoxLayout *layout = new QHBoxLayout;
    layout->addLayout(left);
    layout->addLayout(right);

    mode_box->setLayout(layout);

    return mode_box;
}

QLayout *ServerDialog::createButtonLayout()
{
    QHBoxLayout *button_layout = new QHBoxLayout;
    button_layout->addStretch();

    QPushButton *ok_button = new QPushButton(tr("OK"));
    QPushButton *cancel_button = new QPushButton(tr("Cancel"));

    button_layout->addWidget(ok_button);
    button_layout->addWidget(cancel_button);

    connect(ok_button, SIGNAL(clicked()), this, SLOT(onOkButtonClicked()));
    connect(cancel_button, SIGNAL(clicked()), this, SLOT(reject()));

    return button_layout;
}

void ServerDialog::onDetectButtonClicked()
{
    QHostInfo vHostInfo = QHostInfo::fromName(QHostInfo::localHostName());
    QList<QHostAddress> vAddressList = vHostInfo.addresses();
    foreach (const QHostAddress &address, vAddressList) {
        if (!address.isNull() && address != QHostAddress::LocalHost && address.protocol() == QAbstractSocket::IPv4Protocol) {
            address_edit->setText(address.toString());
            return;
        }
    }
}

void ServerDialog::onOkButtonClicked()
{
    // Two generals need a pool large enough for every seat to see a full choice list
    if (second_general_checkbox->isChecked() && !checkSecondGeneralPool())
        return;

    accept();
}

int ServerDialog::selectedGeneralCount() const
{
    // Packages without a checkbox (standard, mixed packs) count as enabled
    QSet<QString> disabled;
    if (extension_group != nullptr) {
        foreach (QAbstractButton *button, extension_group->buttons()) {
            if (!button->isChecked())
                disabled << button->objectName();
        }
    }

    const QStringList banned = Config.value("Banlist/Roles").toStringList();

    int total = 0;
    foreach (const General *general, Sanguosha->findChildren<const General *>()) {
        if (general->isTotallyHidden())
            continue;
        if (disabled.contains(general->getPackage()))
            continue;
        if (banned.contains(general->objectName()))
            continue;
        total++;
    }
    return total;
}

bool ServerDialog::checkSecondGeneralPool()
{
    const QString mode = mode_group->checkedButton()->objectName();
    const int players = Sanguosha->getPlayerCount(mode);
    if (players <= 0)
        return true; // free-form mode, nothing to compare against

    int max_choice = maxchoice_spinbox->value();
    if (mode == "03_1v2")
        max_choice = qMax(qMax(landlord_maxchoice_spinbox->value(), peasant_maxchoice_spinbox->value()), 2);
    max_choice = qMax(max_choice, 2);

    const int needed = players * max_choice;
    const int available = selectedGeneralCount();
    if (available >= needed)
        return true;

    QMessageBox::warning(this, tr("Warning"),
                         tr("The general pool is not large enough for two generals: %1 generals available, %2 required.")
                             .arg(available)
                             .arg(needed));
    return false;
}

void ServerDialog::updateSecondGeneralLimits()
{
    // A pair needs at least two candidates per seat
    const bool second = second_general_checkbox->isChecked();
    maxchoice_spinbox->setMinimum(second ? 2 : 3);
    if (second && maxchoice_spinbox->value() < 2)
        maxchoice_spinbox->setValue(2);
}

Select3v3GeneralDialog::Select3v3GeneralDialog(QDialog *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Select generals in extend 3v3 mode"));
    ex_generals = Config.value("3v3/ExtensionGenerals").toStringList().toSet();
    QVBoxLayout *layout = new QVBoxLayout;
    tab_widget = new QTabWidget;
    fillTabWidget();

    QPushButton *ok_button = new QPushButton(tr("OK"));
    connect(ok_button, SIGNAL(clicked()), this, SLOT(accept()));
    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addStretch();
    hlayout->addWidget(ok_button);

    layout->addWidget(tab_widget);
    layout->addLayout(hlayout);
    setLayout(layout);
    setMinimumWidth(550);

    connect(this, SIGNAL(accepted()), this, SLOT(save3v3Generals()));
}

void Select3v3GeneralDialog::fillTabWidget()
{
    QList<const Package *> packages = Sanguosha->findChildren<const Package *>();
    foreach (const Package *package, packages) {
        switch (package->getType()) {
        case Package::GeneralPack:
        case Package::MixedPack: {
            QListWidget *list = new QListWidget;
            list->setViewMode(QListView::IconMode);
            list->setDragDropMode(QListView::NoDragDrop);
            fillListWidget(list, package);

            tab_widget->addTab(list, Sanguosha->translate(package->objectName()));
        }
        default:
            break;
        }
    }
}

void Select3v3GeneralDialog::fillListWidget(QListWidget *list, const Package *pack)
{
    QList<const General *> generals = pack->findChildren<const General *>();
    foreach (const General *general, generals) {
        if (Sanguosha->isGeneralHidden(general->objectName()))
            continue;

        QListWidgetItem *item = new QListWidgetItem(list);
        item->setData(Qt::UserRole, general->objectName());
        item->setIcon(QIcon(G_ROOM_SKIN.getGeneralPixmap(general->objectName(), QSanRoomSkin::S_GENERAL_ICON_SIZE_TINY, false)));

        bool checked = false;
        if (ex_generals.isEmpty()) {
            checked = (pack->objectName() == "standard" || pack->objectName() == "wind") && general->objectName() != "yuji";
        } else
            checked = ex_generals.contains(general->objectName());

        if (checked)
            item->setCheckState(Qt::Checked);
        else
            item->setCheckState(Qt::Unchecked);
    }

    QAction *action = new QAction(tr("Check/Uncheck all"), list);
    list->addAction(action);
    list->setContextMenuPolicy(Qt::ActionsContextMenu);
    list->setResizeMode(QListView::Adjust);

    connect(action, SIGNAL(triggered()), this, SLOT(toggleCheck()));
}

void ServerDialog::checkCurrentBtnIsHegemonyMode(bool v)
{
    QRadioButton *button = qobject_cast<QRadioButton *>(sender());
    if (button != nullptr && v) {
        const bool hegemony = isHegemonyGameMode(button->objectName());
        hegemonyBox->setEnabled(hegemony);

        // Two generals are mandatory in hegemony and optional everywhere else
        if (second_general_checkbox != nullptr) {
            second_general_checkbox->setEnabled(!hegemony);
            if (hegemony) {
                // Remember the player's own choice once, then force the box on. Coming back to
                // another mode has to restore that choice instead of leaving hegemony's value
                // behind, which used to hand him two generals he never asked for.
                if (!second_general_forced) {
                    user_second_general = second_general_checkbox->isChecked();
                    second_general_forced = true;
                }
                second_general_checkbox->setChecked(true);
            } else if (second_general_forced) {
                second_general_forced = false;
                second_general_checkbox->setChecked(user_second_general);
            }
        }

        // The hegemony max HP rule is fixed, so its settings cannot be edited
        if (second_general_button != nullptr)
            second_general_button->setEnabled(!hegemony);
    }
}

void ServerDialog::checkCurrentBtnIsRoleMode(bool v)
{
    QRadioButton *button = qobject_cast<QRadioButton *>(sender());
    if (button != nullptr && v)
        roleBox->setEnabled(isNormalGameMode(button->objectName()));
}

void Select3v3GeneralDialog::toggleCheck()
{
    QWidget *widget = tab_widget->currentWidget();
    QListWidget *list = qobject_cast<QListWidget *>(widget);

    if (list == nullptr || list->item(0) == nullptr)
        return;

    bool checked = list->item(0)->checkState() != Qt::Checked;

    for (int i = 0; i < list->count(); i++)
        list->item(i)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}

void Select3v3GeneralDialog::save3v3Generals()
{
    ex_generals.clear();

    for (int i = 0; i < tab_widget->count(); i++) {
        QWidget *widget = tab_widget->widget(i);
        QListWidget *list = qobject_cast<QListWidget *>(widget);
        if (list != nullptr) {
            for (int j = 0; j < list->count(); j++) {
                QListWidgetItem *item = list->item(j);
                if (item->checkState() == Qt::Checked)
                    ex_generals << item->data(Qt::UserRole).toString();
            }
        }
    }

    QStringList list = ex_generals.toList();
    QVariant data = QVariant::fromValue(list);
    Config.setValue("3v3/ExtensionGenerals", data);
}

void ServerDialog::select3v3Generals()
{
    QDialog *dialog = new Select3v3GeneralDialog(this);
    dialog->exec();
}

bool ServerDialog::config()
{
    exec();

    if (result() != Accepted)
        return false;

    Config.ServerName = server_name_edit->text();
    Config.OperationTimeout = timeout_spinbox->value();
    Config.OperationNoLimit = nolimit_checkbox->isChecked();
    Config.RandomSeat = random_seat_checkbox->isChecked();
    Config.AssignLatestGeneral = assign_latest_general_checkbox->isChecked();
    Config.EnableCheat = enable_cheat_checkbox->isChecked();
    Config.FreeChoose = Config.EnableCheat && free_choose_checkbox->isChecked();
    Config.FreeAssignSelf = Config.EnableCheat && free_assign_self_checkbox->isChecked() && free_assign_checkbox->isEnabled();
    Config.ForbidSIMC = forbid_same_ip_checkbox->isChecked();
    Config.DisableChat = disable_chat_checkbox->isChecked();
    Config.setValue("RecordOmniscient", record_omniscient_checkbox->isChecked());
    Config.MaxHpScheme = second_general_max_hp_scheme;
    if (Config.MaxHpScheme == 0)
        Config.Scheme0Subtraction = second_general_scheme0_subtraction;
    else
        Config.Scheme0Subtraction = 3;
    Config.PreventAwakenBelow3 = second_general_prevent_awaken_below3;
    Config.Address = address_edit->text();
    Config.CountDownSeconds = game_start_spinbox->value();

    Config.NullificationCountDown = nullification_spinbox->value();
    Config.EnableMinimizeDialog = minimize_dialog_checkbox->isChecked();
    Config.EnableAI = ai_enable_checkbox->isChecked();
    Config.OriginAIDelay = ai_delay_spinbox->value();
    Config.AIDelay = Config.OriginAIDelay;
    Config.AIDelayAD = ai_delay_ad_spinbox->value();
    Config.AlterAIDelayAD = ai_delay_altered_checkbox->isChecked();
    Config.AIProhibitBlindAttack = ai_prohibit_blind_attack_checkbox->isChecked();
    Config.LimitRobot = limit_robot_checkbox->isChecked();
    Config.ServerPort = port_edit->text().toInt();
    Config.DisableLua = disable_lua_checkbox->isChecked();
    Config.SurrenderAtDeath = surrender_at_death_checkbox->isChecked();
    Config.LuckCardLimitation = luck_card_spinbox->value();

    // game mode
    QString objname = mode_group->checkedButton()->objectName();

    Config.GameMode = objname;
    Config.Enable2ndGeneral = isHegemonyGameMode(Config.GameMode) || second_general_checkbox->isChecked();

    if (isHegemonyGameMode(Config.GameMode)) {
        Config.HegemonyFirstShowReward = hegemony_first_show->itemData(hegemony_first_show->currentIndex()).toString();
        Config.HegemonyCompanionReward = hegemony_companion->itemData(hegemony_companion->currentIndex()).toString();
        Config.HegemonyHalfHpReward = hegemony_half_hp_draw->itemData(hegemony_half_hp_draw->currentIndex()).toString();
        Config.HegemonyCareeristKillReward = hegemony_careerist_kill->itemData(hegemony_careerist_kill->currentIndex()).toString();
    } else if (isNormalGameMode(Config.GameMode)) {
        Config.RoleRuleMode = role_rule_mode->currentData().toString();
        Config.RoleRuleRenegadeWin = role_rule_renegade_win->isChecked();
        Config.RoleRuleLoyalistDraw = role_rule_loyalist_draw->isChecked();
        Config.RoleRuleLoyalistRecover = role_rule_loyalist_recover->isChecked();
        Config.RoleRuleRenegadeKill = role_rule_renegade_kill->isChecked();
        Config.RoleRuleLordEnhance = role_rule_lord_enhance->isChecked();
        Config.RoleRuleRearInitialDraw = role_rule_rear_initial_draw->isChecked();
        if (Config.RoleRuleMode == "reform") {
            Config.RoleRenegadeWinLoyalistNum = role_renegade_win_loyalist_num->value();
            Config.RoleRenegadeWinRebelNum = role_renegade_win_rebel_num->value();
            Config.RoleRuleLoyalistDrawNum = qBound(1, role_rule_loyalist_draw_num->value(), 10);
            Config.RoleRuleLoyalistRecoverNum = qBound(1, role_rule_loyalist_recover_num->value(), 10);
            Config.RoleRuleRenegadeKillLoseHp = qBound(1, role_rule_renegade_kill_hp->value(), 10);
            Config.RoleInitialDrawLast1 = role_initial_draw_last1->value();
            Config.RoleInitialDrawLast2 = role_initial_draw_last2->value();
            Config.RoleInitialDrawLast3 = role_initial_draw_last3->value();
            Config.RoleInitialDrawLast4 = role_initial_draw_last4->value();
        } else {
            Config.RoleRenegadeWinLoyalistNum = 0;
            Config.RoleRenegadeWinRebelNum = 0;
            Config.RoleRuleLoyalistDrawNum = 2;
            Config.RoleRuleLoyalistRecoverNum = 1;
            Config.RoleRuleRenegadeKillLoseHp = 1;
            Config.RoleInitialDrawLast1 = 6;
            Config.RoleInitialDrawLast2 = 6;
            Config.RoleInitialDrawLast3 = 5;
            Config.RoleInitialDrawLast4 = 5;
        }
    }

    Config.setValue("ServerName", Config.ServerName);
    Config.setValue("GameMode", Config.GameMode);
    Config.setValue("OperationTimeout", Config.OperationTimeout);
    Config.setValue("OperationNoLimit", Config.OperationNoLimit);
    Config.setValue("RandomSeat", Config.RandomSeat);
    Config.setValue("AssignLatestGeneral", Config.AssignLatestGeneral);
    Config.setValue("EnableCheat", Config.EnableCheat);
    Config.setValue("FreeChoose", Config.FreeChoose);
    Config.setValue("FreeAssign", Config.EnableCheat && free_assign_checkbox->isChecked());
    Config.setValue("FreeAssignSelf", Config.FreeAssignSelf);
    Config.setValue("PileSwappingLimitation", pile_swapping_spinbox->value());
    Config.setValue("WithoutLordskill", without_lordskill_checkbox->isChecked());
    Config.setValue("EnableSPConvert", sp_convert_checkbox->isChecked());
    Config.setValue("MaxChoice", maxchoice_spinbox->value());
    Config.setValue("GodLimit", godlimit_spinbox->value());
    Config.setValue("LordMaxChoice", lord_maxchoice_spinbox->value());
    Config.setValue("NonLordMaxChoice", nonlord_maxchoice_spinbox->value());
    Config.setValue("LandlordMaxChoice", landlord_maxchoice_spinbox->value());
    Config.setValue("PeasantMaxChoice", peasant_maxchoice_spinbox->value());

    Config.setValue("ForbidSIMC", Config.ForbidSIMC);
    Config.setValue("DisableChat", Config.DisableChat);
    Config.setValue("Enable2ndGeneral", Config.Enable2ndGeneral);
    Config.setValue("MaxHpScheme", Config.MaxHpScheme);
    Config.setValue("Scheme0Subtraction", Config.Scheme0Subtraction);
    Config.setValue("PreventAwakenBelow3", Config.PreventAwakenBelow3);
    Config.setValue("Banlist/SecondGeneralPairs", second_general_banned_pairs);
    Config.setValue("CountDownSeconds", game_start_spinbox->value());
    Config.setValue("NullificationCountDown", nullification_spinbox->value());
    Config.setValue("EnableMinimizeDialog", Config.EnableMinimizeDialog);
    Config.setValue("EnableAI", Config.EnableAI);
    Config.setValue("OriginAIDelay", Config.OriginAIDelay);
    Config.setValue("AlterAIDelayAD", ai_delay_altered_checkbox->isChecked());
    Config.setValue("AIDelayAD", Config.AIDelayAD);
    Config.setValue("AIProhibitBlindAttack", Config.AIProhibitBlindAttack);
    Config.setValue("LimitRobot", Config.LimitRobot);

    Config.setValue("SurrenderAtDeath", Config.SurrenderAtDeath);
    Config.setValue("LuckCardLimitation", Config.LuckCardLimitation);
    Config.setValue("ServerPort", Config.ServerPort);
    Config.setValue("Address", Config.Address);
    Config.setValue("DisableLua", disable_lua_checkbox->isChecked());
#if 0
    Config.beginGroup("3v3");
    //Config.setValue("UsingExtension", !official_3v3_radiobutton->isChecked());
    Config.setValue("RoleChoose", role_choose_ComboBox->itemData(role_choose_ComboBox->currentIndex()).toString());
    Config.setValue("ExcludeDisaster", exclude_disaster_checkbox->isChecked());
    //Config.setValue("OfficialRule", official_3v3_ComboBox->itemData(official_3v3_ComboBox->currentIndex()).toString());
    Config.endGroup();

    Config.beginGroup("1v1");
    Config.setValue("Rule", official_1v1_ComboBox->itemData(official_1v1_ComboBox->currentIndex()).toString());
    //Config.setValue("UsingExtension", kof_using_extension_checkbox->isChecked());
    //Config.setValue("UsingCardExtension", kof_card_extension_checkbox->isChecked());
    Config.endGroup();

    //Config.beginGroup("XMode");
    //Config.setValue("RoleChooseX", role_choose_xmode_ComboBox->itemData(role_choose_xmode_ComboBox->currentIndex()).toString());
    //Config.endGroup();
#endif
    if (isHegemonyGameMode(Config.GameMode)) {
        Config.setValue("HegemonyFirstShowReward", Config.HegemonyFirstShowReward);
        Config.setValue("HegemonyCompanionReward", Config.HegemonyCompanionReward);
        Config.setValue("HegemonyHalfHpReward", Config.HegemonyHalfHpReward);
        Config.setValue("HegemonyCareeristKillReward", Config.HegemonyCareeristKillReward);
    } else if (isNormalGameMode(Config.GameMode)) {
        Config.setValue("RoleRenegadeWinLoyalistNum", Config.RoleRenegadeWinLoyalistNum);
        Config.setValue("RoleRenegadeWinRebelNum", Config.RoleRenegadeWinRebelNum);
    }
    Config.setValue("RoleRuleMode", Config.RoleRuleMode);
    Config.setValue("RoleRuleRenegadeWin", Config.RoleRuleRenegadeWin);
    Config.setValue("RoleRuleLoyalistDraw", Config.RoleRuleLoyalistDraw);
    Config.setValue("RoleRuleLoyalistRecover", Config.RoleRuleLoyalistRecover);
    Config.setValue("RoleRuleRenegadeKill", Config.RoleRuleRenegadeKill);
    Config.setValue("RoleRuleLordEnhance", Config.RoleRuleLordEnhance);
    Config.setValue("RoleRuleRearInitialDraw", Config.RoleRuleRearInitialDraw);
    Config.setValue("RoleRuleLoyalistDrawNum", Config.RoleRuleLoyalistDrawNum);
    Config.setValue("RoleRuleLoyalistRecoverNum", Config.RoleRuleLoyalistRecoverNum);
    Config.setValue("RoleRuleRenegadeKillLoseHp", Config.RoleRuleRenegadeKillLoseHp);
    Config.setValue("RoleInitialDrawLast1", Config.RoleInitialDrawLast1);
    Config.setValue("RoleInitialDrawLast2", Config.RoleInitialDrawLast2);
    Config.setValue("RoleInitialDrawLast3", Config.RoleInitialDrawLast3);
    Config.setValue("RoleInitialDrawLast4", Config.RoleInitialDrawLast4);

    QSet<QString> ban_packages;
    // The in-process host reads its banned packages from the engine copy, which only ever
    // grows: a package unchecked in a previous game would stay banned until the program
    // restarts. Rebuild it from the current dialog instead.
    Sanguosha->clearBanPackages();
    QList<QAbstractButton *> checkboxes = extension_group->buttons();
    foreach (QAbstractButton *checkbox, checkboxes) {
        if (!checkbox->isChecked()) {
            QString package_name = checkbox->objectName();
            Sanguosha->addBanPackage(package_name);
            ban_packages.insert(package_name);
        }
    }

    Config.BanPackages = ban_packages.toList();
    Config.setValue("BanPackages", Config.BanPackages);

    return true;
}

Server::Server(QObject *parent)
    : QObject(parent)
{
    server = new NativeServerSocket;
    server->setParent(this);

    //synchronize ServerInfo on the server side to avoid ambiguous usage of Config and ServerInfo
    ServerInfo.parse(Sanguosha->getSetupString());

    current = nullptr;
    createNewRoom();

    connect(server, SIGNAL(new_connection(ClientSocket *)), this, SLOT(processNewConnection(ClientSocket *)));
    connect(qApp, SIGNAL(aboutToQuit()), this, SLOT(deleteLater()));
}

void Server::broadcast(const QString &msg)
{
    QString to_sent = msg.toUtf8().toBase64();
    JsonArray arg;
    arg << "." << to_sent;

    Packet packet(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_SPEAK);
    packet.setMessageBody(arg);
    foreach (Room *room, rooms)
        room->broadcastInvoke(&packet);
}

bool Server::listen()
{
    return server->listen();
}

void Server::daemonize()
{
    server->daemonize();
}

Room *Server::createNewRoom()
{
    // Custom test: the room is created with the real mode chosen in the scene (role mode / landlord / happy pair / hegemony),
    // so the role table, win rules and client UI all follow the native logic; whether the scene is applied is marked by a tag.
    const bool ai_test = Config.GameMode == "aitest" && AITest::instance()->isLoaded();
    QString room_mode = ai_test ? AITest::instance()->roomMode() : Config.GameMode;
    if (room_mode == QLatin1String("aitest"))
        room_mode = QStringLiteral("05p"); // no scene loaded: treat it as a normal 5-player role mode
    // A scene in a hegemony mode needs the dual-general rules even though the dialog
    // checked the option against Config.GameMode ("aitest") rather than the scene's mode.
    if (ai_test && isHegemonyGameMode(room_mode))
        Config.Enable2ndGeneral = true;

    Room *new_room = new Room(this, room_mode);
    if (new_room->getLuaState() == nullptr) {
        delete new_room;
        return nullptr;
    }
    if (ai_test)
        new_room->setTag("AITest", true);
    current = new_room;
    rooms.insert(current);

    connect(current, SIGNAL(room_message(QString)), this, SIGNAL(server_message(QString)));
    connect(current, SIGNAL(game_over(QString)), this, SLOT(gameOver()));

    return current;
}

void Server::processNewConnection(ClientSocket *socket)
{
    Packet packet(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_CHECK_VERSION);
    packet.setMessageBody((Sanguosha->getVersion()));
    socket->send((packet.toString()));
    emit server_message(tr("%1 connected").arg(socket->peerName()));

    connect(socket, SIGNAL(message_got(const char *)), this, SLOT(processRequest(const char *)));
}

void Server::processRequest(const char *request)
{
    ClientSocket *socket = qobject_cast<ClientSocket *>(sender());
    socket->disconnect(this, SLOT(processRequest(const char *)));

    Packet signup;
    if (!signup.parse(request) || signup.getCommandType() != S_COMMAND_SIGNUP) {
        emit server_message(tr("Invalid signup string: %1").arg(request));
        QSanProtocol::Packet packet(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_WARN);
        packet.setMessageBody("INVALID_FORMAT");
        socket->send(packet.toString());
        socket->disconnectFromHost();
        return;
    }

    const JsonArray &body = signup.getMessageBody().value<JsonArray>();
    QString urlPath = body[0].toString();

    enum
    {
        DefaultConnect,
        Observe,
        Reconnect,
    } connectionType
        = DefaultConnect;

    QStringList ps = urlPath.split('/', QString::SkipEmptyParts);
    QString messageBodyToSend;
    if (ps.length() == 0) {
        // default connected
    } else {
        if (ps.length() == 2) {
            // check valid ps.first
            if (ps.first() == "reconnect") {
                connectionType = Reconnect;

                // check valid ps.last
                if (!ps.last().startsWith("sgs")) {
                    emit server_message(tr("reconnect username incorrect: %1").arg(ps.last()));
                    messageBodyToSend = "USERNAME_INCORRECT";
                } else {
                    QString num = ps.last().mid(3);
                    bool ok = false;
                    num.toInt(&ok);
                    if (ok) {
                        // valid connection name
                    } else {
                        emit server_message(tr("reconnect username incorrect: %1").arg(ps.last()));
                        messageBodyToSend = "USERNAME_INCORRECT";
                    }
                }
            } else if (ps.first() == "observe") {
                // warning, not implemented
                emit server_message(tr("unimplemented operation: %1").arg(ps.first()));
                messageBodyToSend = "OPERATION_NOT_IMPLEMENTED";
            } else if (ps.first() == "getwinners") {
                const QString &tableName = ps.last();
                getWinnersTableFile(socket, tableName);
                return;
            } else {
                emit server_message(tr("invalid operation: %1").arg(ps.first()));
                messageBodyToSend = "INVALID_OPERATION";
            }
        } else if (ps.length() == 1) {
            if (ps.first() == "getlack") {
                getLack(socket);
                return;
            } else {
                emit server_message(tr("invalid operation: %1").arg(ps.first()));
                messageBodyToSend = "INVALID_OPERATION";
            }
        } else {
            emit server_message(tr("invalid operation: more than 2 parts"));
            messageBodyToSend = "INVALID_OPERATION";
        }

        if (!messageBodyToSend.isEmpty()) {
            QSanProtocol::Packet packet(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_WARN);
            packet.setMessageBody(messageBodyToSend);
            socket->send(packet.toString());
            socket->disconnectFromHost();
            return;
        }
    }

    if (Config.ForbidSIMC) {
        QString addr = socket->peerAddress();
        if (addresses.contains(addr)) {
            socket->disconnectFromHost();
            emit server_message(tr("Forbid the connection of address %1").arg(addr));
            return;
        } else {
            addresses.insert(addr);
            connect(socket, SIGNAL(disconnected()), this, SLOT(cleanupSimc()));
        }
    }

    Packet packet2(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_SETUP);
    QString s = Sanguosha->getSetupString();
    packet2.setMessageBody(s);
    socket->send((packet2.toString()));

    if (connectionType == Reconnect) {
        ServerPlayer *player = players.value(ps.last());
        if ((player != nullptr) && player->getState() == "offline" && !player->getRoom()->isFinished()) {
            player->getRoom()->reconnect(player, socket);
            return;
        }

        // player not found
        emit server_message(tr("reconnect username not found: %1").arg(ps.last()));
        QSanProtocol::Packet packet(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_WARN);
        packet.setMessageBody("USERNAME_INCORRECT");
        socket->send(packet.toString());
        socket->disconnectFromHost();

        return;
    }

    if (current == nullptr || current->isFull() || current->isFinished())
        createNewRoom();

    QString screen_name = QString::fromUtf8(QByteArray::fromBase64(body[1].toString().toLatin1()));
    QString avatar = body[2].toString();

    ServerPlayer *player = current->addSocket(socket);
    current->signup(player, screen_name, avatar, false);

    // Newer clients carry their own four spectate switches after the avatar, so
    // each machine keeps its own preferences instead of the host's last values.
    if (body.size() >= 7)
        current->applySpectateDefaults(player, body.at(3).toBool(), body.at(4).toBool(), body.at(5).toBool(), body.at(6).toBool());
}

void Server::cleanupSimc()
{
    if (Config.ForbidSIMC) {
        const ClientSocket *socket = qobject_cast<const ClientSocket *>(sender());
        addresses.remove(socket->peerAddress());
    }
}

void Server::signupPlayer(ServerPlayer *player)
{
    name2objname.insert(player->screenName(), player->objectName());
    players.insert(player->objectName(), player);
}

void Server::getLack(ClientSocket *socket)
{
    int playingRooms = 0;
    foreach (Room *room, rooms) {
        if (room->isFull())
            ++playingRooms;
    }

    int lack = -1;

    if (current == nullptr || current->isFull() || current->isFinished())
        lack = Sanguosha->getPlayerCount(ServerInfo.GameMode);
    else
        lack = current->getLack();

    QJsonObject ob;
    ob["playingRooms"] = playingRooms;
    ob["currentLack"] = lack;
    QJsonDocument doc(ob);

    Packet packet(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_HEARTBEAT);
    packet.setMessageBody(doc.toJson(QJsonDocument::Compact));
    socket->send(packet.toString());
    socket->disconnectFromHost();
}

void Server::getWinnersTableFile(ClientSocket *socket, const QString &tableName)
{
    QJsonObject ob;
    QFile f("etc/winner/" + tableName + ".txt");

    if (f.exists()) {
        if (f.open(QIODevice::ReadOnly)) {
            QByteArray arr = f.readAll();
            f.close();
            ob["data"] = QString::fromLatin1(arr.toBase64());
        } else {
            ob["error"] = QStringLiteral("file open failed");
        }
    } else {
        ob["data"] = QString();
    }
    QJsonDocument doc(ob);

    Packet packet(S_SRC_ROOM | S_TYPE_NOTIFICATION | S_DEST_CLIENT, S_COMMAND_HEARTBEAT);
    packet.setMessageBody(doc.toJson(QJsonDocument::Compact));
    socket->send(packet.toString());
    socket->disconnectFromHost();
}

void Server::gameOver()
{
    Room *room = qobject_cast<Room *>(sender());
    rooms.remove(room);

    foreach (ServerPlayer *player, room->findChildren<ServerPlayer *>()) {
        name2objname.remove(player->screenName(), player->objectName());
        players.remove(player->objectName());
    }
}
