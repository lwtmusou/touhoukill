#include "aitestdialog.h"

#include "aitest.h"
#include "aitestmarklist.h"
#include "card.h"
#include "choosegeneraldialog.h"
#include "engine.h"
#include "general.h"
#include "settings.h"
#include "standard.h"
#include "util.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPair>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QSet>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

// ---------------------------------------------------------------- shared data

// Width shared by the general columns: one merged column, or two halves of it
static const int general_column_total = 192;

// A card that actually exists in the draw pile (identified by name + suit + rank)
struct DeckEntry
{
    QString name;
    QString suit;
    int number = 0;
    QString package;      // card package, tells a test-pack copy from the original card
    Card::CardType type = Card::TypeBasic;
    bool delayed = false; // delayed trick
    int slot = -1;        // EquipCard::Location, -1 when not equipping
    QString as;           // judge area: which delayed trick a non-delayed card is treated as
    bool shown = false;   // hand: shown
    bool broken = false;  // equip: broken
};

// Hegemony scenes always use the hegemony card pack, whether or not it is ticked in the
// card package selection; other scenes use exactly the ticked (non-banned) card packs.
static QList<DeckEntry> deckPool(bool hegemony, const QStringList &banned_packages)
{
    QList<DeckEntry> pool;
    for (int i = 0; i < Sanguosha->getCardCount(); ++i) {
        const Card *card = Sanguosha->getEngineCard(i);
        if (card == nullptr)
            continue;
        const QString package = card->getPackage();
        if (hegemony) {
            if (!isHegemonyPackage(package))
                continue;
        } else if (isHegemonyPackage(package) || banned_packages.contains(package)) {
            continue;
        }

        DeckEntry entry;
        entry.name = card->objectName();
        entry.suit = card->getSuitString();
        entry.package = package;
        entry.number = card->getNumber();
        entry.type = card->getTypeId();
        entry.delayed = card->isKindOf("DelayedTrick");
        if (entry.type == Card::TypeEquip) {
            const EquipCard *equip = qobject_cast<const EquipCard *>(card);
            if (equip != nullptr)
                entry.slot = equip->location();
        }
        pool << entry;
    }
    return pool;
}

// How many copies of one card (name + suit + rank) the draw pile really holds
static int copiesInPool(const QList<DeckEntry> &pool, const QString &name, const QString &suit, int number)
{
    int count = 0;
    foreach (const DeckEntry &entry, pool) {
        if (entry.name.compare(name, Qt::CaseInsensitive) != 0)
            continue;
        if (!suit.isEmpty() && (entry.suit != suit || entry.number != number))
            continue;
        ++count;
    }
    return count;
}

// Card names in old configs vary in case ("Slash"); normalize to the spelling used by the draw pile
static QString canonicalCardName(const QList<DeckEntry> &pool, const QString &name)
{
    foreach (const DeckEntry &entry, pool) {
        if (entry.name.compare(name, Qt::CaseInsensitive) == 0)
            return entry.name;
    }
    return name;
}

static int suitOrder(const QString &suit)
{
    if (suit == "spade")
        return 0;
    if (suit == "club")
        return 1;
    if (suit == "heart")
        return 2;
    if (suit == "diamond")
        return 3;
    return 4;
}

// Keep one family together: entries whose translated names share a suffix form a family (Slash / Fire Slash / Thunder Slash, Wine / Fruit Wine, Dodge / Magnet Dodge)
static QStringList groupedNameOrder(const QStringList &names)
{
    QStringList sorted = names;
    std::sort(sorted.begin(), sorted.end(), [](const QString &a, const QString &b) {
        if (a.size() != b.size())
            return a.size() < b.size();
        return a < b;
    });

    QList<QStringList> groups;
    foreach (const QString &name, sorted) {
        int target = -1;
        int best = -1;
        for (int i = 0; i < groups.size(); ++i) {
            const QString &base = groups.at(i).first();
            if (name == base || !name.endsWith(base))
                continue;
            if (base.size() > best) {
                best = base.size();
                target = i;
            }
        }
        if (target >= 0)
            groups[target] << name;
        else
            groups << (QStringList() << name);
    }

    std::sort(groups.begin(), groups.end(), [](const QStringList &a, const QStringList &b) {
        return a.first() < b.first();
    });

    QStringList result;
    foreach (const QStringList &group, groups) {
        QStringList items = group;
        std::sort(items.begin(), items.end(), [](const QString &a, const QString &b) {
            if (a.size() != b.size())
                return a.size() < b.size();
            return a < b;
        });
        result << items;
    }
    return result;
}

// Sort one card type by "family adjacent + suit + rank"; the card picker uses this order as is
static QList<DeckEntry> orderedEntries(const QList<DeckEntry> &pool, Card::CardType type)
{
    QMap<QString, QStringList> raw_names; // translated name -> raw card name
    QStringList translated;
    foreach (const DeckEntry &entry, pool) {
        if (entry.type != type)
            continue;
        const QString shown = Sanguosha->translate(entry.name);
        if (!raw_names.contains(shown)) {
            translated << shown;
            raw_names.insert(shown, QStringList());
        }
        if (!raw_names[shown].contains(entry.name))
            raw_names[shown] << entry.name;
    }

    QList<DeckEntry> result;
    foreach (const QString &shown, groupedNameOrder(translated)) {
        foreach (const QString &raw, raw_names.value(shown)) {
            QList<DeckEntry> same;
            foreach (const DeckEntry &entry, pool) {
                if (entry.type == type && entry.name == raw)
                    same << entry;
            }
            std::sort(same.begin(), same.end(), [](const DeckEntry &a, const DeckEntry &b) {
                if (suitOrder(a.suit) != suitOrder(b.suit))
                    return suitOrder(a.suit) < suitOrder(b.suit);
                return a.number < b.number;
            });
            result << same;
        }
    }
    return result;
}

static QString suitName(const QString &suit)
{
    if (suit == "spade")
        return QCoreApplication::translate("AITestDialog", "Spade");
    if (suit == "heart")
        return QCoreApplication::translate("AITestDialog", "Heart");
    if (suit == "club")
        return QCoreApplication::translate("AITestDialog", "Club");
    if (suit == "diamond")
        return QCoreApplication::translate("AITestDialog", "Diamond");
    return suit;
}

static QString pointName(int number)
{
    if (number == 1)
        return QStringLiteral("A");
    if (number >= 2 && number <= 10)
        return QString::number(number);
    if (number == 11)
        return QStringLiteral("J");
    if (number == 12)
        return QStringLiteral("Q");
    if (number == 13)
        return QStringLiteral("K");
    return QString::number(number);
}

// "card name suit+rank", shared by the card picker and the list
static QString cardLabel(const DeckEntry &entry)
{
    if (entry.suit.isEmpty())
        return Sanguosha->translate(entry.name);
    return QStringLiteral("%1  %2%3")
        .arg(Sanguosha->translate(entry.name))
        .arg(suitName(entry.suit))
        .arg(pointName(entry.number));
}

// Identity of one concrete card: name + suit + rank (the same card may appear only once in a scene)
static QString cardKey(const QString &name, const QString &suit, int number)
{
    return name.toLower() + QLatin1Char('|') + suit + QLatin1Char('|') + QString::number(number);
}

static QString cardKey(const DeckEntry &entry)
{
    return cardKey(entry.name, entry.suit, entry.number);
}

// Tooltip for a card row: the same description shown when hovering a card in the game
static QString cardTip(const DeckEntry &entry)
{
    for (int i = 0; i < Sanguosha->getCardCount(); ++i) {
        const Card *card = Sanguosha->getEngineCard(i);
        if (card == nullptr || card->objectName() != entry.name)
            continue;
        if (!entry.suit.isEmpty()
            && (card->getSuitString() != entry.suit || card->getNumber() != entry.number))
            continue;
        if (!entry.package.isEmpty() && card->getPackage() != entry.package)
            continue;
        return card->getDescription();
    }
    return QString();
}

// Put the same tip on every plain cell of one table row
static void setRowTip(QTableWidget *table, int row, const QString &tip)
{
    if (tip.isEmpty())
        return;
    for (int column = 0; column < table->columnCount(); ++column) {
        QTableWidgetItem *cell = table->item(row, column);
        if (cell != nullptr)
            cell->setToolTip(tip);
    }
}

// The project does not load Qt's own Chinese translation, so QDialogButtonBox shows OK / Cancel by default;
// this helper builds "OK / Cancel" buttons so the dialog stays in Chinese.
static QDialogButtonBox *makeOkCancelBox(QWidget *parent)
{
    QDialogButtonBox *box = new QDialogButtonBox(parent);
    box->addButton(QCoreApplication::translate("AITestDialog", "OK"), QDialogButtonBox::AcceptRole);
    box->addButton(QCoreApplication::translate("AITestDialog", "Cancel"), QDialogButtonBox::RejectRole);
    return box;
}

// Put a check box centered in a table cell (setCellWidget alone would leave it glued to the left edge)
static QWidget *centeredCheck(bool checked, const QString &tip, QWidget *parent = nullptr)
{
    QWidget *host = new QWidget(parent);
    QCheckBox *check = new QCheckBox(host);
    check->setChecked(checked);
    if (!tip.isEmpty())
        check->setToolTip(tip);

    QHBoxLayout *layout = new QHBoxLayout(host);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(check);
    layout->setAlignment(Qt::AlignCenter);
    return host;
}

// Get back the check box wrapped by centeredCheck
static QCheckBox *checkInside(QWidget *host)
{
    return host == nullptr ? nullptr : host->findChild<QCheckBox *>();
}

// Generals that need "X (extra general cards)": currently the anyun-bearing Shenfengshou Nue
static bool generalNeedsX(const QString &name)
{
    if (name.isEmpty())
        return false;
    const General *general = Sanguosha->getGeneral(name);
    return general != nullptr && general->hasSkill(QStringLiteral("anyun"));
}

// Written to a separate subdirectory on "Apply": it must not mix with the user's own presets
static QString customScenePath()
{
    return AITestDialog::sceneDir() + QStringLiteral("/current/scene.json");
}

// ---------------------------------------------------------------- multi-select dialog

// Full list on the left (searchable), picked on the right; shared by card names and general names
class AITestPickDialog : public QDialog
{
    Q_DECLARE_TR_FUNCTIONS(AITestPickDialog)

public:
    AITestPickDialog(const QString &title, const QStringList &all, const QStringList &selected, QWidget *parent,
                     int max_pick = 0)
        : QDialog(parent), limit(max_pick)
    {
        setWindowTitle(title);
        resize(660, 480);

        filter_edit = new QLineEdit(this);
        filter_edit->setPlaceholderText(tr("Filter by keyword..."));

        hint_label = new QLabel(this);
        if (limit > 0)
            hint_label->setText(tr("At most %1 can be added, %2 selected").arg(limit).arg(0));
        else
            hint_label->setVisible(false);

        left = new QListWidget(this);
        left->setSelectionMode(QAbstractItemView::ExtendedSelection);
        right = new QListWidget(this);
        right->setSelectionMode(QAbstractItemView::ExtendedSelection);

        foreach (const QString &name, all) {
            QListWidgetItem *item = new QListWidgetItem(Sanguosha->translate(name), left);
            item->setData(Qt::UserRole, name);
        }
        foreach (const QString &name, selected) {
            if (limit > 0 && right_names.size() >= limit)
                break;
            addRight(name);
        }
        refreshHint();

        QPushButton *add_button = new QPushButton(tr("Add ->"), this);
        QPushButton *remove_button = new QPushButton(tr("<- Remove"), this);
        QPushButton *clear_button = new QPushButton(tr("Clear"), this);

        QVBoxLayout *middle = new QVBoxLayout;
        middle->addStretch();
        middle->addWidget(add_button);
        middle->addWidget(remove_button);
        middle->addWidget(clear_button);
        middle->addStretch();

        QHBoxLayout *body = new QHBoxLayout;
        body->addWidget(left, 3);
        body->addLayout(middle);
        body->addWidget(right, 2);

        QDialogButtonBox *buttons = makeOkCancelBox(this);
        connect(buttons, SIGNAL(accepted()), this, SLOT(accept()));
        connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->addWidget(filter_edit);
        layout->addWidget(hint_label);
        layout->addLayout(body, 1);
        layout->addWidget(buttons);

        connect(filter_edit, &QLineEdit::textChanged, this, [this](const QString &text) {
            for (int i = 0; i < left->count(); ++i) {
                QListWidgetItem *item = left->item(i);
                item->setHidden(!text.isEmpty() && !item->text().contains(text, Qt::CaseInsensitive));
            }
        });
        connect(add_button, &QPushButton::clicked, this, [this]() {
            foreach (QListWidgetItem *item, left->selectedItems()) {
                if (!addRight(item->data(Qt::UserRole).toString()))
                    break;
            }
        });
        connect(remove_button, &QPushButton::clicked, this, [this]() {
            foreach (QListWidgetItem *item, right->selectedItems()) {
                right_names.removeAll(item->data(Qt::UserRole).toString());
                delete item;
            }
            refreshHint();
        });
        connect(clear_button, &QPushButton::clicked, this, [this]() {
            right_names.clear();
            right->clear();
            refreshHint();
        });
    }

    QStringList selection() const { return right_names; }

private:
    // Warn and return false once the limit is exceeded
    bool addRight(const QString &name)
    {
        if (name.isEmpty() || right_names.contains(name))
            return true;
        if (limit > 0 && right_names.size() >= limit) {
            QMessageBox::information(this, tr("Limit reached"),
                                     tr("At most %1 extra general cards can be added; remove some first.").arg(limit));
            return false;
        }
        right_names << name;
        QListWidgetItem *item = new QListWidgetItem(Sanguosha->translate(name), right);
        item->setData(Qt::UserRole, name);
        refreshHint();
        return true;
    }

    void refreshHint()
    {
        if (limit <= 0)
            return;
        hint_label->setText(tr("At most %1 can be added, %2 selected").arg(limit).arg(right_names.size()));
    }

    QLineEdit *filter_edit;
    QLabel *hint_label;
    QListWidget *left;
    QListWidget *right;
    QStringList right_names;
    int limit = 0;
};

// ---------------------------------------------------------------- card picker

