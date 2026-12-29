#include "cardoverview.h"
#include "SkinBank.h"
#include "client.h"
#include "clientstruct.h"
#include "engine.h"
#include "settings.h"
#include "ui_cardoverview.h"
#include "util.h"

#include <QAction>
#include <QFile>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegExp>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

static CardOverview *Overview;

// ==== Card search ==========================================================
// Same rule as the general overview: a plain term matches anywhere in the text, while '?' and
// '*' turn it into a whole-string wildcard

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

static bool matchesCardKeyword(const Card *card, const QString &keyword)
{
    // Every printed attribute answers the search, and both spellings are offered: the translated
    // one a player types ("黑桃", "基本牌") and the engine key ("spade", "basic") an English query
    // may use
    QStringList candidates;
    candidates << Sanguosha->translate(card->objectName()) << card->objectName();
    candidates << Sanguosha->translate(card->getSuitString()) << card->getSuitString();
    candidates << Sanguosha->translate(card->getType()) << card->getType();
    candidates << Sanguosha->translate(card->getSubtype()) << card->getSubtype();
    candidates << card->getNumberString() << QString::number(card->getNumber());
    candidates << Sanguosha->translate(card->getPackage()) << card->getPackage();

    foreach (const QString &candidate, candidates) {
        if (matchesSearchTerm(keyword, candidate))
            return true;
    }
    return false;
}

// The drop-downs are fed from the table itself, so a player can only pick a value that exists
static QString cardFilterLabel(const QString &category, const QString &value)
{
    // Colour has no engine translation table of its own, so it carries its own two labels
    if (category == "color")
        return QCoreApplication::translate("CardSearch", value == "black" ? "Black" : "Red");
    return Sanguosha->translate(value);
}

// A checkable menu that also reacts to the right button: right-clicking one entry leaves only
// that entry checked, which is the quickest way to look at a single type
class TypeFilterMenu : public QMenu
{
public:
    explicit TypeFilterMenu(CardOverview *overview)
        : QMenu(overview)
        , m_overview(overview)
    {
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::RightButton) {
            QAction *action = actionAt(event->pos());
            if (action != nullptr) {
                m_overview->soloTypeFilter(action);
                close();
                event->accept();
                return;
            }
        }
        QMenu::mousePressEvent(event);
    }

private:
    CardOverview *m_overview;
};

// An empty entry always passes, so the same map can hold a partly filled set of conditions
static bool matchesCardFilters(const Card *card, const QMap<QString, QString> &filters)
{
    const QString type = filters.value("type");
    if (!type.isEmpty() && card->getType() != type)
        return false;

    const QString suit = filters.value("suit");
    if (!suit.isEmpty() && card->getSuitString() != suit)
        return false;

    const QString color = filters.value("color");
    if (!color.isEmpty()) {
        const bool black = card->isBlack();
        if ((color == "black" && !black) || (color == "red" && black))
            return false;
    }

    const QString number = filters.value("number");
    if (!number.isEmpty() && card->getNumber() != number.toInt())
        return false;

    const QString package = filters.value("package");
    if (!package.isEmpty() && card->getPackage() != package)
        return false;

    return true;
}

