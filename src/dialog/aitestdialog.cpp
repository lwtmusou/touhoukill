#ifdef _MSC_VER
// 文件带 UTF-8 BOM，MSVC 会按 UTF-8 读源码，但窄字符串默认转成本地代码页（GBK），
// 而 Qt5 的 tr() 按 UTF-8 解释 -> 界面中文全变方块。显式指定执行字符集即可。
#pragma execution_character_set("utf-8")
#endif

#include "aitestdialog.h"

#include "aitest.h"
#include "aitestmarklist.h"
#include "card.h"
#include "choosegeneraldialog.h"
#include "engine.h"
#include "general.h"
#include "settings.h"
#include "standard.h"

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

// ---------------------------------------------------------------- 共用数据

// 牌堆里实际存在的一张牌（用于「指定牌 + 花色点数」）
struct DeckEntry
{
    QString name;
    QString suit;
    int number = 0;
    Card::CardType type = Card::TypeBasic;
    bool delayed = false; // 延时锦囊
    int slot = -1;        // EquipCard::Location，非装备为 -1
    QString as;           // 判定区：非延时锦囊牌被视为的延时锦囊
    bool shown = false;   // 手牌：明置
    bool broken = false;  // 装备：横置
};

// 只列出「游戏包选择」里勾选的包；国战与非国战互斥（国战标准版牌只在国战可用）
static QList<DeckEntry> deckPool(bool hegemony)
{
    QList<DeckEntry> pool;
    const QStringList banned = Sanguosha->getBanPackages();
    for (int i = 0; i < Sanguosha->getCardCount(); ++i) {
        const Card *card = Sanguosha->getEngineCard(i);
        if (card == nullptr)
            continue;
        const QString package = card->getPackage();
        if (banned.contains(package))
            continue;
        const bool hegemony_card = (package == QLatin1String("hegemony_card"));
        if (hegemony_card != hegemony)
            continue;

        DeckEntry entry;
        entry.name = card->objectName();
        entry.suit = card->getSuitString();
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

// 同一张牌（牌名 + 花色 + 点数）在牌堆里的实际张数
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

// 老配置里的牌名大小写不定（"Slash"），统一回牌堆里的写法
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

// 同族牌排在一起：译名后缀相同的算一族（杀 / 火杀 / 雷杀、酒 / 果酒、闪 / 磁闪）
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

// 某一类牌按「同族相邻 + 花色 + 点数」排好，选牌界面直接用
static QList<DeckEntry> orderedEntries(const QList<DeckEntry> &pool, Card::CardType type)
{
    QMap<QString, QStringList> raw_names; // 译名 -> 原始牌名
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
        return QCoreApplication::translate("AITestDialog", "黑桃");
    if (suit == "heart")
        return QCoreApplication::translate("AITestDialog", "红桃");
    if (suit == "club")
        return QCoreApplication::translate("AITestDialog", "梅花");
    if (suit == "diamond")
        return QCoreApplication::translate("AITestDialog", "方块");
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

// 「牌名 花色点数」，选牌界面与列表里共用
static QString cardLabel(const DeckEntry &entry)
{
    if (entry.suit.isEmpty())
        return Sanguosha->translate(entry.name);
    return QStringLiteral("%1  %2%3")
        .arg(Sanguosha->translate(entry.name))
        .arg(suitName(entry.suit))
        .arg(pointName(entry.number));
}

// 一张具体牌的身份证：牌名 + 花色 + 点数（同一张牌在整份方案里只允许出现一次）
static QString cardKey(const QString &name, const QString &suit, int number)
{
    return name.toLower() + QLatin1Char('|') + suit + QLatin1Char('|') + QString::number(number);
}

static QString cardKey(const DeckEntry &entry)
{
    return cardKey(entry.name, entry.suit, entry.number);
}

// 工程没有加载 Qt 自带的中文翻译，QDialogButtonBox 默认会显示 OK / Cancel；
// 统一用这个函数生成「确定 / 取消」，界面全中文
static QDialogButtonBox *makeOkCancelBox(QWidget *parent)
{
    QDialogButtonBox *box = new QDialogButtonBox(parent);
    box->addButton(QCoreApplication::translate("AITestDialog", "确定"), QDialogButtonBox::AcceptRole);
    box->addButton(QCoreApplication::translate("AITestDialog", "取消"), QDialogButtonBox::RejectRole);
    return box;
}

// 表格单元格里居中放一个勾选框（直接 setCellWidget 会贴着左边）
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

// 取回 centeredCheck 包着的勾选框
static QCheckBox *checkInside(QWidget *host)
{
    return host == nullptr ? nullptr : host->findChild<QCheckBox *>();
}

// 需要「X（额外武将牌）」的武将：目前是带 anyun 的神封兽鵺
static bool generalNeedsX(const QString &name)
{
    if (name.isEmpty())
        return false;
    const General *general = Sanguosha->getGeneral(name);
    return general != nullptr && general->hasSkill(QStringLiteral("anyun"));
}

// 点「应用」时写到单独的子目录：不和用户自己的预设混在一起
static QString customScenePath()
{
    return AITestDialog::sceneDir() + QStringLiteral("/current/scene.json");
}

// ---------------------------------------------------------------- 多选对话框

// 左侧全量（可搜索）、右侧已选；牌名与武将名共用
class AITestPickDialog : public QDialog
{
public:
    AITestPickDialog(const QString &title, const QStringList &all, const QStringList &selected, QWidget *parent,
                     int max_pick = 0)
        : QDialog(parent), limit(max_pick)
    {
        setWindowTitle(title);
        resize(660, 480);

        filter_edit = new QLineEdit(this);
        filter_edit->setPlaceholderText(tr("输入关键字筛选…"));

        hint_label = new QLabel(this);
        if (limit > 0)
            hint_label->setText(tr("最多只能添加 %1 张，已选 %2 张").arg(limit).arg(0));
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

        QPushButton *add_button = new QPushButton(tr("添加 →"), this);
        QPushButton *remove_button = new QPushButton(tr("← 移除"), this);
        QPushButton *clear_button = new QPushButton(tr("清空"), this);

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
    // 超出上限时提示并返回 false
    bool addRight(const QString &name)
    {
        if (name.isEmpty() || right_names.contains(name))
            return true;
        if (limit > 0 && right_names.size() >= limit) {
            QMessageBox::information(this, tr("已达上限"),
                                     tr("最多只能添加 %1 张额外武将牌，请先移除已有的。").arg(limit));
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
        hint_label->setText(tr("最多只能添加 %1 张，已选 %2 张").arg(limit).arg(right_names.size()));
    }

    QLineEdit *filter_edit;
    QLabel *hint_label;
    QListWidget *left;
    QListWidget *right;
    QStringList right_names;
    int limit = 0;
};

// ---------------------------------------------------------------- 选牌界面

// 三类牌分页、同名牌相邻；左侧牌池、右侧已选。
// 手牌、装备、判定共用这一套，用 type_mask 决定显示哪几页。
class AITestCardPickDialog : public QDialog
{
public:
    AITestCardPickDialog(const QString &title, const QList<DeckEntry> &pool, int type_mask,
                         const QList<DeckEntry> &selected, const QSet<QString> &blocked, QWidget *parent)
        : QDialog(parent), blocked_keys(blocked)
    {
        setWindowTitle(title);
        resize(860, 560);

        filter_edit = new QLineEdit(this);
        filter_edit->setPlaceholderText(tr("输入关键字筛选…"));

        blocked_hint = new QLabel(tr("已在其它座位或其它区域用掉的牌不会出现在列表里。"), this);
        blocked_hint->setWordWrap(true);

        tabs = new QTabWidget(this);

        QList<QPair<Card::CardType, QString> > pages;
        if (type_mask & (1 << Card::TypeBasic))
            pages << qMakePair(Card::TypeBasic, tr("基本牌"));
        if (type_mask & (1 << Card::TypeTrick))
            pages << qMakePair(Card::TypeTrick, tr("锦囊牌"));
        if (type_mask & (1 << Card::TypeEquip))
            pages << qMakePair(Card::TypeEquip, tr("装备牌"));

        for (int p = 0; p < pages.size(); ++p) {
            QTableWidget *table = new QTableWidget(0, 3, this);
            table->setHorizontalHeaderLabels(QStringList() << tr("牌名") << tr("花色") << tr("点数"));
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
            }
            entries_of.insert(table, entries);
            tabs->addTab(table, pages.at(p).second);

            connect(table, &QTableWidget::itemDoubleClicked, this, [this, table](QTableWidgetItem *item) {
                addRow(table, item->row());
            });
        }

        chosen_view = new QListWidget(this);
        chosen_view->setSelectionMode(QAbstractItemView::ExtendedSelection);

        QPushButton *add_button = new QPushButton(tr("添加 →"), this);
        QPushButton *remove_button = new QPushButton(tr("← 移除"), this);
        QPushButton *clear_button = new QPushButton(tr("清空"), this);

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
                return; // 同一张牌不重复加入
        }
        chosen << entry;
        new QListWidgetItem(cardLabel(entry), chosen_view);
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

// ---------------------------------------------------------------- 初始手牌

// 张数 + 指定牌（具体到花色点数），不足的由随机牌补足
class AITestHandDialog : public QDialog
{
public:
    AITestHandDialog(int count, const QJsonArray &spec, bool hegemony, const QSet<QString> &blocked, QWidget *parent)
        : QDialog(parent), pool(deckPool(hegemony)), blocked_keys(blocked)
    {
        setWindowTitle(tr("初始手牌"));
        resize(760, 460);

        count_spin = new QSpinBox(this);
        count_spin->setRange(0, 20);
        count_spin->setValue(count < 0 ? 4 : count);

        hint_label = new QLabel(this);

        // 「全部明置」只是个批量开关：勾一下把表里所有行的勾选框同步过去，
        // 之后新加的行也按它初始化
        all_shown = new QCheckBox(tr("全部明置"), this);
        all_shown->setToolTip(tr("把表格里所有指定牌的「明置」一起勾上"));
        connect(all_shown, &QCheckBox::toggled, this, [this](bool on) {
            for (int i = 0; i < table->rowCount(); ++i) {
                QCheckBox *check = checkInside(table->cellWidget(i, 3));
                if (check != nullptr)
                    check->setChecked(on);
            }
        });

        table = new QTableWidget(0, 4, this);
        table->setHorizontalHeaderLabels(QStringList() << tr("牌名") << tr("花色点数") << tr("张数") << tr("明置"));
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

        QPushButton *add_button = new QPushButton(tr("添加牌..."), this);
        QPushButton *del_button = new QPushButton(tr("删除选中"), this);
        connect(add_button, &QPushButton::clicked, this, [this]() { addCards(); });
        connect(del_button, &QPushButton::clicked, this, [this]() { removeSelected(); });

        QDialogButtonBox *buttons = makeOkCancelBox(this);
        connect(buttons, &QDialogButtonBox::accepted, this, [this]() { accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, [this]() { reject(); });

        QHBoxLayout *top = new QHBoxLayout;
        QLabel *count_label = new QLabel(tr("初始手牌数"), this);
        count_label->setToolTip(tr("开局每人摸的牌数，也就是起手手牌总数（默认 4 张）"));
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

        QLabel *state_hint = new QLabel(tr("新增的手牌默认暗置（只有该座位自己看得到）；勾选「明置」后这些牌对所有人可见，手牌数不变。"), this);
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
            QMessageBox::warning(this, tr("张数不对"),
                                 tr("指定牌共 %1 张，超过手牌总数 %2 张。").arg(specified).arg(count_spin->value()));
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
        // 只写了牌名的老配置保持「任意花色」，上限按同名牌总张数算
        if (!entry.suit.isEmpty())
            enrich(entry);

        const int row = table->rowCount();
        table->insertRow(row);
        table->setItem(row, 0, new QTableWidgetItem(Sanguosha->translate(entry.name)));
        const QString where = entry.suit.isEmpty()
                                  ? tr("任意")
                                  : suitName(entry.suit) + pointName(entry.number);
        table->setItem(row, 1, new QTableWidgetItem(where));

        QSpinBox *amount_spin = new QSpinBox(table);
        // 上限 = 这张牌在牌堆里的实际张数，避免配出根本拿不到的牌
        amount_spin->setRange(1, qMax(1, copiesInPool(pool, entry.name, entry.suit, entry.number)));
        amount_spin->setValue(qBound(1, amount, amount_spin->maximum()));
        table->setCellWidget(row, 2, amount_spin);
        connect(amount_spin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, [this](int) {
            updateHint();
        });

        table->setCellWidget(row, 3, centeredCheck(entry.shown || all_shown->isChecked(),
                                                   tr("勾选后这张牌开局即明置：所有玩家可见，但仍计入手牌数")));

        entries << entry;
        updateHint();
    }

    // 补全类型/装备位等信息（老配置只有牌名，花色点数可能为空）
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
                return;
            }
        }
    }

    void addCards()
    {
        // 「任意花色」的老条目不在选牌界面里显示，也不会被它删掉
        QList<DeckEntry> current;
        foreach (const DeckEntry &entry, entries) {
            if (!entry.suit.isEmpty())
                current << entry;
        }

        AITestCardPickDialog dialog(tr("选择手牌"), pool,
                                    (1 << Card::TypeBasic) | (1 << Card::TypeTrick) | (1 << Card::TypeEquip),
                                    current, blocked_keys, this);
        if (dialog.exec() != QDialog::Accepted)
            return;

        const QList<DeckEntry> picked = dialog.selection();

        // 选牌界面里移除的，这里同步删掉；新选上的追加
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
            hint_label->setText(tr("指定牌 %1 张，已超过总数 %2 张").arg(specified).arg(count_spin->value()));
        else
            hint_label->setText(tr("指定牌 %1 张，其余 %2 张随机").arg(specified).arg(random_part));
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

// ---------------------------------------------------------------- 装备 / 判定

// 装备区与判定区：选具体牌；判定区里非延时锦囊要指定视为哪一种，且同名只能有一张
class AITestCardListDialog : public QDialog
{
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
        headers << tr("牌名") << tr("花色点数");
        headers << (kind == Judge ? tr("视为延时锦囊") : tr("横置"));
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
                                ? tr("每类装备位只能放一件；勾选「横置」的装备以横置状态进场，其余正常。")
                                : tr("判定区里同名的延时锦囊只能有一张；非延时牌要逐张指定被视为哪一种延时锦囊。"));

        QPushButton *add_button = new QPushButton(tr("添加牌..."), this);
        QPushButton *del_button = new QPushButton(tr("删除选中"), this);
        connect(add_button, &QPushButton::clicked, this, [this]() { addCards(); });
        connect(del_button, &QPushButton::clicked, this, [this]() { removeSelected(); });

        if (kind == Judge) {
            // 双击某一行可以改「视为哪种延时锦囊」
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
                // 同名延时锦囊只能有一张（改自己这一行不算重复）
                bool duplicated = false;
                for (int i = 0; i < entries.size() && !duplicated; ++i) {
                    if (i == row)
                        continue;
                    const QString used = entries.at(i).as.isEmpty() ? entries.at(i).name : entries.at(i).as;
                    duplicated = (used.compare(trick, Qt::CaseInsensitive) == 0);
                }
                if (duplicated) {
                    QMessageBox::information(this, tr("不能重复"),
                                             tr("判定区里已经有「%1」了，同名延时锦囊只能有一张。")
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
                    QMessageBox::warning(this, tr("还不能应用"),
                                         tr("「%1」不是延时锦囊，请删除后重新添加，并指定它被视为哪一种。")
                                             .arg(cardLabel(entry)));
                    return;
                }
                const QString trick = entry.as.isEmpty() ? entry.name : entry.as;
                if (used_tricks.contains(trick)) {
                    QMessageBox::warning(this, tr("不能重复"),
                                         tr("判定区里已经有「%1」了。").arg(Sanguosha->translate(trick)));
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

        // 只写了牌名的老配置：从牌堆里补一张还没用过的同名牌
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
                                  ? tr("任意")
                                  : suitName(entry.suit) + pointName(entry.number);
        table->setItem(row, 1, new QTableWidgetItem(where));
        if (kind == Judge) {
            table->setItem(row, 2, new QTableWidgetItem(entry.as.isEmpty() ? QString()
                                                                            : Sanguosha->translate(entry.as)));
        } else {
            table->setCellWidget(row, 2, centeredCheck(entry.broken,
                                                       tr("勾选后这件装备以横置状态进场")));
        }
        entries << entry;
    }

    // 整表重建：行号、entries、界面三者始终对得上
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

    // 询问「视为哪一种延时锦囊」。提示里带上这张牌的花色点数，
    // 加两张同名牌时才分得清问的是哪一张。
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
        dialog.setWindowTitle(tr("转化"));
        dialog.setLabelText(tr("「%1」被视为哪一种延时锦囊：").arg(cardLabel(entry)));
        dialog.setComboBoxItems(translated);
        dialog.setComboBoxEditable(false);
        dialog.setOkButtonText(tr("确定"));
        dialog.setCancelButtonText(tr("取消"));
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
        AITestCardPickDialog dialog(kind == Equips ? tr("选择装备牌") : tr("选择判定区牌"), pool, mask,
                                    entries, blocked_keys, this);
        if (dialog.exec() != QDialog::Accepted)
            return;

        const QList<DeckEntry> picked = dialog.selection();

        // 已经在列表里的牌原样保留（连同「视为」），只有这次新加的牌才询问、才查重。
        // 旧实现按 entry.delayed 判断，导致每张已存在的非延时牌都被重新问一遍，
        // 加一张牌能连弹好几个「转化」框。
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
                    QMessageBox::information(this, tr("装备位已占用"),
                                             tr("「%1」所在的装备位已经有牌了，请先删除。")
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
                    QMessageBox::information(this, tr("不能重复"),
                                             tr("判定区里已经有「%1」了，同名延时锦囊只能有一张。")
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

// ---------------------------------------------------------------- 标记编辑

class AITestMarkDialog : public QDialog
{
public:
    AITestMarkDialog(const QMap<QString, int> &marks, const QMap<QString, AITestPileSpec> &piles,
                     const QSet<QString> &blocked, bool hegemony, QWidget *parent)
        : QDialog(parent), pool(deckPool(hegemony)), blocked_keys(blocked)
    {
        setWindowTitle(tr("标记与标记牌"));
        resize(580, 540);

        // ---- 标记（数值）：名字只能从现有技能真正用过的清单里挑
        QGroupBox *mark_box = new QGroupBox(tr("标记（数值）"), this);
        mark_table = new QTableWidget(0, 2, mark_box);
        setupTable(mark_table, QStringList() << tr("标记") << tr("数值"), 88);

        QPushButton *add_mark_button = new QPushButton(tr("添加标记..."), mark_box);
        QPushButton *del_mark_button = new QPushButton(tr("删除选中"), mark_box);
        QHBoxLayout *mark_tools = new QHBoxLayout;
        mark_tools->addWidget(add_mark_button);
        mark_tools->addWidget(del_mark_button);
        mark_tools->addStretch();

        QVBoxLayout *mark_layout = new QVBoxLayout(mark_box);
        mark_layout->addWidget(mark_table, 1);
        mark_layout->addLayout(mark_tools);

        // ---- 标记牌：武将牌上的牌，可以随机取，也可以指定具体是哪一张
        QGroupBox *pile_box = new QGroupBox(tr("标记牌（武将牌上的牌）"), this);
        pile_table = new QTableWidget(0, 3, pile_box);
        pile_table->setHorizontalHeaderLabels(QStringList() << tr("牌堆名") << tr("牌") << tr("张数"));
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

        QLabel *pile_hint = new QLabel(tr("不指定牌时从牌堆随机取；双击一行可以指定具体是哪几张牌。"), pile_box);
        pile_hint->setWordWrap(true);

        QPushButton *add_pile_button = new QPushButton(tr("添加牌堆..."), pile_box);
        QPushButton *pick_card_button = new QPushButton(tr("指定牌..."), pile_box);
        QPushButton *del_pile_button = new QPushButton(tr("删除选中"), pile_box);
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
            cell->setText(tr("随机"));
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
        cell->setText(labels.join(tr("、")));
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
            QMessageBox::information(this, tr("没有可加的标记"), tr("现有技能用过的标记都已在列表里了。"));
            return;
        }

        AITestPickDialog dialog(tr("选择标记"), available, QStringList(), this);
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
            QMessageBox::information(this, tr("没有可加的标记牌"), tr("现有技能用过的标记牌都已在列表里了。"));
            return;
        }

        AITestPickDialog dialog(tr("选择牌堆"), available, QStringList(), this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        foreach (const QString &name, dialog.selection()) {
            AITestPileSpec spec;
            spec.count = 1;
            appendPile(name, spec);
        }
    }

    // 指定某一行牌堆里的具体牌；选空则退回「随机」
    void pickCards()
    {
        const int row = pile_table->currentRow();
        if (row < 0) {
            QMessageBox::information(this, tr("先选一行"), tr("请先在列表里选中一个牌堆。"));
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

        // 同一个座位的其它牌堆已经点名的牌也要藏起来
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

        AITestCardPickDialog dialog(tr("选择标记牌"), pool,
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

// ---------------------------------------------------------------- 主对话框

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
    setWindowTitle(tr("自定义剧场 —— 局面配置"));
    // 高度按「10 人座位」一次算足，改人数时窗口不再忽大忽小
    resize(1160, 640);
    setMinimumWidth(1160);

    // 预设行
    preset_combo = new QComboBox(this);
    preset_combo->setMinimumWidth(300);

    QPushButton *refresh_button = new QPushButton(tr("刷新"), this);
    QPushButton *save_button = new QPushButton(tr("另存为..."), this);
    QPushButton *import_button = new QPushButton(tr("导入..."), this);

    preset_info = new QLabel(this);

    QHBoxLayout *preset_row = new QHBoxLayout;
    preset_row->addWidget(new QLabel(tr("预设方案"), this));
    preset_row->addWidget(preset_combo);
    preset_row->addWidget(refresh_button);
    preset_row->addWidget(save_button);
    preset_row->addWidget(import_button);
    preset_row->addWidget(preset_info, 1);

    // 座位表
    table = new QTableWidget(this);
    table->setColumnCount(10);
    table->setHorizontalHeaderLabels(QStringList() << tr("座位") << tr("控制") << tr("武将")
                                                   << tr("体力 / 上限 / 下限") << tr("摸牌 / 恢复轮")
                                                   << tr("手牌") << tr("装备") << tr("判定") << tr("标记") << tr("X"));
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
    header->setSectionResizeMode(2, QHeaderView::Stretch);
    header->setSectionResizeMode(3, QHeaderView::Fixed);
    table->setColumnWidth(3, 236);
    header->setSectionResizeMode(4, QHeaderView::Fixed);
    table->setColumnWidth(4, 158);
    for (int i = 5; i < 10; ++i) {
        header->setSectionResizeMode(i, QHeaderView::Fixed);
        table->setColumnWidth(i, 72);
    }

    // 模式与人数
    mode_combo = new QComboBox(this);
    mode_combo->addItem(tr("身份局"), QStringLiteral("normal"));
    mode_combo->addItem(tr("斗地主"), QStringLiteral("1v2"));
    mode_combo->addItem(tr("欢乐成双"), QStringLiteral("2v2"));
    mode_combo->addItem(tr("国战"), QStringLiteral("hegemony"));

    count_combo = new QComboBox(this);
    for (int i = 2; i <= 10; ++i)
        count_combo->addItem(tr("%1 人").arg(i), i);
    count_combo->setCurrentIndex(3); // 5 人

    QPushButton *add_button = new QPushButton(tr("增加座位"), this);
    QPushButton *del_button = new QPushButton(tr("删除座位"), this);
    del_button->setToolTip(tr("删除选中的座位；没有选中时删除最后一座"));
    QPushButton *up_button = new QPushButton(tr("上移"), this);
    QPushButton *down_button = new QPushButton(tr("下移"), this);
    up_button->setToolTip(tr("把选中的座位和上面一位交换"));
    down_button->setToolTip(tr("把选中的座位和下面一位交换"));

    seed_spin = new QSpinBox(this);
    seed_spin->setRange(1, 999999999);
    seed_spin->setValue(12345);
    seed_spin->setToolTip(tr("锁定后，随机座位与随机武将都按这个种子复现"));
    seed_spin->setEnabled(false);

    seed_lock = new QCheckBox(tr("锁定种子"), this);
    seed_lock->setChecked(false);

    lock_check = new QCheckBox(tr("锁定座位"), this);
    lock_check->setToolTip(tr("勾选后按「控制」列固定人机位置；不勾选则随机分配座位"));

    QHBoxLayout *tools = new QHBoxLayout;
    tools->addWidget(new QLabel(tr("模式"), this));
    tools->addWidget(mode_combo);
    tools->addSpacing(12);
    tools->addWidget(new QLabel(tr("人数"), this));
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

    // 身份局选项
    role_box = new QGroupBox(tr("身份局选项"), this);
    renegade_combo = new QComboBox(role_box);
    renegade_combo->setToolTip(tr("内奸数量随人数变化：6 人可选双内奸，8 / 10 人还可选无内奸"));
    renegade_loyalist = new QSpinBox(role_box);
    renegade_loyalist->setRange(0, 3);
    renegade_rebel = new QSpinBox(role_box);
    renegade_rebel->setRange(0, 4);
    QHBoxLayout *role_layout = new QHBoxLayout(role_box);
    role_layout->setContentsMargins(8, 4, 8, 4);
    role_layout->setSpacing(6);
    QLabel *role_label = new QLabel(tr("内奸胜利需要存活：忠臣 ≤"), role_box);
    role_label->setToolTip(tr("内奸获胜时，场上存活的忠臣数不大于这个值"));
    role_layout->addWidget(new QLabel(tr("内奸数量"), role_box));
    role_layout->addWidget(renegade_combo);
    role_layout->addSpacing(14);
    role_layout->addWidget(role_label);
    role_layout->addWidget(renegade_loyalist);
    role_layout->addSpacing(12);
    QLabel *rebel_label = new QLabel(tr("反贼 ≤"), role_box);
    rebel_label->setToolTip(tr("内奸获胜时，场上存活的反贼数不大于这个值"));
    role_layout->addWidget(rebel_label);
    role_layout->addWidget(renegade_rebel);
    role_layout->addStretch();

    // 国战选项
    hegemony_box = new QGroupBox(tr("国战模式选项"), this);
    hegemony_first = new QComboBox(hegemony_box);
    hegemony_first->addItem(tr("不使用奖励"), QStringLiteral("None"));
    hegemony_first->addItem(tr("立刻结算奖励"), QStringLiteral("Instant"));
    hegemony_first->addItem(tr("延迟结算奖励"), QStringLiteral("Postponed"));
    hegemony_companion = new QComboBox(hegemony_box);
    hegemony_companion->addItem(tr("立刻结算奖励"), QStringLiteral("Instant"));
    hegemony_companion->addItem(tr("延迟结算奖励"), QStringLiteral("Postponed"));
    hegemony_half = new QComboBox(hegemony_box);
    hegemony_half->addItem(tr("立刻结算奖励"), QStringLiteral("Instant"));
    hegemony_half->addItem(tr("延迟结算奖励"), QStringLiteral("Postponed"));
    hegemony_careerist = new QComboBox(hegemony_box);
    hegemony_careerist->addItem(tr("通常"), QStringLiteral("AsUsual"));
    hegemony_careerist->addItem(tr("始终摸3张"), QStringLiteral("AlwaysDraw3"));
    QGridLayout *hegemony_layout = new QGridLayout(hegemony_box);
    hegemony_layout->setContentsMargins(8, 4, 8, 4);
    hegemony_layout->setHorizontalSpacing(6);
    hegemony_layout->setVerticalSpacing(4);
    hegemony_layout->addWidget(new QLabel(tr("首亮奖励"), hegemony_box), 0, 0);
    hegemony_layout->addWidget(hegemony_first, 0, 1);
    hegemony_layout->addWidget(new QLabel(tr("珠联璧合"), hegemony_box), 0, 2);
    hegemony_layout->addWidget(hegemony_companion, 0, 3);
    hegemony_layout->addWidget(new QLabel(tr("半血奖励"), hegemony_box), 1, 0);
    hegemony_layout->addWidget(hegemony_half, 1, 1);
    hegemony_layout->addWidget(new QLabel(tr("野心家击杀"), hegemony_box), 1, 2);
    hegemony_layout->addWidget(hegemony_careerist, 1, 3);
    hegemony_layout->setColumnStretch(1, 1);
    hegemony_layout->setColumnStretch(3, 1);

    QWidget *options_host = new QWidget(this);
    // 两个选项框共用同一块固定高度：切模式时窗口高度不变
    options_host->setFixedHeight(qMax(72, qMax(role_box->sizeHint().height(),
                                               hegemony_box->sizeHint().height()) + 4));
    QHBoxLayout *options_row = new QHBoxLayout(options_host);
    options_row->setContentsMargins(0, 0, 0, 0);
    options_row->addWidget(role_box, 0, Qt::AlignTop);
    options_row->addWidget(hegemony_box, 0, Qt::AlignTop);
    options_row->addStretch();

    summary_label = new QLabel(this);
    summary_label->setWordWrap(true);
    summary_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    summary_label->setFixedHeight(46);
    summary_label->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    QDialogButtonBox *buttons = new QDialogButtonBox(this);
    QPushButton *apply_button = buttons->addButton(tr("应用"), QDialogButtonBox::AcceptRole);
    buttons->addButton(tr("取消"), QDialogButtonBox::RejectRole);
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
    connect(mode_combo, SIGNAL(currentIndexChanged(int)), this, SLOT(onModeChanged(int)));
    connect(count_combo, SIGNAL(currentIndexChanged(int)), this, SLOT(setSeatCount(int)));
    connect(add_button, &QPushButton::clicked, this, &AITestDialog::addSeat);
    connect(del_button, &QPushButton::clicked, this, &AITestDialog::removeSeat);
    connect(up_button, &QPushButton::clicked, this, &AITestDialog::moveSeatUp);
    connect(down_button, &QPushButton::clicked, this, &AITestDialog::moveSeatDown);
    connect(seed_lock, &QCheckBox::toggled, seed_spin, &QSpinBox::setEnabled);
    connect(lock_check, &QCheckBox::toggled, this, [this]() { refreshSummary(); });
    connect(renegade_combo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { refreshSummary(); });
    connect(buttons, SIGNAL(accepted()), this, SLOT(apply()));
    connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

    fixWindowSize();
}

void AITestDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    // 每次打开都从「全随机」的新方案开始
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

    // 选项默认取服务器当前设置，避免新方案把全局选项悄悄改回 0
    renegade_loyalist->setValue(Config.RoleRenegadeWinLoyalistNum);
    renegade_rebel->setValue(Config.RoleRenegadeWinRebelNum);
    hegemony_first->setCurrentIndex(qMax(0, hegemony_first->findData(Config.HegemonyFirstShowReward)));
    hegemony_companion->setCurrentIndex(qMax(0, hegemony_companion->findData(Config.HegemonyCompanionReward)));
    hegemony_half->setCurrentIndex(qMax(0, hegemony_half->findData(Config.HegemonyHalfHpReward)));
    hegemony_careerist->setCurrentIndex(qMax(0, hegemony_careerist->findData(Config.HegemonyCareeristKillReward)));

    clearSeats();
    for (int i = 0; i < count; ++i)
        appendSeatRow(QJsonObject());
    // 默认 1 号位是玩家、其余机器人：新方案直接开局就能打
    if (!rows.isEmpty())
        rows[0].controller->setCurrentIndex(1);

    refreshRenegadeCombo(false);

    loading = false;

    preset_info->setText(tr("新方案（全随机）"));
    refreshModeUi();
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

void AITestDialog::appendSeatRow(const QJsonObject &seat)
{
    const int r = table->rowCount();
    table->insertRow(r);

    SeatRow row;

    QTableWidgetItem *seat_item = new QTableWidgetItem(QString::number(r + 1));
    seat_item->setTextAlignment(Qt::AlignCenter);
    table->setItem(r, 0, seat_item);

    // 控制者
    row.controller = new QComboBox(table);
    row.controller->addItem(tr("机器人"), QStringLiteral("ai"));
    row.controller->addItem(tr("玩家"), QStringLiteral("human"));
    row.controller->setCurrentIndex(seat.value(QStringLiteral("controller")).toString() == QLatin1String("human") ? 1 : 0);
    table->setCellWidget(r, 1, row.controller);

    // 武将：随机 / 自选
    row.general = new QComboBox(table);
    row.general->addItem(tr("随机"), QString());
    row.general->addItem(tr("自选..."), QStringLiteral("__pick__"));
    const QString general = seat.value(QStringLiteral("general")).toString();
    if (!general.isEmpty()) {
        row.general->addItem(Sanguosha->translate(general), general);
        row.general->setCurrentIndex(2);
    }
    table->setCellWidget(r, 2, row.general);

    // 体力三项
    QWidget *hp_box = new QWidget(table);
    QHBoxLayout *hp_layout = new QHBoxLayout(hp_box);
    hp_layout->setContentsMargins(2, 0, 2, 0);
    hp_layout->setSpacing(4);
    const QString stat_default = tr("默认");
    row.hp = makeStatSpin(seat.value(QStringLiteral("hp")).toInt(-1), stat_default, hp_box);
    row.maxHp = makeStatSpin(seat.value(QStringLiteral("maxHp")).toInt(-1), stat_default, hp_box);
    row.minHp = makeStatSpin(seat.value(QStringLiteral("minHp")).toInt(-1), stat_default, hp_box);
    hp_layout->addWidget(row.hp);
    hp_layout->addWidget(row.maxHp);
    hp_layout->addWidget(row.minHp);
    table->setCellWidget(r, 3, hp_box);

    // 摸牌
    QWidget *draw_box = new QWidget(table);
    QHBoxLayout *draw_layout = new QHBoxLayout(draw_box);
    draw_layout->setContentsMargins(2, 0, 2, 0);
    draw_layout->setSpacing(6);
    const QJsonObject draw = seat.value(QStringLiteral("draw")).toObject();
    row.draw = new QCheckBox(tr("摸牌"), draw_box);
    row.draw->setChecked(draw.value(QStringLiteral("enabled")).toBool(true));
    row.resume = new QSpinBox(draw_box);
    row.resume->setRange(-1, 99);
    row.resume->setSpecialValueText(tr("不恢复"));
    row.resume->setValue(draw.value(QStringLiteral("resumeRound")).toInt(-1));
    row.resume->setFixedWidth(88);
    draw_layout->addWidget(row.draw);
    draw_layout->addWidget(row.resume);
    table->setCellWidget(r, 4, draw_box);

    // 卡牌与标记按钮
    row.hand = new QPushButton(table);
    row.hand->setToolTip(tr("初始手牌：开局摸牌数（起手手牌总数）+ 指定牌，余量随机；未设置时沿用默认 4 张"));
    row.equips = new QPushButton(table);
    row.judge = new QPushButton(table);
    row.marks = new QPushButton(table);
    row.extra = new QPushButton(table);
    row.extra->setToolTip(tr("X（额外武将牌）：仅神封兽鵺可用，最多 3 张"));
    foreach (QPushButton *button, QList<QPushButton *>() << row.hand << row.equips << row.judge << row.marks << row.extra)
        button->setFlat(true);

    // 手牌：新格式为对象，旧格式为牌名数组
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

    table->setCellWidget(r, 5, row.hand);
    table->setCellWidget(r, 6, row.equips);
    table->setCellWidget(r, 7, row.judge);
    table->setCellWidget(r, 8, row.marks);
    table->setCellWidget(r, 9, row.extra);

    rows.append(row);

    connect(row.hand, &QPushButton::clicked, this, [this, r]() { editHand(r); });
    connect(row.equips, &QPushButton::clicked, this, [this, r]() { editCardSlot(r, 0); });
    connect(row.judge, &QPushButton::clicked, this, [this, r]() { editCardSlot(r, 1); });
    connect(row.marks, &QPushButton::clicked, this, [this, r]() { editMarks(r); });
    connect(row.extra, &QPushButton::clicked, this, [this, r]() { editExtras(r); });
    connect(row.general, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this, r](int index) { onGeneralChanged(r, index); });
    row.general->view()->viewport()->installEventFilter(this);

    refreshSeatButton(r);
}

QStringList AITestDialog::stringListOf(const QJsonValue &value)
{
    QStringList result;
    foreach (const QJsonValue &item, value.toArray())
        result << item.toString();
    return result;
}

// 武将下拉里右键：删掉「记忆过」的武将条目；前两项（随机 / 自选...）不可删
bool AITestDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::ContextMenu) {
        for (int i = 0; i < rows.size(); ++i) {
            QComboBox *combo = rows.at(i).general;
            if (combo->view()->viewport() != watched)
                continue;

            QContextMenuEvent *context = static_cast<QContextMenuEvent *>(event);
            const QModelIndex index = combo->view()->indexAt(context->pos());
            if (!index.isValid() || index.row() < 2)
                return false;

            const QString name = index.data(Qt::UserRole).toString();
            if (name.isEmpty() || name == QLatin1String("__pick__"))
                return false;

            const QString shown = index.data(Qt::DisplayRole).toString();
            QMessageBox question(QMessageBox::Question, tr("删除武将"),
                                 tr("从候选列表里删除「%1」？").arg(shown), QMessageBox::NoButton, this);
            QPushButton *delete_button = question.addButton(tr("删除"), QMessageBox::DestructiveRole);
            question.addButton(tr("取消"), QMessageBox::RejectRole);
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
    row.hand->setText(tr("%1 张").arg(hand_count));
    row.equips->setText(row.equipSpec.isEmpty() ? tr("无") : tr("%1 件").arg(row.equipSpec.size()));
    row.judge->setText(row.judgeSpec.isEmpty() ? tr("无") : tr("%1 张").arg(row.judgeSpec.size()));
    const int mark_total = row.markValues.size() + row.pileValues.size();
    row.marks->setText(mark_total == 0 ? tr("无") : tr("%1 项").arg(mark_total));
    row.marks->setToolTip(tr("标记 %1 项，标记牌 %2 种").arg(row.markValues.size()).arg(row.pileValues.size()));
}

void AITestDialog::updateXColumn()
{
    bool any = false;
    for (int i = 0; i < rows.size(); ++i) {
        SeatRow &row = rows[i];
        const bool need = generalNeedsX(row.general->currentData().toString());
        row.extra->setEnabled(need);
        // 不需要 X 的座位：留空且不可点，避免出现占位符文字
        row.extra->setText(need ? (row.extraGenerals.isEmpty() ? tr("无") : tr("%1 张").arg(row.extraGenerals.size()))
                                : QString());
        if (need)
            any = true;
    }
    table->setColumnHidden(9, !any);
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

    // 身份局的内奸数量落到引擎自带的模式上：06pd / 08pd / 08pz / 10p / 10pd / 10pz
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

    // 国战：双将/同势力由原生选将处理，这里只允许「随机」
    const bool hegemony = (type == QLatin1String("hegemony"));
    for (int i = 0; i < rows.size(); ++i) {
        QComboBox *general = rows.at(i).general;
        general->setEnabled(!hegemony);
        if (hegemony && general->currentIndex() != 0) {
            QSignalBlocker blocker(general);
            general->setCurrentIndex(0);
        }
    }

    refreshRenegadeCombo(true);
    updateXColumn();
    refreshSummary();
}

// 身份局的内奸数量：6 人可双内奸，8 / 10 人还可无内奸，其余人数只有单内奸。
// reset = true 时按人数取默认值（10 人双内奸），否则保留当前选择
void AITestDialog::refreshRenegadeCombo(bool reset)
{
    const int count = rows.size();
    int wanted = (!reset && renegade_combo->count() > 0) ? renegade_combo->currentData().toInt() : -1;

    QSignalBlocker blocker(renegade_combo);
    renegade_combo->clear();
    renegade_combo->addItem(tr("单内奸"), 1);
    if (count == 6 || count == 8 || count == 10)
        renegade_combo->addItem(tr("双内奸"), 2);
    if (count == 8 || count == 10)
        renegade_combo->addItem(tr("无内奸"), 0);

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
        const QString who = (row.controller->currentData().toString() == QLatin1String("human")) ? tr("玩家")
                                                                                                 : tr("机器人");
        const QString general = row.general->currentData().toString();
        QString text = tr("%1号 %2").arg(i + 1).arg(who);
        if (!general.isEmpty() && general != QLatin1String("__pick__"))
            text += tr("·%1").arg(Sanguosha->translate(general));
        brief << text;
    }

    QString mode_name;
    if (isHegemony())
        mode_name = tr("国战 %1 人").arg(rows.size());
    else if (modeType() == QLatin1String("1v2"))
        mode_name = tr("斗地主");
    else if (modeType() == QLatin1String("2v2"))
        mode_name = tr("欢乐成双");
    else {
        mode_name = tr("身份局 %1 人").arg(rows.size());
        const int renegade = renegadeCount();
        if (renegade == 2)
            mode_name += tr("（双内奸）");
        else if (renegade == 0)
            mode_name += tr("（无内奸）");
    }

    summary_label->setText(tr("当前方案：%1，%2，种子 %3\n%4")
                               .arg(mode_name)
                               .arg(lock_check->isChecked() ? tr("座位锁定") : tr("座位随机"))
                               .arg(seed_lock->isChecked() ? QString::number(seed_spin->value()) : tr("随机"))
                               .arg(brief.join(" ")));
}

// 座位表固定按 10 人的高度，窗口高度一次算足：改人数、切模式都不再忽大忽小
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

// 选中的座位与相邻座位整体交换：控制者、武将、体力、手牌、装备、判定、标记、X 全都跟着走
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

    SeatRow &seat = rows[row];
    if (seat.general->currentData().toString() == QLatin1String("__pick__")) {
        QString chosen;
        FreeChooseDialog dialog(this);
        connect(&dialog, &FreeChooseDialog::general_chosen, this, [&chosen](const QString &name) { chosen = name; });

        if (dialog.exec() == QDialog::Accepted && !chosen.isEmpty()) {
            QSignalBlocker blocker(seat.general);
            int found = seat.general->findData(chosen);
            if (found < 0) {
                seat.general->addItem(Sanguosha->translate(chosen), chosen);
                found = seat.general->count() - 1;
            }
            seat.general->setCurrentIndex(found);
        } else {
            QSignalBlocker blocker(seat.general);
            seat.general->setCurrentIndex(0);
        }
    }

    updateXColumn();
    refreshSummary();
}

// 同一张牌（牌名 + 花色点数）在整份方案里只能摆一处：
// 收集「除本座位本区域以外」已经用掉的牌，选牌界面直接把它们藏掉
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
    return used;
}

void AITestDialog::editHand(int index)
{
    if (index < 0 || index >= rows.size())
        return;

    SeatRow &row = rows[index];
    AITestHandDialog dialog(row.handCount, row.handSpec, isHegemony(), usedCardKeys(index, 0), this);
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
    const QList<DeckEntry> pool = deckPool(isHegemony());
    const bool equip = (slot == 0);

    AITestCardListDialog dialog(equip ? AITestCardListDialog::Equips : AITestCardListDialog::Judge,
                                equip ? tr("第 %1 座 · 装备区").arg(index + 1)
                                      : tr("第 %1 座 · 判定区").arg(index + 1),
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
    AITestMarkDialog dialog(row.markValues, row.pileValues, usedCardKeys(index, 3), isHegemony(), this);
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

    AITestPickDialog dialog(tr("第 %1 座 · X（额外武将牌）").arg(index + 1), generals, row.extraGenerals, this, 3);
    if (dialog.exec() != QDialog::Accepted)
        return;

    row.extraGenerals = dialog.selection();
    updateXColumn();
}

QJsonObject AITestDialog::collectSeat(int index) const
{
    const SeatRow &row = rows.at(index);
    QJsonObject seat;

    // 控制者一直写：座位锁定时决定谁坐哪，不锁时则是「这局有几个真人座位」
    seat.insert(QStringLiteral("controller"), row.controller->currentData().toString());

    const QString general = row.general->currentData().toString();
    if (!general.isEmpty() && general != QLatin1String("__pick__"))
        seat.insert(QStringLiteral("general"), general);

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
        QMessageBox::warning(this, tr("无法保存"), tr("无法创建目录：%1").arg(dir_path));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("无法保存"), tr("无法写入：%1").arg(path));
        return false;
    }
    file.write(QJsonDocument(collectScene()).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void AITestDialog::saveAs()
{
    QString path = QFileDialog::getSaveFileName(this, tr("保存方案"),
                                                sceneDir() + QStringLiteral("/scene-custom.json"),
                                                QStringLiteral("JSON (*.json)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QLatin1String(".json"), Qt::CaseInsensitive))
        path += QStringLiteral(".json");

    if (!writeScene(path))
        return;

    reloadPresets();
    const int index = preset_combo->findData(path);
    if (index >= 0)
        preset_combo->setCurrentIndex(index);

    QString error;
    if (!AITest::instance()->load(path, &error)) {
        QMessageBox::warning(this, tr("配置不可用"), error);
        return;
    }
    preset_info->setText(tr("已保存并载入：%1").arg(QFileInfo(path).fileName()));
}

void AITestDialog::importScene()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("导入方案"), sceneDir(),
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
            QMessageBox::warning(this, tr("导入失败"), tr("无法复制到：%1").arg(target));
            return;
        }
    }

    reloadPresets();
    const int index = preset_combo->findData(target);
    if (index >= 0)
        preset_combo->setCurrentIndex(index);
    preset_info->setText(tr("已导入：%1").arg(QFileInfo(target).fileName()));
}

void AITestDialog::apply()
{
    if (rows.isEmpty()) {
        QMessageBox::warning(this, tr("无法应用"), tr("至少要保留一个座位。"));
        return;
    }

    const QString path = customScenePath();
    if (!writeScene(path))
        return;

    QString error;
    if (!AITest::instance()->load(path, &error)) {
        QMessageBox::warning(this, tr("配置不可用"), error);
        return;
    }

    accept();
}

void AITestDialog::reloadPresets()
{
    QSignalBlocker blocker(preset_combo);
    preset_combo->clear();
    preset_combo->addItem(tr("新建方案（全随机）"), QString());
    // 内置预设：只有人数不同，内容全随机
    preset_combo->addItem(tr("身份局 5 人（全随机）"), QStringLiteral("preset:normal:5"));
    preset_combo->addItem(tr("身份局 6 人（全随机）"), QStringLiteral("preset:normal:6"));
    preset_combo->addItem(tr("身份局 8 人（全随机）"), QStringLiteral("preset:normal:8"));

    // 用户自己「另存为 / 导入」的方案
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
        preset_combo->addItem(tr("%1（%2 座）").arg(file).arg(seats), path);
    }

    preset_combo->setCurrentIndex(0);
    blocker.unblock();

    // 默认回到「全随机」新方案；要看旧预设由用户自己在下拉里选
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
        preset_info->setText(tr("无法读取：%1").arg(data));
        return;
    }

    QJsonParseError parse_error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse_error);
    file.close();

    if (parse_error.error != QJsonParseError::NoError || !doc.isObject()) {
        preset_info->setText(tr("解析失败：%1").arg(data));
        return;
    }

    const QJsonObject root = doc.object();
    const QJsonArray seat_array = root.value(QStringLiteral("seats")).toArray();

    loading = true;
    clearSeats();

    // 模式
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

    // 人数下拉：2..10，旧配置里有其它人数时临时补一项
    {
        QSignalBlocker blocker(count_combo);
        int count_index = count_combo->findData(seat_array.size());
        if (count_index < 0) {
            count_combo->addItem(tr("%1 人").arg(seat_array.size()), seat_array.size());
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

    // 身份局 / 国战选项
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

    // 内奸数量从模式名反推（06pd / 08pd 双内奸，08pz / 10pz 无内奸，10p 单内奸）
    int renegade = 1;
    if (mode.endsWith(QLatin1String("pd")))
        renegade = 2;
    else if (mode.endsWith(QLatin1String("pz")))
        renegade = 0;
    refreshRenegadeCombo(false);
    {
        QSignalBlocker blocker(renegade_combo);
        const int found = renegade_combo->findData(renegade);
        if (found >= 0)
            renegade_combo->setCurrentIndex(found);
    }
    refreshModeUi();
    preset_info->setText(tr("已载入：%1").arg(QFileInfo(data).fileName()));
}