// Three card types in pages, same-name cards adjacent; pool on the left, picked on the right.
// Hand, equip and judge all use this widget; type_mask decides which pages are shown.
class AITestCardPickDialog : public QDialog
{
    Q_DECLARE_TR_FUNCTIONS(AITestCardPickDialog)

public:
    AITestCardPickDialog(const QString &title, const QList<DeckEntry> &pool, int type_mask,
                         const QList<DeckEntry> &selected, const QSet<QString> &blocked, QWidget *parent)
        : QDialog(parent), blocked_keys(blocked)
    {
        setWindowTitle(title);
        resize(860, 560);

        filter_edit = new QLineEdit(this);
        filter_edit->setPlaceholderText(tr("Filter by keyword..."));

        blocked_hint = new QLabel(tr("Cards already used by another seat or area do not appear in the list."), this);
        blocked_hint->setWordWrap(true);

        tabs = new QTabWidget(this);

        QList<QPair<Card::CardType, QString> > pages;
        if (type_mask & (1 << Card::TypeBasic))
            pages << qMakePair(Card::TypeBasic, tr("Basic card"));
        if (type_mask & (1 << Card::TypeTrick))
            pages << qMakePair(Card::TypeTrick, tr("Trick card"));
        if (type_mask & (1 << Card::TypeEquip))
            pages << qMakePair(Card::TypeEquip, tr("Equip card"));

        for (int p = 0; p < pages.size(); ++p) {
            QTableWidget *table = new QTableWidget(0, 3, this);
            table->setHorizontalHeaderLabels(QStringList() << tr("Card name") << tr("Suit") << tr("Rank"));
            table->verticalHeader()->setVisible(false);
            table->setEditTriggers(QAbstractItemView::NoEditTriggers);
            table->setSelectionBehavior(QAbstractItemView::SelectRows);
            table->setSelectionMode(QAbstractItemView::ExtendedSelection);
            QHeaderView *header = table->horizontalHeader();
            header->setSectionResizeMode(0, QHeaderView::Stretch);
            header->setSectionResizeMode(1, QHeaderView::Fixed);
            header->setSectionResizeMode(2, QHeaderView::Fixed);
            table->setColumnWidth(1, 76);
            table->setColumnWidth(2, 60);

            const QList<DeckEntry> all_entries = orderedEntries(pool, pages.at(p).first);
            QList<DeckEntry> entries;
            foreach (const DeckEntry &entry, all_entries) {
                if (!blocked_keys.contains(cardKey(entry)))
                    entries << entry;
            }
            table->setRowCount(entries.size());
            for (int i = 0; i < entries.size(); ++i) {
                const DeckEntry &entry = entries.at(i);
                table->setItem(i, 0, new QTableWidgetItem(Sanguosha->translate(entry.name)));
                table->setItem(i, 1, new QTableWidgetItem(suitName(entry.suit)));
                table->setItem(i, 2, new QTableWidgetItem(pointName(entry.number)));
                setRowTip(table, i, cardTip(entry));
            }
            entries_of.insert(table, entries);
            tabs->addTab(table, pages.at(p).second);

            connect(table, &QTableWidget::itemDoubleClicked, this, [this, table](QTableWidgetItem *item) {
                addRow(table, item->row());
            });
        }

        chosen_view = new QListWidget(this);
        chosen_view->setSelectionMode(QAbstractItemView::ExtendedSelection);

        QPushButton *add_button = new QPushButton(tr("Add ->"), this);
        QPushButton *remove_button = new QPushButton(tr("<- Remove"), this);
        QPushButton *clear_button = new QPushButton(tr("Clear"), this);

        QVBoxLayout *middle = new QVBoxLayout;
        middle->addStretch();
        middle->addWidget(add_button);
        middle->addWidget(remove_button);
        middle->addWidget(clear_button);
        middle->addStretch();

        QHBoxLayout *body = new QHBoxLayout;
        body->addWidget(tabs, 3);
        body->addLayout(middle);
        body->addWidget(chosen_view, 2);

        QDialogButtonBox *buttons = makeOkCancelBox(this);
        connect(buttons, &QDialogButtonBox::accepted, this, [this]() { accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, [this]() { reject(); });

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->addWidget(filter_edit);
        layout->addWidget(blocked_hint);
        layout->addLayout(body, 1);
        layout->addWidget(buttons);

        connect(filter_edit, &QLineEdit::textChanged, this, [this](const QString &text) { applyFilter(text); });
        connect(add_button, &QPushButton::clicked, this, [this]() {
            QTableWidget *table = qobject_cast<QTableWidget *>(tabs->currentWidget());
            if (table == nullptr)
                return;
            QList<int> rows;
            foreach (QTableWidgetItem *item, table->selectedItems()) {
                if (!rows.contains(item->row()))
                    rows << item->row();
            }
            std::sort(rows.begin(), rows.end());
            foreach (int row, rows)
                addRow(table, row);
        });
        connect(remove_button, &QPushButton::clicked, this, [this]() {
            const QList<QListWidgetItem *> items = chosen_view->selectedItems();
            for (int i = items.size() - 1; i >= 0; --i) {
                const int row = chosen_view->row(items.at(i));
                if (row >= 0 && row < chosen.size())
                    chosen.removeAt(row);
                delete items.at(i);
            }
        });
        connect(clear_button, &QPushButton::clicked, this, [this]() {
            chosen.clear();
            chosen_view->clear();
        });

        foreach (const DeckEntry &entry, selected)
            addEntry(entry);
    }

    QList<DeckEntry> selection() const { return chosen; }

private:
    void addRow(QTableWidget *table, int row)
    {
        const QList<DeckEntry> entries = entries_of.value(table);
        if (row < 0 || row >= entries.size())
            return;
        addEntry(entries.at(row));
    }

    void addEntry(const DeckEntry &entry)
    {
        if (blocked_keys.contains(cardKey(entry)))
            return;
        foreach (const DeckEntry &one, chosen) {
            if (one.name == entry.name && one.suit == entry.suit && one.number == entry.number)
                return; // the same card is not added twice
        }
        chosen << entry;
        QListWidgetItem *item = new QListWidgetItem(cardLabel(entry), chosen_view);
        item->setToolTip(cardTip(entry));
    }

    void applyFilter(const QString &text)
    {
        for (int i = 0; i < tabs->count(); ++i) {
            QTableWidget *table = qobject_cast<QTableWidget *>(tabs->widget(i));
            if (table == nullptr)
                continue;
            for (int r = 0; r < table->rowCount(); ++r) {
                QTableWidgetItem *item = table->item(r, 0);
                table->setRowHidden(r, item != nullptr && !text.isEmpty()
                                           && !item->text().contains(text, Qt::CaseInsensitive));
            }
        }
    }

    QLineEdit *filter_edit;
    QLabel *blocked_hint;
    QTabWidget *tabs;
    QListWidget *chosen_view;
    QMap<QTableWidget *, QList<DeckEntry> > entries_of;
    QList<DeckEntry> chosen;
    QSet<QString> blocked_keys;
};

// ---------------------------------------------------------------- initial hand

// Count + specific cards (down to suit and rank); whatever is missing is filled with random cards
class AITestHandDialog : public QDialog
{
    Q_DECLARE_TR_FUNCTIONS(AITestHandDialog)

public:
    AITestHandDialog(int count, const QJsonArray &spec, bool hegemony, const QStringList &banned_packages,
                     const QSet<QString> &blocked, QWidget *parent)
        : QDialog(parent), pool(deckPool(hegemony, banned_packages)), blocked_keys(blocked)
    {
        setWindowTitle(tr("Initial hand"));
        resize(760, 460);

        count_spin = new QSpinBox(this);
        count_spin->setRange(0, 20);
        count_spin->setValue(count < 0 ? 4 : count);

        hint_label = new QLabel(this);

        // "All shown" is just a bulk switch: ticking it syncs the check box of every row,
        // and rows added afterwards are initialised from it as well
        all_shown = new QCheckBox(tr("Show all"), this);
        all_shown->setToolTip(tr("Tick \"shown\" for every specified card in the table"));
        connect(all_shown, &QCheckBox::toggled, this, [this](bool on) {
            for (int i = 0; i < table->rowCount(); ++i) {
                QCheckBox *check = checkInside(table->cellWidget(i, 3));
                if (check != nullptr)
                    check->setChecked(on);
            }
        });

        table = new QTableWidget(0, 4, this);
        table->setHorizontalHeaderLabels(QStringList() << tr("Card name") << tr("Suit and rank") << tr("Count") << tr("Shown"));
        table->verticalHeader()->setVisible(false);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::ExtendedSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        QHeaderView *header = table->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Stretch);
        header->setSectionResizeMode(1, QHeaderView::Fixed);
        header->setSectionResizeMode(2, QHeaderView::Fixed);
        header->setSectionResizeMode(3, QHeaderView::Fixed);
        table->setColumnWidth(1, 110);
        table->setColumnWidth(2, 90);
        table->setColumnWidth(3, 60);

        foreach (const QJsonValue &value, spec)
            appendSpec(value.toObject());

        QPushButton *add_button = new QPushButton(tr("Add cards..."), this);
        QPushButton *del_button = new QPushButton(tr("Remove selected"), this);
        connect(add_button, &QPushButton::clicked, this, [this]() { addCards(); });
        connect(del_button, &QPushButton::clicked, this, [this]() { removeSelected(); });

        QDialogButtonBox *buttons = makeOkCancelBox(this);
        connect(buttons, &QDialogButtonBox::accepted, this, [this]() { accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, [this]() { reject(); });

        QHBoxLayout *top = new QHBoxLayout;
        QLabel *count_label = new QLabel(tr("Initial hand size"), this);
        count_label->setToolTip(tr("Cards each player draws at the start, i.e. the total opening hand (4 by default)"));
        count_spin->setToolTip(count_label->toolTip());
        top->addWidget(count_label);
        top->addWidget(count_spin);
        top->addSpacing(12);
        top->addWidget(all_shown);
        top->addSpacing(12);
        top->addWidget(hint_label, 1);

        QHBoxLayout *tools = new QHBoxLayout;
        tools->addWidget(add_button);
        tools->addWidget(del_button);
        tools->addStretch();

        QLabel *state_hint = new QLabel(tr("Added hand cards are face down by default (only that seat sees them); ticking \"Shown\" makes them visible to everyone without changing the count."), this);
        state_hint->setWordWrap(true);

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->addLayout(top);
        layout->addWidget(table, 1);
        layout->addLayout(tools);
        layout->addWidget(state_hint);
        layout->addWidget(buttons);

        connect(count_spin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, [this](int) {
            updateHint();
        });
        updateHint();
    }

    int count() const { return count_spin->value(); }
    QJsonArray spec() const { return result_spec; }

    void accept() override
    {
        int specified = 0;
        for (int i = 0; i < table->rowCount(); ++i) {
            QSpinBox *amount = qobject_cast<QSpinBox *>(table->cellWidget(i, 2));
            if (amount != nullptr)
                specified += amount->value();
        }
        if (specified > count_spin->value()) {
            QMessageBox::warning(this, tr("Wrong count"),
                                 tr("%1 specified cards exceed the total hand size of %2.").arg(specified).arg(count_spin->value()));
            return;
        }

        QJsonArray result;
        for (int i = 0; i < entries.size() && i < table->rowCount(); ++i) {
            QSpinBox *amount = qobject_cast<QSpinBox *>(table->cellWidget(i, 2));
            if (amount == nullptr)
                continue;
            const DeckEntry &entry = entries.at(i);
            QJsonObject item;
            item.insert(QStringLiteral("name"), entry.name);
            item.insert(QStringLiteral("suit"), entry.suit);
            item.insert(QStringLiteral("number"), entry.number);
            item.insert(QStringLiteral("count"), amount->value());
            QCheckBox *shown_check = checkInside(table->cellWidget(i, 3));
            if (shown_check != nullptr && shown_check->isChecked())
                item.insert(QStringLiteral("shown"), true);
            result.append(item);
        }

        result_spec = result;
        QDialog::accept();
    }

private:
    void appendSpec(const QJsonObject &spec)
    {
        DeckEntry entry;
        entry.name = canonicalCardName(pool, spec.value(QStringLiteral("name")).toString());
        entry.suit = spec.value(QStringLiteral("suit")).toString();
        entry.number = spec.value(QStringLiteral("number")).toInt(0);
        entry.shown = spec.value(QStringLiteral("shown")).toBool(false);
        if (entry.name.isEmpty())
            return;
        appendEntry(entry, spec.value(QStringLiteral("count")).toInt(1));
    }

    bool used(const DeckEntry &entry) const
    {
        foreach (const DeckEntry &one, entries) {
            if (one.name == entry.name && one.suit == entry.suit && one.number == entry.number)
                return true;
        }
        return false;
    }

    void appendEntry(DeckEntry entry, int amount)
    {
        // Old configs that only name a card keep "any suit"; the limit is the total copies of that name
        if (!entry.suit.isEmpty())
            enrich(entry);

        const int row = table->rowCount();
        table->insertRow(row);
        table->setItem(row, 0, new QTableWidgetItem(Sanguosha->translate(entry.name)));
        const QString where = entry.suit.isEmpty()
                                  ? tr("Any")
                                  : suitName(entry.suit) + pointName(entry.number);
        table->setItem(row, 1, new QTableWidgetItem(where));
        const QString tip = cardTip(entry);
        setRowTip(table, row, tip);

        QSpinBox *amount_spin = new QSpinBox(table);
        // Limit = how many copies the draw pile actually holds, so no config that can never be dealt is accepted
        amount_spin->setRange(1, qMax(1, copiesInPool(pool, entry.name, entry.suit, entry.number)));
        amount_spin->setValue(qBound(1, amount, amount_spin->maximum()));
        if (!tip.isEmpty())
            amount_spin->setToolTip(tip);
        table->setCellWidget(row, 2, amount_spin);
        connect(amount_spin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, [this](int) {
            updateHint();
        });

        table->setCellWidget(row, 3, centeredCheck(entry.shown || all_shown->isChecked(),
                                                   tr("When ticked, this card is shown from the start: visible to all, still counted in hand")));

        entries << entry;
        updateHint();
    }

    // Fill in type, equip location and the like (old configs have only a name; suit and rank may be empty)
    void enrich(DeckEntry &entry) const
    {
        if (entry.suit.isEmpty()) {
            foreach (const DeckEntry &one, pool) {
                if (one.name == entry.name) {
                    entry.suit = one.suit;
                    entry.number = one.number;
                    break;
                }
            }
        }
        foreach (const DeckEntry &one, pool) {
            if (one.name == entry.name && one.suit == entry.suit && one.number == entry.number) {
                entry.type = one.type;
                entry.delayed = one.delayed;
                entry.slot = one.slot;
                entry.package = one.package;
                return;
            }
        }
    }

    void addCards()
    {
        // Old "any suit" entries are not shown in the card picker and are not removed by it either
        QList<DeckEntry> current;
        foreach (const DeckEntry &entry, entries) {
            if (!entry.suit.isEmpty())
                current << entry;
        }

        AITestCardPickDialog dialog(tr("Select hand cards"), pool,
                                    (1 << Card::TypeBasic) | (1 << Card::TypeTrick) | (1 << Card::TypeEquip),
                                    current, blocked_keys, this);
        if (dialog.exec() != QDialog::Accepted)
            return;

        const QList<DeckEntry> picked = dialog.selection();

        // Whatever the card picker drops is dropped here too; newly picked cards are appended
        QList<int> dropped;
        for (int i = 0; i < entries.size(); ++i) {
            if (entries.at(i).suit.isEmpty())
                continue;
            bool still = false;
            foreach (const DeckEntry &one, picked) {
                if (one.name == entries.at(i).name && one.suit == entries.at(i).suit
                    && one.number == entries.at(i).number) {
                    still = true;
                    break;
                }
            }
            if (!still)
                dropped << i;
        }
        for (int i = dropped.size() - 1; i >= 0; --i) {
            table->removeRow(dropped.at(i));
            entries.removeAt(dropped.at(i));
        }

        foreach (const DeckEntry &one, picked) {
            if (!used(one))
                appendEntry(one, 1);
        }
        updateHint();
    }

    void removeSelected()
    {
        QList<int> selected_rows;
        foreach (QTableWidgetItem *item, table->selectedItems()) {
            if (!selected_rows.contains(item->row()))
                selected_rows << item->row();
        }
        std::sort(selected_rows.begin(), selected_rows.end(), std::greater<int>());
        foreach (int row, selected_rows) {
            table->removeRow(row);
            if (row < entries.size())
                entries.removeAt(row);
        }
        updateHint();
    }

    void updateHint()
    {
        int specified = 0;
        for (int i = 0; i < table->rowCount(); ++i) {
            QSpinBox *amount = qobject_cast<QSpinBox *>(table->cellWidget(i, 2));
            if (amount != nullptr)
                specified += amount->value();
        }
        const int random_part = count_spin->value() - specified;
        if (random_part < 0)
            hint_label->setText(tr("%1 specified cards exceed the total of %2").arg(specified).arg(count_spin->value()));
        else
            hint_label->setText(tr("%1 specified cards, the other %2 random").arg(specified).arg(random_part));
    }