CardSearch::CardSearch(CardOverview *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Search card"));

    QVBoxLayout *layout = new QVBoxLayout;

    keyword_edit = new QLineEdit;
    keyword_edit->setClearButtonEnabled(true);
    keyword_edit->setMinimumWidth(280);
    keyword_edit->setPlaceholderText(tr("Card name, suit, type, point or package"));
    layout->addWidget(keyword_edit);

    QLabel *hint = new QLabel(tr("<font color=#000000>Part of a card name, suit, type, point or "
                                 "package is enough. '?' and '*' are available as wildcards.</font>"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    // One drop-down per printed attribute, each filled with the values present in the current list
    QHBoxLayout *filter_layout = new QHBoxLayout;
    filter_layout->setSpacing(4);
    filter_layout->addWidget(createFilterButton("type", tr("Type")));
    filter_layout->addWidget(createFilterButton("suit", tr("Suit")));
    filter_layout->addWidget(createFilterButton("color", tr("Color")));
    filter_layout->addWidget(createFilterButton("number", tr("Point")));
    filter_layout->addWidget(createFilterButton("package", tr("Package")));
    filter_layout->addStretch();
    layout->addLayout(filter_layout);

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
    layout->addLayout(button_layout);

    setLayout(layout);

    // The overview filters itself while the keyword changes, so the dialog never has to be
    // dismissed to see the result; a short delay keeps typing from re-rendering on every key
    refresh_timer = new QTimer(this);
    refresh_timer->setSingleShot(true);
    refresh_timer->setInterval(250);
    connect(refresh_timer, SIGNAL(timeout()), this, SLOT(emitSearch()));
    connect(keyword_edit, SIGNAL(textChanged(QString)), this, SLOT(scheduleSearch()));
    connect(clear_button, SIGNAL(clicked()), this, SLOT(clearAll()));
    connect(ok_button, SIGNAL(clicked()), this, SLOT(accept()));
    connect(this, SIGNAL(search()), parent, SLOT(startSearch()));
    connect(parent, SIGNAL(searchFinished(int)), this, SLOT(setResultCount(int)));
}

QToolButton *CardSearch::createFilterButton(const QString &category, const QString &title)
{
    QToolButton *button = new QToolButton;
    button->setText(title);
    button->setPopupMode(QToolButton::InstantPopup);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button->setProperty("title", title);
    button->setProperty("category", category);

    QMenu *menu = new QMenu(button);
    menu->setProperty("category", category);
    connect(menu, SIGNAL(triggered(QAction *)), this, SLOT(onFilterTriggered(QAction *)));
    button->setMenu(menu);

    filter_buttons[category] = button;
    return button;
}

void CardSearch::rebuildMenu(const QString &category, const QList<SearchChoice> &choices)
{
    QToolButton *button = filter_buttons.value(category);
    if (button == nullptr)
        return;
    QMenu *menu = button->menu();
    menu->clear();

    QAction *any = menu->addAction(tr("Any"));
    any->setData(QString());
    menu->addSeparator();
    foreach (const SearchChoice &choice, choices) {
        QAction *action = menu->addAction(choice.second);
        action->setData(choice.first);
    }

    // Keep the current pick if the new list still offers it, otherwise fall back to "any"
    const QString current = filter_values.value(category);
    bool found = current.isEmpty();
    foreach (QAction *action, menu->actions()) {
        if (!action->data().toString().isEmpty() && action->data().toString() == current)
            found = true;
    }
    if (!found)
        filter_values[category] = QString();
    updateFilterButton(category);
}

void CardSearch::updateFilterButton(const QString &category)
{
    QToolButton *button = filter_buttons.value(category);
    if (button == nullptr)
        return;
    const QString title = button->property("title").toString();
    const QString value = filter_values.value(category);
    button->setText(value.isEmpty() ? title : QString("%1: %2").arg(title, cardFilterLabel(category, value)));

    QFont font = button->font();
    if (font.bold() != !value.isEmpty()) {
        font.setBold(!value.isEmpty());
        button->setFont(font);
    }
}

void CardSearch::setAvailableCards(const QList<int> &card_ids)
{
    QStringList types, suits, colors, numbers, packages;
    foreach (int id, card_ids) {
        const Card *card = Sanguosha->getEngineCard(id);
        if (card == nullptr)
            continue;
        if (!types.contains(card->getType()))
            types << card->getType();
        if (!suits.contains(card->getSuitString()))
            suits << card->getSuitString();
        if (card->isBlack()) {
            if (!colors.contains("black"))
                colors << "black";
        } else if (!colors.contains("red"))
            colors << "red";
        if (!numbers.contains(QString::number(card->getNumber())))
            numbers << QString::number(card->getNumber());
        if (!packages.contains(card->getPackage()))
            packages << card->getPackage();
    }

    std::sort(numbers.begin(), numbers.end(), [](const QString &a, const QString &b) {
        return a.toInt() < b.toInt();
    });
    std::sort(packages.begin(), packages.end(), [](const QString &a, const QString &b) {
        return Sanguosha->translate(a) < Sanguosha->translate(b);
    });

    QList<SearchChoice> choices;
    // Basic / trick / equip keeps the order the game itself uses, the rest follow alphabetically
    foreach (const QString &type, QStringList() << "basic" << "trick" << "equip") {
        if (types.contains(type))
            choices << qMakePair(type, Sanguosha->translate(type));
    }
    foreach (const QString &type, types) {
        if (type != "basic" && type != "trick" && type != "equip")
            choices << qMakePair(type, Sanguosha->translate(type));
    }
    rebuildMenu("type", choices);

    choices.clear();
    foreach (const QString &suit, suits)
        choices << qMakePair(suit, Sanguosha->translate(suit));
    rebuildMenu("suit", choices);

    choices.clear();
    foreach (const QString &color, colors)
        choices << qMakePair(color, cardFilterLabel("color", color));
    rebuildMenu("color", choices);

    choices.clear();
    foreach (const QString &number, numbers) {
        const int value = number.toInt();
        static const char *number_string = "-A23456789-JQK";
        const QString label = (value == 10) ? QString("10") : QString(number_string[value]);
        choices << qMakePair(number, label);
    }
    rebuildMenu("number", choices);

    choices.clear();
    foreach (const QString &package, packages)
        choices << qMakePair(package, Sanguosha->translate(package));
    rebuildMenu("package", choices);
}

QMap<QString, QString> CardSearch::filters() const
{
    return filter_values;
}

QString CardSearch::keyword() const
{
    return keyword_edit->text().trimmed();
}

void CardSearch::onFilterTriggered(QAction *action)
{
    QMenu *menu = qobject_cast<QMenu *>(sender());
    if (menu == nullptr || action == nullptr)
        return;
    const QString category = menu->property("category").toString();
    filter_values[category] = action->data().toString();
    updateFilterButton(category);
    emitSearch();
}

void CardSearch::accept()
{
    emitSearch();
    QDialog::accept();
}

void CardSearch::emitSearch()
{
    if (suppress_search)
        return;
    refresh_timer->stop();
    emit search();
}

void CardSearch::scheduleSearch()
{
    if (suppress_search)
        return;
    refresh_timer->start();
}

void CardSearch::setResultCount(int count)
{
    result_label->setText(tr("Search results: %1").arg(count));
}

void CardSearch::clearAll()
{
    resetFields();
    emitSearch();
}

void CardSearch::resetFields()
{
    suppress_search = true;
    if (refresh_timer != nullptr)
        refresh_timer->stop();
    keyword_edit->clear();
    filter_values.clear();
    foreach (const QString &category, filter_buttons.keys())
        updateFilterButton(category);
    suppress_search = false;
}

CardOverview *CardOverview::getInstance(QWidget *main_window)
{
    if (Overview == nullptr)
        Overview = new CardOverview(main_window);

    return Overview;
}

CardOverview::CardOverview(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::CardOverview)
{
    ui->setupUi(this);
    // The table sits inside a vertical layout now, which does not ask for horizontal space on its
    // own; give the left column the stretch so the table keeps filling the dialog
    ui->horizontalLayout_2->setStretch(0, 1);
    connect(ui->normalModeRadio, SIGNAL(toggled(bool)), this, SLOT(onModeToggled(bool)));
    connect(ui->hegemonyModeRadio, SIGNAL(toggled(bool)), this, SLOT(onModeToggled(bool)));
    connect(ui->reformModeRadio, SIGNAL(toggled(bool)), this, SLOT(onModeToggled(bool)));

    // The three card types double as the filter; the menu closes after each pick, which is the
    // usual behaviour of a checkable menu and keeps the row one button wide. Right-clicking one
    // of them keeps only that one, see TypeFilterMenu
    TypeFilterMenu *filter_menu = new TypeFilterMenu(this);
    basic_filter_action = filter_menu->addAction(tr("Basic card"));
    trick_filter_action = filter_menu->addAction(tr("Trick card"));
    equip_filter_action = filter_menu->addAction(tr("Equip card"));
    foreach (QAction *action, QList<QAction *>() << basic_filter_action << trick_filter_action << equip_filter_action) {
        action->setCheckable(true);
        action->setChecked(true);
    }
    connect(filter_menu, SIGNAL(triggered(QAction *)), this, SLOT(onTypeFilterTriggered()));
    ui->filterButton->setMenu(filter_menu);

    card_search = new CardSearch(this);
    connect(ui->searchButton, SIGNAL(clicked()), card_search, SLOT(show()));

    // The row-number column takes its width from the widest number it holds, so listing 208 cards
    // and listing 58 shifted every column sideways; pin it and give all six columns a fixed width
    ui->tableWidget->verticalHeader()->setFixedWidth(QFontMetrics(ui->tableWidget->font()).width("0000") + 8);
    ui->tableWidget->setColumnWidth(0, 80);
    ui->tableWidget->setColumnWidth(1, 60);
    ui->tableWidget->setColumnWidth(2, 40);
    ui->tableWidget->setColumnWidth(3, 65);
    ui->tableWidget->setColumnWidth(4, 65);
    ui->tableWidget->setColumnWidth(5, 125);

    ui->tableWidget->setSortingEnabled(false);

    if (ServerInfo.EnableCheat)
        connect(ui->getCardButton, SIGNAL(clicked()), this, SLOT(askCard()));
    else
        ui->getCardButton->hide();

    ui->cardDescriptionBox->setProperty("description", true);
    ui->malePlayButton->hide();
    ui->femalePlayButton->hide();
    ui->playAudioEffectButton->hide();
}

void CardOverview::loadFromAll()
{
    all_card_ids.clear();
    int n = Sanguosha->getCardCount();
    for (int i = 0; i < n; i++) {
        if (Sanguosha->getEngineCard(i) != nullptr)
            all_card_ids << i;
    }

    current_page = NormalPage;
    if (ServerInfo.DuringGame) {
        if (isHegemonyGameMode(ServerInfo.GameMode))
            current_page = HegemonyPage;
        else if (Sanguosha->isTestCardPackEnabled())
            current_page = ReformPage;
    }
    ui->normalModeRadio->blockSignals(true);
    ui->hegemonyModeRadio->blockSignals(true);
    ui->reformModeRadio->blockSignals(true);
    ui->normalModeRadio->setChecked(current_page == NormalPage);
    ui->hegemonyModeRadio->setChecked(current_page == HegemonyPage);
    ui->reformModeRadio->setChecked(current_page == ReformPage);
    ui->normalModeRadio->blockSignals(false);
    ui->hegemonyModeRadio->blockSignals(false);
    ui->reformModeRadio->blockSignals(false);

    // Opening the table starts from a clean slate: every type shown, no keyword and no drop-down
    // left over from the last visit. Setting the actions does not emit triggered(), so a single
    // refresh follows
    if (card_search != nullptr) {
        relayoutSearchChoices();
        card_search->resetFields();
    }
    basic_filter_action->setChecked(true);
    trick_filter_action->setChecked(true);
    equip_filter_action->setChecked(true);

    ui->modeLabel->show();
    ui->normalModeRadio->show();
    ui->hegemonyModeRadio->show();
    ui->reformModeRadio->show();
    ui->filterButton->show();
    ui->searchButton->show();

    refreshList();
}

bool CardOverview::cardInPage(const Card *card) const
{
    const QString package = card->getPackage();
    switch (current_page) {
    case HegemonyPage:
        return isHegemonyPackage(package);
    case ReformPage:
        return package == "test_cards";
    case NormalPage:
    default:
        return !isHegemonyPackage(package) && package != "test_cards";
    }
}

void CardOverview::refreshList()
{
    QList<int> card_ids;
    const QMap<QString, QString> filters = (card_search != nullptr) ? card_search->filters() : QMap<QString, QString>();
    const QString keyword = (card_search != nullptr) ? card_search->keyword() : QString();
    foreach (int card_id, all_card_ids) {
        const Card *card = Sanguosha->getEngineCard(card_id);
        if (card == nullptr)
            continue;
        if (!cardInPage(card))
            continue;
        if (!isTypeShown(card->getTypeId()))
            continue;
        if (!keyword.isEmpty() && !matchesCardKeyword(card, keyword))
            continue;
        if (!matchesCardFilters(card, filters))
            continue;
        card_ids << card_id;
    }
    fillRows(card_ids);

    // The filter state has no other indicator, so the button turns bold once a type is dropped
    const bool filtered = !basic_filter_action->isChecked() || !trick_filter_action->isChecked()
        || !equip_filter_action->isChecked();
    QFont button_font = ui->filterButton->font();
    if (button_font.bold() != filtered) {
        button_font.setBold(filtered);
        ui->filterButton->setFont(button_font);
    }

    emit searchFinished(card_ids.size());
}

bool CardOverview::isTypeShown(Card::CardType type) const
{
    switch (type) {
    case Card::TypeBasic:
        return basic_filter_action->isChecked();
    case Card::TypeTrick:
        return trick_filter_action->isChecked();
    case Card::TypeEquip:
        return equip_filter_action->isChecked();
    default:
        return true;
    }
}

void CardOverview::fillRows(const QList<int> &card_ids)
{
    ui->tableWidget->clearContents();
    ui->tableWidget->setRowCount(card_ids.length());
    for (int i = 0; i < card_ids.length(); i++)
        addCard(i, Sanguosha->getEngineCard(card_ids.at(i)));

    if (card_ids.isEmpty()) {
        ui->cardLabel->clear();
        ui->cardDescriptionBox->clear();
        ui->playAudioEffectButton->hide();
        ui->malePlayButton->hide();
        ui->femalePlayButton->hide();
        return;
    }
    ui->tableWidget->setCurrentItem(ui->tableWidget->item(0, 0));
}

void CardOverview::onModeToggled(bool)
{
    if (all_card_ids.isEmpty())
        return;
    Page page = NormalPage;
    if (ui->hegemonyModeRadio->isChecked())
        page = HegemonyPage;
    else if (ui->reformModeRadio->isChecked())
        page = ReformPage;
    if (page == current_page)
        return;
    current_page = page;

    // A keyword may name a package of the mode that was just left, so it goes with the list it was
    // meant for; the type filter applies to every mode and stays as the player set it
    relayoutSearchChoices();

    refreshList();
}

void CardOverview::relayoutSearchChoices()
{
    if (card_search == nullptr)
        return;
    QList<int> visible_ids;
    foreach (int card_id, all_card_ids) {
        const Card *card = Sanguosha->getEngineCard(card_id);
        if ((card != nullptr) && cardInPage(card))
            visible_ids << card_id;
    }
    card_search->setAvailableCards(visible_ids);
    card_search->resetFields();
}

void CardOverview::onTypeFilterTriggered()
{
    if (all_card_ids.isEmpty())
        return;
    refreshList();
}

void CardOverview::soloTypeFilter(QAction *action)
{
    if (action == nullptr)
        return;
    basic_filter_action->setChecked(action == basic_filter_action);
    trick_filter_action->setChecked(action == trick_filter_action);
    equip_filter_action->setChecked(action == equip_filter_action);
    refreshList();
}

void CardOverview::startSearch()
{
    refreshList();
}

void CardOverview::loadFromList(const QList<const Card *> &list)
{
    all_card_ids.clear();
    ui->modeLabel->hide();
    ui->normalModeRadio->hide();
    ui->hegemonyModeRadio->hide();
    ui->reformModeRadio->hide();
    // The ad hoc list is shown as it was handed in, so the conditions of the full table make no
    // sense here
    ui->filterButton->hide();
    ui->searchButton->hide();

    int n = list.length();
    ui->tableWidget->setRowCount(n);
    for (int i = 0; i < n; i++)
        addCard(i, list.at(i));

    if (n > 0) {
        ui->tableWidget->setCurrentItem(ui->tableWidget->item(0, 0));

        const Card *card = list.first();
        if (card->getTypeId() == Card::TypeEquip) {
            ui->playAudioEffectButton->show();
            ui->malePlayButton->hide();
            ui->femalePlayButton->hide();
        } else {
            ui->playAudioEffectButton->hide();
            ui->malePlayButton->show();
            ui->femalePlayButton->show();
        }
    }
}

void CardOverview::addCard(int i, const Card *card)
{
    QString name = Sanguosha->translate(card->objectName());
    QIcon suit_icon = QIcon(QString("image/system/suit/%1.png").arg(card->getSuitString()));
    QString suit_str = Sanguosha->translate(card->getSuitString());
    QString point = card->getNumberString();
    QString type = Sanguosha->translate(card->getType());
    QString subtype = Sanguosha->translate(card->getSubtype());
    QString package = Sanguosha->translate(card->getPackage());

    QTableWidgetItem *name_item = new QTableWidgetItem(name);
    name_item->setData(Qt::UserRole, card->getId());

    ui->tableWidget->setItem(i, 0, name_item);
    ui->tableWidget->setItem(i, 1, new QTableWidgetItem(suit_icon, suit_str));
    ui->tableWidget->setItem(i, 2, new QTableWidgetItem(point));
    ui->tableWidget->setItem(i, 3, new QTableWidgetItem(type));
    ui->tableWidget->setItem(i, 4, new QTableWidgetItem(subtype));

    QTableWidgetItem *package_item = new QTableWidgetItem(package);
    if (Config.value("LuaPackages", QString()).toString().split("+").contains(card->getPackage())) {
        package_item->setBackgroundColor(QColor(0x66, 0xCC, 0xFF));
        package_item->setToolTip(tr("<font color=#FFFF33>This is an Lua extension</font>"));
    }
    ui->tableWidget->setItem(i, 5, package_item);
}

CardOverview::~CardOverview()
{
    delete ui;
}

void CardOverview::on_tableWidget_itemSelectionChanged()
{
    int row = ui->tableWidget->currentRow();
    QTableWidgetItem *first_item = (row >= 0) ? ui->tableWidget->item(row, 0) : nullptr;
    if (first_item == nullptr)
        return;
    int card_id = first_item->data(Qt::UserRole).toInt();
    const Card *card = Sanguosha->getEngineCard(card_id);
    QString pixmap_path = QString("image/big-card/%1.png").arg(card->objectName());
    ui->cardLabel->setPixmap(pixmap_path);

    ui->cardDescriptionBox->setText(card->getDescription(false));

    if (card->getTypeId() == Card::TypeEquip) {
        ui->playAudioEffectButton->show();
        ui->malePlayButton->hide();
        ui->femalePlayButton->hide();
    } else {
        ui->playAudioEffectButton->hide();
        ui->malePlayButton->show();
        ui->femalePlayButton->show();
    }
}

void CardOverview::askCard()
{
    if (!ServerInfo.EnableCheat || Self == nullptr)
        return;

    int row = ui->tableWidget->currentRow();
    if (row >= 0) {
        int card_id = ui->tableWidget->item(row, 0)->data(Qt::UserRole).toInt();
        const Card *card = Sanguosha->getEngineCard(card_id);
        // A card of the other mode is not part of this game's card pool
        if (card != nullptr && isHegemonyPackage(card->getPackage()) != isHegemonyGameMode(ServerInfo.GameMode)) {
            QMessageBox::warning(this, tr("Warning"), tr("This card belongs to the other mode and cannot be used here"));
            return;
        }
        if (!ClientInstance->getAvailableCards().contains(card_id)) {
            QMessageBox::warning(this, tr("Warning"), tr("These packages don't contain this card"));
            return;
        }
        ClientInstance->requestCheatGetOneCard(card_id);
    }
}

void CardOverview::on_tableWidget_itemDoubleClicked(QTableWidgetItem * /*unused*/)
{
    if (Self != nullptr)
        askCard();
}

void CardOverview::on_malePlayButton_clicked()
{
    int row = ui->tableWidget->currentRow();
    if (row >= 0) {
        int card_id = ui->tableWidget->item(row, 0)->data(Qt::UserRole).toInt();
        const Card *card = Sanguosha->getEngineCard(card_id);
        Sanguosha->playAudioEffect(G_ROOM_SKIN.getPlayerAudioEffectPath(card->objectName(), true));
    }
}

void CardOverview::on_femalePlayButton_clicked()
{
    int row = ui->tableWidget->currentRow();
    if (row >= 0) {
        int card_id = ui->tableWidget->item(row, 0)->data(Qt::UserRole).toInt();
        const Card *card = Sanguosha->getEngineCard(card_id);
        Sanguosha->playAudioEffect(G_ROOM_SKIN.getPlayerAudioEffectPath(card->objectName(), false));
    }
}

void CardOverview::on_playAudioEffectButton_clicked()
{
    int row = ui->tableWidget->currentRow();
    if (row >= 0) {
        int card_id = ui->tableWidget->item(row, 0)->data(Qt::UserRole).toInt();
        const Card *card = Sanguosha->getEngineCard(card_id);
        if (card->getTypeId() == Card::TypeEquip) {
            QString effectName = card->getEffectName();
            if (effectName == "vscrossbow")
                effectName = "crossbow";
            QString fileName = G_ROOM_SKIN.getPlayerAudioEffectPath(effectName, QString("equip"), -1);
            if (!QFile::exists(fileName))
                fileName = G_ROOM_SKIN.getPlayerAudioEffectPath(card->getCommonEffectName(), QString("common"), -1);
            Sanguosha->playAudioEffect(fileName);
        }
    }
}