    QList<DeckEntry> pool;
    QList<DeckEntry> entries;
    QSpinBox *count_spin;
    QLabel *hint_label;
    QCheckBox *all_shown;
    QTableWidget *table;
    QJsonArray result_spec;
    QSet<QString> blocked_keys;
};

// ---------------------------------------------------------------- draw pile top

// Top cards of the draw pile: listed in draw order, the first row is the first card drawn
class AITestDeckTopDialog : public QDialog
{
    Q_DECLARE_TR_FUNCTIONS(AITestDeckTopDialog)

public:
    AITestDeckTopDialog(const QJsonArray &spec, bool hegemony, const QStringList &banned_packages,
                        const QSet<QString> &blocked, QWidget *parent)
        : QDialog(parent), pool(deckPool(hegemony, banned_packages)), blocked_keys(blocked)
    {
        setWindowTitle(tr("Draw pile top"));
        resize(660, 420);

        hint_label = new QLabel(tr("The first row is the top card of the draw pile; the rest are drawn in order. Cards not listed keep their random order."), this);
        hint_label->setWordWrap(true);

        table = new QTableWidget(0, 2, this);
        table->setHorizontalHeaderLabels(QStringList() << tr("Card name") << tr("Suit and rank"));
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        QHeaderView *header = table->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Stretch);
        header->setSectionResizeMode(1, QHeaderView::Fixed);
        table->setColumnWidth(1, 120);

        foreach (const QJsonValue &value, spec) {
            if (value.isObject())
                appendSpec(value.toObject());
            else if (value.isString())
                appendName(value.toString());
        }
        rebuildTable();

        QPushButton *add_button = new QPushButton(tr("Add cards..."), this);
        QPushButton *del_button = new QPushButton(tr("Remove selected"), this);
        QPushButton *up_button = new QPushButton(tr("Move up"), this);
        QPushButton *down_button = new QPushButton(tr("Move down"), this);
        connect(add_button, &QPushButton::clicked, this, [this]() { addCards(); });
        connect(del_button, &QPushButton::clicked, this, [this]() { removeSelected(); });
        connect(up_button, &QPushButton::clicked, this, [this]() { moveSelected(-1); });
        connect(down_button, &QPushButton::clicked, this, [this]() { moveSelected(1); });

        QDialogButtonBox *buttons = makeOkCancelBox(this);
        connect(buttons, &QDialogButtonBox::accepted, this, [this]() { accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, [this]() { reject(); });

        QHBoxLayout *tools = new QHBoxLayout;
        tools->addWidget(add_button);
        tools->addWidget(del_button);
        tools->addSpacing(12);
        tools->addWidget(up_button);
        tools->addWidget(down_button);
        tools->addStretch();

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->addWidget(hint_label);
        layout->addWidget(table, 1);
        layout->addLayout(tools);
        layout->addWidget(buttons);
    }

    QJsonArray spec() const { return result_spec; }

    void accept() override
    {
        QJsonArray result;
        foreach (const DeckEntry &entry, entries) {
            QJsonObject item;
            item.insert(QStringLiteral("name"), entry.name);
            item.insert(QStringLiteral("suit"), entry.suit);
            item.insert(QStringLiteral("number"), entry.number);
            result.append(item);
        }
        result_spec = result;
        QDialog::accept();
    }

private:
    void appendSpec(const QJsonObject &spec)
    {
        DeckEntry entry;
        entry.name = canonicalCardName(pool, spec.value(QStringLiteral("name")).toString());
        entry.suit = spec.value(QStringLiteral("suit")).toString();
        entry.number = spec.value(QStringLiteral("number")).toInt(0);
        if (entry.name.isEmpty())
            return;
        // A JSON entry may carry a count: expand it into one row per copy so accepting keeps every copy
        int count = spec.value(QStringLiteral("count")).toInt(1);
        if (count < 1)
            count = 1;
        if (!entry.suit.isEmpty()) {
            // A concrete card repeats the same row, one per copy
            for (int k = 0; k < count; ++k)
                appendEntry(entry);
            return;
        }
        // A name-only entry stands for any copy of that name: take the next unused copies in pool order
        QSet<QString> taken;
        foreach (const DeckEntry &one, entries)
            taken.insert(cardKey(one));
        for (int k = 0; k < count; ++k) {
            DeckEntry chosen;
            bool found = false;
            foreach (const DeckEntry &one, pool) {
                if (one.name == entry.name && !taken.contains(cardKey(one))) {
                    chosen = one;
                    found = true;
                    break;
                }
            }
            if (!found)
                break;
            taken.insert(cardKey(chosen));
            appendEntry(chosen);
        }
    }

    void appendName(const QString &name)
    {
        DeckEntry entry;
        entry.name = canonicalCardName(pool, name);
        appendEntry(entry);
    }

    void appendEntry(DeckEntry entry)
    {
        if (entry.name.isEmpty())
            return;
        // A name-only entry takes the suit and rank of the first copy of that name in the pool
        foreach (const DeckEntry &one, pool) {
            if (one.name != entry.name)
                continue;
            if (entry.suit.isEmpty()) {
                entry.suit = one.suit;
                entry.number = one.number;
            } else if (one.suit == entry.suit && one.number == entry.number) {
                entry.type = one.type;
                entry.delayed = one.delayed;
                entry.slot = one.slot;
                entry.package = one.package;
            }
        }
        entries << entry;
    }

    void rebuildTable()
    {
        table->setRowCount(entries.size());
        for (int i = 0; i < entries.size(); ++i) {
            const DeckEntry &entry = entries.at(i);
            table->setItem(i, 0, new QTableWidgetItem(Sanguosha->translate(entry.name)));
            table->setItem(i, 1, new QTableWidgetItem(suitName(entry.suit) + pointName(entry.number)));
            setRowTip(table, i, cardTip(entry));
        }
    }

    int selectedRow() const
    {
        const QList<QTableWidgetItem *> items = table->selectedItems();
        return items.isEmpty() ? -1 : items.first()->row();
    }

    void addCards()
    {
        // Existing rows stay untouched: the picker's chosen list merges identical cards,
        // which would collapse several copies of the same card back into one
        QSet<QString> blocked = blocked_keys;
        foreach (const DeckEntry &entry, entries)
            blocked.insert(cardKey(entry));
        AITestCardPickDialog dialog(tr("Select draw pile top cards"), pool,
                                    (1 << Card::TypeBasic) | (1 << Card::TypeTrick) | (1 << Card::TypeEquip),
                                    QList<DeckEntry>(), blocked, this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        // The card picker keeps the order in which cards were added, which is the draw order
        entries += dialog.selection();
        rebuildTable();
    }

    void removeSelected()
    {
        const int row = selectedRow();
        if (row < 0 || row >= entries.size())
            return;
        entries.removeAt(row);
        rebuildTable();
        if (!entries.isEmpty())
            table->selectRow(qMin(row, entries.size() - 1));
    }

    void moveSelected(int delta)
    {
        const int row = selectedRow();
        const int target = row + delta;
        if (row < 0 || target < 0 || target >= entries.size())
            return;
        DeckEntry tmp = entries.at(row);
        entries[row] = entries.at(target);
        entries[target] = tmp;
        rebuildTable();
        table->selectRow(target);
    }

    QList<DeckEntry> pool;
    QList<DeckEntry> entries;
    QLabel *hint_label;
    QTableWidget *table;
    QJsonArray result_spec;
    QSet<QString> blocked_keys;
};

// ---------------------------------------------------------------- equip / judge

// Equip and judge areas pick concrete cards; a non-delayed trick in the judge area must say which delayed trick it counts as, and each name may appear only once
class AITestCardListDialog : public QDialog
{
    Q_DECLARE_TR_FUNCTIONS(AITestCardListDialog)

public:
    enum Kind
    {
        Equips,
        Judge
    };

    AITestCardListDialog(Kind kind, const QString &title, const QList<DeckEntry> &pool,
                         const QJsonArray &current, const QSet<QString> &blocked, QWidget *parent)
        : QDialog(parent), kind(kind), pool(pool), blocked_keys(blocked)
    {
        setWindowTitle(title);
        resize(740, 450);

        table = new QTableWidget(0, 3, this);
        QStringList headers;
        headers << tr("Card name") << tr("Suit and rank");
        headers << (kind == Judge ? tr("Treated as delayed trick") : tr("Broken"));
        table->setHorizontalHeaderLabels(headers);
        table->verticalHeader()->setVisible(false);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::ExtendedSelection);
        QHeaderView *header = table->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Stretch);
        header->setSectionResizeMode(1, QHeaderView::Fixed);
        table->setColumnWidth(1, 110);
        header->setSectionResizeMode(2, QHeaderView::Fixed);
        table->setColumnWidth(2, kind == Judge ? 160 : 60);

        foreach (const QJsonValue &value, current)
            appendSpec(value);

        hint_label = new QLabel(this);
        hint_label->setWordWrap(true);
        hint_label->setText(kind == Equips
                                ? tr("One card per equip slot; cards ticked \"Broken\" enter broken, the rest normal.")
                                : tr("Only one delayed trick of a name may sit in the judge area; each non-delayed card must say which delayed trick it is treated as."));

        QPushButton *add_button = new QPushButton(tr("Add cards..."), this);
        QPushButton *del_button = new QPushButton(tr("Remove selected"), this);
        connect(add_button, &QPushButton::clicked, this, [this]() { addCards(); });
        connect(del_button, &QPushButton::clicked, this, [this]() { removeSelected(); });

        if (kind == Judge) {
            // Double-click a row to change "treated as which delayed trick"
            connect(table, &QTableWidget::itemDoubleClicked, this, [this](QTableWidgetItem *item) {
                if (item == nullptr)
                    return;
                const int row = item->row();
                if (row < 0 || row >= entries.size())
                    return;
                DeckEntry &entry = entries[row];
                const QString trick = askTrick(entry);
                if (trick.isEmpty())
                    return;
                // Only one copy of a delayed trick name (editing this row itself does not count as a duplicate)
                bool duplicated = false;
                for (int i = 0; i < entries.size() && !duplicated; ++i) {
                    if (i == row)
                        continue;
                    const QString used = entries.at(i).as.isEmpty() ? entries.at(i).name : entries.at(i).as;
                    duplicated = (used.compare(trick, Qt::CaseInsensitive) == 0);
                }
                if (duplicated) {
                    QMessageBox::information(this, tr("Duplicate"),
                                             tr("The judge area already has \"%1\"; only one delayed trick of a name is allowed.")
                                                 .arg(Sanguosha->translate(trick)));
                    return;
                }
                entry.as = (trick.compare(entry.name, Qt::CaseInsensitive) == 0) ? QString() : trick;
                QTableWidgetItem *cell = table->item(row, 2);
                if (cell != nullptr)
                    cell->setText(entry.as.isEmpty() ? QString() : Sanguosha->translate(entry.as));
            });
        }

        QDialogButtonBox *buttons = makeOkCancelBox(this);
        connect(buttons, &QDialogButtonBox::accepted, this, [this]() { accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, [this]() { reject(); });

        QHBoxLayout *tools = new QHBoxLayout;
        tools->addWidget(add_button);
        tools->addWidget(del_button);
        tools->addStretch();

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->addWidget(hint_label);
        layout->addWidget(table, 1);
        layout->addLayout(tools);
        layout->addWidget(buttons);
    }

    QJsonArray spec() const { return result_spec; }

    void accept() override
    {
        if (kind == Judge) {
            QSet<QString> used_tricks;
            foreach (const DeckEntry &entry, entries) {
                if (!entry.delayed && entry.as.isEmpty()) {
                    QMessageBox::warning(this, tr("Cannot apply yet"),
                                         tr("\"%1\" is not a delayed trick; remove it, add it again and say which delayed trick it is treated as.")
                                             .arg(cardLabel(entry)));
                    return;
                }
                const QString trick = entry.as.isEmpty() ? entry.name : entry.as;
                if (used_tricks.contains(trick)) {
                    QMessageBox::warning(this, tr("Duplicate"),
                                         tr("The judge area already has \"%1\".").arg(Sanguosha->translate(trick)));
                    return;
                }
                used_tricks << trick;
            }
        }

        QJsonArray result;
        for (int i = 0; i < entries.size(); ++i) {
            const DeckEntry &entry = entries.at(i);
            QJsonObject item;
            item.insert(QStringLiteral("name"), entry.name);
            item.insert(QStringLiteral("suit"), entry.suit);
            item.insert(QStringLiteral("number"), entry.number);
            if (kind == Judge) {
                if (!entry.as.isEmpty())
                    item.insert(QStringLiteral("as"), entry.as);
            } else {
                QCheckBox *broken_check = checkInside(table->cellWidget(i, 2));
                if (broken_check != nullptr && broken_check->isChecked())
                    item.insert(QStringLiteral("broken"), true);
            }
            result.append(item);
        }
        result_spec = result;
        QDialog::accept();
    }

private:
    void appendSpec(const QJsonValue &value)
    {
        DeckEntry entry;
        if (value.isObject()) {
            const QJsonObject o = value.toObject();
            entry.name = canonicalCardName(pool, o.value(QStringLiteral("name")).toString());
            entry.suit = o.value(QStringLiteral("suit")).toString();
            entry.number = o.value(QStringLiteral("number")).toInt(0);
            entry.as = o.value(QStringLiteral("as")).toString();
            entry.broken = o.value(QStringLiteral("broken")).toBool(false);
        } else {
            entry.name = canonicalCardName(pool, value.toString());
        }
        if (entry.name.isEmpty())
            return;

        // Old configs that only name a card: take an unused copy of that name from the draw pile
        if (entry.suit.isEmpty()) {
            const QString as = entry.as;
            const bool broken = entry.broken;
            foreach (const DeckEntry &one, pool) {
                if (one.name.compare(entry.name, Qt::CaseInsensitive) != 0)
                    continue;
                if (used(one))
                    continue;
                entry = one;
                break;
            }
            entry.as = as;
            entry.broken = broken;
        }
        enrich(entry);
        appendRow(entry);
    }

    bool used(const DeckEntry &entry) const
    {
        foreach (const DeckEntry &one, entries) {
            if (one.name == entry.name && one.suit == entry.suit && one.number == entry.number)
                return true;
        }
        return false;
    }

    static bool sameCard(const DeckEntry &a, const DeckEntry &b)
    {
        return a.name == b.name && a.suit == b.suit && a.number == b.number;
    }

    void appendRow(const DeckEntry &entry)
    {
        const int row = table->rowCount();
        table->insertRow(row);
        table->setItem(row, 0, new QTableWidgetItem(Sanguosha->translate(entry.name)));
        const QString where = entry.suit.isEmpty()
                                  ? tr("Any")
                                  : suitName(entry.suit) + pointName(entry.number);
        table->setItem(row, 1, new QTableWidgetItem(where));
        setRowTip(table, row, cardTip(entry));
        if (kind == Judge) {
            table->setItem(row, 2, new QTableWidgetItem(entry.as.isEmpty() ? QString()
                                                                            : Sanguosha->translate(entry.as)));
        } else {
            table->setCellWidget(row, 2, centeredCheck(entry.broken,
                                                       tr("When ticked, this equip enters broken")));
        }
        entries << entry;
    }

    // Full rebuild: row index, entry and widget always stay in sync
    void rebuild(const QList<DeckEntry> &list)
    {
        table->setRowCount(0);
        entries.clear();
        foreach (const DeckEntry &entry, list)
            appendRow(entry);
    }

    void enrich(DeckEntry &entry) const
    {
        foreach (const DeckEntry &one, pool) {
            if (one.name == entry.name && one.suit == entry.suit && one.number == entry.number) {
                entry.type = one.type;
                entry.delayed = one.delayed;
                entry.slot = one.slot;
                entry.package = one.package;
                return;
            }
        }
    }

    static bool trickUsedIn(const QList<DeckEntry> &list, const QString &trick)
    {
        foreach (const DeckEntry &one, list) {
            const QString used = one.as.isEmpty() ? one.name : one.as;
            if (used.compare(trick, Qt::CaseInsensitive) == 0)
                return true;
        }
        return false;
    }

    static bool slotTakenIn(const QList<DeckEntry> &list, int slot)
    {
        if (slot < 0)
            return false;
        foreach (const DeckEntry &one, list) {
            if (one.slot == slot)
                return true;
        }
        return false;
    }

    // Ask "treated as which delayed trick". The prompt carries the card's suit and rank,
    // so two copies of the same name can still be told apart.
    QString askTrick(const DeckEntry &entry)
    {
        QStringList translated;
        QStringList raw;
        foreach (const DeckEntry &one, pool) {
            if (!one.delayed || raw.contains(one.name))
                continue;
            raw << one.name;
            translated << Sanguosha->translate(one.name);
        }
        if (raw.isEmpty())
            return QString();

        QInputDialog dialog(this);
        dialog.setWindowTitle(tr("Convert"));
        dialog.setLabelText(tr("\"%1\" is treated as which delayed trick:").arg(cardLabel(entry)));
        dialog.setComboBoxItems(translated);
        dialog.setComboBoxEditable(false);
        dialog.setOkButtonText(tr("OK"));
        dialog.setCancelButtonText(tr("Cancel"));
        if (!entry.as.isEmpty())
            dialog.setTextValue(Sanguosha->translate(entry.as));

        if (dialog.exec() != QDialog::Accepted)
            return QString();

        const int index = translated.indexOf(dialog.textValue());
        return (index >= 0) ? raw.at(index) : QString();
    }

    void addCards()
    {
        const int mask = (kind == Equips)
                             ? (1 << Card::TypeEquip)
                             : ((1 << Card::TypeBasic) | (1 << Card::TypeTrick) | (1 << Card::TypeEquip));
        AITestCardPickDialog dialog(kind == Equips ? tr("Select equip cards") : tr("Select judge-area cards"), pool, mask,
                                    entries, blocked_keys, this);
        if (dialog.exec() != QDialog::Accepted)
            return;

        const QList<DeckEntry> picked = dialog.selection();

        // Cards already in the list are kept as they are (including "treated as"); only newly added ones are asked about and deduplicated.
        // The old code keyed off entry.delayed, so every existing non-delayed card was asked again,
        // and adding a single card could pop several "conversion" dialogs in a row.
        QVector<bool> matched(entries.size(), false);
        QList<DeckEntry> result;
        QList<DeckEntry> fresh;
        foreach (const DeckEntry &one, picked) {
            int hit = -1;
            for (int i = 0; i < entries.size(); ++i) {
                if (!matched.at(i) && sameCard(entries.at(i), one)) {
                    hit = i;
                    break;
                }
            }
            if (hit >= 0) {
                matched[hit] = true;
                result << entries.at(hit);
            } else {
                fresh << one;
            }
        }

        foreach (DeckEntry entry, fresh) {
            enrich(entry);
            if (kind == Equips) {
                if (entry.type != Card::TypeEquip)
                    continue;
                if (slotTakenIn(result, entry.slot)) {
                    QMessageBox::information(this, tr("Equip slot occupied"),
                                             tr("The equip slot of \"%1\" already holds a card; remove it first.")
                                                 .arg(Sanguosha->translate(entry.name)));
                    continue;
                }
                entry.as.clear();
            } else {
                QString trick = entry.delayed ? entry.name : QString();
                if (trick.isEmpty()) {
                    trick = askTrick(entry);
                    if (trick.isEmpty())
                        continue;
                }
                if (trickUsedIn(result, trick)) {
                    QMessageBox::information(this, tr("Duplicate"),
                                             tr("The judge area already has \"%1\"; only one delayed trick of a name is allowed.")
                                                 .arg(Sanguosha->translate(trick)));
                    continue;
                }
                entry.as = (trick.compare(entry.name, Qt::CaseInsensitive) == 0) ? QString() : trick;
            }
            result << entry;
        }

        rebuild(result);
    }

    void removeSelected()
    {
        QList<int> selected_rows;
        foreach (QTableWidgetItem *item, table->selectedItems()) {
            if (!selected_rows.contains(item->row()))
                selected_rows << item->row();
        }
        std::sort(selected_rows.begin(), selected_rows.end(), std::greater<int>());
        foreach (int row, selected_rows) {
            table->removeRow(row);
            if (row < entries.size())
                entries.removeAt(row);
        }
    }

    Kind kind;
    QList<DeckEntry> pool;
    QList<DeckEntry> entries;
    QTableWidget *table;
    QLabel *hint_label;
    QJsonArray result_spec;
    QSet<QString> blocked_keys;
};

// ---------------------------------------------------------------- mark editing

class AITestMarkDialog : public QDialog
{
    Q_DECLARE_TR_FUNCTIONS(AITestMarkDialog)

public:
    AITestMarkDialog(const QMap<QString, int> &marks, const QMap<QString, AITestPileSpec> &piles,
                     const QSet<QString> &blocked, bool hegemony, const QStringList &banned_packages, QWidget *parent)
        : QDialog(parent), pool(deckPool(hegemony, banned_packages)), blocked_keys(blocked)
    {
        setWindowTitle(tr("Marks and mark cards"));
        resize(580, 540);

        // ---- marks (numeric): the name may only be picked from what existing skills really use
        QGroupBox *mark_box = new QGroupBox(tr("Marks (numeric)"), this);
        mark_table = new QTableWidget(0, 2, mark_box);
        setupTable(mark_table, QStringList() << tr("Marks") << tr("Value"), 88);

        QPushButton *add_mark_button = new QPushButton(tr("Add marks..."), mark_box);
        QPushButton *del_mark_button = new QPushButton(tr("Remove selected"), mark_box);
        QHBoxLayout *mark_tools = new QHBoxLayout;
        mark_tools->addWidget(add_mark_button);
        mark_tools->addWidget(del_mark_button);
        mark_tools->addStretch();

        QVBoxLayout *mark_layout = new QVBoxLayout(mark_box);
        mark_layout->addWidget(mark_table, 1);
        mark_layout->addLayout(mark_tools);

        // ---- mark cards: cards on the general card, either random or a specific one
        QGroupBox *pile_box = new QGroupBox(tr("Mark cards (cards on the general card)"), this);
        pile_table = new QTableWidget(0, 3, pile_box);
        pile_table->setHorizontalHeaderLabels(QStringList() << tr("Pile name") << tr("Cards") << tr("Count"));
        pile_table->verticalHeader()->setVisible(false);
        pile_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        pile_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        pile_table->setSelectionMode(QAbstractItemView::SingleSelection);
        QHeaderView *pile_header = pile_table->horizontalHeader();
        pile_header->setSectionResizeMode(0, QHeaderView::Fixed);
        pile_table->setColumnWidth(0, 136);
        pile_header->setSectionResizeMode(1, QHeaderView::Stretch);
        pile_header->setSectionResizeMode(2, QHeaderView::Fixed);
        pile_table->setColumnWidth(2, 76);

        QLabel *pile_hint = new QLabel(tr("Without specified cards the pile is taken at random; double-click a row to name the exact cards."), pile_box);
        pile_hint->setWordWrap(true);

        QPushButton *add_pile_button = new QPushButton(tr("Add pile..."), pile_box);
        QPushButton *pick_card_button = new QPushButton(tr("Pick cards..."), pile_box);
        QPushButton *del_pile_button = new QPushButton(tr("Remove selected"), pile_box);
        QHBoxLayout *pile_tools = new QHBoxLayout;
        pile_tools->addWidget(add_pile_button);
        pile_tools->addWidget(pick_card_button);
        pile_tools->addWidget(del_pile_button);
        pile_tools->addStretch();

        QVBoxLayout *pile_layout = new QVBoxLayout(pile_box);
        pile_layout->addWidget(pile_hint);
        pile_layout->addWidget(pile_table, 1);
        pile_layout->addLayout(pile_tools);

        QDialogButtonBox *buttons = makeOkCancelBox(this);
        connect(buttons, SIGNAL(accepted()), this, SLOT(accept()));
        connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->addWidget(mark_box, 1);
        layout->addWidget(pile_box, 1);
        layout->addWidget(buttons);

        connect(add_mark_button, &QPushButton::clicked, this, [this]() { addMarks(); });
        connect(del_mark_button, &QPushButton::clicked, this, [this]() { removeSelectedRows(mark_table); });
        connect(add_pile_button, &QPushButton::clicked, this, [this]() { addPiles(); });
        connect(pick_card_button, &QPushButton::clicked, this, [this]() { pickCards(); });
        connect(del_pile_button, &QPushButton::clicked, this, [this]() { removeSelectedRows(pile_table); });
        connect(pile_table, &QTableWidget::itemDoubleClicked, this, [this](QTableWidgetItem *) { pickCards(); });

        for (QMap<QString, int>::const_iterator it = marks.constBegin(); it != marks.constEnd(); ++it)
            appendMark(it.key(), it.value());
        for (QMap<QString, AITestPileSpec>::const_iterator it = piles.constBegin(); it != piles.constEnd(); ++it)
            appendPile(it.key(), it.value());
    }

    QMap<QString, int> marks() const
    {
        QMap<QString, int> result;
        for (int i = 0; i < mark_table->rowCount(); ++i) {
            QTableWidgetItem *item = mark_table->item(i, 0);
            QSpinBox *spin = qobject_cast<QSpinBox *>(mark_table->cellWidget(i, 1));
            if (item == nullptr || spin == nullptr)
                continue;
            result.insert(item->text(), spin->value());
        }
        return result;
    }

    QMap<QString, AITestPileSpec> piles() const
    {
        QMap<QString, AITestPileSpec> result;
        for (int i = 0; i < pile_table->rowCount(); ++i) {
            const QString name = pileName(i);
            if (name.isEmpty())
                continue;
            AITestPileSpec spec;
            spec.cards = pileCards(i);
            if (spec.cards.isEmpty()) {
                QSpinBox *spin = qobject_cast<QSpinBox *>(pile_table->cellWidget(i, 2));
                spec.count = (spin == nullptr) ? 1 : spin->value();
            } else {
                spec.count = spec.cards.size();
            }
            result.insert(name, spec);
        }
        return result;
    }

private:
    static void setupTable(QTableWidget *table, const QStringList &headers, int value_width)
    {
        table->setHorizontalHeaderLabels(headers);
        table->verticalHeader()->setVisible(false);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::ExtendedSelection);
        QHeaderView *header = table->horizontalHeader();
        header->setSectionResizeMode(0, QHeaderView::Stretch);
        header->setSectionResizeMode(1, QHeaderView::Fixed);
        table->setColumnWidth(1, value_width);
    }

    static QStringList knownNames(const char *const *names, int count)
    {
        QStringList result;
        for (int i = 0; i < count; ++i)
            result << QString::fromLatin1(names[i]);
        return result;
    }

    void appendMark(const QString &name, int value)
    {
        const int row = mark_table->rowCount();
        mark_table->insertRow(row);
        mark_table->setItem(row, 0, new QTableWidgetItem(name));
        QSpinBox *spin = new QSpinBox(mark_table);
        spin->setRange(-999, 999);
        spin->setValue(value);
        mark_table->setCellWidget(row, 1, spin);
    }

    QString pileName(int row) const
    {
        QTableWidgetItem *item = pile_table->item(row, 0);
        return (item == nullptr) ? QString() : item->data(Qt::UserRole).toString();
    }

    QJsonArray pileCards(int row) const
    {
        QTableWidgetItem *item = pile_table->item(row, 0);
        if (item == nullptr)
            return QJsonArray();
        const QString json = item->data(Qt::UserRole + 1).toString();
        if (json.isEmpty())
            return QJsonArray();
        return QJsonDocument::fromJson(json.toUtf8()).array();
    }

    void setPileCards(int row, const QJsonArray &cards)
    {
        QTableWidgetItem *item = pile_table->item(row, 0);
        if (item == nullptr)
            return;
        item->setData(Qt::UserRole + 1,
                      cards.isEmpty()
                          ? QString()
                          : QString::fromUtf8(QJsonDocument(cards).toJson(QJsonDocument::Compact)));
        refreshPileRow(row);
    }

    void appendPile(const QString &name, const AITestPileSpec &spec)
    {
        const int row = pile_table->rowCount();
        pile_table->insertRow(row);

        QTableWidgetItem *name_item = new QTableWidgetItem(name);
        name_item->setData(Qt::UserRole, name);
        pile_table->setItem(row, 0, name_item);
        pile_table->setItem(row, 1, new QTableWidgetItem());

        QSpinBox *spin = new QSpinBox(pile_table);
        spin->setRange(1, 20);
        spin->setValue(qBound(1, spec.count, 20));
        pile_table->setCellWidget(row, 2, spin);

        setPileCards(row, spec.cards);
    }

    void refreshPileRow(int row)
    {
        QTableWidgetItem *cell = pile_table->item(row, 1);
        QSpinBox *spin = qobject_cast<QSpinBox *>(pile_table->cellWidget(row, 2));
        if (cell == nullptr)
            return;

        const QJsonArray cards = pileCards(row);
        if (cards.isEmpty()) {
            cell->setText(tr("Random"));
            if (spin != nullptr)
                spin->setEnabled(true);
            return;
        }

        QStringList labels;
        foreach (const QJsonValue &value, cards) {
            const QJsonObject o = value.toObject();
            DeckEntry entry;
            entry.name = o.value(QStringLiteral("name")).toString();
            entry.suit = o.value(QStringLiteral("suit")).toString();
            entry.number = o.value(QStringLiteral("number")).toInt();
            labels << cardLabel(entry);
        }
        cell->setText(labels.join(tr(", ")));
        if (spin != nullptr) {
            spin->setValue(cards.size());
            spin->setEnabled(false);
        }
    }

    void addMarks()
    {
        const int count = sizeof(AITestKnownMarks) / sizeof(AITestKnownMarks[0]);
        QStringList available = knownNames(AITestKnownMarks, count);
        foreach (const QString &used, marks().keys())
            available.removeAll(used);
        if (available.isEmpty()) {
            QMessageBox::information(this, tr("No mark to add"), tr("Every mark used by existing skills is already listed."));
            return;
        }

        AITestPickDialog dialog(tr("Select marks"), available, QStringList(), this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        foreach (const QString &name, dialog.selection())
            appendMark(name, 1);
    }

    void addPiles()
    {
        const int count = sizeof(AITestKnownPiles) / sizeof(AITestKnownPiles[0]);
        QStringList available = knownNames(AITestKnownPiles, count);
        for (int i = 0; i < pile_table->rowCount(); ++i)
            available.removeAll(pileName(i));
        if (available.isEmpty()) {
            QMessageBox::information(this, tr("No mark card to add"), tr("Every mark card used by existing skills is already listed."));
            return;
        }

        AITestPickDialog dialog(tr("Select piles"), available, QStringList(), this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        foreach (const QString &name, dialog.selection()) {
            AITestPileSpec spec;
            spec.count = 1;
            appendPile(name, spec);
        }
    }

    // Pick one concrete card from the named draw pile; empty falls back to "random"
    void pickCards()
    {
        const int row = pile_table->currentRow();
        if (row < 0) {
            QMessageBox::information(this, tr("Select a row first"), tr("Select a pile in the list first."));
            return;
        }

        QList<DeckEntry> current;
        foreach (const QJsonValue &value, pileCards(row)) {
            const QJsonObject o = value.toObject();
            DeckEntry entry;
            entry.name = o.value(QStringLiteral("name")).toString();
            entry.suit = o.value(QStringLiteral("suit")).toString();
            entry.number = o.value(QStringLiteral("number")).toInt();
            if (!entry.name.isEmpty())
                current << entry;
        }

        // Cards already named by other draw piles of the same seat must be hidden too
        QSet<QString> blocked = blocked_keys;
        for (int i = 0; i < pile_table->rowCount(); ++i) {
            if (i == row)
                continue;
            foreach (const QJsonValue &value, pileCards(i)) {
                const QJsonObject o = value.toObject();
                blocked.insert(cardKey(o.value(QStringLiteral("name")).toString(),
                                       o.value(QStringLiteral("suit")).toString(),
                                       o.value(QStringLiteral("number")).toInt()));
            }
        }

        AITestCardPickDialog dialog(tr("Select mark cards"), pool,
                                    (1 << Card::TypeBasic) | (1 << Card::TypeTrick) | (1 << Card::TypeEquip),
                                    current, blocked, this);
        if (dialog.exec() != QDialog::Accepted)
            return;

        QJsonArray result;
        foreach (const DeckEntry &entry, dialog.selection()) {
            QJsonObject item;
            item.insert(QStringLiteral("name"), entry.name);
            item.insert(QStringLiteral("suit"), entry.suit);
            item.insert(QStringLiteral("number"), entry.number);
            result.append(item);
        }
        setPileCards(row, result);
    }

    static void removeSelectedRows(QTableWidget *table)
    {
        QList<int> selected_rows;
        foreach (QTableWidgetItem *item, table->selectedItems()) {
            if (!selected_rows.contains(item->row()))
                selected_rows << item->row();
        }
        std::sort(selected_rows.begin(), selected_rows.end(), std::greater<int>());
        foreach (int row, selected_rows)
            table->removeRow(row);
    }

    QList<DeckEntry> pool;
    QSet<QString> blocked_keys;
    QTableWidget *mark_table;
    QTableWidget *pile_table;
};

// ---------------------------------------------------------------- main dialog

QString AITestDialog::sceneDir()
{
    QDir dir(QCoreApplication::applicationDirPath() + QStringLiteral("/workspace/ai-test-mode"));
    if (dir.exists())
        return dir.absolutePath();

    QDir relative(QStringLiteral("workspace/ai-test-mode"));
    if (relative.exists())
        return relative.absolutePath();

    return QCoreApplication::applicationDirPath() + QStringLiteral("/workspace/ai-test-mode");
}

AITestDialog *AITestDialog::getInstance(QWidget *parent)
{
    static QPointer<AITestDialog> instance;
    if (instance.isNull()) {
        instance = new AITestDialog(parent);
        if (qApp != nullptr)
            QObject::connect(qApp, &QCoreApplication::aboutToQuit, instance.data(), &AITestDialog::deleteLater);
    }
    return instance;
}

AITestDialog::AITestDialog(QWidget *parent)
    : QDialog(parent)
{
    buildUi();
    reloadPresets();
}

void AITestDialog::setDoubleGeneral(bool on)
{
    double_general = on;
    if (table != nullptr)
        updateGeneralColumns();
}

void AITestDialog::setCardPackageBanList(const QStringList &banned_packages)
{
    banned_card_packages = banned_packages;
}

static QSpinBox *makeStatSpin(int value, const QString &special, QWidget *parent)
{
    QSpinBox *spin = new QSpinBox(parent);
    spin->setRange(-1, 99);
    spin->setSpecialValueText(special);
    spin->setValue(value);
    spin->setFixedWidth(72);
    return spin;
}

void AITestDialog::buildUi()
{
    setWindowTitle(tr("Custom Scenario - Scene Setup"));
    // Height is computed once for "10 seats", so the window no longer jumps when the count changes
    resize(1160, 640);
    setMinimumWidth(1160);

    // preset row
    preset_combo = new QComboBox(this);
    preset_combo->setMinimumWidth(300);

    QPushButton *refresh_button = new QPushButton(tr("Refresh"), this);
    QPushButton *save_button = new QPushButton(tr("Save as..."), this);
    QPushButton *import_button = new QPushButton(tr("Import..."), this);
    delete_preset_button = new QPushButton(tr("Delete preset"), this);
    delete_preset_button->setToolTip(tr("Delete the selected preset file; the built-in entries cannot be deleted"));

    preset_info = new QLabel(this);

    QHBoxLayout *preset_row = new QHBoxLayout;
    preset_row->addWidget(new QLabel(tr("Presets"), this));
    preset_row->addWidget(preset_combo);
    preset_row->addWidget(refresh_button);
    preset_row->addWidget(save_button);
    preset_row->addWidget(import_button);
    preset_row->addWidget(delete_preset_button);
    preset_row->addWidget(preset_info, 1);

    // seat table
    table = new QTableWidget(this);
    table->setColumnCount(13);
    table->setHorizontalHeaderLabels(QStringList() << tr("Seat") << tr("Control") << tr("Role") << tr("General")
                                                   << tr("General 2")
                                                   << tr("HP / max / min") << tr("Draw / recover turn")
                                                   << tr("Hand") << tr("Equip") << tr("Judge") << tr("Chained")
                                                   << tr("Marks") << tr("X"));
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    table->verticalHeader()->setDefaultSectionSize(30);
    table->verticalHeader()->setMinimumSectionSize(30);

    QHeaderView *header = table->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Fixed);
    table->setColumnWidth(0, 44);
    header->setSectionResizeMode(1, QHeaderView::Fixed);
    table->setColumnWidth(1, 74);
    header->setSectionResizeMode(2, QHeaderView::Fixed);
    table->setColumnWidth(2, 76);
    header->setSectionResizeMode(3, QHeaderView::Fixed);
    // The general columns share one fixed total: merged it is the whole width, split it is two
    // halves, so the rest of the table never moves when double generals are switched on
    table->setColumnWidth(3, general_column_total);
    header->setSectionResizeMode(4, QHeaderView::Fixed);
    table->setColumnWidth(4, general_column_total / 2);
    header->setSectionResizeMode(5, QHeaderView::Stretch);
    header->setSectionResizeMode(6, QHeaderView::Fixed);
    table->setColumnWidth(6, 158);
    for (int i = 7; i < 13; ++i) {
        header->setSectionResizeMode(i, QHeaderView::Fixed);
        table->setColumnWidth(i, 72);
    }
    table->setColumnWidth(10, 60); // Chained only holds a tick box

    // mode and player count
    mode_combo = new QComboBox(this);
    mode_combo->addItem(tr("Role mode"), QStringLiteral("normal"));
    mode_combo->addItem(tr("Landlord"), QStringLiteral("1v2"));
    mode_combo->addItem(tr("Happy Pair"), QStringLiteral("2v2"));
    mode_combo->addItem(tr("Hegemony"), QStringLiteral("hegemony"));

    count_combo = new QComboBox(this);
    for (int i = 2; i <= 10; ++i)
        count_combo->addItem(tr("%1 players").arg(i), i);
    count_combo->setCurrentIndex(3); // 5 players

    QPushButton *add_button = new QPushButton(tr("Add seat"), this);
    QPushButton *del_button = new QPushButton(tr("Remove seat"), this);
    del_button->setToolTip(tr("Remove the selected seat; without a selection, remove the last one"));
    QPushButton *up_button = new QPushButton(tr("Move up"), this);
    QPushButton *down_button = new QPushButton(tr("Move down"), this);
    up_button->setToolTip(tr("Swap the selected seat with the one above"));
    down_button->setToolTip(tr("Swap the selected seat with the one below"));

    seed_spin = new QSpinBox(this);
    seed_spin->setRange(1, 999999999);
    seed_spin->setValue(12345);
    seed_spin->setToolTip(tr("When locked, random seats and generals are reproduced from this seed"));
    seed_spin->setEnabled(false);

    seed_lock = new QCheckBox(tr("Lock seed"), this);
    seed_lock->setChecked(false);

    lock_check = new QCheckBox(tr("Lock seats"), this);
    lock_check->setToolTip(tr("When ticked, the Control column fixes who sits where; otherwise seats are dealt at random"));

    QHBoxLayout *tools = new QHBoxLayout;
    tools->addWidget(new QLabel(tr("Mode"), this));
    tools->addWidget(mode_combo);
    tools->addSpacing(12);
    tools->addWidget(new QLabel(tr("Player count"), this));
    tools->addWidget(count_combo);
    tools->addWidget(add_button);
    tools->addWidget(del_button);
    tools->addWidget(up_button);
    tools->addWidget(down_button);
    tools->addSpacing(16);
    tools->addWidget(seed_lock);
    tools->addWidget(seed_spin);
    tools->addSpacing(12);
    tools->addWidget(lock_check);
    tools->addStretch();

    // role-mode options
    role_box = new QGroupBox(tr("Role mode options"), this);
    renegade_combo = new QComboBox(role_box);
    renegade_combo->setToolTip(tr("The renegade count depends on the player count: 6 may have two, 8 / 10 may also have none"));
    renegade_loyalist = new QSpinBox(role_box);
    renegade_loyalist->setRange(0, 3);
    renegade_rebel = new QSpinBox(role_box);
    renegade_rebel->setRange(0, 4);
    QHBoxLayout *role_layout = new QHBoxLayout(role_box);
    role_layout->setContentsMargins(8, 4, 8, 4);
    role_layout->setSpacing(6);
    QLabel *role_label = new QLabel(tr("Renegade win needs at most this many loyalists alive:"), role_box);
    role_label->setToolTip(tr("When the renegade wins, the loyalists still alive must not exceed this"));
    role_layout->addWidget(new QLabel(tr("Renegade count"), role_box));
    role_layout->addWidget(renegade_combo);
    role_layout->addSpacing(14);
    role_layout->addWidget(role_label);
    role_layout->addWidget(renegade_loyalist);
    role_layout->addSpacing(12);
    QLabel *rebel_label = new QLabel(tr("Rebels <="), role_box);
    rebel_label->setToolTip(tr("When the renegade wins, the rebels still alive must not exceed this"));
    role_layout->addWidget(rebel_label);
    role_layout->addWidget(renegade_rebel);
    role_layout->addStretch();

    // hegemony options
    hegemony_box = new QGroupBox(tr("Hegemony options"), this);
    hegemony_first = new QComboBox(hegemony_box);
    hegemony_first->addItem(tr("No rewards"), QStringLiteral("None"));
    hegemony_first->addItem(tr("Rewards immediately"), QStringLiteral("Instant"));
    hegemony_first->addItem(tr("Rewards delayed"), QStringLiteral("Postponed"));
    hegemony_companion = new QComboBox(hegemony_box);
    hegemony_companion->addItem(tr("Rewards immediately"), QStringLiteral("Instant"));
    hegemony_companion->addItem(tr("Rewards delayed"), QStringLiteral("Postponed"));
    hegemony_half = new QComboBox(hegemony_box);
    hegemony_half->addItem(tr("Rewards immediately"), QStringLiteral("Instant"));
    hegemony_half->addItem(tr("Rewards delayed"), QStringLiteral("Postponed"));
    hegemony_careerist = new QComboBox(hegemony_box);
    hegemony_careerist->addItem(tr("Normal"), QStringLiteral("AsUsual"));
    hegemony_careerist->addItem(tr("Always draw 3"), QStringLiteral("AlwaysDraw3"));
    QGridLayout *hegemony_layout = new QGridLayout(hegemony_box);
    hegemony_layout->setContentsMargins(8, 4, 8, 4);
    hegemony_layout->setHorizontalSpacing(6);
    hegemony_layout->setVerticalSpacing(4);
    hegemony_layout->addWidget(new QLabel(tr("First-reveal reward"), hegemony_box), 0, 0);
    hegemony_layout->addWidget(hegemony_first, 0, 1);
    hegemony_layout->addWidget(new QLabel(tr("Perfect pair"), hegemony_box), 0, 2);
    hegemony_layout->addWidget(hegemony_companion, 0, 3);
    hegemony_layout->addWidget(new QLabel(tr("Half-HP reward"), hegemony_box), 1, 0);
    hegemony_layout->addWidget(hegemony_half, 1, 1);
    hegemony_layout->addWidget(new QLabel(tr("Usurper kill"), hegemony_box), 1, 2);
    hegemony_layout->addWidget(hegemony_careerist, 1, 3);
    hegemony_layout->setColumnStretch(1, 1);
    hegemony_layout->setColumnStretch(3, 1);

    deck_top_button = new QPushButton(tr("Deck top"), this);
    deck_top_button->setToolTip(tr("Set the top cards of the draw pile in draw order"));

    QWidget *options_host = new QWidget(this);
    // Both option boxes share one fixed height: switching the mode does not change the window height
    options_host->setFixedHeight(qMax(72, qMax(role_box->sizeHint().height(),
                                               hegemony_box->sizeHint().height()) + 4));
    QHBoxLayout *options_row = new QHBoxLayout(options_host);
    options_row->setContentsMargins(0, 0, 0, 0);
    options_row->addWidget(role_box, 0, Qt::AlignTop);
    options_row->addWidget(hegemony_box, 0, Qt::AlignTop);
    options_row->addSpacing(12);
    options_row->addWidget(deck_top_button, 0, Qt::AlignTop);
    options_row->addStretch();

    summary_label = new QLabel(this);
    summary_label->setWordWrap(true);
    summary_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    summary_label->setFixedHeight(46);
    summary_label->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    QDialogButtonBox *buttons = new QDialogButtonBox(this);
    QPushButton *apply_button = buttons->addButton(tr("Apply"), QDialogButtonBox::AcceptRole);
    buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    apply_button->setDefault(true);
    main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(10, 8, 10, 8);
    main_layout->setSpacing(8);
    main_layout->addLayout(preset_row);
    main_layout->addLayout(tools);
    main_layout->addWidget(options_host);
    main_layout->addWidget(table);
    main_layout->addWidget(summary_label);
    main_layout->addWidget(buttons);

    connect(preset_combo, SIGNAL(currentIndexChanged(int)), this, SLOT(loadPreset(int)));
    connect(refresh_button, &QPushButton::clicked, this, &AITestDialog::reloadPresets);
    connect(save_button, &QPushButton::clicked, this, &AITestDialog::saveAs);
    connect(import_button, &QPushButton::clicked, this, &AITestDialog::importScene);
    connect(delete_preset_button, &QPushButton::clicked, this, &AITestDialog::deletePreset);
    connect(preset_combo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { updatePresetButtons(); });
    connect(mode_combo, SIGNAL(currentIndexChanged(int)), this, SLOT(onModeChanged(int)));
    connect(count_combo, SIGNAL(currentIndexChanged(int)), this, SLOT(setSeatCount(int)));
    connect(add_button, &QPushButton::clicked, this, &AITestDialog::addSeat);
    connect(del_button, &QPushButton::clicked, this, &AITestDialog::removeSeat);
    connect(up_button, &QPushButton::clicked, this, &AITestDialog::moveSeatUp);
    connect(down_button, &QPushButton::clicked, this, &AITestDialog::moveSeatDown);
    connect(seed_lock, &QCheckBox::toggled, seed_spin, &QSpinBox::setEnabled);
    connect(lock_check, &QCheckBox::toggled, this, [this]() { refreshSummary(); });
    connect(renegade_combo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) {
                // The renegade count picks the engine mode (08p / 08pd / 08pz), which changes the roles on offer
                refreshRoleCombos();
                refreshSummary();
            });
    connect(deck_top_button, &QPushButton::clicked, this, [this]() { editDeckTop(); });
    connect(buttons, SIGNAL(accepted()), this, SLOT(apply()));
    connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

    fixWindowSize();
}

void AITestDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    // Every open starts from a fresh "all random" scene
    if (preset_combo->count() > 0 && preset_combo->currentIndex() != 0) {
        QSignalBlocker blocker(preset_combo);
        preset_combo->setCurrentIndex(0);
    }
    newScene();
    fixWindowSize();
}

void AITestDialog::newScene(int count, const QString &modeType)
{
    loading = true;

    {
        QSignalBlocker blocker(mode_combo);
        mode_combo->setCurrentIndex(qMax(0, mode_combo->findData(modeType)));
    }
    {
        QSignalBlocker blocker(count_combo);
        count_combo->setCurrentIndex(qMax(0, count_combo->findData(count)));
    }
    {
        QSignalBlocker blocker(seed_lock);
        seed_lock->setChecked(false);
    }
    seed_spin->setEnabled(false);
    seed_spin->setValue(12345);
    {
        QSignalBlocker blocker(lock_check);
        lock_check->setChecked(false);
    }

    // Options default to the server's current settings, so a new scene does not quietly reset global options to 0
    renegade_loyalist->setValue(Config.RoleRenegadeWinLoyalistNum);
    renegade_rebel->setValue(Config.RoleRenegadeWinRebelNum);
    hegemony_first->setCurrentIndex(qMax(0, hegemony_first->findData(Config.HegemonyFirstShowReward)));
    hegemony_companion->setCurrentIndex(qMax(0, hegemony_companion->findData(Config.HegemonyCompanionReward)));
    hegemony_half->setCurrentIndex(qMax(0, hegemony_half->findData(Config.HegemonyHalfHpReward)));
    hegemony_careerist->setCurrentIndex(qMax(0, hegemony_careerist->findData(Config.HegemonyCareeristKillReward)));

    clearSeats();
    deckTopSpec = QJsonArray();
    for (int i = 0; i < count; ++i)
        appendSeatRow(QJsonObject());
    // Seat 1 is the human and the rest are bots by default, so a new scene can be played right away
    if (!rows.isEmpty())
        rows[0].controller->setCurrentIndex(1);

    refreshRenegadeCombo(false);
    refreshDeckTopButton();

    loading = false;

    preset_info->setText(tr("Create new scene (all random)"));
    refreshModeUi();

    baseline_scene = collectScene();
}

void AITestDialog::clearSeats()
{
    table->setRowCount(0);
    rows.clear();
}

void AITestDialog::renumberSeats()
{
    for (int i = 0; i < table->rowCount(); ++i) {
        QTableWidgetItem *item = table->item(i, 0);
        if (item != nullptr)
            item->setText(QString::number(i + 1));
    }
}

// General combo: Random / Chosen... / the remembered preset
static QComboBox *makeGeneralCombo(QWidget *parent, const QString &current)
{
    QComboBox *box = new QComboBox(parent);
    box->addItem(AITestDialog::tr("Random"), QString());
    box->addItem(AITestDialog::tr("Chosen..."), QStringLiteral("__pick__"));
    if (!current.isEmpty()) {
        box->addItem(Sanguosha->translate(current), current);
        box->setCurrentIndex(2);
    }
    return box;
}

void AITestDialog::appendSeatRow(const QJsonObject &seat)
{
    const int r = table->rowCount();
    table->insertRow(r);

    SeatRow row;

    QTableWidgetItem *seat_item = new QTableWidgetItem(QString::number(r + 1));
    seat_item->setTextAlignment(Qt::AlignCenter);
    table->setItem(r, 0, seat_item);

    // controller
    row.controller = new QComboBox(table);
    row.controller->addItem(tr("Bot"), QStringLiteral("ai"));
    row.controller->addItem(tr("Player"), QStringLiteral("human"));
    row.controller->setCurrentIndex(seat.value(QStringLiteral("controller")).toString() == QLatin1String("human") ? 1 : 0);
    table->setCellWidget(r, 1, row.controller);

    // role: Auto follows the mode's seat-order deal; the mode's roles are rebuilt by refreshRoleCombos
    row.role = new QComboBox(table);
    row.role->setToolTip(tr("Seat role: Auto deals roles in seat order; a named role takes this seat and the rest are filled in order"));
    fillRoleCombo(row.role, seat.value(QStringLiteral("role")).toString(), true);
    table->setCellWidget(r, 2, row.role);

    // general: random / chosen
    row.general = makeGeneralCombo(table, seat.value(QStringLiteral("general")).toString());
    table->setCellWidget(r, 3, row.general);

    // second general: only shown in double-general mode
    row.general2 = makeGeneralCombo(table, seat.value(QStringLiteral("general2")).toString());
    row.general2->setToolTip(tr("Second general, used only in double-general mode. Leave one of the two random and the seat picks it at the start."));
    table->setCellWidget(r, 4, row.general2);

    // the three HP fields
    QWidget *hp_box = new QWidget(table);
    QHBoxLayout *hp_layout = new QHBoxLayout(hp_box);
    hp_layout->setContentsMargins(2, 0, 2, 0);
    hp_layout->setSpacing(4);
    const QString stat_default = tr("Default");
    row.hp = makeStatSpin(seat.value(QStringLiteral("hp")).toInt(-1), stat_default, hp_box);
    row.maxHp = makeStatSpin(seat.value(QStringLiteral("maxHp")).toInt(-1), stat_default, hp_box);
    row.minHp = makeStatSpin(seat.value(QStringLiteral("minHp")).toInt(-1), stat_default, hp_box);
    hp_layout->addWidget(row.hp);
    hp_layout->addWidget(row.maxHp);
    hp_layout->addWidget(row.minHp);
    table->setCellWidget(r, 5, hp_box);

    // draw count
    QWidget *draw_box = new QWidget(table);
    QHBoxLayout *draw_layout = new QHBoxLayout(draw_box);
    draw_layout->setContentsMargins(2, 0, 2, 0);
    draw_layout->setSpacing(6);
    const QJsonObject draw = seat.value(QStringLiteral("draw")).toObject();
    row.draw = new QCheckBox(tr("Draw"), draw_box);
    row.draw->setChecked(draw.value(QStringLiteral("enabled")).toBool(true));
    row.resume = new QSpinBox(draw_box);
    row.resume->setRange(-1, 99);
    row.resume->setSpecialValueText(tr("No recover"));
    row.resume->setValue(draw.value(QStringLiteral("resumeRound")).toInt(-1));
    row.resume->setFixedWidth(88);
    draw_layout->addWidget(row.draw);
    draw_layout->addWidget(row.resume);
    table->setCellWidget(r, 6, draw_box);

    // chained: a tick box only, the opening state of the chain mark
    QWidget *chain_cell = centeredCheck(seat.value(QStringLiteral("chained")).toBool(false),
                                        tr("Chained when the game starts"), table);
    row.chained = checkInside(chain_cell);

    // cards and marks buttons
    row.hand = new QPushButton(table);
    row.hand->setToolTip(tr("Initial hand: opening draw (total hand) + specified cards, the rest random; 4 by default"));
    row.equips = new QPushButton(table);
    row.judge = new QPushButton(table);
    row.marks = new QPushButton(table);
    row.extra = new QPushButton(table);
    row.extra->setToolTip(tr("X (extra general cards): only Shenfengshou Nue, at most 3"));
    foreach (QPushButton *button, QList<QPushButton *>() << row.hand << row.equips << row.judge << row.marks << row.extra)
        button->setFlat(true);

    // hand: the new format is an object, the old one is an array of names
    const QJsonValue hand_value = seat.value(QStringLiteral("hand"));
    if (hand_value.isObject()) {
        const QJsonObject hand = hand_value.toObject();
        row.handCount = hand.value(QStringLiteral("count")).toInt(0);
        row.handSpec = hand.value(QStringLiteral("cards")).toArray();
    } else if (hand_value.isArray()) {
        const QJsonArray hand_array = hand_value.toArray();
        row.handCount = hand_array.size();
        foreach (const QJsonValue &value, hand_array) {
            QJsonObject item;
            item.insert(QStringLiteral("name"), value.toString());
            item.insert(QStringLiteral("count"), 1);
            row.handSpec.append(item);
        }
    }

    row.equipSpec = seat.value(QStringLiteral("equips")).toArray();
    row.judgeSpec = seat.value(QStringLiteral("judge")).toArray();
    row.extraGenerals = stringListOf(seat.value(QStringLiteral("x")));
    if (row.extraGenerals.size() > 3)
        row.extraGenerals = row.extraGenerals.mid(0, 3);

    const QJsonObject marks = seat.value(QStringLiteral("marks")).toObject();
    for (QJsonObject::const_iterator it = marks.constBegin(); it != marks.constEnd(); ++it)
        row.markValues.insert(it.key(), it.value().toInt());

    const QJsonObject piles = seat.value(QStringLiteral("piles")).toObject();
    for (QJsonObject::const_iterator it = piles.constBegin(); it != piles.constEnd(); ++it) {
        AITestPileSpec spec;
        if (it.value().isArray()) {
            spec.cards = it.value().toArray();
            spec.count = spec.cards.size();
        } else {
            spec.count = it.value().toInt(1);
        }
        row.pileValues.insert(it.key(), spec);
    }

    table->setCellWidget(r, 7, row.hand);
    table->setCellWidget(r, 8, row.equips);
    table->setCellWidget(r, 9, row.judge);
    table->setCellWidget(r, 10, chain_cell);
    table->setCellWidget(r, 11, row.marks);
    table->setCellWidget(r, 12, row.extra);

    rows.append(row);

    connect(row.hand, &QPushButton::clicked, this, [this, r]() { editHand(r); });
    connect(row.equips, &QPushButton::clicked, this, [this, r]() { editCardSlot(r, 0); });
    connect(row.judge, &QPushButton::clicked, this, [this, r]() { editCardSlot(r, 1); });
    connect(row.marks, &QPushButton::clicked, this, [this, r]() { editMarks(r); });
    connect(row.extra, &QPushButton::clicked, this, [this, r]() { editExtras(r); });
    connect(row.role, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshSummary(); });
    connect(row.general, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this, r](int index) { onGeneralChanged(r, index); });
    row.general->view()->viewport()->installEventFilter(this);
    connect(row.general2, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this, r](int) {
                if (!loading && r >= 0 && r < rows.size())
                    pickGeneral(r, rows.at(r).general2);
            });
    row.general2->view()->viewport()->installEventFilter(this);

    refreshSeatButton(r);
    // A row added while the dialog is already open has to follow the current mode as well
    updateGeneralColumns();
}

QStringList AITestDialog::stringListOf(const QJsonValue &value)
{
    QStringList result;
    foreach (const QJsonValue &item, value.toArray())
        result << item.toString();
    return result;
}

// Right-click the general combo box: delete remembered generals; the first two entries (random / chosen...) cannot be deleted
bool AITestDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::ContextMenu) {
        for (int i = 0; i < rows.size(); ++i) {
            // Both general columns share the same list behaviour
            QComboBox *combo = rows.at(i).general;
            if (combo->view()->viewport() != watched) {
                combo = rows.at(i).general2;
                if (combo == nullptr || combo->view()->viewport() != watched)
                    continue;
            }

            QContextMenuEvent *context = static_cast<QContextMenuEvent *>(event);
            const QModelIndex index = combo->view()->indexAt(context->pos());
            if (!index.isValid() || index.row() < 2)
                return false;

            const QString name = index.data(Qt::UserRole).toString();
            if (name.isEmpty() || name == QLatin1String("__pick__"))
                return false;

            const QString shown = index.data(Qt::DisplayRole).toString();
            QMessageBox question(QMessageBox::Question, tr("Delete general"),
                                 tr("Delete \"%1\" from the candidate list?").arg(shown), QMessageBox::NoButton, this);
            QPushButton *delete_button = question.addButton(tr("Delete"), QMessageBox::DestructiveRole);
            question.addButton(tr("Cancel"), QMessageBox::RejectRole);
            question.exec();
            if (question.clickedButton() != delete_button) {
                return true;
            }

            const bool was_current = (combo->currentIndex() == index.row());
            {
                QSignalBlocker blocker(combo);
                combo->removeItem(index.row());
            }
            if (was_current) {
                combo->setCurrentIndex(0);
                updateXColumn();
                refreshSummary();
            }
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void AITestDialog::refreshSeatButton(int index)
{
    if (index < 0 || index >= rows.size())
        return;

    const SeatRow &row = rows.at(index);
    const int hand_count = (row.handCount < 0) ? 4 : row.handCount;
    row.hand->setText(tr("%1 cards").arg(hand_count));
    row.equips->setText(row.equipSpec.isEmpty() ? tr("None") : tr("%1 items").arg(row.equipSpec.size()));
    row.judge->setText(row.judgeSpec.isEmpty() ? tr("None") : tr("%1 cards").arg(row.judgeSpec.size()));
    const int mark_total = row.markValues.size() + row.pileValues.size();
    row.marks->setText(mark_total == 0 ? tr("None") : tr("%1 entries").arg(mark_total));
    row.marks->setToolTip(tr("%1 marks, %2 mark card types").arg(row.markValues.size()).arg(row.pileValues.size()));
}

void AITestDialog::updateXColumn()
{
    bool any = false;
    for (int i = 0; i < rows.size(); ++i) {
        SeatRow &row = rows[i];
        const bool need = generalNeedsX(row.general->currentData().toString())
                          || generalNeedsX(row.general2->currentData().toString());
        row.extra->setEnabled(need);
        // Seats that do not need X: leave it empty and unclickable, so no placeholder text appears
        row.extra->setText(need ? (row.extraGenerals.isEmpty() ? tr("None") : tr("%1 cards").arg(row.extraGenerals.size()))
                                : QString());
        if (need)
            any = true;
    }
    table->setColumnHidden(12, !any);
}

void AITestDialog::updateGeneralColumns()
{
    if (table == nullptr)
        return;

    // The second column exists only with double generals, and hegemony keeps its native flow
    const bool split = double_general && !isHegemony();
    table->setColumnHidden(4, !split);
    table->setHorizontalHeaderItem(3, new QTableWidgetItem(split ? tr("General 1") : tr("General")));
    if (split)
        table->setHorizontalHeaderItem(4, new QTableWidgetItem(tr("General 2")));
    // One merged column or two halves of the same width: the table keeps its size either way
    table->setColumnWidth(3, split ? general_column_total / 2 : general_column_total);
    table->setColumnWidth(4, general_column_total / 2);

    for (int i = 0; i < rows.size(); ++i) {
        SeatRow &row = rows[i];
        row.general->setEnabled(!isHegemony());
        row.general2->setEnabled(split);
    }
}

QString AITestDialog::modeType() const
{
    return mode_combo->currentData().toString();
}

bool AITestDialog::isHegemony() const
{
    return modeType() == QLatin1String("hegemony");
}

QString AITestDialog::modeKey() const
{
    const QString type = modeType();
    const int count = rows.size();

    if (type == QLatin1String("1v2"))
        return QStringLiteral("03_1v2");
    if (type == QLatin1String("2v2"))
        return QStringLiteral("04_2v2");
    if (type == QLatin1String("hegemony"))
        return QStringLiteral("hegemony_%1").arg(count, 2, 10, QLatin1Char('0'));

    // The renegade count maps onto the engine's own modes: 06pd / 08pd / 08pz / 10p / 10pd / 10pz
    const int renegade = renegadeCount();
    if (count == 6 && renegade == 2)
        return QStringLiteral("06pd");
    if (count == 8 && renegade == 2)
        return QStringLiteral("08pd");
    if (count == 8 && renegade == 0)
        return QStringLiteral("08pz");
    if (count == 10 && renegade == 1)
        return QStringLiteral("10p");
    if (count == 10 && renegade == 0)
        return QStringLiteral("10pz");
    if (count == 10)
        return QStringLiteral("10pd");
    return QStringLiteral("%1p").arg(count, 2, 10, QLatin1Char('0'));
}

void AITestDialog::refreshModeUi()
{
    const QString type = modeType();
    role_box->setVisible(type == QLatin1String("normal"));
    hegemony_box->setVisible(type == QLatin1String("hegemony"));

    const bool fixed = (type == QLatin1String("1v2") || type == QLatin1String("2v2"));
    count_combo->setEnabled(!fixed);
    if (fixed) {
        const int count = (type == QLatin1String("1v2")) ? 3 : 4;
        if (rows.size() != count) {
            QSignalBlocker blocker(count_combo);
            count_combo->setCurrentIndex(count_combo->findData(count));
            setSeatCount(count_combo->currentIndex());
        }
    }

    // Hegemony: dual generals and same-faction are handled by the native general choosing; only "random" is offered here
    const bool hegemony = (type == QLatin1String("hegemony"));
    for (int i = 0; i < rows.size(); ++i) {
        QComboBox *general = rows.at(i).general;
        if (hegemony && general->currentIndex() != 0) {
            QSignalBlocker blocker(general);
            general->setCurrentIndex(0);
        }
    }
    updateGeneralColumns();

    refreshRenegadeCombo(true);
    refreshRoleCombos();
    updateXColumn();
    refreshSummary();
}

// Roles the current mode deals out, in a fixed order; hegemony takes its factions from the general flow instead
QStringList AITestDialog::roleChoices() const
{
    if (isHegemony())
        return QStringList();

    const QStringList pool = Sanguosha->getRoleList(modeKey());
    static const char *order[] = {"lord", "loyalist", "rebel", "renegade"};
    QStringList roles;
    for (size_t k = 0; k < sizeof(order) / sizeof(order[0]); ++k) {
        const QString role = QLatin1String(order[k]);
        if (pool.contains(role))
            roles << role;
    }
    return roles;
}

void AITestDialog::fillRoleCombo(QComboBox *combo, const QString &current, bool keep_unknown)
{
    QSignalBlocker blocker(combo);
    combo->clear();
    combo->addItem(tr("Auto"), QString());
    foreach (const QString &role, roleChoices())
        combo->addItem(Sanguosha->translate(role), role);
    int index = combo->findData(current);
    // A loaded scene may name a role this mode does not deal; keep it in the list so Apply can report it
    if (index < 0 && keep_unknown && !current.isEmpty()) {
        combo->addItem(Sanguosha->translate(current), current);
        index = combo->count() - 1;
    }
    combo->setCurrentIndex(index < 0 ? 0 : index);
}

void AITestDialog::refreshRoleCombos()
{
    for (int i = 0; i < rows.size(); ++i) {
        QComboBox *combo = rows.at(i).role;
        fillRoleCombo(combo, combo->currentData().toString(), false);
        combo->setEnabled(!isHegemony());
    }
    // Hegemony has no seat roles at all, so the column goes away there
    table->setColumnHidden(2, isHegemony());
}

// Renegade count in role mode: 6 players can have two, 8 / 10 can also have none, any other count only one.
// reset = true takes the default for that count (two at 10 players); otherwise the current choice is kept
void AITestDialog::refreshRenegadeCombo(bool reset)
{
    const int count = rows.size();
    int wanted = (!reset && renegade_combo->count() > 0) ? renegade_combo->currentData().toInt() : -1;

    QSignalBlocker blocker(renegade_combo);
    renegade_combo->clear();
    renegade_combo->addItem(tr("One renegade"), 1);
    if (count == 6 || count == 8 || count == 10)
        renegade_combo->addItem(tr("Two renegades"), 2);
    if (count == 8 || count == 10)
        renegade_combo->addItem(tr("No renegade"), 0);

    if (wanted < 0)
        wanted = (count == 10) ? 2 : 1;
    int index = renegade_combo->findData(wanted);
    if (index < 0)
        index = 0;
    renegade_combo->setCurrentIndex(index);
    renegade_combo->setEnabled(modeType() == QLatin1String("normal") && renegade_combo->count() > 1);
}

int AITestDialog::renegadeCount() const
{
    if (modeType() != QLatin1String("normal") || renegade_combo->count() == 0)
        return 1;
    const int value = renegade_combo->currentData().toInt();
    return (value >= 0 && value <= 2) ? value : 1;
}

void AITestDialog::refreshSummary()
{
    QStringList brief;
    for (int i = 0; i < rows.size(); ++i) {
        const SeatRow &row = rows.at(i);
        const QString who = (row.controller->currentData().toString() == QLatin1String("human")) ? tr("Player")
                                                                                                 : tr("Bot");
        const QString general = row.general->currentData().toString();
        QString text = tr("Seat %1 %2").arg(i + 1).arg(who);
        const QString role = row.role->currentData().toString();
        if (!role.isEmpty())
            text += QStringLiteral(" [%1]").arg(Sanguosha->translate(role));
        if (!general.isEmpty() && general != QLatin1String("__pick__"))
            text += tr(" / %1").arg(Sanguosha->translate(general));
        const QString general2 = row.general2->currentData().toString();
        if (double_general && !general2.isEmpty() && general2 != QLatin1String("__pick__"))
            text += tr(" / %1").arg(Sanguosha->translate(general2));
        brief << text;
    }

    QString mode_name;
    if (isHegemony())
        mode_name = tr("Hegemony %1 players").arg(rows.size());
    else if (modeType() == QLatin1String("1v2"))
        mode_name = tr("Landlord");
    else if (modeType() == QLatin1String("2v2"))
        mode_name = tr("Happy Pair");
    else {
        mode_name = tr("Role mode %1 players").arg(rows.size());
        const int renegade = renegadeCount();
        if (renegade == 2)
            mode_name += tr(" (two renegades)");
        else if (renegade == 0)
            mode_name += tr(" (no renegade)");
    }

    summary_label->setText(tr("Current scene: %1, %2, seed %3\n%4")
                               .arg(mode_name)
                               .arg(lock_check->isChecked() ? tr("Seats locked") : tr("Seats random"))
                               .arg(seed_lock->isChecked() ? QString::number(seed_spin->value()) : tr("Random"))
                               .arg(brief.join(" ")));
}

// The seat table is fixed at 10 rows and the window height is computed once: changing the count or the mode no longer resizes it
void AITestDialog::fixWindowSize()
{
    if (main_layout == nullptr)
        return;

    const int row_height = table->verticalHeader()->defaultSectionSize();
    const int wanted = table->horizontalHeader()->sizeHint().height() + 2 * table->frameWidth() + 2
                       + 10 * row_height;
    if (table->height() != wanted)
        table->setFixedHeight(wanted);

    resize(qMax(1160, main_layout->sizeHint().width()), main_layout->sizeHint().height());
}

void AITestDialog::onModeChanged(int index)
{
    Q_UNUSED(index);
    if (loading)
        return;
    refreshModeUi();
}

void AITestDialog::setSeatCount(int combo_index)
{
    if (loading)
        return;

    const int count = count_combo->itemData(combo_index).toInt();
    if (count <= 0 || count == rows.size())
        return;

    while (rows.size() > count) {
        table->removeRow(table->rowCount() - 1);
        rows.removeLast();
    }
    while (rows.size() < count)
        appendSeatRow(QJsonObject());

    renumberSeats();
    refreshRenegadeCombo(false);
    refreshModeUi();
}

void AITestDialog::addSeat()
{
    if (rows.size() >= 10)
        return;

    const int count = rows.size() + 1;
    QSignalBlocker blocker(count_combo);
    count_combo->setCurrentIndex(count_combo->findData(count));
    setSeatCount(count_combo->currentIndex());
}

void AITestDialog::removeSeat()
{
    if (rows.size() <= 2)
        return;

    int target = rows.size() - 1;
    const int current_row = table->currentRow();
    if (current_row >= 0 && current_row < rows.size())
        target = current_row;

    table->removeRow(target);
    rows.removeAt(target);

    const int count = rows.size();
    QSignalBlocker blocker(count_combo);
    count_combo->setCurrentIndex(count_combo->findData(count));

    renumberSeats();
    refreshRenegadeCombo(false);
    refreshModeUi();
}

// Swap the selected seat with its neighbour: controller, general, HP, hand, equip, judge, chained, marks and X all move along
void AITestDialog::moveSeat(int delta)
{
    const int row = table->currentRow();
    const int target = row + delta;
    if (row < 0 || target < 0 || target >= rows.size())
        return;

    QList<QJsonObject> snapshot;
    for (int i = 0; i < rows.size(); ++i)
        snapshot << collectSeat(i);
    std::swap(snapshot[row], snapshot[target]);

    loading = true;
    clearSeats();
    foreach (const QJsonObject &seat, snapshot)
        appendSeatRow(seat);
    loading = false;

    renumberSeats();
    table->setCurrentCell(target, 0);
    refreshModeUi();
}

void AITestDialog::moveSeatUp()
{
    moveSeat(-1);
}

void AITestDialog::moveSeatDown()
{
    moveSeat(1);
}

void AITestDialog::onGeneralChanged(int row, int combo_index)
{
    Q_UNUSED(combo_index);

    if (loading || row < 0 || row >= rows.size())
        return;

    pickGeneral(row, rows.at(row).general);
}

// "Chosen..." opens the free picker for either general column
void AITestDialog::pickGeneral(int row, QComboBox *box)
{
    if (box == nullptr || row < 0 || row >= rows.size())
        return;

    if (box->currentData().toString() == QLatin1String("__pick__")) {
        QString chosen;
        FreeChooseDialog dialog(this);
        connect(&dialog, &FreeChooseDialog::general_chosen, this, [&chosen](const QString &name) { chosen = name; });

        if (dialog.exec() == QDialog::Accepted && !chosen.isEmpty()) {
            QSignalBlocker blocker(box);
            int found = box->findData(chosen);
            if (found < 0) {
                box->addItem(Sanguosha->translate(chosen), chosen);
                found = box->count() - 1;
            }
            box->setCurrentIndex(found);
        } else {
            QSignalBlocker blocker(box);
            box->setCurrentIndex(0);
        }
    }

    updateXColumn();
    refreshSummary();
}

// One card (name + suit + rank) may be placed only once in a whole scene:
// collect the cards already used "outside this seat and area" and hide them in the card picker
QSet<QString> AITestDialog::usedCardKeys(int exceptSeat, int exceptRegion) const
{
    QSet<QString> used;
    const auto add_specs = [&used](const QJsonArray &specs) {
        foreach (const QJsonValue &value, specs) {
            const QJsonObject o = value.toObject();
            const QString name = o.value(QStringLiteral("name")).toString();
            if (name.isEmpty())
                continue;
            used.insert(cardKey(name, o.value(QStringLiteral("suit")).toString(),
                                o.value(QStringLiteral("number")).toInt(0)));
        }
    };

    for (int i = 0; i < rows.size(); ++i) {
        const SeatRow &seat = rows.at(i);
        if (!(i == exceptSeat && exceptRegion == 0))
            add_specs(seat.handSpec);
        if (!(i == exceptSeat && exceptRegion == 1))
            add_specs(seat.equipSpec);
        if (!(i == exceptSeat && exceptRegion == 2))
            add_specs(seat.judgeSpec);
        if (!(i == exceptSeat && exceptRegion == 3)) {
            for (QMap<QString, AITestPileSpec>::const_iterator it = seat.pileValues.constBegin();
                 it != seat.pileValues.constEnd(); ++it)
                add_specs(it.value().cards);
        }
    }
    // Draw pile top cards are used by every seat area as well, except in the draw pile top editor itself (region 4)
    if (exceptRegion != 4)
        add_specs(deckTopSpec);
    return used;
}

void AITestDialog::editHand(int index)
{
    if (index < 0 || index >= rows.size())
        return;

    SeatRow &row = rows[index];
    AITestHandDialog dialog(row.handCount, row.handSpec, isHegemony(), banned_card_packages,
                            usedCardKeys(index, 0), this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    row.handCount = dialog.count();
    row.handSpec = dialog.spec();
    refreshSeatButton(index);
}

void AITestDialog::editCardSlot(int index, int slot)
{
    if (index < 0 || index >= rows.size())
        return;

    SeatRow &row = rows[index];
    const QList<DeckEntry> pool = deckPool(isHegemony(), banned_card_packages);
    const bool equip = (slot == 0);

    AITestCardListDialog dialog(equip ? AITestCardListDialog::Equips : AITestCardListDialog::Judge,
                                equip ? tr("Seat %1 - equip area").arg(index + 1)
                                      : tr("Seat %1 - judge area").arg(index + 1),
                                pool, equip ? row.equipSpec : row.judgeSpec,
                                usedCardKeys(index, equip ? 1 : 2), this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    if (equip)
        row.equipSpec = dialog.spec();
    else
        row.judgeSpec = dialog.spec();
    refreshSeatButton(index);
}

void AITestDialog::editMarks(int index)
{
    if (index < 0 || index >= rows.size())
        return;

    SeatRow &row = rows[index];
    AITestMarkDialog dialog(row.markValues, row.pileValues, usedCardKeys(index, 3), isHegemony(),
                            banned_card_packages, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    row.markValues = dialog.marks();
    row.pileValues = dialog.piles();
    refreshSeatButton(index);
}

void AITestDialog::editExtras(int index)
{
    if (index < 0 || index >= rows.size())
        return;

    SeatRow &row = rows[index];
    QStringList generals = Sanguosha->getGenerals();
    generals.sort();

    AITestPickDialog dialog(tr("Seat %1 - X (extra general cards)").arg(index + 1), generals, row.extraGenerals, this, 3);
    if (dialog.exec() != QDialog::Accepted)
        return;

    row.extraGenerals = dialog.selection();
    updateXColumn();
}

void AITestDialog::editDeckTop()
{
    AITestDeckTopDialog dialog(deckTopSpec, isHegemony(), banned_card_packages, usedCardKeys(-1, 4), this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    deckTopSpec = dialog.spec();
    refreshDeckTopButton();
}

void AITestDialog::refreshDeckTopButton()
{
    if (deck_top_button == nullptr)
        return;
    // A raw entry may still carry a count (preset files are loaded as written): the label counts cards, not entries
    int cards = 0;
    foreach (const QJsonValue &value, deckTopSpec) {
        if (value.isObject()) {
            const int count = value.toObject().value(QStringLiteral("count")).toInt(1);
            cards += count > 0 ? count : 1;
        } else {
            cards += 1;
        }
    }
    deck_top_button->setText(cards == 0 ? tr("Deck top") : tr("Deck top (%1)").arg(cards));
}

QJsonObject AITestDialog::collectSeat(int index) const
{
    const SeatRow &row = rows.at(index);
    QJsonObject seat;

    // The controller is always written: with locked seats it decides who sits where, without it it says how many humans this round has
    seat.insert(QStringLiteral("controller"), row.controller->currentData().toString());

    const QString role = row.role->currentData().toString();
    if (!role.isEmpty())
        seat.insert(QStringLiteral("role"), role);

    const QString general = row.general->currentData().toString();
    if (!general.isEmpty() && general != QLatin1String("__pick__"))
        seat.insert(QStringLiteral("general"), general);

    // Kept even when the column is hidden, so turning double generals off and on again does
    // not lose the second slot; the engine ignores it while the mode is off. The same name in
    // both slots is not a pair, so it is dropped instead of being written out as an invalid scene
    const QString general2 = row.general2->currentData().toString();
    if (!general2.isEmpty() && general2 != QLatin1String("__pick__") && general2 != general)
        seat.insert(QStringLiteral("general2"), general2);

    if (row.hp->value() >= 0)
        seat.insert(QStringLiteral("hp"), row.hp->value());
    if (row.maxHp->value() >= 0)
        seat.insert(QStringLiteral("maxHp"), row.maxHp->value());
    if (row.minHp->value() >= 0)
        seat.insert(QStringLiteral("minHp"), row.minHp->value());

    QJsonObject draw;
    if (!row.draw->isChecked())
        draw.insert(QStringLiteral("enabled"), false);
    if (row.resume->value() >= 0)
        draw.insert(QStringLiteral("resumeRound"), row.resume->value());
    if (!draw.isEmpty())
        seat.insert(QStringLiteral("draw"), draw);

    if (row.handCount >= 0) {
        QJsonObject hand;
        hand.insert(QStringLiteral("count"), row.handCount);
        hand.insert(QStringLiteral("cards"), row.handSpec);
        seat.insert(QStringLiteral("hand"), hand);
    }

    if (!row.equipSpec.isEmpty())
        seat.insert(QStringLiteral("equips"), row.equipSpec);
    if (!row.judgeSpec.isEmpty())
        seat.insert(QStringLiteral("judge"), row.judgeSpec);
    if (row.chained->isChecked())
        seat.insert(QStringLiteral("chained"), true);
    if (generalNeedsX(general) && !row.extraGenerals.isEmpty())
        seat.insert(QStringLiteral("x"), QJsonArray::fromStringList(row.extraGenerals));

    if (!row.markValues.isEmpty()) {
        QJsonObject marks;
        for (QMap<QString, int>::const_iterator it = row.markValues.constBegin(); it != row.markValues.constEnd(); ++it)
            marks.insert(it.key(), it.value());
        seat.insert(QStringLiteral("marks"), marks);
    }

    if (!row.pileValues.isEmpty()) {
        QJsonObject piles;
        for (QMap<QString, AITestPileSpec>::const_iterator it = row.pileValues.constBegin();
             it != row.pileValues.constEnd(); ++it) {
            if (it.value().cards.isEmpty())
                piles.insert(it.key(), it.value().count);
            else
                piles.insert(it.key(), it.value().cards);
        }
        seat.insert(QStringLiteral("piles"), piles);
    }

    return seat;
}

QJsonObject AITestDialog::collectScene() const
{
    QJsonObject root;
    root.insert(QStringLiteral("mode"), modeKey());
    root.insert(QStringLiteral("lockSeats"), lock_check->isChecked());
    root.insert(QStringLiteral("seed"), seed_lock->isChecked() ? seed_spin->value() : 0);

    if (modeType() == QLatin1String("normal")) {
        QJsonObject role;
        role.insert(QStringLiteral("ruleMode"), Config.RoleRuleMode);
        role.insert(QStringLiteral("renegadeWin"), Config.RoleRuleRenegadeWin);
        role.insert(QStringLiteral("loyalistDraw"), Config.RoleRuleLoyalistDraw);
        role.insert(QStringLiteral("loyalistRecover"), Config.RoleRuleLoyalistRecover);
        role.insert(QStringLiteral("renegadeKill"), Config.RoleRuleRenegadeKill);
        role.insert(QStringLiteral("lordEnhance"), Config.RoleRuleLordEnhance);
        role.insert(QStringLiteral("rearInitialDraw"), Config.RoleRuleRearInitialDraw);
        role.insert(QStringLiteral("loyalistDrawNum"), Config.RoleRuleLoyalistDrawNum);
        role.insert(QStringLiteral("loyalistRecoverNum"), Config.RoleRuleLoyalistRecoverNum);
        role.insert(QStringLiteral("renegadeKillHp"), Config.RoleRuleRenegadeKillLoseHp);
        role.insert(QStringLiteral("initialDrawLast1"), Config.RoleInitialDrawLast1);
        role.insert(QStringLiteral("initialDrawLast2"), Config.RoleInitialDrawLast2);
        role.insert(QStringLiteral("initialDrawLast3"), Config.RoleInitialDrawLast3);
        role.insert(QStringLiteral("initialDrawLast4"), Config.RoleInitialDrawLast4);
        role.insert(QStringLiteral("renegadeWinLoyalist"), renegade_loyalist->value());
        role.insert(QStringLiteral("renegadeWinRebel"), renegade_rebel->value());
        root.insert(QStringLiteral("roleOptions"), role);
    } else if (isHegemony()) {
        QJsonObject hegemony;
        hegemony.insert(QStringLiteral("firstShow"), hegemony_first->currentData().toString());
        hegemony.insert(QStringLiteral("companion"), hegemony_companion->currentData().toString());
        hegemony.insert(QStringLiteral("halfHpDraw"), hegemony_half->currentData().toString());
        hegemony.insert(QStringLiteral("careeristKill"), hegemony_careerist->currentData().toString());
        root.insert(QStringLiteral("hegemonyOptions"), hegemony);
    }

    if (!deckTopSpec.isEmpty())
        root.insert(QStringLiteral("drawPileTop"), deckTopSpec);

    QJsonArray seats;
    for (int i = 0; i < rows.size(); ++i)
        seats.append(collectSeat(i));
    root.insert(QStringLiteral("seats"), seats);

    return root;
}

bool AITestDialog::writeScene(const QString &path)
{
    const QString dir_path = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(dir_path)) {
        QMessageBox::warning(this, tr("Cannot save"), tr("Cannot create directory: %1").arg(dir_path));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Cannot save"), tr("Cannot write: %1").arg(path));
        return false;
    }
    file.write(QJsonDocument(collectScene()).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void AITestDialog::saveAs()
{
    saveSceneAs();
}

bool AITestDialog::saveSceneAs()
{
    QString path = QFileDialog::getSaveFileName(this, tr("Save scene"),
                                                sceneDir() + QStringLiteral("/scene-custom.json"),
                                                QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return false;
    if (!path.endsWith(QLatin1String(".json"), Qt::CaseInsensitive))
        path += QStringLiteral(".json");

    if (!writeScene(path))
        return false;

    reloadPresets();
    const int index = preset_combo->findData(path);
    if (index >= 0)
        preset_combo->setCurrentIndex(index);

    QString error;
    if (!AITest::instance()->load(path, &error)) {
        QMessageBox::warning(this, tr("Config unavailable"), error);
        return false;
    }
    preset_info->setText(tr("Saved and loaded: %1").arg(QFileInfo(path).fileName()));
    baseline_scene = collectScene();
    return true;
}

void AITestDialog::importScene()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Import scene"), sceneDir(),
                                                      QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;

    const QFileInfo info(path);
    QString target = path;
    if (info.absolutePath() != sceneDir()) {
        target = sceneDir() + QStringLiteral("/") + info.fileName();
        if (QFileInfo(target).exists())
            QFile::remove(target);
        if (!QFile::copy(path, target)) {
            QMessageBox::warning(this, tr("Import failed"), tr("Cannot copy to: %1").arg(target));
            return;
        }
    }

    reloadPresets();
    const int index = preset_combo->findData(target);
    if (index >= 0)
        preset_combo->setCurrentIndex(index);
    preset_info->setText(tr("Imported: %1").arg(QFileInfo(target).fileName()));
}

void AITestDialog::updatePresetButtons()
{
    const QString data = preset_combo->currentData().toString();
    // "New scene" holds no data, the built-in entries start with "preset:"; neither is a file on disk
    delete_preset_button->setEnabled(!data.isEmpty() && !data.startsWith(QLatin1String("preset:")));
}

void AITestDialog::deletePreset()
{
    const QString data = preset_combo->currentData().toString();
    if (data.isEmpty() || data.startsWith(QLatin1String("preset:")))
        return;

    const QString file = QFileInfo(data).fileName();
    QMessageBox question(QMessageBox::Question, tr("Delete preset"),
                         tr("Delete \"%1\"? This cannot be undone.").arg(file), QMessageBox::NoButton, this);
    QPushButton *confirm = question.addButton(tr("Delete"), QMessageBox::DestructiveRole);
    question.addButton(tr("Cancel"), QMessageBox::RejectRole);
    question.exec();
    if (question.clickedButton() != confirm)
        return;

    if (!QFile::remove(data)) {
        QMessageBox::warning(this, tr("Cannot delete"), tr("Cannot delete: %1").arg(file));
        return;
    }

    // Reloading the list also rebuilds the scene, same as "Refresh"; the hint then says what was removed
    reloadPresets();
    preset_info->setText(tr("Deleted: %1").arg(file));
}

void AITestDialog::apply()
{
    if (rows.isEmpty()) {
        QMessageBox::warning(this, tr("Cannot apply"), tr("At least one seat must remain."));
        return;
    }

    if (collectScene() != baseline_scene) {
        QMessageBox question(QMessageBox::Question, tr("Unsaved changes"),
                             tr("The scene has been changed. Save it as a preset?"),
                             QMessageBox::NoButton, this);
        QPushButton *save_button = question.addButton(tr("Save as..."), QMessageBox::AcceptRole);
        QPushButton *skip_button = question.addButton(tr("Apply without saving"), QMessageBox::DestructiveRole);
        question.addButton(tr("Cancel"), QMessageBox::RejectRole);
        question.exec();
        if (question.clickedButton() == save_button) {
            if (!saveSceneAs())
                return;
        } else if (question.clickedButton() != skip_button) {
            return;
        }
    }

    const QString path = customScenePath();
    if (!writeScene(path))
        return;

    QString error;
    if (!AITest::instance()->load(path, &error)) {
        QMessageBox::warning(this, tr("Config unavailable"), error);
        return;
    }

    accept();
}

void AITestDialog::reloadPresets()
{
    QSignalBlocker blocker(preset_combo);
    preset_combo->clear();
    preset_combo->addItem(tr("New scene (all random)"), QString());
    // built-in presets: they differ only in player count, everything else is random
    preset_combo->addItem(tr("Role mode, 5 players (all random)"), QStringLiteral("preset:normal:5"));
    preset_combo->addItem(tr("Role mode, 6 players (all random)"), QStringLiteral("preset:normal:6"));
    preset_combo->addItem(tr("Role mode, 8 players (all random)"), QStringLiteral("preset:normal:8"));

    // scenes saved or imported by the user
    QDir dir(sceneDir());
    const QStringList files = dir.entryList(QStringList() << QStringLiteral("*.json"), QDir::Files, QDir::Name);
    foreach (const QString &file, files) {
        const QString path = dir.absoluteFilePath(file);
        QFile scene_file(path);
        int seats = 0;
        if (scene_file.open(QIODevice::ReadOnly)) {
            const QJsonDocument doc = QJsonDocument::fromJson(scene_file.readAll());
            seats = doc.object().value(QStringLiteral("seats")).toArray().size();
            scene_file.close();
        }
        preset_combo->addItem(tr("%1 (%2 seats)").arg(file).arg(seats), path);
    }

    preset_combo->setCurrentIndex(0);
    blocker.unblock();
    updatePresetButtons();

    // Back to a fresh "all random" scene by default; old presets are picked from the combo box by the user
    newScene();
}

void AITestDialog::loadPreset(int index)
{
    if (index < 0 || index >= preset_combo->count())
        return;

    const QString data = preset_combo->itemData(index).toString();
    if (data.isEmpty()) {
        newScene();
        return;
    }
    if (data.startsWith(QLatin1String("preset:"))) {
        const QStringList parts = data.split(QLatin1Char(':'));
        const QString type = parts.value(1, QStringLiteral("normal"));
        const int count = parts.value(2).toInt();
        newScene(count, type);
        preset_info->setText(preset_combo->itemText(index));
        return;
    }

    QFile file(data);
    if (!file.open(QIODevice::ReadOnly)) {
        preset_info->setText(tr("Cannot read: %1").arg(data));
        return;
    }

    QJsonParseError parse_error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse_error);
    file.close();

    if (parse_error.error != QJsonParseError::NoError || !doc.isObject()) {
        preset_info->setText(tr("Parse failed: %1").arg(data));
        return;
    }

    const QJsonObject root = doc.object();
    const QJsonArray seat_array = root.value(QStringLiteral("seats")).toArray();

    loading = true;
    clearSeats();

    // mode
    const QString mode = root.value(QStringLiteral("mode")).toString();
    QString type = QStringLiteral("normal");
    if (mode.startsWith(QLatin1String("hegemony")))
        type = QStringLiteral("hegemony");
    else if (mode == QLatin1String("03_1v2"))
        type = QStringLiteral("1v2");
    else if (mode == QLatin1String("04_2v2"))
        type = QStringLiteral("2v2");
    {
        QSignalBlocker blocker(mode_combo);
        mode_combo->setCurrentIndex(mode_combo->findData(type));
    }

    const int seed = root.value(QStringLiteral("seed")).toInt(0);
    {
        QSignalBlocker blocker(seed_lock);
        seed_lock->setChecked(seed != 0);
    }
    seed_spin->setEnabled(seed != 0);
    if (seed != 0)
        seed_spin->setValue(seed);

    // player count combo: 2..10; an extra entry is added temporarily when an old config has another count
    {
        QSignalBlocker blocker(count_combo);
        int count_index = count_combo->findData(seat_array.size());
        if (count_index < 0) {
            count_combo->addItem(tr("%1 players").arg(seat_array.size()), seat_array.size());
            count_index = count_combo->count() - 1;
        }
        count_combo->setCurrentIndex(count_index);
    }

    bool any_controller = false;
    for (int i = 0; i < seat_array.size(); ++i) {
        if (seat_array.at(i).toObject().contains(QStringLiteral("controller")))
            any_controller = true;
    }
    const QJsonValue lock_value = root.value(QStringLiteral("lockSeats"));
    lock_check->setChecked(lock_value.isBool() ? lock_value.toBool() : any_controller);

    deckTopSpec = root.value(QStringLiteral("drawPileTop")).toArray();

    // role-mode / hegemony options
    const QJsonObject role_object = root.value(QStringLiteral("roleOptions")).toObject();
    renegade_loyalist->setValue(role_object.value(QStringLiteral("renegadeWinLoyalist")).toInt(0));
    renegade_rebel->setValue(role_object.value(QStringLiteral("renegadeWinRebel")).toInt(0));

    const QJsonObject hegemony_object = root.value(QStringLiteral("hegemonyOptions")).toObject();
    hegemony_first->setCurrentIndex(qMax(0, hegemony_first->findData(
        hegemony_object.value(QStringLiteral("firstShow")).toString(QStringLiteral("None")))));
    hegemony_companion->setCurrentIndex(qMax(0, hegemony_companion->findData(
        hegemony_object.value(QStringLiteral("companion")).toString(QStringLiteral("Instant")))));
    hegemony_half->setCurrentIndex(qMax(0, hegemony_half->findData(
        hegemony_object.value(QStringLiteral("halfHpDraw")).toString(QStringLiteral("Instant")))));
    hegemony_careerist->setCurrentIndex(qMax(0, hegemony_careerist->findData(
        hegemony_object.value(QStringLiteral("careeristKill")).toString(QStringLiteral("AsUsual")))));

    for (int i = 0; i < seat_array.size(); ++i)
        appendSeatRow(seat_array.at(i).toObject());

    loading = false;

    // Renegade count is derived from the mode name (06pd / 08pd two, 08pz / 10pz none, 10p one).
    // refreshModeUi resets it to the count default, so the loaded value is selected afterwards
    int renegade = 1;
    if (mode.endsWith(QLatin1String("pd")))
        renegade = 2;
    else if (mode.endsWith(QLatin1String("pz")))
        renegade = 0;
    refreshModeUi();
    {
        QSignalBlocker blocker(renegade_combo);
        const int found = renegade_combo->findData(renegade);
        if (found >= 0)
            renegade_combo->setCurrentIndex(found);
    }
    // The role choices depend on the renegade count, so they follow the loaded value
    refreshRoleCombos();
    refreshSummary();
    refreshDeckTopButton();
    preset_info->setText(tr("Loaded: %1").arg(QFileInfo(data).fileName()));

    baseline_scene = collectScene();
}
