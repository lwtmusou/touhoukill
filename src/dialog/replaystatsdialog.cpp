#include "replaystatsdialog.h"
#include "engine.h"
#include "generalsearch.h"
#include "general.h"
#include "settings.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QBrush>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCursor>
#include <QDateTime>
#include <QDesktopWidget>
#include <QDialogButtonBox>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QProgressDialog>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QTabWidget>
#include <QTableView>
#include <QToolButton>
#include <QToolTip>
#include <QVBoxLayout>
#include <QVector>
#include <algorithm>
#include <functional>

namespace {

// ---------- names, labels and formatting ----------

QString modeName(const QString &mode)
{
    const QString name = Sanguosha->getModeName(mode);
    return name.isEmpty() ? mode : name;
}

// Mode name for the statistics window and exported tables. The internal mode
// key (e.g. "08p") is deliberately not appended.
QString modeTitle(const QString &mode)
{
    return modeName(mode);
}

// Like the reference spreadsheet, rates are whole percentages rounded half to
// even. An empty string is returned when there is nothing to divide by.
QString percentText(int part, int whole)
{
    if (whole <= 0)
        return QString();
    const int numerator = part * 100;
    int value = numerator / whole;
    const int remainder = numerator % whole;
    const int twice = remainder * 2;
    if (twice > whole || (twice == whole && (value % 2) != 0))
        ++value;
    return QString("%1%").arg(value);
}

// Role win rate cell: "0%" is shown when the general played that role but
// never won; only a role the general never played stays blank.
QString roleWinRateText(int wins, int games)
{
    return games > 0 ? percentText(wins, games) : QString();
}

// Numeric sort key for a rate; rows without games in that slot sort lowest.
double ratioKey(int part, int whole)
{
    return whole > 0 ? static_cast<double>(part) / whole : -1.0;
}

QString normalizedSearchText(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for (int i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (!c.isSpace())
            out.append(c.toLower());
    }
    return out;
}

// Whether a row matches the search box. The row carries every spelling of its
// general(s) as candidates: name, title, full name, romaji, aliases. The box
// works like the general overview search, so pinyin finds Chinese names too.
bool searchCandidatesMatch(const QStringList &candidates, const QString &rawQuery)
{
    const QString query = rawQuery.trimmed();
    if (query.isEmpty())
        return true;
    if (query.contains('?') || query.contains('*')) {
        foreach (const QString &candidate, candidates) {
            if (GeneralNameSearch::matchesTerm(query, candidate))
                return true;
        }
        return false;
    }
    const QString compact = normalizedSearchText(query);
    foreach (const QString &candidate, candidates) {
        if (normalizedSearchText(candidate).contains(compact))
            return true;
    }
    if (!GeneralNameSearch::isLatinQuery(compact))
        return false;
    foreach (const QString &candidate, candidates) {
        if (GeneralNameSearch::pinyinMatches(candidate, compact, true))
            return true;
    }
    return false;
}

bool isIdentityMode(const QString &mode)
{
    return mode.endsWith("p") || mode.endsWith("pd") || mode.endsWith("pz");
}

bool isHegemonyMode(const QString &mode)
{
    return mode.startsWith("hegemony_");
}

// A general that can be picked as the lord in identity games (the "$" lords
// of the engine).
bool isStandardLord(const QString &name)
{
    const General *general = Sanguosha->getGeneral(name);
    return general != nullptr && general->isLord();
}

// Text colours close to the in-game identity / kingdom emblems. They are
// darkened just enough to stay readable on the white table rows.
QColor roleTextColor(const QString &role)
{
    if (role == "lord" || role == "landlord")
        return QColor(0xB2, 0x22, 0x22);    // 主公 / 地主: dark red emblem
    if (role == "loyalist")
        return QColor(0xBF, 0x73, 0x00);    // 忠臣: golden orange emblem
    if (role == "rebel" || role == "peasant")
        return QColor(0x2F, 0x8B, 0x3A);    // 反贼 / 农民: green emblem
    if (role == "renegade")
        return QColor(0x3F, 0x51, 0xB5);    // 内奸: blue emblem
    if (role == "wei")
        return QColor(0x2E, 0x6D, 0xA4);    // 冬(魏): blue
    if (role == "shu")
        return QColor(0xC0, 0x39, 0x2B);    // 夏(蜀): red
    if (role == "wu")
        return QColor(0x2E, 0x8B, 0x57);    // 春(吴): green
    if (role == "qun")
        return QColor(0x9A, 0x7B, 0x0A);    // 秋(群): autumn gold
    if (role == "careerist")
        return QColor(0x7D, 0x3C, 0x98);    // 野心家: purple
    return QColor();
}

QColor campTextColor(const QString &camp)
{
    if (camp == "lord+loyalist")
        return roleTextColor("lord");
    if (camp == "landlord")
        return roleTextColor("landlord");
    if (camp == "peasant")
        return roleTextColor("peasant");
    return roleTextColor(camp);
}

// Player-facing name of a camp in the camp table.
QString campLabel(const QString &camp)
{
    if (camp == "lord+loyalist")
        return ReplayStatsResultDialog::tr("Lord & Loyalists");
    if (camp == "landlord")
        return ReplayStatsResultDialog::tr("Landlord");
    if (camp == "peasant")
        return ReplayStatsResultDialog::tr("Peasants");
    return Sanguosha->translate(camp);
}

int campOrder(const QString &mode, const QString &camp)
{
    if (mode == "03_1v2") {
        if (camp == "landlord")
            return 0;
        if (camp == "peasant")
            return 1;
    } else if (mode == "04_2v2") {
        if (camp == "loyalist")
            return 0;
        if (camp == "rebel")
            return 1;
    } else if (isHegemonyMode(mode)) {
        if (camp == "wu")
            return 0;
        if (camp == "shu")
            return 1;
        if (camp == "qun")
            return 2;
        if (camp == "wei")
            return 3;
        if (camp == "careerist")
            return 4;
    } else {
        // Same order as the reference sheet: lord & loyalists, renegade, rebel.
        if (camp == "lord+loyalist")
            return 0;
        if (camp == "renegade")
            return 1;
        if (camp == "rebel")
            return 2;
    }
    return 10;
}

int roleOrder(const QString &role)
{
    static const char *const order[] = {"lord", "landlord", "loyalist", "rebel", "peasant",
                                        "renegade", "wu", "shu", "qun", "wei", "careerist"};
    const int count = static_cast<int>(sizeof(order) / sizeof(order[0]));
    for (int i = 0; i < count; ++i) {
        if (role == order[i])
            return i;
    }
    return 100;
}

// Name of a role inside a general's breakdown. In 03_1v2 the recorded role
// "lord" is the landlord and "rebel" are the peasants.
QString roleLabel(const QString &mode, const QString &role)
{
    if (mode == "03_1v2") {
        if (role == "lord")
            return ReplayStatsResultDialog::tr("Landlord");
        if (role == "rebel")
            return ReplayStatsResultDialog::tr("Peasants");
    }
    return Sanguosha->translate(role);
}

QString generalLabel(const QString &mode, const QString &name)
{
    return Sanguosha->translate(name, mode.startsWith("hegemony_"));
}

// The translated general name; empty when the general has no translation yet.
QString chineseGeneralName(const QString &mode, const QString &name)
{
    const QString translated = generalLabel(mode, name);
    return translated == name ? QString() : translated;
}

// English name without the engine's mode suffix: hegemony generals are stored
// as "cirno_hegemony" but the tables show "cirno".
QString displayGeneralName(const QString &name)
{
    static const QString suffix = "_hegemony";
    return name.endsWith(suffix) ? name.left(name.length() - suffix.length()) : name;
}

int compareVersions(const QString &a, const QString &b)
{
    int i = 0;
    int j = 0;
    while (i < a.size() && j < b.size()) {
        const QChar ca = a.at(i);
        const QChar cb = b.at(j);
        if (ca.isDigit() && cb.isDigit()) {
            int endA = i;
            while (endA < a.size() && a.at(endA).isDigit())
                ++endA;
            int endB = j;
            while (endB < b.size() && b.at(endB).isDigit())
                ++endB;
            QString runA = a.mid(i, endA - i);
            QString runB = b.mid(j, endB - j);
            while (runA.size() > 1 && runA.at(0) == '0')
                runA.remove(0, 1);
            while (runB.size() > 1 && runB.at(0) == '0')
                runB.remove(0, 1);
            if (runA.size() != runB.size())
                return runA.size() < runB.size() ? -1 : 1;
            const int cmp = runA.compare(runB);
            if (cmp != 0)
                return cmp < 0 ? -1 : 1;
            i = endA;
            j = endB;
        } else {
            const QChar la = ca.toLower();
            const QChar lb = cb.toLower();
            if (la != lb)
                return la < lb ? -1 : 1;
            ++i;
            ++j;
        }
    }
    if (i < a.size())
        return 1;
    if (j < b.size())
        return -1;
    return 0;
}

// Known versions newest first, unknowns ("?") last.
QStringList sortedVersionList(const QStringList &keys)
{
    QStringList list = keys;
    std::sort(list.begin(), list.end(), [](const QString &a, const QString &b) {
        const bool unknownA = (a == "?");
        const bool unknownB = (b == "?");
        if (unknownA != unknownB)
            return unknownB;
        // Labels with a known release date sort by that date, which keeps
        // old labels such as V0.80 and V0.8.1 in the right order.
        const QDate dateA = ReplayStats::releaseDateForVersion(a);
        const QDate dateB = ReplayStats::releaseDateForVersion(b);
        if (dateA.isValid() && dateB.isValid() && dateA != dateB)
            return dateA > dateB;
        return compareVersions(a, b) > 0;
    });
    return list;
}

QStringList sortedVersions(const QMap<QString, ReplayModeStats> &versions)
{
    return sortedVersionList(versions.keys());
}

QString versionLabel(const QString &version)
{
    return version == "?" ? ReplayStatsResultDialog::tr("Unknown version") : version;
}

QStringList sortedCamps(const QString &mode, const QMap<QString, ReplayTally> &camps)
{
    QStringList keys = camps.keys();
    std::sort(keys.begin(), keys.end(), [&mode](const QString &a, const QString &b) {
        const int orderA = campOrder(mode, a);
        const int orderB = campOrder(mode, b);
        if (orderA != orderB)
            return orderA < orderB;
        return a < b;
    });
    return keys;
}

QList<ReplayGeneralTally> sortedGenerals(const QMap<QString, ReplayGeneralTally> &generals)
{
    QList<ReplayGeneralTally> list = generals.values();
    std::sort(list.begin(), list.end(), [](const ReplayGeneralTally &a, const ReplayGeneralTally &b) {
        if (a.games != b.games)
            return a.games > b.games;
        if (a.wins != b.wins)
            return a.wins > b.wins;
        return a.name < b.name;
    });
    return list;
}

QList<ReplayPairTally> sortedPairs(const QMap<QString, ReplayPairTally> &pairs)
{
    QList<ReplayPairTally> list = pairs.values();
    std::sort(list.begin(), list.end(), [](const ReplayPairTally &a, const ReplayPairTally &b) {
        if (a.games != b.games)
            return a.games > b.games;
        if (a.wins != b.wins)
            return a.wins > b.wins;
        if (a.first != b.first)
            return a.first < b.first;
        return a.second < b.second;
    });
    return list;
}

// The role a general is counted under in the hegemony single-general sheet:
// the kingdom it was played as most often.
QString mainRoleOf(const ReplayGeneralTally &tally)
{
    QString role;
    int best = -1;
    for (QMap<QString, ReplayTally>::const_iterator it = tally.byRole.constBegin(); it != tally.byRole.constEnd(); ++it) {
        if (it.value().games > best) {
            best = it.value().games;
            role = it.key();
        }
    }
    return role;
}

// Same idea for a two-general combo: the faction of the seats that held it
// most often. Old snapshots without the breakdown fall back to the recorded role.
QString mainRoleOf(const ReplayPairTally &tally)
{
    QString role;
    int best = -1;
    for (QMap<QString, ReplayTally>::const_iterator it = tally.byRole.constBegin(); it != tally.byRole.constEnd(); ++it) {
        if (it.value().games > best) {
            best = it.value().games;
            role = it.key();
        }
    }
    return role.isEmpty() ? tally.role : role;
}

void mergeModeStats(ReplayModeStats *into, const ReplayModeStats &part)
{
    into->files += part.files;
    into->games += part.games;
    into->draws += part.draws;
    into->skipped += part.skipped;

    for (QMap<QString, ReplayTally>::const_iterator it = part.camps.constBegin(); it != part.camps.constEnd(); ++it) {
        ReplayTally &tally = into->camps[it.key()];
        tally.games += it.value().games;
        tally.wins += it.value().wins;
    }
    for (QMap<QString, ReplayGeneralTally>::const_iterator it = part.generals.constBegin();
         it != part.generals.constEnd(); ++it) {
        ReplayGeneralTally &tally = into->generals[it.key()];
        if (tally.name.isEmpty())
            tally.name = it.key();
        tally.games += it.value().games;
        tally.wins += it.value().wins;
        for (QMap<QString, ReplayTally>::const_iterator rit = it.value().byRole.constBegin();
             rit != it.value().byRole.constEnd(); ++rit) {
            ReplayTally &roleTally = tally.byRole[rit.key()];
            roleTally.games += rit.value().games;
            roleTally.wins += rit.value().wins;
        }
    }
    for (QMap<QString, ReplayPairTally>::const_iterator it = part.pairs.constBegin(); it != part.pairs.constEnd(); ++it) {
        ReplayPairTally &pair = into->pairs[it.key()];
        if (pair.first.isEmpty()) {
            pair.first = it.value().first;
            pair.second = it.value().second;
            pair.role = it.value().role;
        }
        pair.games += it.value().games;
        pair.wins += it.value().wins;
        for (QMap<QString, ReplayTally>::const_iterator rit = it.value().byRole.constBegin();
             rit != it.value().byRole.constEnd(); ++rit) {
            ReplayTally &roleTally = pair.byRole[rit.key()];
            roleTally.games += rit.value().games;
            roleTally.wins += rit.value().wins;
        }
    }
}

QString modeHeadline(const QString &mode, const ReplayModeStats &stats, int sourceKind)
{
    if (sourceKind == 1) {
        return ReplayStatsResultDialog::tr("%1: %2 log files, %3 games counted, %4 draws, %5 invalid records skipped.")
            .arg(modeTitle(mode), QString::number(stats.files), QString::number(stats.games),
                 QString::number(stats.draws), QString::number(stats.skipped));
    }
    if (sourceKind == 2) {
        return ReplayStatsResultDialog::tr("%1: %2 games counted, %3 draws, %4 invalid records skipped.")
            .arg(modeTitle(mode), QString::number(stats.games), QString::number(stats.draws),
                 QString::number(stats.skipped));
    }
    return ReplayStatsResultDialog::tr("%1: %2 replay files, %3 games counted, %4 draws, %5 incomplete files skipped.")
        .arg(modeTitle(mode), QString::number(stats.files), QString::number(stats.games),
             QString::number(stats.draws), QString::number(stats.skipped));
}

// ---------- sorting and filtering models ----------

// Every item carries its own sort key (a double for numbers and rates, a
// string for names) so columns sort by value rather than by display text.
const int SortKeyRole = Qt::UserRole + 1;
const int SearchKeyRole = Qt::UserRole + 2;
const int CountRole = Qt::UserRole + 3;

class StatsSortProxy : public QSortFilterProxyModel
{
public:
    explicit StatsSortProxy(QObject *parent = nullptr)
        : QSortFilterProxyModel(parent), m_serialColumn(0), m_sortColumn(-1),
          m_pinnedLastRow(-1), m_sortOrder(Qt::AscendingOrder) {}

    // Keeps one source row (the Total row of the role sheet) at the bottom
    // whatever the sort column or order.
    void setPinnedLastRow(int row) { m_pinnedLastRow = row; }

    void setSerialColumn(int column) { m_serialColumn = column; }

    void sort(int column, Qt::SortOrder order) override
    {
        m_sortColumn = column;
        m_sortOrder = order;
        QSortFilterProxyModel::sort(column, order);
    }

    // The serial column behaves like spreadsheet row numbers: its value is the
    // row's current visible position, so it renumbers after filtering,
    // searching or sorting instead of staying attached to the source row.
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override
    {
        if (index.isValid() && index.column() == m_serialColumn) {
            if (role == Qt::TextAlignmentRole)
                return static_cast<int>(Qt::AlignCenter);
            if (role == Qt::DisplayRole) {
                const QModelIndex source = mapToSource(index);
                if (!source.isValid()
                    || (m_pinnedLastRow >= 0 && source.row() == m_pinnedLastRow))
                    return QString();
                return QString::number(index.row() + 1);
            }
        }
        return QSortFilterProxyModel::data(index, role);
    }

protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override
    {
        if (m_pinnedLastRow >= 0) {
            const bool leftPinned = (left.row() == m_pinnedLastRow);
            const bool rightPinned = (right.row() == m_pinnedLastRow);
            if (leftPinned != rightPinned) {
                // Descending sorts call lessThan with swapped arguments, so the
                // pinned row has to compare the other way round to stay last.
                return m_sortOrder == Qt::AscendingOrder ? !leftPinned : leftPinned;
            }
        }
        if (m_sortColumn == m_serialColumn)
            return left.row() < right.row();
        const QVariant leftKey = left.data(SortKeyRole);
        const QVariant rightKey = right.data(SortKeyRole);
        if (leftKey.type() == QVariant::Double && rightKey.type() == QVariant::Double)
            return leftKey.toDouble() < rightKey.toDouble();
        return QString::localeAwareCompare(leftKey.toString(), rightKey.toString()) < 0;
    }

private:
    int m_serialColumn;
    int m_sortColumn;
    int m_pinnedLastRow;
    Qt::SortOrder m_sortOrder;
};

// Filters the general sheet. Every condition is combined with AND: the
// standard-lord toggle, the role filter (the general must have played that
// role), the minimum-games threshold and the search text. With a role
// selected, the threshold applies to that role's own games column; without a
// role it applies to the total.
class GeneralFilterProxy : public StatsSortProxy
{
public:
    GeneralFilterProxy(int totalGamesColumn, int nameColumn, QObject *parent = nullptr)
        : StatsSortProxy(parent), m_totalGamesColumn(totalGamesColumn), m_nameColumn(nameColumn),
          m_roleColumn(-1), m_lordColumn(-1), m_minGames(0), m_standardLordOnly(false) {}

    void setSearch(const QString &text)
    {
        const QString trimmed = text.trimmed();
        if (trimmed == m_rawSearch)
            return;
        m_rawSearch = trimmed;
        invalidateFilter();
    }

    QString searchText() const { return m_rawSearch; }

    void setRoleColumn(int column)
    {
        m_roleColumn = column;
        invalidateFilter();
    }

    void setLordColumn(int column)
    {
        m_lordColumn = column;
        invalidateFilter();
    }

    void setStandardLordOnly(bool only)
    {
        if (only == m_standardLordOnly)
            return;
        m_standardLordOnly = only;
        invalidateFilter();
    }

    void setMinGames(int minGames)
    {
        m_minGames = minGames;
        invalidateFilter();
    }

    // Whether the proxy row's name column matches the given search text. Used
    // by the locate action, which searches even while the text filter is off.
    bool rowMatchesText(int proxyRow, const QString &text) const
    {
        const QModelIndex source = mapToSource(index(proxyRow, m_nameColumn));
        if (!source.isValid())
            return false;
        QStringList candidates = source.data(SearchKeyRole).toStringList();
        if (candidates.isEmpty())
            candidates << source.data(Qt::DisplayRole).toString();
        return searchCandidatesMatch(candidates, text);
    }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        const QAbstractItemModel *model = sourceModel();
        if (model == nullptr)
            return false;
        // The standard-lord column stores 1.0 for a lord and 0.0 otherwise.
        if (m_standardLordOnly) {
            if (m_lordColumn < 0
                || model->index(sourceRow, m_lordColumn, sourceParent).data(SortKeyRole).toDouble() <= 0.0)
                return false;
        }
        if (m_roleColumn >= 0) {
            const int roleGames = model->index(sourceRow, m_roleColumn, sourceParent).data(CountRole).toInt();
            if (m_minGames > 0 ? roleGames < m_minGames : roleGames <= 0)
                return false;
        } else if (m_minGames > 0) {
            const int totalGames = model->index(sourceRow, m_totalGamesColumn, sourceParent).data(CountRole).toInt();
            if (totalGames < m_minGames)
                return false;
        }
        if (!m_rawSearch.isEmpty()) {
            const QModelIndex name = model->index(sourceRow, m_nameColumn, sourceParent);
            QStringList candidates = name.data(SearchKeyRole).toStringList();
            if (candidates.isEmpty())
                candidates << name.data(Qt::DisplayRole).toString();
            if (!searchCandidatesMatch(candidates, m_rawSearch))
                return false;
        }
        return true;
    }

private:
    int m_totalGamesColumn;
    int m_nameColumn;
    int m_roleColumn;
    int m_lordColumn;
    int m_minGames;
    bool m_standardLordOnly;
    QString m_rawSearch;
};

// Locate button: a normal left click emits clicked() (next match); a right
// click calls onPreviousMatch (previous match) without also advancing.
class LocateButton : public QPushButton
{
public:
    explicit LocateButton(const QString &text, QWidget *parent = nullptr)
        : QPushButton(text, parent) {}

    std::function<void()> onPreviousMatch;

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::RightButton) {
            event->accept();
            return;
        }
        QPushButton::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::RightButton) {
            event->accept();
            if (rect().contains(event->pos()) && onPreviousMatch)
                onPreviousMatch();
            return;
        }
        QPushButton::mouseReleaseEvent(event);
    }
};

// Spreadsheet-style find: locate the matching row in the full (unfiltered)
// table, scroll it into view and select it. Repeated calls move to the next
// match; backward moves to the previous one.
bool locateMatchingRow(QTableView *view, GeneralFilterProxy *proxy, int nameColumn,
                       const QString &query, QLineEdit *searchEdit, bool backward = false)
{
    const QString trimmed = query.trimmed();
    if (trimmed.isEmpty())
        return false;
    proxy->setSearch(QString());
    const int rows = proxy->rowCount();
    const QModelIndex current = view->currentIndex();
    const int step = backward ? -1 : 1;
    int start = backward ? rows - 1 : 0;
    if (rows > 0 && current.isValid())
        start = ((current.row() + step) % rows + rows) % rows;
    for (int offset = 0; offset < rows; ++offset) {
        const int row = ((start + offset * step) % rows + rows) % rows;
        if (!proxy->rowMatchesText(row, trimmed))
            continue;
        view->selectRow(row);
        view->scrollTo(proxy->index(row, nameColumn), QAbstractItemView::PositionAtCenter);
        view->setFocus(Qt::OtherFocusReason);
        QToolTip::hideText();
        return true;
    }
    QToolTip::showText(searchEdit->mapToGlobal(QPoint(0, searchEdit->height())),
                       ReplayStatsResultDialog::tr("No matching row found."), searchEdit);
    return false;
}

// ---------- group table layout ----------

// The columns of the general sheet follow the reference table: English name,
// Chinese name, (standard lord for identity games,) pick rate, then one group
// per role (games, wins, win rate, role tendency) and a total group.
struct RoleColumnGroup
{
    QString role;
    QString title;
    int firstColumn;
};

struct GeneralTableLayout
{
    QString mode;
    int columnCount;
    int serialColumn;
    int nameColumn;
    int lordColumn;
    int pickRateColumn;
    QVector<RoleColumnGroup> roles;
    int totalGamesColumn;
    int totalWinsColumn;
    int totalRateColumn;

    GeneralTableLayout()
        : columnCount(0), serialColumn(0), nameColumn(1), lordColumn(-1), pickRateColumn(2),
          totalGamesColumn(0), totalWinsColumn(0), totalRateColumn(0) {}
};

QStringList roleKeysForMode(const QString &mode, const ReplayModeStats &stats)
{
    QStringList roles;
    if (mode == "03_1v2") {
        roles << "lord" << "rebel";
        return roles;
    }
    if (mode == "04_2v2") {
        roles << "loyalist" << "rebel";
        return roles;
    }
    if (isHegemonyMode(mode)) {
        roles << "wu" << "shu" << "qun" << "wei" << "careerist";
        return roles;
    }

    // Engine::getRoles() letters: Z lord, C loyalist, N renegade, F rebel.
    const QString pattern = Sanguosha->getRoles(mode);
    if (pattern.contains('Z'))
        roles << "lord";
    if (pattern.contains('C'))
        roles << "loyalist";
    if (pattern.contains('N'))
        roles << "renegade";
    if (pattern.contains('F'))
        roles << "rebel";

    if (roles.isEmpty()) {
        // Unknown mode key: fall back to whatever the counted games recorded.
        QSet<QString> seen;
        for (QMap<QString, ReplayGeneralTally>::const_iterator it = stats.generals.constBegin();
             it != stats.generals.constEnd(); ++it) {
            foreach (const QString &role, it.value().byRole.keys())
                seen.insert(role);
        }
        QStringList keys = seen.values();
        std::sort(keys.begin(), keys.end(), [](const QString &a, const QString &b) {
            const int orderA = roleOrder(a);
            const int orderB = roleOrder(b);
            if (orderA != orderB)
                return orderA < orderB;
            return a < b;
        });
        roles = keys;
    }
    return roles;
}

GeneralTableLayout buildGeneralLayout(const QString &mode, const ReplayModeStats &stats)
{
    GeneralTableLayout layout;
    layout.mode = mode;
    layout.serialColumn = 0;
    layout.nameColumn = 1;
    layout.lordColumn = isIdentityMode(mode) ? 3 : -1;
    layout.pickRateColumn = layout.lordColumn >= 0 ? 4 : 3;
    const QStringList roles = roleKeysForMode(mode, stats);
    int column = layout.pickRateColumn + 1;
    foreach (const QString &role, roles) {
        RoleColumnGroup group;
        group.role = role;
        group.title = roleLabel(mode, role);
        group.firstColumn = column;
        layout.roles.append(group);
        column += 4;
    }
    layout.totalGamesColumn = column;
    layout.totalWinsColumn = column + 1;
    layout.totalRateColumn = column + 2;
    layout.columnCount = column + 3;
    return layout;
}

struct HeaderGroup
{
    QString title;
    int firstColumn;
    int span;
};

void buildGeneralHeader(const GeneralTableLayout &layout, QVector<HeaderGroup> *groups, QStringList *subTitles)
{
    groups->clear();
    subTitles->clear();

    QStringList singles;
    singles << ReplayStatsResultDialog::tr("No.") << ReplayStatsResultDialog::tr("English Name")
            << ReplayStatsResultDialog::tr("Chinese Name");
    if (layout.lordColumn >= 0)
        singles << ReplayStatsResultDialog::tr("Standard Lord");
    // In hegemony each game fields 8 seats with up to 2 generals each, so
    // games / total games is the average number of appearances per game, not
    // the share of games in which the general appeared.
    if (isHegemonyMode(layout.mode))
        singles << ReplayStatsResultDialog::tr("Avg per Game");
    else
        singles << ReplayStatsResultDialog::tr("Pick Rate");
    for (int column = 0; column < singles.size(); ++column) {
        HeaderGroup group;
        group.title = singles.at(column);
        group.firstColumn = column;
        group.span = 1;
        groups->append(group);
        subTitles->append(QString());
    }

    for (int i = 0; i < layout.roles.size(); ++i) {
        const RoleColumnGroup &role = layout.roles.at(i);
        HeaderGroup group;
        group.title = role.title;
        group.firstColumn = role.firstColumn;
        group.span = 4;
        groups->append(group);
        subTitles->append(ReplayStatsResultDialog::tr("Games"));
        subTitles->append(ReplayStatsResultDialog::tr("Wins"));
        subTitles->append(ReplayStatsResultDialog::tr("Win Rate"));
        subTitles->append(ReplayStatsResultDialog::tr("Role Tendency"));
    }

    HeaderGroup total;
    total.title = ReplayStatsResultDialog::tr("Total");
    total.firstColumn = layout.totalGamesColumn;
    total.span = 3;
    groups->append(total);
    subTitles->append(ReplayStatsResultDialog::tr("Games"));
    subTitles->append(ReplayStatsResultDialog::tr("Wins"));
    subTitles->append(ReplayStatsResultDialog::tr("Win Rate"));
}

// ---------- grouped header view ----------

// A two-row header: the top row holds merged group titles (one cell per
// role) and the bottom row holds the sub-column titles, like the reference
// spreadsheet. Columns with a single header cell span both rows.
class GroupedHeaderView : public QHeaderView
{
public:
    explicit GroupedHeaderView(QWidget *parent = nullptr)
        : QHeaderView(Qt::Horizontal, parent), m_rowHeight(22)
    {
        setSectionsClickable(true);
        setHighlightSections(false);
        updateMetrics();
    }

    void setHeaderSpec(const QVector<HeaderGroup> &groups, const QStringList &subTitles)
    {
        m_groups = groups;
        m_subTitles = subTitles;
        updateMetrics();
        viewport()->update();
    }

    // Colours the titles of the role groups (column -> text colour).
    void setColumnColors(const QMap<int, QColor> &colors)
    {
        m_columnColors = colors;
        viewport()->update();
    }

    // Hover help per section; the general sheet explains every group this way.
    void setColumnToolTips(const QMap<int, QString> &tips)
    {
        m_columnTips = tips;
        viewport()->update();
    }

    void setDefaultToolTip(const QString &tip)
    {
        m_defaultTip = tip;
        setToolTip(tip);
    }

    QSize sizeHint() const override
    {
        return QSize(QHeaderView::sizeHint().width(), m_rowHeight * 2);
    }

protected:
    bool viewportEvent(QEvent *e) override
    {
        if (e->type() == QEvent::ToolTip) {
            QHelpEvent *help = static_cast<QHelpEvent *>(e);
            const int column = logicalIndexAt(help->pos());
            QString tip = (column >= 0) ? m_columnTips.value(column) : QString();
            if (tip.isEmpty())
                tip = m_defaultTip;
            if (tip.isEmpty())
                QToolTip::hideText();
            else
                QToolTip::showText(help->globalPos(), tip, this);
            return true;
        }
        return QHeaderView::viewportEvent(e);
    }
    QSize sectionSizeFromContents(int logicalIndex) const override
    {
        int width = 0;
        const QString subTitle = m_subTitles.value(logicalIndex);
        if (!subTitle.isEmpty())
            width = fontMetrics().boundingRect(subTitle).width() + 14;
        const HeaderGroup *group = groupOf(logicalIndex);
        if (group != nullptr) {
            const QFontMetrics boldMetrics(m_boldFont);
            const int share = (boldMetrics.boundingRect(group->title).width() + 14 + group->span - 1) / group->span;
            width = qMax(width, share);
        }
        if (isSortIndicatorShown() && sortIndicatorSection() == logicalIndex)
            width += 14;    // room for the sort arrow next to the title
        const QSize base = QHeaderView::sectionSizeFromContents(logicalIndex);
        return QSize(qMax(width, base.width()), m_rowHeight * 2);
    }

    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(viewport());
        const QPalette pal = palette();
        const QColor base = pal.color(QPalette::Button);
        const QColor band = base.lighter(106);
        const QColor line = pal.color(QPalette::Mid);
        const QColor textColor = pal.color(QPalette::ButtonText);
        const int fullHeight = viewport()->height();
        const int fullWidth = viewport()->width();
        const int topHeight = m_rowHeight;
        const int bottomHeight = fullHeight - topHeight;

        painter.fillRect(viewport()->rect(), base);

        for (int g = 0; g < m_groups.size(); ++g) {
            const HeaderGroup &group = m_groups.at(g);
            int x = 0;
            int width = 0;
            if (!visibleGroupGeometry(group, &x, &width))
                continue;
            const QRect fullRect(x, 0, width, fullHeight);
            const QColor groupColor = m_columnColors.value(group.firstColumn, textColor);

            if (group.span == 1) {
                const bool sorted = isSortIndicatorShown() && sortIndicatorSection() == group.firstColumn;
                painter.fillRect(fullRect, band);
                painter.setPen(textColor);
                painter.setFont(m_boldFont);
                const int right = sorted ? 18 : 6;
                const QRect textRect = fullRect.adjusted(6, 0, -right, 0);
                painter.drawText(textRect, Qt::AlignCenter,
                                 QFontMetrics(m_boldFont).elidedText(group.title, Qt::ElideRight, textRect.width()));
                if (sorted)
                    drawSortArrow(&painter, fullRect, sortIndicatorOrder());
                continue;
            }

            // Merged group title in the top row.
            const QRect topRect(x, 0, width, topHeight);
            painter.fillRect(topRect, band);
            painter.setPen(groupColor);
            painter.setFont(m_boldFont);
            painter.drawText(topRect, Qt::AlignCenter,
                             QFontMetrics(m_boldFont).elidedText(group.title, Qt::ElideRight, width - 8));

            // One cell per visible sub-column in the bottom row.
            int cellX = x;
            for (int c = 0; c < group.span; ++c) {
                const int column = group.firstColumn + c;
                if (isSectionHidden(column))
                    continue;
                const int cellWidth = sectionSize(column);
                const QRect cell(cellX, topHeight, cellWidth, bottomHeight);
                const bool sorted = isSortIndicatorShown() && sortIndicatorSection() == column;
                painter.setFont(font());
                painter.setPen(groupColor);
                const int right = sorted ? 18 : 4;
                const QRect textRect = cell.adjusted(4, 0, -right, 0);
                painter.drawText(textRect, Qt::AlignCenter,
                                 fontMetrics().elidedText(m_subTitles.value(column), Qt::ElideRight, textRect.width()));
                if (sorted)
                    drawSortArrow(&painter, cell, sortIndicatorOrder());
                cellX += cellWidth;
            }
        }

        // Grid lines: full-height lines between groups, a line under each
        // merged group title and lines between its sub-columns.
        painter.setPen(QPen(line));
        painter.drawLine(0, fullHeight - 1, fullWidth, fullHeight - 1);
        for (int g = 0; g < m_groups.size(); ++g) {
            const HeaderGroup &group = m_groups.at(g);
            int x = 0;
            int width = 0;
            if (!visibleGroupGeometry(group, &x, &width))
                continue;
            if (group.span > 1) {
                painter.drawLine(x, topHeight, x + width, topHeight);
                int cellX = x;
                for (int c = 0; c < group.span; ++c) {
                    const int column = group.firstColumn + c;
                    if (isSectionHidden(column))
                        continue;
                    const int cellWidth = sectionSize(column);
                    painter.drawLine(cellX, topHeight, cellX, fullHeight);
                    cellX += cellWidth;
                }
            }
            painter.drawLine(x, 0, x, fullHeight);
        }
        if (!m_groups.isEmpty()) {
            const HeaderGroup &last = m_groups.last();
            int x = 0;
            int width = 0;
            if (visibleGroupGeometry(last, &x, &width))
                painter.drawLine(x + width - 1, 0, x + width - 1, fullHeight);
        }
    }

private:
    void updateMetrics()
    {
        QFont boldFont = font();
        boldFont.setBold(true);
        m_boldFont = boldFont;
        m_rowHeight = qMax(22, fontMetrics().height() + 8);
        setFixedHeight(m_rowHeight * 2);
    }

    // Position and width of the visible part of a group. Hidden columns take
    // no room, so a group whose columns are all hidden reports false.
    bool visibleGroupGeometry(const HeaderGroup &group, int *x, int *width) const
    {
        *x = 0;
        *width = 0;
        for (int c = 0; c < group.span; ++c) {
            const int column = group.firstColumn + c;
            if (isSectionHidden(column))
                continue;
            if (*width == 0)
                *x = sectionViewportPosition(column);
            *width += sectionSize(column);
        }
        return *width > 0;
    }

    const HeaderGroup *groupOf(int column) const
    {
        for (int i = 0; i < m_groups.size(); ++i) {
            const HeaderGroup &group = m_groups.at(i);
            if (column >= group.firstColumn && column < group.firstColumn + group.span)
                return &group;
        }
        return nullptr;
    }

    void drawSortArrow(QPainter *painter, const QRect &cell, Qt::SortOrder order) const
    {
        const qreal cx = cell.right() - 10;
        const qreal cy = cell.center().y();
        const qreal half = 4;
        QPolygonF triangle;
        if (order == Qt::AscendingOrder) {
            triangle << QPointF(cx - half, cy + half) << QPointF(cx + half, cy + half) << QPointF(cx, cy - half + 1);
        } else {
            triangle << QPointF(cx - half, cy - half) << QPointF(cx + half, cy - half) << QPointF(cx, cy + half - 1);
        }
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(palette().color(QPalette::ButtonText));
        painter->drawPolygon(triangle);
        painter->restore();
    }

    QVector<HeaderGroup> m_groups;
    QStringList m_subTitles;
    QMap<int, QColor> m_columnColors;
    QMap<int, QString> m_columnTips;
    QString m_defaultTip;
    QFont m_boldFont;
    int m_rowHeight;
};

// ---------- item helpers and sheet models ----------

// Header that shows per-column hover help: the tooltip stored on the model's
// header item (Qt::ToolTipRole), falling back to one shared hint.
class ToolTipHeaderView : public QHeaderView
{
public:
    explicit ToolTipHeaderView(QWidget *parent = nullptr) : QHeaderView(Qt::Horizontal, parent) {}

    void setDefaultToolTip(const QString &tip)
    {
        m_defaultTip = tip;
        setToolTip(tip);
    }

protected:
    bool viewportEvent(QEvent *e) override
    {
        if (e->type() == QEvent::ToolTip) {
            QHelpEvent *help = static_cast<QHelpEvent *>(e);
            const int column = logicalIndexAt(help->pos());
            QString tip;
            if (column >= 0 && model() != nullptr)
                tip = model()->headerData(column, Qt::Horizontal, Qt::ToolTipRole).toString();
            if (tip.isEmpty())
                tip = m_defaultTip;
            if (tip.isEmpty())
                QToolTip::hideText();
            else
                QToolTip::showText(help->globalPos(), tip, this);
            return true;
        }
        return QHeaderView::viewportEvent(e);
    }

private:
    QString m_defaultTip;
};

void setHeaderToolTip(QStandardItemModel *model, int column, const QString &tip)
{
    QStandardItem *item = model->horizontalHeaderItem(column);
    if (item != nullptr)
        item->setToolTip(tip);
}

QStandardItem *makeTextItem(const QString &text, const QVariant &sortKey, const QColor &color = QColor())
{
    QStandardItem *item = new QStandardItem(text);
    item->setEditable(false);
    item->setData(sortKey, SortKeyRole);
    item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    if (color.isValid())
        item->setForeground(QBrush(color));
    return item;
}

QStandardItem *makeNumberItem(const QString &text, double sortKey, int count = -1, const QColor &color = QColor())
{
    QStandardItem *item = new QStandardItem(text);
    item->setEditable(false);
    item->setData(sortKey, SortKeyRole);
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    if (count >= 0)
        item->setData(count, CountRole);
    if (color.isValid())
        item->setForeground(QBrush(color));
    return item;
}

QStandardItem *makeRateItem(const QString &text, double sortKey, const QColor &color = QColor())
{
    return makeNumberItem(text, sortKey, -1, color);
}

// The source cell is a placeholder: StatsSortProxy supplies the visible row
// number, while the sort key holds the original order for restoring the
// default ranking when the serial header is clicked.
QStandardItem *makeSerialItem(int serial)
{
    QStandardItem *item = new QStandardItem(QString());
    item->setEditable(false);
    item->setData(static_cast<double>(serial), SortKeyRole);
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

QStandardItem *makeTotalSerialItem()
{
    QStandardItem *item = new QStandardItem(QString());
    item->setEditable(false);
    item->setData(1e9, SortKeyRole);
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

QString serialToolTip()
{
    return ReplayStatsResultDialog::tr("Row number in the table as currently shown; it updates when rows are searched, filtered or sorted.");
}

void setupStatsView(QTableView *view)
{
    ToolTipHeaderView *header = new ToolTipHeaderView(view);
    view->setHorizontalHeader(header);
    header->setDefaultToolTip(ReplayStatsResultDialog::tr("Click a column header to sort."));
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setAlternatingRowColors(true);
    view->setShowGrid(true);
    view->setWordWrap(false);
    view->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    view->setMinimumHeight(90);
    view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    view->verticalHeader()->setVisible(false);
    view->verticalHeader()->setDefaultSectionSize(qMax(22, view->fontMetrics().height() + 8));
    view->verticalHeader()->setMinimumSectionSize(18);
    view->horizontalHeader()->setHighlightSections(false);
}

QString totalRowText()
{
    return ReplayStatsResultDialog::tr("Total");
}

void fillCampModel(QStandardItemModel *model, const QString &mode, const ReplayModeStats &stats)
{
    model->clear();
    model->setColumnCount(6);
    model->setHorizontalHeaderLabels(QStringList() << ReplayStatsResultDialog::tr("No.")
                                                   << ReplayStatsResultDialog::tr("Identity")
                                                   << ReplayStatsResultDialog::tr("Games with Camp")
                                                   << ReplayStatsResultDialog::tr("Wins")
                                                   << ReplayStatsResultDialog::tr("Win Rate when Fielded")
                                                   << ReplayStatsResultDialog::tr("Share of All Games"));
    setHeaderToolTip(model, 0, serialToolTip());
    setHeaderToolTip(model, 1, ReplayStatsResultDialog::tr("Camp (identity or kingdom) the seats belong to; lord and loyalists are counted together."));
    setHeaderToolTip(model, 2, ReplayStatsResultDialog::tr("Decisive games in which this camp had at least one seat. The Total row sums the camp appearances."));
    setHeaderToolTip(model, 3, ReplayStatsResultDialog::tr("Games won by this camp."));
    setHeaderToolTip(model, 4, ReplayStatsResultDialog::tr("Wins ÷ games with this camp: the share of games this camp won when it appeared."));
    setHeaderToolTip(model, 5, ReplayStatsResultDialog::tr("Wins ÷ all decisive games of the mode: this camp's wins as a share of every counted game."));

    const QStringList camps = sortedCamps(mode, stats.camps);
    int totalWins = 0;
    int totalFielded = 0;
    for (int row = 0; row < camps.size(); ++row) {
        const QString camp = camps.at(row);
        const ReplayTally tally = stats.camps.value(camp);
        totalWins += tally.wins;
        totalFielded += tally.games;
        QList<QStandardItem *> items;
        items << makeSerialItem(row + 1);
        items << makeTextItem(campLabel(camp), static_cast<double>(campOrder(mode, camp)), campTextColor(camp));
        items << makeNumberItem(QString::number(tally.games), tally.games, tally.games);
        items << makeNumberItem(QString::number(tally.wins), tally.wins, tally.wins);
        items << makeRateItem(percentText(tally.wins, tally.games), ratioKey(tally.wins, tally.games));
        items << makeRateItem(percentText(tally.wins, stats.games), ratioKey(tally.wins, stats.games));
        model->appendRow(items);
    }

    // Total row: bold, always kept at the bottom by the proxy. Each column is
    // summed on its own terms so both denominators stay visible.
    QList<QStandardItem *> totalItems;
    totalItems << makeTotalSerialItem();
    totalItems << makeTextItem(totalRowText(), 1e9);
    totalItems << makeNumberItem(QString::number(totalFielded), totalFielded, totalFielded);
    totalItems << makeNumberItem(QString::number(totalWins), totalWins, totalWins);
    totalItems << makeRateItem(percentText(totalWins, totalFielded), ratioKey(totalWins, totalFielded));
    totalItems << makeRateItem(percentText(totalWins, stats.games), ratioKey(totalWins, stats.games));
    for (int c = 0; c < totalItems.size(); ++c) {
        QFont font = totalItems.at(c)->font();
        font.setBold(true);
        totalItems.at(c)->setFont(font);
    }
    model->appendRow(totalItems);
}

void fillGeneralModel(QStandardItemModel *model, const QString &mode, const ReplayModeStats &stats,
                      const GeneralTableLayout &layout)
{
    model->clear();
    model->setColumnCount(layout.columnCount);

    const QList<ReplayGeneralTally> generals = sortedGenerals(stats.generals);
    for (int row = 0; row < generals.size(); ++row) {
        const ReplayGeneralTally &tally = generals.at(row);
        const QString englishName = displayGeneralName(tally.name);
        const QString chineseName = chineseGeneralName(mode, tally.name);
        QList<QStandardItem *> items;

        items << makeSerialItem(row + 1);

        QStandardItem *idItem = makeTextItem(englishName, englishName.toLower());
        idItem->setData(GeneralNameSearch::candidates(tally.name), SearchKeyRole);
        items << idItem;

        items << makeTextItem(chineseName, chineseName.isEmpty() ? englishName.toLower() : chineseName);

        if (layout.lordColumn >= 0) {
            const bool lord = isStandardLord(tally.name);
            QStandardItem *lordItem = makeTextItem(lord ? QString::fromUtf8("○") : QString(), lord ? 1.0 : 0.0);
            lordItem->setTextAlignment(Qt::AlignCenter);
            items << lordItem;
        }

        if (isHegemonyMode(mode)) {
            // Average number of seats per game that fielded this general.
            const double perGame = stats.games > 0 ? static_cast<double>(tally.games) / stats.games : 0.0;
            items << makeNumberItem(QString::number(perGame, 'f', 2), perGame, tally.games);
        } else {
            items << makeNumberItem(percentText(tally.games, stats.games), ratioKey(tally.games, stats.games), tally.games);
        }

        for (int i = 0; i < layout.roles.size(); ++i) {
            const RoleColumnGroup &group = layout.roles.at(i);
            const ReplayTally roleTally = tally.byRole.value(group.role);
            const QColor color = roleTextColor(group.role);
            items << makeNumberItem(QString::number(roleTally.games), roleTally.games, roleTally.games, color);
            items << makeNumberItem(QString::number(roleTally.wins), roleTally.wins, roleTally.wins, color);
            items << makeRateItem(roleWinRateText(roleTally.wins, roleTally.games), ratioKey(roleTally.wins, roleTally.games), color);
            items << makeNumberItem(percentText(roleTally.games, tally.games), ratioKey(roleTally.games, tally.games),
                                    roleTally.games, color);
        }

        items << makeNumberItem(QString::number(tally.games), tally.games, tally.games);
        items << makeNumberItem(QString::number(tally.wins), tally.wins, tally.wins);
        items << makeNumberItem(percentText(tally.wins, tally.games), ratioKey(tally.wins, tally.games), tally.wins);

        model->appendRow(items);
    }
}

void fillHegemonySingleModel(QStandardItemModel *model, const QString &mode, const ReplayModeStats &stats)
{
    model->clear();
    model->setColumnCount(7);
    model->setHorizontalHeaderLabels(QStringList() << ReplayStatsResultDialog::tr("No.")
                                                   << ReplayStatsResultDialog::tr("English Name")
                                                   << ReplayStatsResultDialog::tr("Chinese Name")
                                                   << ReplayStatsResultDialog::tr("Main Faction")
                                                   << ReplayStatsResultDialog::tr("Games")
                                                   << ReplayStatsResultDialog::tr("Wins")
                                                   << ReplayStatsResultDialog::tr("Win Rate"));
    setHeaderToolTip(model, 0, serialToolTip());
    setHeaderToolTip(model, 1, ReplayStatsResultDialog::tr("Romaji name recorded in replays; the search box also accepts titles, aliases and pinyin."));
    setHeaderToolTip(model, 2, ReplayStatsResultDialog::tr("Chinese name from the current language pack."));
    setHeaderToolTip(model, 3, ReplayStatsResultDialog::tr("The faction this general was played as most often; its games and wins cover every faction it appeared as."));
    setHeaderToolTip(model, 4, ReplayStatsResultDialog::tr("Finished games in which this general appeared in a seat."));
    setHeaderToolTip(model, 5, ReplayStatsResultDialog::tr("Games in which this general's seat won."));
    setHeaderToolTip(model, 6, ReplayStatsResultDialog::tr("Wins ÷ games; a general that appeared but never won shows 0%."));

    const QList<ReplayGeneralTally> generals = sortedGenerals(stats.generals);
    for (int row = 0; row < generals.size(); ++row) {
        const ReplayGeneralTally &tally = generals.at(row);
        const QString englishName = displayGeneralName(tally.name);
        const QString chineseName = chineseGeneralName(mode, tally.name);
        const QString role = mainRoleOf(tally);
        const QColor color = roleTextColor(role);
        QList<QStandardItem *> items;

        items << makeSerialItem(row + 1);
        QStandardItem *idItem = makeTextItem(englishName, englishName.toLower());
        idItem->setData(GeneralNameSearch::candidates(tally.name), SearchKeyRole);
        items << idItem;
        items << makeTextItem(chineseName, chineseName.isEmpty() ? englishName.toLower() : chineseName);
        items << makeTextItem(roleLabel(mode, role), static_cast<double>(roleOrder(role)), color);
        items << makeNumberItem(QString::number(tally.games), tally.games, tally.games, color);
        items << makeNumberItem(QString::number(tally.wins), tally.wins, tally.wins, color);
        items << makeRateItem(percentText(tally.wins, tally.games), ratioKey(tally.wins, tally.games), color);
        model->appendRow(items);
    }
}

void fillHegemonyPairModel(QStandardItemModel *model, const QString &mode, const ReplayModeStats &stats)
{
    model->clear();
    model->setColumnCount(7);
    model->setHorizontalHeaderLabels(QStringList() << ReplayStatsResultDialog::tr("No.")
                                                   << ReplayStatsResultDialog::tr("English Combo")
                                                   << ReplayStatsResultDialog::tr("Chinese Combo")
                                                   << ReplayStatsResultDialog::tr("Main Faction")
                                                   << ReplayStatsResultDialog::tr("Games")
                                                   << ReplayStatsResultDialog::tr("Wins")
                                                   << ReplayStatsResultDialog::tr("Win Rate"));
    setHeaderToolTip(model, 0, serialToolTip());
    setHeaderToolTip(model, 1, ReplayStatsResultDialog::tr("Two generals held by the same seat in the same game; the search box also accepts titles, aliases and pinyin of either general."));
    setHeaderToolTip(model, 2, ReplayStatsResultDialog::tr("Chinese names of the two generals."));
    setHeaderToolTip(model, 3, ReplayStatsResultDialog::tr("The faction this combo was played as most often; its games and wins cover every faction it appeared as."));
    setHeaderToolTip(model, 4, ReplayStatsResultDialog::tr("Games in which one seat held exactly these two generals."));
    setHeaderToolTip(model, 5, ReplayStatsResultDialog::tr("Games in which a seat holding this combo won with its faction."));
    setHeaderToolTip(model, 6, ReplayStatsResultDialog::tr("Wins ÷ games; a combo that appeared but never won shows 0%."));

    const QList<ReplayPairTally> pairs = sortedPairs(stats.pairs);
    for (int row = 0; row < pairs.size(); ++row) {
        const ReplayPairTally &pair = pairs.at(row);
        const QString english = displayGeneralName(pair.first) + " + " + displayGeneralName(pair.second);
        const QString chinese = generalLabel(mode, pair.first) + " + " + generalLabel(mode, pair.second);
        const QString role = mainRoleOf(pair);
        const QColor color = roleTextColor(role);
        QList<QStandardItem *> items;

        items << makeSerialItem(row + 1);
        QStandardItem *idItem = makeTextItem(english, english.toLower());
        QStringList searchKeys = GeneralNameSearch::candidates(pair.first) + GeneralNameSearch::candidates(pair.second);
        searchKeys << english << chinese;
        idItem->setData(searchKeys, SearchKeyRole);
        items << idItem;
        items << makeTextItem(chinese, chinese);
        items << makeTextItem(roleLabel(mode, role), static_cast<double>(roleOrder(role)), color);
        items << makeNumberItem(QString::number(pair.games), pair.games, pair.games, color);
        items << makeNumberItem(QString::number(pair.wins), pair.wins, pair.wins, color);
        items << makeRateItem(percentText(pair.wins, pair.games), ratioKey(pair.wins, pair.games), color);
        model->appendRow(items);
    }
}

void fillVersionModel(QStandardItemModel *model, const QString &mode, const ReplayModeStats &allStats,
                      const QStringList &versionOrder, const QMap<QString, ReplayModeStats> &versions,
                      int sourceKind)
{
    const QStringList camps = sortedCamps(mode, allStats.camps);

    model->clear();
    model->setColumnCount(6 + camps.size() * 2);
    QStringList headers;
    headers << ReplayStatsResultDialog::tr("No.")
            << ReplayStatsResultDialog::tr("Version")
            << (sourceKind == 0 ? ReplayStatsResultDialog::tr("Replay Files") : ReplayStatsResultDialog::tr("Log Files"))
            << ReplayStatsResultDialog::tr("Games") << ReplayStatsResultDialog::tr("Draws")
            << ReplayStatsResultDialog::tr("Skipped");
    for (int column = 0; column < headers.size(); ++column)
        model->setHorizontalHeaderItem(column, new QStandardItem(headers.at(column)));
    setHeaderToolTip(model, 0, serialToolTip());
    for (int i = 0; i < camps.size(); ++i) {
        const QString camp = camps.at(i);
        QStandardItem *fieldedHeader = new QStandardItem(ReplayStatsResultDialog::tr("%1 Win Rate when Fielded").arg(campLabel(camp)));
        fieldedHeader->setTextAlignment(Qt::AlignCenter);
        fieldedHeader->setForeground(QBrush(campTextColor(camp)));
        fieldedHeader->setToolTip(ReplayStatsResultDialog::tr("Wins ÷ games of this version in which the camp appeared."));
        model->setHorizontalHeaderItem(6 + i * 2, fieldedHeader);
        QStandardItem *shareHeader = new QStandardItem(ReplayStatsResultDialog::tr("%1 Share of All Games").arg(campLabel(camp)));
        shareHeader->setTextAlignment(Qt::AlignCenter);
        shareHeader->setForeground(QBrush(campTextColor(camp)));
        shareHeader->setToolTip(ReplayStatsResultDialog::tr("Wins ÷ all decisive games of this version."));
        model->setHorizontalHeaderItem(6 + i * 2 + 1, shareHeader);
    }

    for (int row = 0; row < versionOrder.size(); ++row) {
        const QString version = versionOrder.at(row);
        const ReplayModeStats entry = versions.value(version);
        QList<QStandardItem *> items;
        // Ascending keeps the given order; clicking flips the order.
        items << makeSerialItem(row + 1);
        items << makeTextItem(versionLabel(version), static_cast<double>(row));
        items << makeNumberItem(QString::number(entry.files), entry.files, entry.files);
        items << makeNumberItem(QString::number(entry.games), entry.games, entry.games);
        items << makeNumberItem(QString::number(entry.draws), entry.draws, entry.draws);
        items << makeNumberItem(QString::number(entry.skipped), entry.skipped, entry.skipped);
        foreach (const QString &camp, camps) {
            const ReplayTally tally = entry.camps.value(camp);
            items << makeRateItem(percentText(tally.wins, tally.games), ratioKey(tally.wins, tally.games),
                                  campTextColor(camp));
            items << makeRateItem(percentText(tally.wins, entry.games), ratioKey(tally.wins, entry.games),
                                  campTextColor(camp));
        }
        model->appendRow(items);
    }
}

// ---------- CSV helpers ----------

QString csvField(const QString &text)
{
    QString value = text;
    if (value.contains(',') || value.contains('"') || value.contains('\n') || value.contains('\r')) {
        value.replace("\"", "\"\"");
        value = "\"" + value + "\"";
    }
    return value;
}

QString csvRow(const QStringList &fields)
{
    QStringList escaped;
    foreach (const QString &field, fields)
        escaped << csvField(field);
    return escaped.join(",") + "\r\n";
}

// The filter controls of a mode page, captured for exports so exported tables
// show exactly what the statistics window currently filters to.
struct ExportFilters
{
    QString generalSearch;
    QString generalRole;     // role key, empty = all roles
    int generalMinGames;
    bool generalLordOnly;
    QString singleSearch;
    QString pairSearch;

    ExportFilters() : generalMinGames(0), generalLordOnly(false) {}
};

bool passesGeneralExportFilter(const ReplayGeneralTally &tally, const ExportFilters &filter)
{
    if (!filter.generalRole.isEmpty()) {
        const int roleGames = tally.byRole.value(filter.generalRole).games;
        if (filter.generalMinGames > 0 ? roleGames < filter.generalMinGames : roleGames <= 0)
            return false;
    } else if (filter.generalMinGames > 0 && tally.games < filter.generalMinGames) {
        return false;
    }
    if (filter.generalLordOnly && !isStandardLord(tally.name))
        return false;
    const QString search = filter.generalSearch.trimmed();
    if (!search.isEmpty() && !searchCandidatesMatch(GeneralNameSearch::candidates(tally.name), search))
        return false;
    return true;
}

bool passesSingleExportFilter(const ReplayGeneralTally &tally, const QString &rawSearch)
{
    const QString search = rawSearch.trimmed();
    if (search.isEmpty())
        return true;
    return searchCandidatesMatch(GeneralNameSearch::candidates(tally.name), search);
}

bool passesPairExportFilter(const QString &mode, const ReplayPairTally &pair, const QString &rawSearch)
{
    const QString search = rawSearch.trimmed();
    if (search.isEmpty())
        return true;
    QStringList keys = GeneralNameSearch::candidates(pair.first) + GeneralNameSearch::candidates(pair.second);
    keys << (displayGeneralName(pair.first) + " + " + displayGeneralName(pair.second));
    keys << (generalLabel(mode, pair.first) + " + " + generalLabel(mode, pair.second));
    return searchCandidatesMatch(keys, search);
}

void appendCampCsv(QString *out, const QString &mode, const ReplayModeStats &stats)
{
    *out += csvRow(QStringList() << ReplayStatsResultDialog::tr("Identity") << ReplayStatsResultDialog::tr("Games with Camp")
                                 << ReplayStatsResultDialog::tr("Wins") << ReplayStatsResultDialog::tr("Win Rate when Fielded")
                                 << ReplayStatsResultDialog::tr("Share of All Games"));
    int totalWins = 0;
    int totalFielded = 0;
    foreach (const QString &camp, sortedCamps(mode, stats.camps)) {
        const ReplayTally tally = stats.camps.value(camp);
        totalWins += tally.wins;
        totalFielded += tally.games;
        *out += csvRow(QStringList() << campLabel(camp) << QString::number(tally.games) << QString::number(tally.wins)
                                     << percentText(tally.wins, tally.games) << percentText(tally.wins, stats.games));
    }
    *out += csvRow(QStringList() << totalRowText() << QString::number(totalFielded) << QString::number(totalWins)
                                 << percentText(totalWins, totalFielded) << percentText(totalWins, stats.games));
}

void appendGeneralCsv(QString *out, const QString &mode, const ReplayModeStats &stats,
                      const ExportFilters &filter)
{
    const GeneralTableLayout layout = buildGeneralLayout(mode, stats);
    const bool hegemony = isHegemonyMode(mode);
    QStringList header;
    header << ReplayStatsResultDialog::tr("English Name") << ReplayStatsResultDialog::tr("Chinese Name");
    if (layout.lordColumn >= 0)
        header << ReplayStatsResultDialog::tr("Standard Lord");
    header << (hegemony ? ReplayStatsResultDialog::tr("Avg per Game") : ReplayStatsResultDialog::tr("Pick Rate"));
    for (int i = 0; i < layout.roles.size(); ++i) {
        const QString prefix = layout.roles.at(i).title;
        header << prefix + "-" + ReplayStatsResultDialog::tr("Games") << prefix + "-" + ReplayStatsResultDialog::tr("Wins")
               << prefix + "-" + ReplayStatsResultDialog::tr("Win Rate")
               << prefix + "-" + ReplayStatsResultDialog::tr("Role Tendency");
    }
    const QString total = ReplayStatsResultDialog::tr("Total");
    header << total + "-" + ReplayStatsResultDialog::tr("Games") << total + "-" + ReplayStatsResultDialog::tr("Wins")
           << total + "-" + ReplayStatsResultDialog::tr("Win Rate");
    *out += csvRow(header);

    foreach (const ReplayGeneralTally &tally, sortedGenerals(stats.generals)) {
        if (!passesGeneralExportFilter(tally, filter))
            continue;
        QStringList row;
        row << displayGeneralName(tally.name) << chineseGeneralName(mode, tally.name);
        if (layout.lordColumn >= 0)
            row << (isStandardLord(tally.name) ? QString::fromUtf8("○") : QString());
        if (hegemony)
            row << QString::number(stats.games > 0 ? static_cast<double>(tally.games) / stats.games : 0.0, 'f', 2);
        else
            row << percentText(tally.games, stats.games);
        for (int i = 0; i < layout.roles.size(); ++i) {
            const ReplayTally roleTally = tally.byRole.value(layout.roles.at(i).role);
            row << QString::number(roleTally.games) << QString::number(roleTally.wins)
                << roleWinRateText(roleTally.wins, roleTally.games)
                << percentText(roleTally.games, tally.games);
        }
        row << QString::number(tally.games) << QString::number(tally.wins) << percentText(tally.wins, tally.games);
        *out += csvRow(row);
    }
}

// Hegemony only: single-general table and same-game two-general combos.
void appendHegemonyCsv(QString *out, const QString &mode, const ReplayModeStats &stats,
                       const ExportFilters &filter)
{
    *out += csvRow(QStringList() << ReplayStatsResultDialog::tr("English Name") << ReplayStatsResultDialog::tr("Chinese Name")
                                 << ReplayStatsResultDialog::tr("Main Faction") << ReplayStatsResultDialog::tr("Games")
                                 << ReplayStatsResultDialog::tr("Wins") << ReplayStatsResultDialog::tr("Win Rate"));
    foreach (const ReplayGeneralTally &tally, sortedGenerals(stats.generals)) {
        if (!passesSingleExportFilter(tally, filter.singleSearch))
            continue;
        const QString role = mainRoleOf(tally);
        *out += csvRow(QStringList() << displayGeneralName(tally.name) << chineseGeneralName(mode, tally.name) << roleLabel(mode, role)
                                     << QString::number(tally.games) << QString::number(tally.wins)
                                     << percentText(tally.wins, tally.games));
    }
    *out += "\r\n";

    *out += csvRow(QStringList() << ReplayStatsResultDialog::tr("English Combo") << ReplayStatsResultDialog::tr("Chinese Combo")
                                 << ReplayStatsResultDialog::tr("Main Faction") << ReplayStatsResultDialog::tr("Games")
                                 << ReplayStatsResultDialog::tr("Wins") << ReplayStatsResultDialog::tr("Win Rate"));
    foreach (const ReplayPairTally &pair, sortedPairs(stats.pairs)) {
        if (!passesPairExportFilter(mode, pair, filter.pairSearch))
            continue;
        *out += csvRow(QStringList() << (displayGeneralName(pair.first) + " + " + displayGeneralName(pair.second))
                                     << (generalLabel(mode, pair.first) + " + " + generalLabel(mode, pair.second))
                                     << roleLabel(mode, mainRoleOf(pair)) << QString::number(pair.games)
                                     << QString::number(pair.wins) << percentText(pair.wins, pair.games));
    }
}

// ---------- flat CSV and Excel export ----------

QString colorHex(const QColor &color)
{
    return color.name(QColor::HexRgb).mid(1).toUpper();
}

QString tintHex(const QColor &color, double colorShare)
{
    const int r = qRound(color.red() * colorShare + 255.0 * (1.0 - colorShare));
    const int g = qRound(color.green() * colorShare + 255.0 * (1.0 - colorShare));
    const int b = qRound(color.blue() * colorShare + 255.0 * (1.0 - colorShare));
    return colorHex(QColor(r, g, b));
}

struct XCell
{
    enum Kind { Text, Integer, Decimal, Percent };

    Kind kind;
    QString text;
    double value;
    QString fontColor;   // RRGGBB, empty = default text colour
    bool bold;
    int align;           // 0 auto, 1 left, 2 center, 3 right

    XCell() : kind(Text), value(0.0), bold(false), align(0) {}

    static XCell textCell(const QString &text)
    {
        XCell cell;
        cell.kind = Text;
        cell.text = text;
        return cell;
    }

    static XCell intCell(int value)
    {
        XCell cell;
        cell.kind = Integer;
        cell.value = value;
        return cell;
    }

    static XCell decimalCell(double value)
    {
        XCell cell;
        cell.kind = Decimal;
        cell.value = value;
        return cell;
    }

    // Blank when there is nothing to divide by, matching the on-screen tables.
    static XCell percentCell(int part, int whole)
    {
        if (whole <= 0)
            return XCell();
        XCell cell;
        cell.kind = Percent;
        cell.value = static_cast<double>(part) / whole;
        return cell;
    }
};

// A header group. span == 1 is a normal single header merged over the two
// header rows; span > 1 puts the title on the first row across span columns and
// the per-column sub headers (XSheet::header) on the second row.
struct XGroup
{
    QString title;
    int firstColumn;
    int span;
    QString headerFill;
    QString headerText;
    QString subFill;
    QString subText;

    XGroup() : firstColumn(0), span(1) {}
};

struct XSheet
{
    QString name;
    QString title;
    QStringList header;       // leaf header text per column
    QStringList headerFill;   // optional per-column header fill (single-row sheets)
    QStringList headerText;   // optional per-column header text colour
    QList<XGroup> groups;     // non-empty => grouped two-row header
    QList<QList<XCell> > rows;
    int totalRow;             // index into rows, -1 when none

    XSheet() : totalRow(-1) {}
};

const char *const kHeaderFill = "3B5876";
const char *const kHeaderText = "FFFFFF";
const char *const kTotalFill = "4F5B66";
const char *const kTotalSubFill = "E8ECF0";
const char *const kTotalSubText = "2F3A45";

XGroup singleGroup(const QString &title, int column)
{
    XGroup group;
    group.title = title;
    group.firstColumn = column;
    group.span = 1;
    group.headerFill = QString::fromLatin1(kHeaderFill);
    group.headerText = QString::fromLatin1(kHeaderText);
    return group;
}

void applyRoleGroupColors(XGroup *group, const QColor &color)
{
    group->headerFill = colorHex(color.darker(118));
    group->headerText = QString::fromLatin1("FFFFFF");
    group->subFill = tintHex(color, 0.16);
    group->subText = colorHex(color.darker(135));
}

void applyTotalGroupColors(XGroup *group)
{
    group->headerFill = QString::fromLatin1(kTotalFill);
    group->headerText = QString::fromLatin1(kHeaderText);
    group->subFill = QString::fromLatin1(kTotalSubFill);
    group->subText = QString::fromLatin1(kTotalSubText);
}

QList<XCell> totalRowCells(const QList<QString> &texts, const QList<int> &values, const QList<XCell> &extra)
{
    QList<XCell> row;
    row << XCell::textCell(texts.value(0));
    row[0].bold = true;
    row[0].align = 1;
    for (int i = 1; i < texts.size(); ++i) {
        if (i - 1 < values.size())
            row << XCell::intCell(values.at(i - 1));
        else
            row << extra.value(i - 1 - values.size());
        row.last().bold = true;
    }
    return row;
}

XSheet buildCampXSheet(const QString &mode, const ReplayModeStats &stats)
{
    XSheet sheet;
    sheet.title = modeTitle(mode) + " · " + ReplayStatsResultDialog::tr("Camp Win Rates");
    sheet.header << ReplayStatsResultDialog::tr("Identity") << ReplayStatsResultDialog::tr("Games with Camp")
                 << ReplayStatsResultDialog::tr("Wins") << ReplayStatsResultDialog::tr("Win Rate when Fielded")
                 << ReplayStatsResultDialog::tr("Share of All Games");
    int totalWins = 0;
    int totalFielded = 0;
    foreach (const QString &camp, sortedCamps(mode, stats.camps)) {
        const ReplayTally tally = stats.camps.value(camp);
        totalWins += tally.wins;
        totalFielded += tally.games;
        QList<XCell> row;
        XCell label = XCell::textCell(campLabel(camp));
        label.fontColor = colorHex(campTextColor(camp));
        label.bold = true;
        label.align = 1;
        row << label << XCell::intCell(tally.games) << XCell::intCell(tally.wins)
            << XCell::percentCell(tally.wins, tally.games) << XCell::percentCell(tally.wins, stats.games);
        sheet.rows << row;
    }
    sheet.totalRow = sheet.rows.size();
    QList<XCell> total;
    XCell totalLabel = XCell::textCell(totalRowText());
    totalLabel.bold = true;
    totalLabel.align = 1;
    total << totalLabel << XCell::intCell(totalFielded) << XCell::intCell(totalWins)
          << XCell::percentCell(totalWins, totalFielded) << XCell::percentCell(totalWins, stats.games);
    for (int i = 0; i < total.size(); ++i)
        total[i].bold = true;
    sheet.rows << total;
    return sheet;
}

XSheet buildGeneralXSheet(const QString &mode, const ReplayModeStats &stats, const ExportFilters &filter)
{
    const GeneralTableLayout layout = buildGeneralLayout(mode, stats);
    const bool hegemony = isHegemonyMode(mode);
    XSheet sheet;
    sheet.title = modeTitle(mode) + " · " + ReplayStatsResultDialog::tr("General Win Rates");
    sheet.header << ReplayStatsResultDialog::tr("English Name") << ReplayStatsResultDialog::tr("Chinese Name");
    int column = 0;
    sheet.groups << singleGroup(ReplayStatsResultDialog::tr("English Name"), column++);
    sheet.groups << singleGroup(ReplayStatsResultDialog::tr("Chinese Name"), column++);
    if (layout.lordColumn >= 0) {
        sheet.header << ReplayStatsResultDialog::tr("Standard Lord");
        sheet.groups << singleGroup(ReplayStatsResultDialog::tr("Standard Lord"), column++);
    }
    sheet.header << (hegemony ? ReplayStatsResultDialog::tr("Avg per Game") : ReplayStatsResultDialog::tr("Pick Rate"));
    sheet.groups << singleGroup(hegemony ? ReplayStatsResultDialog::tr("Avg per Game") : ReplayStatsResultDialog::tr("Pick Rate"),
                                column++);
    for (int i = 0; i < layout.roles.size(); ++i) {
        sheet.header << ReplayStatsResultDialog::tr("Games") << ReplayStatsResultDialog::tr("Wins")
                     << ReplayStatsResultDialog::tr("Win Rate") << ReplayStatsResultDialog::tr("Role Tendency");
        XGroup group;
        group.title = layout.roles.at(i).title;
        group.firstColumn = column;
        group.span = 4;
        applyRoleGroupColors(&group, roleTextColor(layout.roles.at(i).role));
        sheet.groups << group;
        column += 4;
    }
    const QString total = ReplayStatsResultDialog::tr("Total");
    sheet.header << ReplayStatsResultDialog::tr("Games") << ReplayStatsResultDialog::tr("Wins")
                 << ReplayStatsResultDialog::tr("Win Rate");
    XGroup totalGroup;
    totalGroup.title = total;
    totalGroup.firstColumn = column;
    totalGroup.span = 3;
    applyTotalGroupColors(&totalGroup);
    sheet.groups << totalGroup;
    column += 3;

    foreach (const ReplayGeneralTally &tally, sortedGenerals(stats.generals)) {
        if (!passesGeneralExportFilter(tally, filter))
            continue;
        QList<XCell> row;
        XCell english = XCell::textCell(displayGeneralName(tally.name));
        english.align = 1;
        XCell chinese = XCell::textCell(chineseGeneralName(mode, tally.name));
        chinese.align = 1;
        row << english << chinese;
        if (layout.lordColumn >= 0) {
            XCell mark = XCell::textCell(isStandardLord(tally.name) ? QString::fromUtf8("○") : QString());
            mark.align = 2;
            mark.bold = true;
            mark.fontColor = QString::fromLatin1("C2840E");
            row << mark;
        }
        if (hegemony)
            row << XCell::decimalCell(stats.games > 0 ? static_cast<double>(tally.games) / stats.games : 0.0);
        else
            row << XCell::percentCell(tally.games, stats.games);
        for (int i = 0; i < layout.roles.size(); ++i) {
            const QString hex = colorHex(roleTextColor(layout.roles.at(i).role));
            const ReplayTally roleTally = tally.byRole.value(layout.roles.at(i).role);
            XCell games = XCell::intCell(roleTally.games);
            XCell wins = XCell::intCell(roleTally.wins);
            XCell rate = XCell::percentCell(roleTally.wins, roleTally.games);
            XCell tendency = XCell::percentCell(roleTally.games, tally.games);
            games.fontColor = hex;
            wins.fontColor = hex;
            rate.fontColor = hex;
            tendency.fontColor = hex;
            row << games << wins << rate << tendency;
        }
        XCell totalGames = XCell::intCell(tally.games);
        XCell totalWins = XCell::intCell(tally.wins);
        XCell totalRate = XCell::percentCell(tally.wins, tally.games);
        totalGames.bold = true;
        totalWins.bold = true;
        totalRate.bold = true;
        row << totalGames << totalWins << totalRate;
        sheet.rows << row;
    }
    return sheet;
}

// Hegemony only: single generals, then same-game two-general combos.
XSheet buildHegemonySingleXSheet(const QString &mode, const ReplayModeStats &stats, const QString &rawSearch)
{
    XSheet sheet;
    sheet.title = modeTitle(mode) + " · " + ReplayStatsResultDialog::tr("Hegemony Single General Win Rates");
    sheet.header << ReplayStatsResultDialog::tr("English Name") << ReplayStatsResultDialog::tr("Chinese Name")
                 << ReplayStatsResultDialog::tr("Main Faction") << ReplayStatsResultDialog::tr("Games")
                 << ReplayStatsResultDialog::tr("Wins") << ReplayStatsResultDialog::tr("Win Rate");
    foreach (const ReplayGeneralTally &tally, sortedGenerals(stats.generals)) {
        if (!passesSingleExportFilter(tally, rawSearch))
            continue;
        const QString role = mainRoleOf(tally);
        QList<XCell> row;
        XCell english = XCell::textCell(displayGeneralName(tally.name));
        english.align = 1;
        XCell chinese = XCell::textCell(chineseGeneralName(mode, tally.name));
        chinese.align = 1;
        XCell faction = XCell::textCell(roleLabel(mode, role));
        faction.fontColor = colorHex(roleTextColor(role));
        faction.bold = true;
        faction.align = 2;
        row << english << chinese << faction << XCell::intCell(tally.games) << XCell::intCell(tally.wins)
            << XCell::percentCell(tally.wins, tally.games);
        sheet.rows << row;
    }
    return sheet;
}

XSheet buildHegemonyPairXSheet(const QString &mode, const ReplayModeStats &stats, const QString &rawSearch)
{
    XSheet sheet;
    sheet.title = modeTitle(mode) + " · " + ReplayStatsResultDialog::tr("Hegemony Combo Win Rates");
    sheet.header << ReplayStatsResultDialog::tr("English Combo") << ReplayStatsResultDialog::tr("Chinese Combo")
                 << ReplayStatsResultDialog::tr("Main Faction") << ReplayStatsResultDialog::tr("Games")
                 << ReplayStatsResultDialog::tr("Wins") << ReplayStatsResultDialog::tr("Win Rate");
    foreach (const ReplayPairTally &pair, sortedPairs(stats.pairs)) {
        if (!passesPairExportFilter(mode, pair, rawSearch))
            continue;
        const QString role = mainRoleOf(pair);
        QList<XCell> row;
        XCell english = XCell::textCell(displayGeneralName(pair.first) + " + " + displayGeneralName(pair.second));
        english.align = 1;
        XCell chinese = XCell::textCell(generalLabel(mode, pair.first) + " + " + generalLabel(mode, pair.second));
        chinese.align = 1;
        XCell faction = XCell::textCell(roleLabel(mode, role));
        faction.fontColor = colorHex(roleTextColor(role));
        faction.bold = true;
        faction.align = 2;
        row << english << chinese << faction << XCell::intCell(pair.games) << XCell::intCell(pair.wins)
            << XCell::percentCell(pair.wins, pair.games);
        sheet.rows << row;
    }
    return sheet;
}

XSheet buildVersionXSheet(const QString &mode, const ReplayModeStats &stats,
                          const QMap<QString, ReplayModeStats> &versions, const QString &fileCountLabel)
{
    XSheet sheet;
    sheet.title = modeTitle(mode) + " · " + ReplayStatsResultDialog::tr("Version Comparison");
    const QStringList camps = sortedCamps(mode, stats.camps);
    sheet.header << ReplayStatsResultDialog::tr("Version") << fileCountLabel << ReplayStatsResultDialog::tr("Games")
                 << ReplayStatsResultDialog::tr("Draws") << ReplayStatsResultDialog::tr("Skipped");
    for (int c = 0; c < 5; ++c) {
        sheet.headerFill << QString::fromLatin1(kHeaderFill);
        sheet.headerText << QString::fromLatin1(kHeaderText);
    }
    foreach (const QString &camp, camps) {
        const QString fill = colorHex(campTextColor(camp).darker(118));
        const QString text = QString::fromLatin1(kHeaderText);
        sheet.header << ReplayStatsResultDialog::tr("%1 Win Rate when Fielded").arg(campLabel(camp))
                     << ReplayStatsResultDialog::tr("%1 Share of All Games").arg(campLabel(camp));
        sheet.headerFill << fill << fill;
        sheet.headerText << text << text;
    }
    const QStringList versionOrder = sortedVersions(versions);
    foreach (const QString &version, versionOrder) {
        const ReplayModeStats entry = versions.value(version);
        QList<XCell> row;
        XCell versionCell = XCell::textCell(versionLabel(version));
        versionCell.bold = true;
        row << versionCell << XCell::intCell(entry.files) << XCell::intCell(entry.games)
            << XCell::intCell(entry.draws) << XCell::intCell(entry.skipped);
        foreach (const QString &camp, camps) {
            const QString hex = colorHex(campTextColor(camp));
            const ReplayTally tally = entry.camps.value(camp);
            XCell fielded = XCell::percentCell(tally.wins, tally.games);
            XCell share = XCell::percentCell(tally.wins, entry.games);
            fielded.fontColor = hex;
            share.fontColor = hex;
            row << fielded << share;
        }
        sheet.rows << row;
    }
    return sheet;
}

// --- style registry and minimal stored (uncompressed) ZIP writer for .xlsx ---

class XlsxStyles
{
public:
    XlsxStyles();

    int font(bool bold, const QString &color, double size = 10.0);
    int fill(const QString &rgb);
    int border(int kind);
    int xf(int fontId, int fillId, int borderId, int numFmt, int halign);

    QString toXml() const;

private:
    struct FontSpec { double size; bool bold; QString color; };
    struct XfSpec { int font; int fill; int border; int numFmt; int halign; };

    QList<FontSpec> m_fonts;
    QMap<QString, int> m_fontIndex;
    QList<QString> m_fills;      // RRGGBB; entry 1 is the reserved gray125 pattern
    QMap<QString, int> m_fillIndex;
    QList<int> m_borders;
    QList<XfSpec> m_xfs;
    QMap<QString, int> m_xfIndex;
};

XlsxStyles::XlsxStyles()
{
    FontSpec base;
    base.size = 10.0;
    base.bold = false;
    m_fonts << base;
    m_fontIndex.insert(QString::fromLatin1("0|"), 0);

    m_fills << QString();
    m_fills << QString::fromLatin1("gray125");
    m_fillIndex.insert(QString::fromLatin1("none"), 0);

    m_borders << 0;

    XfSpec xf0;
    xf0.font = 0;
    xf0.fill = 0;
    xf0.border = 0;
    xf0.numFmt = 0;
    xf0.halign = 0;
    m_xfs << xf0;
    m_xfIndex.insert(QString::fromLatin1("0|0|0|0|0"), 0);
}

int XlsxStyles::font(bool bold, const QString &color, double size)
{
    const QString key = QString("%1|%2|%3").arg(bold ? 1 : 0).arg(size).arg(color);
    const QMap<QString, int>::const_iterator it = m_fontIndex.constFind(key);
    if (it != m_fontIndex.constEnd())
        return it.value();
    FontSpec spec;
    spec.size = size;
    spec.bold = bold;
    spec.color = color;
    m_fonts << spec;
    const int id = m_fonts.size() - 1;
    m_fontIndex.insert(key, id);
    return id;
}

int XlsxStyles::fill(const QString &rgb)
{
    const QString key = rgb.isEmpty() ? QString::fromLatin1("none") : rgb;
    const QMap<QString, int>::const_iterator it = m_fillIndex.constFind(key);
    if (it != m_fillIndex.constEnd())
        return it.value();
    m_fills << rgb;
    const int id = m_fills.size() - 1;
    m_fillIndex.insert(key, id);
    return id;
}

int XlsxStyles::border(int kind)
{
    const int existing = m_borders.indexOf(kind);
    if (existing >= 0)
        return existing;
    m_borders << kind;
    return m_borders.size() - 1;
}

int XlsxStyles::xf(int fontId, int fillId, int borderId, int numFmt, int halign)
{
    const QString key = QString("%1|%2|%3|%4|%5").arg(fontId).arg(fillId).arg(borderId).arg(numFmt).arg(halign);
    const QMap<QString, int>::const_iterator it = m_xfIndex.constFind(key);
    if (it != m_xfIndex.constEnd())
        return it.value();
    XfSpec spec;
    spec.font = fontId;
    spec.fill = fillId;
    spec.border = borderId;
    spec.numFmt = numFmt;
    spec.halign = halign;
    m_xfs << spec;
    const int id = m_xfs.size() - 1;
    m_xfIndex.insert(key, id);
    return id;
}

QString XlsxStyles::toXml() const
{
    QString xml = QString::fromLatin1("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<styleSheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">");

    xml += QString("<fonts count=\"%1\">").arg(m_fonts.size());
    for (int i = 0; i < m_fonts.size(); ++i) {
        const FontSpec &font = m_fonts.at(i);
        xml += QString::fromLatin1("<font>");
        if (font.bold)
            xml += QString::fromLatin1("<b/>");
        xml += QString("<sz val=\"%1\"/>").arg(font.size);
        if (!font.color.isEmpty())
            xml += QString("<color rgb=\"FF%1\"/>").arg(font.color);
        xml += QString::fromLatin1("<name val=\"Microsoft YaHei\"/><family val=\"2\"/></font>");
    }
    xml += QString::fromLatin1("</fonts>");

    xml += QString("<fills count=\"%1\">").arg(m_fills.size());
    for (int i = 0; i < m_fills.size(); ++i) {
        if (i == 0)
            xml += QString::fromLatin1("<fill><patternFill patternType=\"none\"/></fill>");
        else if (i == 1)
            xml += QString::fromLatin1("<fill><patternFill patternType=\"gray125\"/></fill>");
        else
            xml += QString("<fill><patternFill patternType=\"solid\"><fgColor rgb=\"FF%1\"/><bgColor indexed=\"64\"/></patternFill></fill>")
                       .arg(m_fills.at(i));
    }
    xml += QString::fromLatin1("</fills>");

    xml += QString("<borders count=\"%1\">").arg(m_borders.size());
    for (int i = 0; i < m_borders.size(); ++i) {
        const int kind = m_borders.at(i);
        if (kind == 0) {
            xml += QString::fromLatin1("<border><left/><right/><top/><bottom/><diagonal/></border>");
        } else if (kind == 1) {
            xml += QString::fromLatin1(
                "<border><left style=\"thin\"><color rgb=\"FFD5DCE3\"/></left>"
                "<right style=\"thin\"><color rgb=\"FFD5DCE3\"/></right>"
                "<top style=\"thin\"><color rgb=\"FFD5DCE3\"/></top>"
                "<bottom style=\"thin\"><color rgb=\"FFD5DCE3\"/></bottom><diagonal/></border>");
        } else {
            xml += QString::fromLatin1(
                "<border><left style=\"thin\"><color rgb=\"FFD5DCE3\"/></left>"
                "<right style=\"thin\"><color rgb=\"FFD5DCE3\"/></right>"
                "<top style=\"medium\"><color rgb=\"FF7C8B9A\"/></top>"
                "<bottom style=\"thin\"><color rgb=\"FFD5DCE3\"/></bottom><diagonal/></border>");
        }
    }
    xml += QString::fromLatin1("</borders>");

    xml += QString::fromLatin1("<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/></cellStyleXfs>");

    xml += QString("<cellXfs count=\"%1\">").arg(m_xfs.size());
    for (int i = 0; i < m_xfs.size(); ++i) {
        const XfSpec &xfSpec = m_xfs.at(i);
        xml += QString("<xf numFmtId=\"%1\" fontId=\"%2\" fillId=\"%3\" borderId=\"%4\" xfId=\"0\"")
                   .arg(xfSpec.numFmt).arg(xfSpec.font).arg(xfSpec.fill).arg(xfSpec.border);
        if (xfSpec.font != 0)
            xml += QString::fromLatin1(" applyFont=\"1\"");
        if (xfSpec.fill != 0)
            xml += QString::fromLatin1(" applyFill=\"1\"");
        if (xfSpec.border != 0)
            xml += QString::fromLatin1(" applyBorder=\"1\"");
        if (xfSpec.numFmt != 0)
            xml += QString::fromLatin1(" applyNumberFormat=\"1\"");
        if (xfSpec.halign != 0) {
            const char *horizontal = "left";
            if (xfSpec.halign == 2)
                horizontal = "center";
            else if (xfSpec.halign == 3)
                horizontal = "right";
            xml += QString::fromLatin1(" applyAlignment=\"1\">");
            xml += QString("<alignment horizontal=\"%1\" vertical=\"center\"/></xf>").arg(QString::fromLatin1(horizontal));
        } else {
            xml += QString::fromLatin1("/>");
        }
    }
    xml += QString::fromLatin1("</cellXfs>");
    xml += QString::fromLatin1("<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles>");
    xml += QString::fromLatin1("</styleSheet>");
    return xml;
}

quint32 xlsxCrc32(const QByteArray &data)
{
    static quint32 table[256];
    static bool ready = false;
    if (!ready) {
        for (quint32 i = 0; i < 256; ++i) {
            quint32 c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        ready = true;
    }
    quint32 crc = 0xFFFFFFFFu;
    for (int i = 0; i < data.size(); ++i)
        crc = table[(crc ^ static_cast<unsigned char>(data.at(i))) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

void appendLe16(QByteArray &out, quint16 value)
{
    out.append(static_cast<char>(value & 0xFF));
    out.append(static_cast<char>((value >> 8) & 0xFF));
}

void appendLe32(QByteArray &out, quint32 value)
{
    out.append(static_cast<char>(value & 0xFF));
    out.append(static_cast<char>((value >> 8) & 0xFF));
    out.append(static_cast<char>((value >> 16) & 0xFF));
    out.append(static_cast<char>((value >> 24) & 0xFF));
}

typedef QPair<QString, QByteArray> ZipEntry;

QByteArray makeStoredZip(const QList<ZipEntry> &files)
{
    QByteArray out;
    QList<quint32> offsets;
    foreach (const ZipEntry &file, files) {
        const QByteArray name = file.first.toUtf8();
        const QByteArray data = file.second;
        const quint32 crc = xlsxCrc32(data);
        offsets << static_cast<quint32>(out.size());
        appendLe32(out, 0x04034b50u);
        appendLe16(out, 20);
        appendLe16(out, 0);
        appendLe16(out, 0);
        appendLe16(out, 0);
        appendLe16(out, 0x0021);
        appendLe32(out, crc);
        appendLe32(out, static_cast<quint32>(data.size()));
        appendLe32(out, static_cast<quint32>(data.size()));
        appendLe16(out, static_cast<quint16>(name.size()));
        appendLe16(out, 0);
        out.append(name);
        out.append(data);
    }
    const quint32 centralStart = static_cast<quint32>(out.size());
    QByteArray central;
    for (int i = 0; i < files.size(); ++i) {
        const QByteArray name = files.at(i).first.toUtf8();
        const QByteArray data = files.at(i).second;
        const quint32 crc = xlsxCrc32(data);
        appendLe32(central, 0x02014b50u);
        appendLe16(central, 20);
        appendLe16(central, 20);
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe16(central, 0x0021);
        appendLe32(central, crc);
        appendLe32(central, static_cast<quint32>(data.size()));
        appendLe32(central, static_cast<quint32>(data.size()));
        appendLe16(central, static_cast<quint16>(name.size()));
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe16(central, 0);
        appendLe32(central, 0);
        appendLe32(central, offsets.at(i));
        central.append(name);
    }
    out.append(central);
    appendLe32(out, 0x06054b50u);
    appendLe16(out, 0);
    appendLe16(out, 0);
    appendLe16(out, static_cast<quint16>(files.size()));
    appendLe16(out, static_cast<quint16>(files.size()));
    appendLe32(out, static_cast<quint32>(central.size()));
    appendLe32(out, centralStart);
    appendLe16(out, 0);
    return out;
}

QString xlsxEscape(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for (int i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        const ushort u = ch.unicode();
        if (u < 0x20 && u != '\t' && u != '\n' && u != '\r')
            continue;
        switch (u) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        default: out += ch; break;
        }
    }
    return out;
}

QString xlsxColumnName(int column)
{
    QString name;
    int n = column + 1;
    while (n > 0) {
        const int rem = (n - 1) % 26;
        name.prepend(QChar('A' + rem));
        n = (n - 1) / 26;
    }
    return name;
}

QString sanitizeSheetName(const QString &name)
{
    QString result = name;
    const QString forbidden = "\\/?*[]:";
    for (int i = 0; i < result.size(); ++i) {
        if (forbidden.contains(result.at(i)))
            result[i] = QChar(' ');
    }
    result = result.trimmed();
    if (result.isEmpty())
        result = QString::fromLatin1("Sheet");
    if (result.size() > 31)
        result = result.left(31);
    return result;
}

int displayWidth(const QString &text)
{
    int width = 0;
    for (int i = 0; i < text.size(); ++i)
        width += text.at(i).unicode() >= 0x1100 ? 2 : 1;
    return width;
}

QString xlsxTextCellXml(const QString &ref, int style, const QString &text)
{
    return QString("<c r=\"%1\" s=\"%2\" t=\"inlineStr\"><is><t xml:space=\"preserve\">%3</t></is></c>")
        .arg(ref).arg(style).arg(xlsxEscape(text));
}

QString xlsxNumberCellXml(const QString &ref, int style, const QString &number)
{
    return QString("<c r=\"%1\" s=\"%2\"><v>%3</v></c>").arg(ref).arg(style).arg(number);
}

QByteArray xlsxSheetXml(const XSheet &sheet, XlsxStyles *styles)
{
    const int columns = sheet.header.size();
    const bool grouped = !sheet.groups.isEmpty();
    const int headerRows = grouped ? 2 : 1;
    const int dataStart = 2 + headerRows;   // row 1 is the title row
    const QString lastColumn = xlsxColumnName(columns - 1);

    // Column widths from header and cell text.
    QVector<int> widths(columns, 8);
    for (int c = 0; c < columns; ++c) {
        int width = displayWidth(sheet.header.value(c));
        if (grouped) {
            foreach (const XGroup &group, sheet.groups) {
                if (group.firstColumn == c && group.span == 1)
                    width = qMax(width, displayWidth(group.title));
            }
        }
        widths[c] = width;
    }
    foreach (const QList<XCell> &row, sheet.rows) {
        for (int c = 0; c < columns && c < row.size(); ++c) {
            const XCell &cell = row.at(c);
            int width = 8;
            if (cell.kind == XCell::Text)
                width = displayWidth(cell.text);
            else if (cell.kind == XCell::Decimal)
                width = 7;
            if (width > widths[c])
                widths[c] = width;
        }
    }

    // Styles.
    const int titleStyle = styles->xf(styles->font(true, QString::fromLatin1("FFFFFF"), 13.0),
                                      styles->fill(QString::fromLatin1("2B4057")), 0, 0, 2);
    const int dataBorder = styles->border(1);
    const int totalBorder = styles->border(2);
    const QString bandFillColor = QString::fromLatin1("F6F9FC");
    const QString totalFillColor = QString::fromLatin1("EEF3F8");

    QString xml;
    xml += QString::fromLatin1("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n");
    xml += QString::fromLatin1("<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">");
    xml += QString("<sheetViews><sheetView workbookViewId=\"0\"><pane ySplit=\"%1\" topLeftCell=\"A%2\" activePane=\"bottomLeft\" state=\"frozen\"/>"
                   "<selection pane=\"bottomLeft\" activeCell=\"A%2\" sqref=\"A%2\"/></sheetView></sheetViews>")
               .arg(dataStart - 1).arg(dataStart);
    xml += QString::fromLatin1("<cols>");
    for (int c = 0; c < columns; ++c) {
        int width = widths.at(c) + 2;
        if (width < 8)
            width = 8;
        if (width > 42)
            width = 42;
        xml += QString("<col min=\"%1\" max=\"%1\" width=\"%2\" customWidth=\"1\"/>").arg(c + 1).arg(width);
    }
    xml += QString::fromLatin1("</cols><sheetData>");

    QStringList merges;

    // Title row.
    xml += QString("<row r=\"1\" ht=\"27\" customHeight=\"1\">");
    xml += xlsxTextCellXml(QString::fromLatin1("A1"), titleStyle, sheet.title);
    xml += QString::fromLatin1("</row>");
    merges << (QString::fromLatin1("A1:") + lastColumn + QString::number(1));

    if (grouped) {
        // Row 2: group titles (single columns merged vertically over both rows).
        xml += QString("<row r=\"2\" ht=\"22\" customHeight=\"1\">");
        for (int g = 0; g < sheet.groups.size(); ++g) {
            const XGroup &group = sheet.groups.at(g);
            const QString fill = group.headerFill.isEmpty() ? QString::fromLatin1(kHeaderFill) : group.headerFill;
            const QString text = group.headerText.isEmpty() ? QString::fromLatin1(kHeaderText) : group.headerText;
            const int style = styles->xf(styles->font(true, text), styles->fill(fill), dataBorder, 0, 2);
            xml += xlsxTextCellXml(xlsxColumnName(group.firstColumn) + QString::number(2), style, group.title);
            if (group.span > 1) {
                const QString first = xlsxColumnName(group.firstColumn);
                const QString last = xlsxColumnName(group.firstColumn + group.span - 1);
                merges << (first + QString::fromLatin1("2:") + last + QString::fromLatin1("2"));
            } else {
                const QString column = xlsxColumnName(group.firstColumn);
                merges << (column + QString::fromLatin1("2:") + column + QString::fromLatin1("3"));
            }
        }
        xml += QString::fromLatin1("</row>");

        // Row 3: sub headers of the grouped columns.
        xml += QString("<row r=\"3\" ht=\"19\" customHeight=\"1\">");
        for (int g = 0; g < sheet.groups.size(); ++g) {
            const XGroup &group = sheet.groups.at(g);
            if (group.span <= 1)
                continue;
            const QString subFill = group.subFill.isEmpty() ? QString::fromLatin1(kTotalSubFill) : group.subFill;
            const QString subText = group.subText.isEmpty() ? QString::fromLatin1(kTotalSubText) : group.subText;
            const int style = styles->xf(styles->font(true, subText), styles->fill(subFill), dataBorder, 0, 2);
            for (int k = 0; k < group.span && group.firstColumn + k < columns; ++k) {
                const int c = group.firstColumn + k;
                xml += xlsxTextCellXml(xlsxColumnName(c) + QString::number(3), style, sheet.header.value(c));
            }
        }
        xml += QString::fromLatin1("</row>");
    } else {
        xml += QString("<row r=\"2\" ht=\"22\" customHeight=\"1\">");
        for (int c = 0; c < columns; ++c) {
            const QString fill = sheet.headerFill.value(c, QString::fromLatin1(kHeaderFill));
            const QString text = sheet.headerText.value(c, QString::fromLatin1(kHeaderText));
            const int style = styles->xf(styles->font(true, text), styles->fill(fill), dataBorder, 0, 2);
            xml += xlsxTextCellXml(xlsxColumnName(c) + QString::number(2), style, sheet.header.value(c));
        }
        xml += QString::fromLatin1("</row>");
    }

    // Data rows.
    for (int r = 0; r < sheet.rows.size(); ++r) {
        const int rowNumber = dataStart + r;
        const bool isTotal = (r == sheet.totalRow);
        const bool band = !isTotal && (r % 2) == 1;
        xml += QString("<row r=\"%1\" ht=\"19\" customHeight=\"1\">").arg(rowNumber);
        const QList<XCell> &row = sheet.rows.at(r);
        for (int c = 0; c < row.size() && c < columns; ++c) {
            const XCell &cell = row.at(c);
            if (cell.kind == XCell::Text && cell.text.isEmpty())
                continue;
            const bool bold = cell.bold || isTotal;
            int numFmt = 0;
            int halign = cell.align;
            QString number;
            if (cell.kind == XCell::Integer) {
                numFmt = 3;   // #,##0
                number = QString::number(static_cast<qint64>(cell.value));
            } else if (cell.kind == XCell::Decimal) {
                numFmt = 2;   // 0.00
                number = QString::number(cell.value, 'f', 2);
            } else if (cell.kind == XCell::Percent) {
                numFmt = 10;  // 0.00%
                number = QString::number(cell.value, 'g', 12);
            }
            if (halign == 0)
                halign = (cell.kind == XCell::Text) ? 1 : 3;
            const QString fillColor = isTotal ? totalFillColor : (band ? bandFillColor : QString());
            const int style = styles->xf(styles->font(bold, cell.fontColor), styles->fill(fillColor),
                                         isTotal ? totalBorder : dataBorder, numFmt, halign);
            const QString ref = xlsxColumnName(c) + QString::number(rowNumber);
            if (cell.kind == XCell::Text)
                xml += xlsxTextCellXml(ref, style, cell.text);
            else
                xml += xlsxNumberCellXml(ref, style, number);
        }
        xml += QString::fromLatin1("</row>");
    }
    xml += QString::fromLatin1("</sheetData>");

    // Filter buttons on the header row so Excel / WPS users can filter the
    // rows themselves. The total row stays outside the range so filtering
    // never hides it.
    int filterLastRow = dataStart + sheet.rows.size() - 1;
    if (sheet.totalRow >= 0 && sheet.totalRow == sheet.rows.size() - 1)
        filterLastRow -= 1;
    if (filterLastRow >= dataStart) {
        xml += QString("<autoFilter ref=\"A2:%1%2\"/>").arg(lastColumn).arg(filterLastRow);
    }

    xml += QString("<mergeCells count=\"%1\">").arg(merges.size());
    foreach (const QString &range, merges)
        xml += QString("<mergeCell ref=\"%1\"/>").arg(range);
    xml += QString::fromLatin1("</mergeCells>");
    xml += QString::fromLatin1("</worksheet>");
    return xml.toUtf8();
}

// ---------- sheet widgets ----------

class CampSheet : public QWidget
{
public:
    explicit CampSheet(const QString &mode, QWidget *parent = nullptr) : QWidget(parent), m_mode(mode)
    {
        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 6, 0, 0);

        m_model = new QStandardItemModel(this);
        m_model->setColumnCount(6);
        m_proxy = new StatsSortProxy(this);
        m_proxy->setSourceModel(m_model);

        m_view = new QTableView(this);
        m_view->setObjectName("campTable");
        setupStatsView(m_view);
        m_view->setModel(m_proxy);
        m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        m_view->verticalHeader()->setDefaultSectionSize(qMax(28, m_view->fontMetrics().height() + 12));
        m_view->setSortingEnabled(true);
        m_view->sortByColumn(0, Qt::AscendingOrder);
        layout->addWidget(m_view, 1);
    }

    void setStats(const ReplayModeStats &stats)
    {
        fillCampModel(m_model, m_mode, stats);
        m_proxy->setPinnedLastRow(m_model->rowCount() - 1);
        // Sort directly: the indicator already has this column/order, so
        // QTableView::sortByColumn would skip the re-sort after the refill.
        m_proxy->sort(m_view->horizontalHeader()->sortIndicatorSection(),
                      m_view->horizontalHeader()->sortIndicatorOrder());
    }

private:
    QString m_mode;
    QStandardItemModel *m_model;
    StatsSortProxy *m_proxy;
    QTableView *m_view;
};

// Spin box for the filter bar: Enter commits the typed value and is consumed
// here, so it never reaches the dialog and closes it through its default button.
class StatsSpinBox : public QSpinBox
{
public:
    explicit StatsSpinBox(QWidget *parent = nullptr) : QSpinBox(parent) {}

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            interpretText();
            event->accept();
            return;
        }
        QSpinBox::keyPressEvent(event);
    }
};

class GeneralSheet : public QWidget
{
public:
    explicit GeneralSheet(const QString &mode, QWidget *parent = nullptr)
        : QWidget(parent), m_mode(mode), m_lordCheck(nullptr)
    {
        m_layout = buildGeneralLayout(mode, ReplayModeStats());

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 6, 0, 0);
        layout->setSpacing(4);

        QHBoxLayout *tools = new QHBoxLayout;
        tools->setSpacing(6);

        QLabel *searchLabel = new QLabel(ReplayStatsResultDialog::tr("Search:"), this);
        m_searchEdit = new QLineEdit(this);
        m_searchEdit->setObjectName("searchEdit");
        m_searchEdit->setPlaceholderText(ReplayStatsResultDialog::tr("Name, title, pinyin or alias"));
        m_searchEdit->setToolTip(ReplayStatsResultDialog::tr("<font color=#FFFF33>Part of a name, title, romaji, alias or pinyin is enough. '?' and '*' are available as wildcards.</font>"));
        m_searchEdit->setClearButtonEnabled(true);
        m_searchEdit->setMinimumWidth(170);
        m_searchEdit->setMaximumWidth(230);
        searchLabel->setBuddy(m_searchEdit);
        tools->addWidget(searchLabel);
        tools->addWidget(m_searchEdit);

        LocateButton *locateButton = new LocateButton(ReplayStatsResultDialog::tr("Locate"), this);
        locateButton->setObjectName("locateButton");
        locateButton->setToolTip(ReplayStatsResultDialog::tr("Locate the matching row in the full table; left click for the next match, right click for the previous one."));
        tools->addWidget(locateButton);

        QLabel *roleLabel = new QLabel(ReplayStatsResultDialog::tr("Filter:"), this);
        m_roleCombo = new QComboBox(this);
        m_roleCombo->setObjectName("roleFilterCombo");
        m_roleCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        m_roleCombo->setMinimumWidth(76);
        m_roleCombo->addItem(ReplayStatsResultDialog::tr("All"), -1);
        for (int i = 0; i < m_layout.roles.size(); ++i) {
            const RoleColumnGroup &group = m_layout.roles.at(i);
            m_roleCombo->addItem(group.title, group.firstColumn);
        }
        m_roleCombo->setToolTip(ReplayStatsResultDialog::tr("Show only generals who appeared in this role and sort by this role's games."));
        roleLabel->setBuddy(m_roleCombo);
        tools->addWidget(roleLabel);
        tools->addWidget(m_roleCombo);

        if (m_layout.lordColumn >= 0) {
            m_lordCheck = new QCheckBox(ReplayStatsResultDialog::tr("Standard Lord"), this);
            m_lordCheck->setObjectName("lordFilterCheck");
            m_lordCheck->setToolTip(ReplayStatsResultDialog::tr("Show only generals that can be picked as the standard lord."));
            tools->addWidget(m_lordCheck);
        }

        m_minLabel = new QLabel(ReplayStatsResultDialog::tr("Total games ≥"), this);
        m_minLabel->setObjectName("minGamesLabel");
        m_minSpin = new StatsSpinBox(this);
        m_minSpin->setObjectName("minGamesSpin");
        m_minSpin->setRange(0, 999999);
        m_minSpin->setSingleStep(5);
        m_minSpin->setValue(0);
        m_minSpin->setToolTip(ReplayStatsResultDialog::tr("When a role is selected, only generals with at least this many games in that role are shown."));
        m_minLabel->setBuddy(m_minSpin);
        tools->addWidget(m_minLabel);
        tools->addWidget(m_minSpin);

        // Column groups can be hidden as a whole so the wide table fits a
        // small screen; hidden groups stay hidden when the stats are refilled.
        m_columnsButton = new QToolButton(this);
        m_columnsButton->setObjectName("columnsButton");
        m_columnsButton->setText(ReplayStatsResultDialog::tr("Columns"));
        m_columnsButton->setToolTip(ReplayStatsResultDialog::tr("Show or hide whole column groups so the table fits a small screen."));
        m_columnsButton->setPopupMode(QToolButton::InstantPopup);
        QMenu *columnMenu = new QMenu(m_columnsButton);
        columnMenu->setObjectName("columnsMenu");
        for (int i = 0; i < m_layout.roles.size(); ++i) {
            const RoleColumnGroup group = m_layout.roles.at(i);
            QAction *action = columnMenu->addAction(group.title);
            action->setObjectName(QString("columnAction_role_%1").arg(i));
            action->setCheckable(true);
            action->setChecked(true);
            connect(action, &QAction::toggled, this, [this, group](bool checked) {
                setGroupVisible(group.firstColumn, 4, checked);
            });
            m_columnActions.append(action);
        }
        columnMenu->addSeparator();
        QAction *totalAction = columnMenu->addAction(ReplayStatsResultDialog::tr("Total"));
        totalAction->setObjectName("columnAction_total");
        totalAction->setCheckable(true);
        totalAction->setChecked(true);
        const int totalFirst = m_layout.totalGamesColumn;
        connect(totalAction, &QAction::toggled, this, [this, totalFirst](bool checked) {
            setGroupVisible(totalFirst, 3, checked);
        });
        m_columnActions.append(totalAction);
        columnMenu->addSeparator();
        QAction *showAllAction = columnMenu->addAction(ReplayStatsResultDialog::tr("Show All Columns"));
        showAllAction->setObjectName("showAllColumnsAction");
        connect(showAllAction, &QAction::triggered, this, [this]() {
            foreach (QAction *action, m_columnActions)
                action->setChecked(true);
        });
        m_columnsButton->setMenu(columnMenu);
        tools->addWidget(m_columnsButton);

        tools->addStretch(1);
        m_countLabel = new QLabel(this);
        m_countLabel->setObjectName("countLabel");
        tools->addWidget(m_countLabel);
        layout->addLayout(tools);

        m_model = new QStandardItemModel(this);
        m_model->setColumnCount(m_layout.columnCount);
        m_proxy = new GeneralFilterProxy(m_layout.totalGamesColumn, m_layout.nameColumn, this);
        m_proxy->setSourceModel(m_model);

        m_view = new QTableView(this);
        m_view->setObjectName("generalTable");
        setupStatsView(m_view);
        m_header = new GroupedHeaderView(m_view);
        m_header->setObjectName("generalHeader");
        m_view->setHorizontalHeader(m_header);
        m_view->setModel(m_proxy);

        QVector<HeaderGroup> groups;
        QStringList subTitles;
        buildGeneralHeader(m_layout, &groups, &subTitles);
        QMap<int, QColor> columnColors;
        QMap<int, QString> columnTips;
        columnTips.insert(m_layout.serialColumn, serialToolTip());
        columnTips.insert(m_layout.nameColumn, ReplayStatsResultDialog::tr("Romaji name recorded in replays; the search box also accepts titles, aliases and pinyin."));
        columnTips.insert(m_layout.nameColumn + 1, ReplayStatsResultDialog::tr("Chinese name from the current language pack."));
        if (m_layout.lordColumn >= 0)
            columnTips.insert(m_layout.lordColumn, ReplayStatsResultDialog::tr("Standard Lord: ○ marks a general that can be picked as the lord; blank means it cannot."));
        if (isHegemonyMode(mode)) {
            columnTips.insert(m_layout.pickRateColumn, ReplayStatsResultDialog::tr("Avg per Game = the general's games ÷ all games of this mode. A hegemony game has 8 seats with up to 2 generals each, so values usually fall between 0 and 3 rather than being a share of games."));
        } else {
            columnTips.insert(m_layout.pickRateColumn, ReplayStatsResultDialog::tr("Pick Rate = games the general appeared in ÷ all games of this mode."));
        }
        for (int i = 0; i < m_layout.roles.size(); ++i) {
            const RoleColumnGroup &group = m_layout.roles.at(i);
            for (int c = 0; c < 4; ++c)
                columnColors.insert(group.firstColumn + c, roleTextColor(group.role));
            columnTips.insert(group.firstColumn, ReplayStatsResultDialog::tr("%1 — games: games this general appeared as %1 (each seat counts once).").arg(group.title));
            columnTips.insert(group.firstColumn + 1, ReplayStatsResultDialog::tr("%1 — wins: games this general won as %1.").arg(group.title));
            columnTips.insert(group.firstColumn + 2, ReplayStatsResultDialog::tr("%1 — win rate: wins ÷ games as %1; a general that appeared but never won shows 0%, one that never appeared stays blank.").arg(group.title));
            columnTips.insert(group.firstColumn + 3, ReplayStatsResultDialog::tr("%1 — role tendency: games as %1 ÷ the general's total games.").arg(group.title));
        }
        columnTips.insert(m_layout.totalGamesColumn, ReplayStatsResultDialog::tr("Total games of this general across all roles."));
        columnTips.insert(m_layout.totalWinsColumn, ReplayStatsResultDialog::tr("Total wins of this general across all roles."));
        columnTips.insert(m_layout.totalRateColumn, ReplayStatsResultDialog::tr("Total wins ÷ total games."));
        m_header->setHeaderSpec(groups, subTitles);
        m_header->setColumnColors(columnColors);
        m_header->setColumnToolTips(columnTips);
        m_header->setDefaultToolTip(ReplayStatsResultDialog::tr("Click a column header to sort; hover a column for what it counts."));
        m_header->setSectionResizeMode(QHeaderView::ResizeToContents);
        m_header->setSectionResizeMode(m_layout.nameColumn + 1, QHeaderView::Stretch);
        m_view->setSortingEnabled(true);
        m_view->sortByColumn(m_layout.totalGamesColumn, Qt::DescendingOrder);
        layout->addWidget(m_view, 1);

        connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
            m_proxy->setSearch(text);
            updateCount();
        });
        connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
            locateMatchingRow(m_view, m_proxy, m_layout.nameColumn, m_searchEdit->text(), m_searchEdit);
            updateCount();
        });
        connect(locateButton, &QPushButton::clicked, this, [this]() {
            locateMatchingRow(m_view, m_proxy, m_layout.nameColumn, m_searchEdit->text(), m_searchEdit);
            updateCount();
        });
        locateButton->onPreviousMatch = [this]() {
            locateMatchingRow(m_view, m_proxy, m_layout.nameColumn, m_searchEdit->text(), m_searchEdit, true);
            updateCount();
        };
        connect(m_roleCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
                [this](int index) {
                    const int column = m_roleCombo->itemData(index).toInt();
                    m_proxy->setRoleColumn(column);
                    m_minLabel->setText(column >= 0 ? ReplayStatsResultDialog::tr("Role games ≥")
                                                    : ReplayStatsResultDialog::tr("Total games ≥"));
                    if (column >= 0) {
                        const int sortColumn = m_header->sortIndicatorSection();
                        if (sortColumn < column || sortColumn > column + 3)
                            m_view->sortByColumn(column, Qt::DescendingOrder);
                    } else {
                        m_view->sortByColumn(m_layout.totalGamesColumn, Qt::DescendingOrder);
                    }
                    updateCount();
                });
        connect(m_minSpin, static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, [this](int value) {
            m_proxy->setMinGames(value);
            updateCount();
        });
        if (m_lordCheck != nullptr) {
            m_proxy->setLordColumn(m_layout.lordColumn);
            connect(m_lordCheck, &QCheckBox::toggled, this, [this](bool checked) {
                m_proxy->setStandardLordOnly(checked);
                updateCount();
            });
        }

        updateCount();
    }

    QString searchText() const { return m_proxy->searchText(); }
    QString roleKey() const
    {
        const int index = m_roleCombo->currentIndex();
        if (index < 0)
            return QString();
        const int column = m_roleCombo->itemData(index).toInt();
        if (column < 0)
            return QString();
        for (int i = 0; i < m_layout.roles.size(); ++i) {
            if (m_layout.roles.at(i).firstColumn == column)
                return m_layout.roles.at(i).role;
        }
        return QString();
    }
    int minGames() const { return m_minSpin->value(); }
    bool lordOnly() const { return m_lordCheck != nullptr && m_lordCheck->isChecked(); }

    void setStats(const ReplayModeStats &stats)
    {
        const int sortColumn = m_header->sortIndicatorSection();
        const Qt::SortOrder sortOrder = m_header->sortIndicatorOrder();
        fillGeneralModel(m_model, m_mode, stats, m_layout);
        foreach (int column, m_hiddenColumns) {
            if (column >= 0 && column < m_layout.columnCount)
                m_view->setColumnHidden(column, true);
        }
        if (sortColumn >= 0 && sortColumn < m_layout.columnCount && !m_hiddenColumns.contains(sortColumn))
            m_view->sortByColumn(sortColumn, sortOrder);
        else if (!m_hiddenColumns.contains(m_layout.totalGamesColumn))
            m_view->sortByColumn(m_layout.totalGamesColumn, Qt::DescendingOrder);
        else
            m_view->sortByColumn(0, Qt::AscendingOrder);
        updateCount();
    }

private:
    void setGroupVisible(int firstColumn, int span, bool visible)
    {
        for (int c = 0; c < span; ++c) {
            const int column = firstColumn + c;
            m_view->setColumnHidden(column, !visible);
            m_hiddenColumns.removeAll(column);
            if (!visible)
                m_hiddenColumns.append(column);
        }
        if (!visible) {
            // Keep the sort on a column that can still be seen.
            const int sortColumn = m_header->sortIndicatorSection();
            if (sortColumn >= firstColumn && sortColumn < firstColumn + span) {
                if (!m_hiddenColumns.contains(m_layout.totalGamesColumn))
                    m_view->sortByColumn(m_layout.totalGamesColumn, Qt::DescendingOrder);
                else
                    m_view->sortByColumn(0, Qt::AscendingOrder);
            }
        }
        m_header->viewport()->update();
    }

    void updateCount()
    {
        m_countLabel->setText(ReplayStatsResultDialog::tr("Showing %1 of %2 generals")
                                  .arg(m_proxy->rowCount())
                                  .arg(m_model->rowCount()));
    }

    QString m_mode;
    GeneralTableLayout m_layout;
    QStandardItemModel *m_model;
    GeneralFilterProxy *m_proxy;
    QTableView *m_view;
    GroupedHeaderView *m_header;
    QLineEdit *m_searchEdit;
    QComboBox *m_roleCombo;
    QCheckBox *m_lordCheck;
    QLabel *m_minLabel;
    QSpinBox *m_minSpin;
    QLabel *m_countLabel;
    QToolButton *m_columnsButton;
    QList<QAction *> m_columnActions;
    QList<int> m_hiddenColumns;
};

// Hegemony: win rate of each single general (one count per seat it appeared in).
class HegemonySingleSheet : public QWidget
{
public:
    explicit HegemonySingleSheet(const QString &mode, QWidget *parent = nullptr) : QWidget(parent), m_mode(mode)
    {
        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 6, 0, 0);
        layout->setSpacing(4);

        QHBoxLayout *tools = new QHBoxLayout;
        tools->setSpacing(6);
        QLabel *searchLabel = new QLabel(ReplayStatsResultDialog::tr("Search:"), this);
        m_searchEdit = new QLineEdit(this);
        m_searchEdit->setObjectName("singleSearchEdit");
        m_searchEdit->setPlaceholderText(ReplayStatsResultDialog::tr("Name, title, pinyin or alias"));
        m_searchEdit->setToolTip(ReplayStatsResultDialog::tr("<font color=#FFFF33>Part of a name, title, romaji, alias or pinyin is enough. '?' and '*' are available as wildcards.</font>"));
        m_searchEdit->setClearButtonEnabled(true);
        m_searchEdit->setMinimumWidth(170);
        m_searchEdit->setMaximumWidth(230);
        searchLabel->setBuddy(m_searchEdit);
        tools->addWidget(searchLabel);
        tools->addWidget(m_searchEdit);
        LocateButton *locateButton = new LocateButton(ReplayStatsResultDialog::tr("Locate"), this);
        locateButton->setObjectName("locateButton");
        locateButton->setToolTip(ReplayStatsResultDialog::tr("Locate the matching row in the full table; left click for the next match, right click for the previous one."));
        tools->addWidget(locateButton);
        tools->addStretch(1);
        m_countLabel = new QLabel(this);
        m_countLabel->setObjectName("singleCountLabel");
        tools->addWidget(m_countLabel);
        layout->addLayout(tools);

        QLabel *note = new QLabel(ReplayStatsResultDialog::tr("Single-general stats count each general once per seat it appeared in; the faction column shows the faction it was played as most often."), this);
        note->setObjectName("singleNoteLabel");
        note->setWordWrap(true);
        layout->addWidget(note);

        m_model = new QStandardItemModel(this);
        m_model->setColumnCount(7);
        m_proxy = new GeneralFilterProxy(4, 1, this);
        m_proxy->setSourceModel(m_model);

        m_view = new QTableView(this);
        m_view->setObjectName("hegemonySingleTable");
        setupStatsView(m_view);
        m_view->setModel(m_proxy);
        m_view->setSortingEnabled(true);
        m_view->horizontalHeader()->setToolTip(ReplayStatsResultDialog::tr("Click a column header to sort."));
        m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        m_view->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        m_view->sortByColumn(4, Qt::DescendingOrder);
        layout->addWidget(m_view, 1);

        connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
            m_proxy->setSearch(text);
            updateCount();
        });
        connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
            locateMatchingRow(m_view, m_proxy, 1, m_searchEdit->text(), m_searchEdit);
            updateCount();
        });
        connect(locateButton, &QPushButton::clicked, this, [this]() {
            locateMatchingRow(m_view, m_proxy, 1, m_searchEdit->text(), m_searchEdit);
            updateCount();
        });
        locateButton->onPreviousMatch = [this]() {
            locateMatchingRow(m_view, m_proxy, 1, m_searchEdit->text(), m_searchEdit, true);
            updateCount();
        };
        updateCount();
    }

    QString searchText() const { return m_proxy->searchText(); }

    void setStats(const ReplayModeStats &stats)
    {
        const int sortColumn = m_view->horizontalHeader()->sortIndicatorSection();
        const Qt::SortOrder sortOrder = m_view->horizontalHeader()->sortIndicatorOrder();
        fillHegemonySingleModel(m_model, m_mode, stats);
        if (sortColumn >= 0 && sortColumn < m_model->columnCount())
            m_view->sortByColumn(sortColumn, sortOrder);
        updateCount();
    }

private:
    void updateCount()
    {
        m_countLabel->setText(ReplayStatsResultDialog::tr("Showing %1 of %2 generals")
                                  .arg(m_proxy->rowCount())
                                  .arg(m_model->rowCount()));
    }

    QString m_mode;
    QStandardItemModel *m_model;
    GeneralFilterProxy *m_proxy;
    QTableView *m_view;
    QLineEdit *m_searchEdit;
    QLabel *m_countLabel;
};

// Hegemony: two-general line-ups of one seat in one game.
class HegemonyPairSheet : public QWidget
{
public:
    explicit HegemonyPairSheet(const QString &mode, QWidget *parent = nullptr) : QWidget(parent), m_mode(mode)
    {
        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 6, 0, 0);
        layout->setSpacing(4);

        QHBoxLayout *tools = new QHBoxLayout;
        tools->setSpacing(6);
        QLabel *searchLabel = new QLabel(ReplayStatsResultDialog::tr("Search:"), this);
        m_searchEdit = new QLineEdit(this);
        m_searchEdit->setObjectName("pairSearchEdit");
        m_searchEdit->setPlaceholderText(ReplayStatsResultDialog::tr("Name, title, pinyin or alias"));
        m_searchEdit->setToolTip(ReplayStatsResultDialog::tr("<font color=#FFFF33>Part of a name, title, romaji, alias or pinyin is enough. '?' and '*' are available as wildcards.</font>"));
        m_searchEdit->setClearButtonEnabled(true);
        m_searchEdit->setMinimumWidth(170);
        m_searchEdit->setMaximumWidth(230);
        searchLabel->setBuddy(m_searchEdit);
        tools->addWidget(searchLabel);
        tools->addWidget(m_searchEdit);
        LocateButton *locateButton = new LocateButton(ReplayStatsResultDialog::tr("Locate"), this);
        locateButton->setObjectName("locateButton");
        locateButton->setToolTip(ReplayStatsResultDialog::tr("Locate the matching row in the full table; left click for the next match, right click for the previous one."));
        tools->addWidget(locateButton);
        tools->addStretch(1);
        m_countLabel = new QLabel(this);
        m_countLabel->setObjectName("pairCountLabel");
        tools->addWidget(m_countLabel);
        layout->addLayout(tools);

        QLabel *note = new QLabel(ReplayStatsResultDialog::tr("Pairs count only the two generals held by the same seat in the same game; generals from different games are never combined, and a pair wins together with its seat's faction."), this);
        note->setObjectName("pairNoteLabel");
        note->setWordWrap(true);
        layout->addWidget(note);

        m_model = new QStandardItemModel(this);
        m_model->setColumnCount(7);
        m_proxy = new GeneralFilterProxy(4, 1, this);
        m_proxy->setSourceModel(m_model);

        m_view = new QTableView(this);
        m_view->setObjectName("hegemonyPairTable");
        setupStatsView(m_view);
        m_view->setModel(m_proxy);
        m_view->setSortingEnabled(true);
        m_view->horizontalHeader()->setToolTip(ReplayStatsResultDialog::tr("Click a column header to sort."));
        m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        m_view->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        m_view->sortByColumn(4, Qt::DescendingOrder);
        layout->addWidget(m_view, 1);

        connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
            m_proxy->setSearch(text);
            updateCount();
        });
        connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
            locateMatchingRow(m_view, m_proxy, 1, m_searchEdit->text(), m_searchEdit);
            updateCount();
        });
        connect(locateButton, &QPushButton::clicked, this, [this]() {
            locateMatchingRow(m_view, m_proxy, 1, m_searchEdit->text(), m_searchEdit);
            updateCount();
        });
        locateButton->onPreviousMatch = [this]() {
            locateMatchingRow(m_view, m_proxy, 1, m_searchEdit->text(), m_searchEdit, true);
            updateCount();
        };
        updateCount();
    }

    QString searchText() const { return m_proxy->searchText(); }

    void setStats(const ReplayModeStats &stats)
    {
        const int sortColumn = m_view->horizontalHeader()->sortIndicatorSection();
        const Qt::SortOrder sortOrder = m_view->horizontalHeader()->sortIndicatorOrder();
        fillHegemonyPairModel(m_model, m_mode, stats);
        if (sortColumn >= 0 && sortColumn < m_model->columnCount())
            m_view->sortByColumn(sortColumn, sortOrder);
        updateCount();
    }

private:
    void updateCount()
    {
        m_countLabel->setText(ReplayStatsResultDialog::tr("Showing %1 of %2 combos")
                                  .arg(m_proxy->rowCount())
                                  .arg(m_model->rowCount()));
    }

    QString m_mode;
    QStandardItemModel *m_model;
    GeneralFilterProxy *m_proxy;
    QTableView *m_view;
    QLineEdit *m_searchEdit;
    QLabel *m_countLabel;
};

class VersionSheet : public QWidget
{
public:
    explicit VersionSheet(const QString &mode, int sourceKind, QWidget *parent = nullptr)
        : QWidget(parent), m_mode(mode), m_sourceKind(sourceKind)
    {
        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 6, 0, 0);

        m_model = new QStandardItemModel(this);
        m_proxy = new StatsSortProxy(this);
        m_proxy->setSourceModel(m_model);

        m_view = new QTableView(this);
        setupStatsView(m_view);
        m_view->setObjectName("versionTable");
        m_view->setModel(m_proxy);
        m_view->setSortingEnabled(true);
        m_view->horizontalHeader()->setToolTip(ReplayStatsResultDialog::tr("Click a column header to sort."));
        layout->addWidget(m_view, 1);
    }

    void setStats(const ReplayModeStats &allStats, const QStringList &versionOrder,
                  const QMap<QString, ReplayModeStats> &versions)
    {
        fillVersionModel(m_model, m_mode, allStats, versionOrder, versions, m_sourceKind);
        m_view->sortByColumn(0, Qt::AscendingOrder);
        m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    }

private:
    QString m_mode;
    int m_sourceKind;
    QStandardItemModel *m_model;
    StatsSortProxy *m_proxy;
    QTableView *m_view;
};

class ModePage : public QWidget
{
public:
    ModePage(const QString &mode, const ReplayModeStats &allStats,
             const QMap<QString, ReplayModeStats> &versions, int sourceKind, QWidget *parent = nullptr)
        : QWidget(parent), m_mode(mode), m_allStats(allStats), m_versions(versions), m_sourceKind(sourceKind),
          m_fromCombo(nullptr), m_toCombo(nullptr), m_versionSheet(nullptr), m_singleSheet(nullptr), m_pairSheet(nullptr)
    {
        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setContentsMargins(6, 6, 6, 6);
        layout->setSpacing(4);

        // Oldest first so the range runs from the earlier version to the later one.
        const QStringList newestFirst = sortedVersions(versions);
        for (int i = newestFirst.size() - 1; i >= 0; --i)
            m_versionOrder.append(newestFirst.at(i));
        const int versionCount = m_versionOrder.size();

        QHBoxLayout *topRow = new QHBoxLayout;
        topRow->setSpacing(6);
        if (versionCount > 1) {
            QLabel *versionFieldLabel = new QLabel(ReplayStatsResultDialog::tr("Version:"), this);
            m_fromCombo = new QComboBox(this);
            m_fromCombo->setObjectName("versionFromCombo");
            m_fromCombo->addItem(ReplayStatsResultDialog::tr("Earlier"), QString());
            foreach (const QString &version, m_versionOrder)
                m_fromCombo->addItem(versionLabel(version), version);
            QLabel *toLabel = new QLabel(ReplayStatsResultDialog::tr("to"), this);
            m_toCombo = new QComboBox(this);
            m_toCombo->setObjectName("versionToCombo");
            foreach (const QString &version, m_versionOrder)
                m_toCombo->addItem(versionLabel(version), version);
            m_toCombo->addItem(ReplayStatsResultDialog::tr("Now"), QString());
            m_toCombo->setCurrentIndex(versionCount);    // "Now" by default
            versionFieldLabel->setBuddy(m_fromCombo);
            topRow->addWidget(versionFieldLabel);
            topRow->addWidget(m_fromCombo);
            topRow->addWidget(toLabel);
            topRow->addWidget(m_toCombo);
        } else if (versionCount == 1) {
            topRow->addWidget(new QLabel(ReplayStatsResultDialog::tr("Version: %1").arg(versionLabel(m_versionOrder.first())), this));
        }
        m_headline = new QLabel(this);
        m_headline->setObjectName("headlineLabel");
        m_headline->setWordWrap(true);
        m_headline->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        topRow->addWidget(m_headline, 1);
        layout->addLayout(topRow);

        m_sheetTabs = new QTabWidget(this);
        m_sheetTabs->setObjectName("sheetTabs");
        m_campSheet = new CampSheet(mode, this);
        m_sheetTabs->addTab(m_campSheet, ReplayStatsResultDialog::tr("Win Rate by Role"));
        m_generalSheet = new GeneralSheet(mode, this);
        m_sheetTabs->addTab(m_generalSheet, ReplayStatsResultDialog::tr("Win Rate by General"));
        if (isHegemonyMode(mode)) {
            m_singleSheet = new HegemonySingleSheet(mode, this);
            m_sheetTabs->addTab(m_singleSheet, ReplayStatsResultDialog::tr("Win Rate by Single General"));
            m_pairSheet = new HegemonyPairSheet(mode, this);
            m_sheetTabs->addTab(m_pairSheet, ReplayStatsResultDialog::tr("Dual General Combos"));
        }
        if (versionCount > 1) {
            m_versionSheet = new VersionSheet(mode, m_sourceKind, this);
            m_sheetTabs->addTab(m_versionSheet, ReplayStatsResultDialog::tr("Win Rate by Version"));
        }
        // The general table is the main sheet, like the second tab of the
        // reference spreadsheet.
        m_sheetTabs->setCurrentIndex(1);
        layout->addWidget(m_sheetTabs, 1);

        m_emptyLabel = new QLabel(ReplayStatsResultDialog::tr("No finished games were found for this mode."), this);
        m_emptyLabel->setAlignment(Qt::AlignCenter);
        m_emptyLabel->setWordWrap(true);
        layout->addWidget(m_emptyLabel, 1);

        applyRange(0, versionCount - 1);

        if (m_fromCombo != nullptr && m_toCombo != nullptr) {
            connect(m_fromCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
                    [this](int index) {
                        const int count = m_versionOrder.size();
                        int toIndex = m_toCombo->currentIndex();
                        int endVersion = (toIndex >= count) ? count - 1 : toIndex;
                        int startVersion = (index <= 0) ? 0 : index - 1;
                        if (startVersion > endVersion) {
                            const QSignalBlocker blocker(m_toCombo);
                            m_toCombo->setCurrentIndex(startVersion);
                            endVersion = startVersion;
                        }
                        applyRange(startVersion, endVersion);
                    });
            connect(m_toCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
                    [this](int index) {
                        const int count = m_versionOrder.size();
                        int endVersion = (index >= count) ? count - 1 : index;
                        int fromIndex = m_fromCombo->currentIndex();
                        int startVersion = (fromIndex <= 0) ? 0 : fromIndex - 1;
                        if (endVersion < startVersion) {
                            const QSignalBlocker blocker(m_fromCombo);
                            m_fromCombo->setCurrentIndex(endVersion + 1);
                            startVersion = endVersion;
                        }
                        applyRange(startVersion, endVersion);
                    });
        }
    }

    ExportFilters exportFilters() const
    {
        ExportFilters filter;
        filter.generalSearch = m_generalSheet->searchText();
        filter.generalRole = m_generalSheet->roleKey();
        filter.generalMinGames = m_generalSheet->minGames();
        filter.generalLordOnly = m_generalSheet->lordOnly();
        if (m_singleSheet != nullptr)
            filter.singleSearch = m_singleSheet->searchText();
        if (m_pairSheet != nullptr)
            filter.pairSearch = m_pairSheet->searchText();
        return filter;
    }

private:
    void applyRange(int from, int to)
    {
        const int count = m_versionOrder.size();
        ReplayModeStats entry;
        QString rangeLabel;
        if (count == 0 || (from <= 0 && to >= count - 1)) {
            entry = m_allStats;
        } else {
            const int first = qBound(0, from, count - 1);
            const int last = qBound(0, to, count - 1);
            entry.mode = m_mode;
            for (int i = first; i <= last; ++i)
                mergeModeStats(&entry, m_versions.value(m_versionOrder.at(i)));
            const QString fromText = (first == 0) ? ReplayStatsResultDialog::tr("Earlier")
                                                  : versionLabel(m_versionOrder.at(first));
            const QString toText = (last == count - 1) ? ReplayStatsResultDialog::tr("Now")
                                                       : versionLabel(m_versionOrder.at(last));
            rangeLabel = fromText + " – " + toText + " · ";
        }

        m_headline->setText(rangeLabel + modeHeadline(m_mode, entry, m_sourceKind));
        const bool hasGames = entry.games > 0;
        m_sheetTabs->setVisible(hasGames);
        m_emptyLabel->setVisible(!hasGames);
        if (hasGames) {
            m_campSheet->setStats(entry);
            m_generalSheet->setStats(entry);
            if (m_singleSheet != nullptr)
                m_singleSheet->setStats(entry);
            if (m_pairSheet != nullptr)
                m_pairSheet->setStats(entry);
        }
        if (m_versionSheet != nullptr && count > 0) {
            const int first = qBound(0, from, count - 1);
            const int last = qBound(0, to, count - 1);
            QStringList visible;
            for (int i = first; i <= last; ++i)
                visible.append(m_versionOrder.at(i));    // oldest first, the order the sheet has always listed
            m_versionSheet->setStats(m_allStats, visible, m_versions);
        }
    }

    QString m_mode;
    ReplayModeStats m_allStats;
    QMap<QString, ReplayModeStats> m_versions;
    int m_sourceKind;
    QStringList m_versionOrder;     // oldest first
    QLabel *m_headline;
    QComboBox *m_fromCombo;
    QComboBox *m_toCombo;
    QTabWidget *m_sheetTabs;
    CampSheet *m_campSheet;
    GeneralSheet *m_generalSheet;
    HegemonySingleSheet *m_singleSheet;
    HegemonyPairSheet *m_pairSheet;
    VersionSheet *m_versionSheet;
    QLabel *m_emptyLabel;
};

ExportFilters exportFiltersForMode(const QMap<QString, QWidget *> &pages, const QString &mode)
{
    const QWidget *page = pages.value(mode, nullptr);
    if (page == nullptr)
        return ExportFilters();
    return static_cast<const ModePage *>(page)->exportFilters();
}

// ---------- screen fitting ----------

QRect availableScreenRect(const QWidget *parent)
{
    const QDesktopWidget *desktop = QApplication::desktop();
    if (desktop == nullptr)
        return QRect(0, 0, 1280, 720);

    QPoint anchor = QCursor::pos();
    if (parent != nullptr && parent->window() != nullptr)
        anchor = parent->window()->frameGeometry().center();

    QRect rect = desktop->availableGeometry(anchor);
    if (!rect.isValid())
        rect = desktop->availableGeometry();
    return rect;
}

// Sizes a dialog to its desired size, clamped to the screen it opens on (so
// the bottom edge and title bar always stay reachable), and keeps it
// resizable down to a modest minimum.
void fitWindowToScreen(QWidget *window, const QSize &desired, const QSize &minimum, int maxWidthPercent,
                       int maxHeightPercent)
{
    const QRect available = availableScreenRect(window->parentWidget());
    // The frame and title bar live outside the client size; keep room for
    // them so the bottom edge never ends up below the screen.
    const int frameWidth = 24;
    const int frameHeight = 56;
    const int usableWidth = qMax(200, available.width() - frameWidth);
    const int usableHeight = qMax(200, available.height() - frameHeight);
    const int minWidth = qMin(minimum.width(), usableWidth);
    const int minHeight = qMin(minimum.height(), usableHeight);
    const int upperWidth = qMax(minWidth, usableWidth * maxWidthPercent / 100);
    const int upperHeight = qMax(minHeight, usableHeight * maxHeightPercent / 100);
    const int width = qBound(minWidth, desired.width(), upperWidth);
    const int height = qBound(minHeight, desired.height(), upperHeight);

    window->setMinimumSize(minWidth, minHeight);
    window->resize(width, height);
    window->move(available.x() + qMax(0, (available.width() - width - frameWidth) / 2),
                 available.y() + qMax(0, (available.height() - height - frameHeight) / 2));
}

} // namespace

ReplayStatsDialog::ReplayStatsDialog(const QString &folder, QWidget *parent)
    : QDialog(parent), m_source(ReplaySource), m_scannedFiles(0), m_folderLabel(nullptr),
      m_sourceCombo(nullptr), m_modeList(nullptr), m_savedList(nullptr), m_openSavedButton(nullptr),
      m_deleteSavedButton(nullptr)
{
    setWindowTitle(tr("Replay Win Rate Statistics"));

    QVBoxLayout *layout = new QVBoxLayout(this);

    m_recordFolder = folder.trimmed();
    if (m_recordFolder.isEmpty())
        m_recordFolder = "records/";
    const QString savedRecordFolder = Config.value("ReplayStatsRecordFolder").toString().trimmed();
    if (!savedRecordFolder.isEmpty())
        m_recordFolder = savedRecordFolder;

    m_winnerFolder = defaultWinnerFolder();
    const QString savedWinnerFolder = Config.value("ReplayStatsWinnerFolder").toString().trimmed();
    if (!savedWinnerFolder.isEmpty())
        m_winnerFolder = savedWinnerFolder;

    if (Config.contains("ReplayStatsSource")) {
        const int savedSource = Config.value("ReplayStatsSource").toInt();
        m_source = (savedSource == 2) ? GameLogSource : (savedSource == 1 ? WinnerLogSource : ReplaySource);
    } else if (QFileInfo(QDir(m_winnerFolder).filePath("games.jsonl")).exists()) {
        // A server machine that already writes the structured game log: use
        // the most complete source without making the player switch manually.
        m_source = GameLogSource;
    } else if (!QDir(m_recordFolder).exists() && QDir(m_winnerFolder).exists()) {
        // On a server machine that only has winner logs, start with that source.
        m_source = WinnerLogSource;
    }

    QHBoxLayout *sourceRow = new QHBoxLayout;
    QLabel *sourceLabel = new QLabel(tr("Data source:"), this);
    m_sourceCombo = new QComboBox(this);
    m_sourceCombo->setObjectName("sourceCombo");
    m_sourceCombo->addItem(tr("Saved replays (records)"));
    m_sourceCombo->addItem(tr("Server winner logs (etc/winner)"));
    m_sourceCombo->addItem(tr("Server game log (etc/winner/games.jsonl)"));
    m_sourceCombo->setCurrentIndex(static_cast<int>(m_source));
    sourceLabel->setBuddy(m_sourceCombo);
    sourceRow->addWidget(sourceLabel);
    sourceRow->addWidget(m_sourceCombo, 1);
    layout->addLayout(sourceRow);
    connect(m_sourceCombo, SIGNAL(currentIndexChanged(int)), this, SLOT(sourceChanged(int)));

    m_folderLabel = new QLabel(this);
    m_folderLabel->setObjectName("folderLabel");
    m_folderLabel->setWordWrap(true);
    m_folderLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    QPushButton *changeButton = new QPushButton(tr("Change Folder..."), this);
    changeButton->setAutoDefault(false);
    connect(changeButton, SIGNAL(clicked()), this, SLOT(changeFolder()));

    QHBoxLayout *folderRow = new QHBoxLayout;
    folderRow->addWidget(m_folderLabel, 1);
    folderRow->addWidget(changeButton, 0, Qt::AlignTop);
    layout->addLayout(folderRow);

    QLabel *hint = new QLabel(tr("Check the game modes to count. Each mode already includes its seat count."), this);
    hint->setWordWrap(true);
    layout->addWidget(hint);

    m_modeList = new QListWidget(this);
    m_modeList->setObjectName("modeList");
    m_modeList->setSelectionMode(QAbstractItemView::NoSelection);
    m_modeList->setAlternatingRowColors(true);

    const QStringList defaults = defaultModes();
    const QMap<QString, QString> available = Sanguosha->getAvailableModes();

    // The default modes come first so they are visible without scrolling.
    QStringList order;
    foreach (const QString &mode, defaults) {
        if (available.contains(mode))
            order.append(mode);
    }
    foreach (const QString &mode, available.keys()) {
        if (mode == "aitest" || order.contains(mode))
            continue;
        order.append(mode);
    }

    foreach (const QString &mode, order) {
        QListWidgetItem *item = new QListWidgetItem(modeTitle(mode), m_modeList);
        item->setData(Qt::UserRole, mode);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(defaults.contains(mode) ? Qt::Checked : Qt::Unchecked);
    }
    layout->addWidget(m_modeList, 1);

    QHBoxLayout *selectRow = new QHBoxLayout;
    QPushButton *allButton = new QPushButton(tr("Select All"), this);
    QPushButton *noneButton = new QPushButton(tr("Clear"), this);
    QPushButton *defaultButton = new QPushButton(tr("Restore Defaults"), this);
    allButton->setAutoDefault(false);
    noneButton->setAutoDefault(false);
    defaultButton->setAutoDefault(false);
    connect(allButton, SIGNAL(clicked()), this, SLOT(selectAll()));
    connect(noneButton, SIGNAL(clicked()), this, SLOT(clearSelection()));
    connect(defaultButton, SIGNAL(clicked()), this, SLOT(restoreDefaults()));
    selectRow->addWidget(allButton);
    selectRow->addWidget(noneButton);
    selectRow->addWidget(defaultButton);
    selectRow->addStretch();
    layout->addLayout(selectRow);

    // Saved results stay in winrate_cache; the player can reopen or delete them.
    QLabel *savedLabel = new QLabel(tr("Saved results (double-click to open):"), this);
    m_savedList = new QListWidget(this);
    m_savedList->setObjectName("savedList");
    m_savedList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_savedList->setAlternatingRowColors(true);
    m_savedList->setMinimumHeight(54);
    m_savedList->setMaximumHeight(82);
    m_openSavedButton = new QPushButton(tr("Open"), this);
    m_openSavedButton->setObjectName("openSavedButton");
    m_deleteSavedButton = new QPushButton(tr("Delete"), this);
    m_deleteSavedButton->setObjectName("deleteSavedButton");
    m_openSavedButton->setAutoDefault(false);
    m_deleteSavedButton->setAutoDefault(false);
    connect(m_openSavedButton, SIGNAL(clicked()), this, SLOT(openSaved()));
    connect(m_deleteSavedButton, SIGNAL(clicked()), this, SLOT(deleteSaved()));
    connect(m_savedList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) { openSaved(); });

    QVBoxLayout *savedLeft = new QVBoxLayout;
    savedLeft->setSpacing(2);
    savedLeft->addWidget(savedLabel);
    savedLeft->addWidget(m_savedList);
    QVBoxLayout *savedButtons = new QVBoxLayout;
    savedButtons->addStretch();
    savedButtons->addWidget(m_openSavedButton);
    savedButtons->addWidget(m_deleteSavedButton);
    savedButtons->addStretch();
    QHBoxLayout *savedRow = new QHBoxLayout;
    savedRow->addLayout(savedLeft, 1);
    savedRow->addLayout(savedButtons);
    layout->addLayout(savedRow);
    reloadSavedList();

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QPushButton *okButton = buttonBox->button(QDialogButtonBox::Ok);
    okButton->setText(tr("Start Counting"));
    okButton->setDefault(true);
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("Cancel"));
    connect(buttonBox, SIGNAL(accepted()), this, SLOT(startCount()));
    connect(buttonBox, SIGNAL(rejected()), this, SLOT(reject()));
    layout->addWidget(buttonBox);

    setFolder(m_source == ReplaySource ? m_recordFolder : m_winnerFolder);
    fitWindowToScreen(this, QSize(600, 700), QSize(460, 420), 100, 100);
}

QStringList ReplayStatsDialog::defaultModes() const
{
    // Identity 8 players, 1 vs 2 (landlord), happy 2v2 and hegemony 8 players.
    QStringList modes;
    modes << "08p" << "03_1v2" << "04_2v2" << "hegemony_08";
    return modes;
}

QString ReplayStatsDialog::defaultWinnerFolder() const
{
    // Servers write etc/winner next to the game; older layouts used winner/.
    if (QDir("etc/winner").exists())
        return "etc/winner";
    if (QDir("winner").exists())
        return "winner";
    return "etc/winner";
}

void ReplayStatsDialog::setFolder(const QString &folder)
{
    m_folder = folder.trimmed();
    if (m_folder.isEmpty())
        m_folder = (m_source == ReplaySource) ? "records/" : "etc/winner";
    if (m_source == ReplaySource)
        m_recordFolder = m_folder;
    else
        m_winnerFolder = m_folder;

    QDir dir(m_folder);
    const QString display = dir.exists() ? dir.absolutePath() : m_folder;
    if (m_source == GameLogSource)
        m_folderLabel->setText(tr("Game log folder: %1").arg(QDir::toNativeSeparators(display)));
    else if (m_source == WinnerLogSource)
        m_folderLabel->setText(tr("Winner log folder: %1").arg(QDir::toNativeSeparators(display)));
    else
        m_folderLabel->setText(tr("Replay folder: %1").arg(QDir::toNativeSeparators(display)));
}

void ReplayStatsDialog::rememberFolder()
{
    if (m_source == ReplaySource)
        Config.setValue("ReplayStatsRecordFolder", m_folder);
    else
        Config.setValue("ReplayStatsWinnerFolder", m_folder);
    Config.setValue("ReplayStatsSource", static_cast<int>(m_source));
    Config.sync();
}

void ReplayStatsDialog::reloadSavedList()
{
    m_saved = ReplayStatsStore::loadAll();
    m_savedList->clear();
    for (int i = 0; i < m_saved.size(); ++i) {
        const ReplayStatsSnapshot &snapshot = m_saved.at(i);
        const QString sourceText = snapshot.gameLog ? tr("Game log") : (snapshot.winnerLog ? tr("Winner logs") : tr("Replays"));
        const QString label = tr("%1 · %2 · %3 games · %4")
                                  .arg(snapshot.savedAt, sourceText, QString::number(snapshot.totalGames()),
                                       QDir::toNativeSeparators(snapshot.folder));
        QListWidgetItem *item = new QListWidgetItem(label, m_savedList);
        item->setData(Qt::UserRole, i);
        QStringList modeLines;
        foreach (const QString &mode, snapshot.modes) {
            const ReplayModeStats entry = snapshot.stats.value(mode);
            modeLines.append(QString("%1: %2").arg(modeTitle(mode), QString::number(entry.games)));
        }
        item->setToolTip(label + "\n" + modeLines.join("\n"));
    }
    if (!m_saved.isEmpty())
        m_savedList->setCurrentRow(0);
    const bool hasSaved = !m_saved.isEmpty();
    m_openSavedButton->setEnabled(hasSaved);
    m_deleteSavedButton->setEnabled(hasSaved);
}

void ReplayStatsDialog::applySnapshot(const ReplayStatsSnapshot &snapshot)
{
    m_modes = snapshot.modes;
    m_stats = snapshot.stats;
    m_versionStats = snapshot.versionStats;
    m_scannedFiles = snapshot.scannedFiles;
    m_source = snapshot.gameLog ? GameLogSource : (snapshot.winnerLog ? WinnerLogSource : ReplaySource);
    m_folder = snapshot.folder;
}

void ReplayStatsDialog::openSaved()
{
    const QListWidgetItem *item = m_savedList->currentItem();
    if (item == nullptr)
        return;
    const int index = item->data(Qt::UserRole).toInt();
    if (index < 0 || index >= m_saved.size())
        return;
    applySnapshot(m_saved.at(index));
    accept();
}

void ReplayStatsDialog::deleteSaved()
{
    const QListWidgetItem *item = m_savedList->currentItem();
    if (item == nullptr)
        return;
    const int index = item->data(Qt::UserRole).toInt();
    if (index < 0 || index >= m_saved.size())
        return;
    const ReplayStatsSnapshot snapshot = m_saved.at(index);

    QMessageBox box(QMessageBox::Question, windowTitle(),
                    tr("Delete the selected saved result?\n%1").arg(item->text()), QMessageBox::NoButton, this);
    QPushButton *deleteButton = box.addButton(tr("Delete"), QMessageBox::AcceptRole);
    box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(deleteButton);
    box.exec();
    if (box.clickedButton() != deleteButton)
        return;
    ReplayStatsStore::remove(snapshot);
    reloadSavedList();
}

void ReplayStatsDialog::sourceChanged(int index)
{
    m_source = (index == 2) ? GameLogSource : (index == 1 ? WinnerLogSource : ReplaySource);
    setFolder(m_source == ReplaySource ? m_recordFolder : m_winnerFolder);
    Config.setValue("ReplayStatsSource", static_cast<int>(m_source));
    Config.sync();
}

QStringList ReplayStatsDialog::checkedModes() const
{
    QStringList modes;
    for (int i = 0; i < m_modeList->count(); ++i) {
        const QListWidgetItem *item = m_modeList->item(i);
        if (item->checkState() == Qt::Checked)
            modes.append(item->data(Qt::UserRole).toString());
    }
    return modes;
}

void ReplayStatsDialog::changeFolder()
{
    QDir dir(m_folder);
    const QString start = dir.exists() ? dir.absolutePath() : QDir::currentPath();
    const QString title = (m_source == GameLogSource) ? tr("Select the Game Log Folder")
                          : (m_source == WinnerLogSource) ? tr("Select the Winner Log Folder") : tr("Select the Replay Folder");
    const QString path = QFileDialog::getExistingDirectory(this, title, start);
    if (!path.isEmpty()) {
        setFolder(path);
        rememberFolder();
    }
}

void ReplayStatsDialog::selectAll()
{
    for (int i = 0; i < m_modeList->count(); ++i)
        m_modeList->item(i)->setCheckState(Qt::Checked);
}

void ReplayStatsDialog::clearSelection()
{
    for (int i = 0; i < m_modeList->count(); ++i)
        m_modeList->item(i)->setCheckState(Qt::Unchecked);
}

void ReplayStatsDialog::restoreDefaults()
{
    const QStringList defaults = defaultModes();
    for (int i = 0; i < m_modeList->count(); ++i) {
        QListWidgetItem *item = m_modeList->item(i);
        const QString mode = item->data(Qt::UserRole).toString();
        item->setCheckState(defaults.contains(mode) ? Qt::Checked : Qt::Unchecked);
    }
}

void ReplayStatsDialog::startCount()
{
    const QStringList modes = checkedModes();
    if (modes.isEmpty()) {
        QMessageBox::information(this, windowTitle(), tr("Please check at least one game mode to count."));
        return;
    }

    QDir dir(m_folder);
    if (!dir.exists()) {
        if (m_source == GameLogSource)
            QMessageBox::warning(this, windowTitle(), tr("The game log folder does not exist:\n%1").arg(QDir::toNativeSeparators(m_folder)));
        else if (m_source == WinnerLogSource)
            QMessageBox::warning(this, windowTitle(), tr("The winner log folder does not exist:\n%1").arg(QDir::toNativeSeparators(m_folder)));
        else
            QMessageBox::warning(this, windowTitle(), tr("The replay folder does not exist:\n%1").arg(QDir::toNativeSeparators(m_folder)));
        return;
    }

    QFileInfoList entries;
    if (m_source == GameLogSource) {
        // The structured log is a single file written by the server.
        const QFileInfo info(dir.filePath("games.jsonl"));
        if (info.exists() && info.isReadable())
            entries.append(info);
        if (entries.isEmpty()) {
            QMessageBox::information(this, windowTitle(), tr("No games.jsonl was found in:\n%1").arg(QDir::toNativeSeparators(dir.absolutePath())));
            return;
        }
    } else {
        QStringList filters;
        if (m_source == WinnerLogSource)
            filters << "*.txt" << "*.TXT";
        else
            filters << "*.txt" << "*.TXT" << "*.png" << "*.PNG";
        entries = dir.entryInfoList(filters, QDir::Files | QDir::Readable, QDir::Name);
        if (entries.isEmpty()) {
            if (m_source == WinnerLogSource)
                QMessageBox::information(this, windowTitle(), tr("No winner log files were found in:\n%1").arg(QDir::toNativeSeparators(dir.absolutePath())));
            else
                QMessageBox::information(this, windowTitle(), tr("No replay files were found in:\n%1").arg(QDir::toNativeSeparators(dir.absolutePath())));
            return;
        }
    }

    const QString progressText = (m_source == GameLogSource) ? tr("Reading game log...")
                                 : (m_source == WinnerLogSource) ? tr("Reading winner logs...") : tr("Reading replay files...");
    QProgressDialog progress(progressText, tr("Cancel"), 0, entries.size(), this);
    progress.setWindowTitle(windowTitle());
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(200);
    progress.setValue(0);

    ReplayStatsCollector collector(modes);
    for (int i = 0; i < entries.size(); ++i) {
        if (progress.wasCanceled())
            return;
        if (m_source == GameLogSource)
            collector.addGameLogFile(entries.at(i).absoluteFilePath());
        else if (m_source == WinnerLogSource)
            collector.addWinnerFile(entries.at(i).absoluteFilePath());
        else
            collector.addFile(entries.at(i).absoluteFilePath());
        // QProgressDialog::setValue processes events, so Cancel stays responsive.
        progress.setValue(i + 1);
    }
    progress.setValue(entries.size());

    m_modes = collector.selectedModes();
    m_stats = collector.stats();
    m_versionStats = collector.versionStats();
    m_scannedFiles = collector.scannedFiles();

    int games = 0;
    foreach (const ReplayModeStats &stats, m_stats)
        games += stats.games;
    if (games == 0) {
        if (m_source == GameLogSource)
            QMessageBox::information(this, windowTitle(), tr("No finished games of the checked modes were found in this game log."));
        else if (m_source == WinnerLogSource)
            QMessageBox::information(this, windowTitle(), tr("No finished games of the checked modes were found in these winner logs."));
        else
            QMessageBox::information(this, windowTitle(), tr("No finished games of the checked modes were found in this folder."));
        return;
    }

    rememberFolder();

    // Reading the same numbers again (even from another folder) does not save
    // a second copy: offer to open the saved one instead.
    const QString fingerprint = ReplayStatsStore::fingerprint(static_cast<int>(m_source), m_modes, m_stats, m_versionStats);
    for (int i = 0; i < m_saved.size(); ++i) {
        if (m_saved.at(i).fingerprint != fingerprint)
            continue;
        QMessageBox box(this);
        box.setWindowTitle(windowTitle());
        box.setIcon(QMessageBox::Question);
        box.setText(tr("This result is identical to a saved result from %1.").arg(m_saved.at(i).savedAt));
        box.setInformativeText(tr("Open the saved result instead of saving a duplicate?"));
        QPushButton *openButton = box.addButton(tr("Open Saved Result"), QMessageBox::AcceptRole);
        box.addButton(tr("Cancel"), QMessageBox::RejectRole);
        box.setDefaultButton(openButton);
        box.exec();
        if (box.clickedButton() == openButton) {
            applySnapshot(m_saved.at(i));
            accept();
        }
        return;
    }

    ReplayStatsSnapshot snapshot;
    snapshot.winnerLog = (m_source == WinnerLogSource);
    snapshot.gameLog = (m_source == GameLogSource);
    snapshot.folder = m_folder;
    snapshot.scannedFiles = m_scannedFiles;
    snapshot.modes = m_modes;
    snapshot.stats = m_stats;
    snapshot.versionStats = m_versionStats;
    ReplayStatsStore::save(&snapshot);

    accept();
}

ReplayStatsResultDialog::ReplayStatsResultDialog(const QString &folder, const QStringList &modes,
                                                 const QMap<QString, ReplayModeStats> &stats,
                                                 const QMap<QString, QMap<QString, ReplayModeStats> > &versionStats,
                                                 int sourceKind, int scannedFiles, QWidget *parent)
    : QDialog(parent), m_folder(folder), m_modes(modes), m_stats(stats), m_versionStats(versionStats),
      m_winnerLog(sourceKind == 1), m_gameLog(sourceKind == 2)
{
    setWindowTitle(tr("Replay Win Rate Statistics"));

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);

    int files = 0;
    int games = 0;
    int draws = 0;
    int skipped = 0;
    foreach (const ReplayModeStats &entry, m_stats) {
        files += entry.files;
        games += entry.games;
        draws += entry.draws;
        skipped += entry.skipped;
    }
    if (scannedFiles >= 0)
        files = scannedFiles;

    QStringList allVersions;
    for (QMap<QString, QMap<QString, ReplayModeStats> >::const_iterator it = m_versionStats.constBegin();
         it != m_versionStats.constEnd(); ++it) {
        foreach (const QString &version, it.value().keys()) {
            if (!allVersions.contains(version))
                allVersions.append(version);
        }
    }
    allVersions = sortedVersionList(allVersions);

    QLabel *summary = new QLabel(this);
    summary->setObjectName("summaryLabel");
    summary->setWordWrap(true);
    summary->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto appendVersionList = [&summary, &allVersions]() {
        if (allVersions.isEmpty())
            return;
        QStringList labels;
        foreach (const QString &version, allVersions)
            labels.append(versionLabel(version));
        summary->setText(summary->text() + "\n" + tr("Versions: %1").arg(labels.join(", ")));
    };
    if (m_gameLog) {
        summary->setText(tr("Game log folder: %1\nGames counted: %2, draws: %3, invalid records skipped: %4.")
                             .arg(QDir::toNativeSeparators(QDir(m_folder).absolutePath()), QString::number(games),
                                  QString::number(draws), QString::number(skipped)));
        appendVersionList();
    } else if (m_winnerLog) {
        summary->setText(tr("Winner log folder: %1\n%2 winner log files scanned: %3 games counted, %4 draws, %5 invalid records skipped.")
                             .arg(QDir::toNativeSeparators(QDir(m_folder).absolutePath()), QString::number(files), QString::number(games),
                                  QString::number(draws), QString::number(skipped)));
        appendVersionList();
    } else {
        summary->setText(tr("Folder: %1\n%2 replay files scanned: %3 games counted, %4 draws, %5 incomplete files skipped.")
                             .arg(QDir::toNativeSeparators(QDir(m_folder).absolutePath()), QString::number(files), QString::number(games),
                                  QString::number(draws), QString::number(skipped)));
        appendVersionList();
    }
    layout->addWidget(summary);

    QTabWidget *tabs = new QTabWidget(this);
    tabs->setObjectName("modeTabs");
    foreach (const QString &mode, m_modes) {
        const ReplayModeStats modeStats = m_stats.value(mode);
        tabs->addTab(buildModePage(mode, modeStats, m_versionStats.value(mode)),
                     tr("%1 (%2 games)").arg(modeName(mode), QString::number(modeStats.games)));
    }
    layout->addWidget(tabs, 1);

    QString noteText;
    if (m_gameLog) {
        noteText = tr("Note: the server game log (etc/winner/games.jsonl) records every finished game once, with the real mode, every seat's true generals (including hidden hegemony generals), human/robot seats and the winner. All-robot games, very early surrenders and 1v1/1v3/XMode games are not recorded.")
            + "\n" + tr("Version filtering uses the version recorded for each game; older entries without a version are grouped as Unknown version.");
    } else if (m_winnerLog) {
        noteText = tr("Note: server winner logs only contain identity games and hegemony games, and robot seats are counted as well. Old hegemony entries where a multi-player winning side was logged as all losses are skipped as invalid. 03_1v2, 04_2v2 and low-seat games appear only once the server records them.")
            + "\n" + tr("Winner logs do not record the game version; versions are assigned from each game's date using the release date of each version (games before the earliest known release or without a date are grouped as Unknown version).");
    } else {
        noteText = tr("Note: every player's client saves its own copy of the same game, so a network game played by several human players is counted once per copy. Replays also do not reliably record which seats were robots.");
    }
    QLabel *note = new QLabel(noteText, this);
    note->setObjectName("noteLabel");
    note->setWordWrap(true);
    note->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    layout->addWidget(note);

    QHBoxLayout *buttonRow = new QHBoxLayout;
    QPushButton *exportButton = new QPushButton(tr("Export CSV..."), this);
    exportButton->setAutoDefault(false);
    connect(exportButton, SIGNAL(clicked()), this, SLOT(exportCsv()));

    QPushButton *exportFlatButton = new QPushButton(tr("Export Flat CSV..."), this);
    exportFlatButton->setAutoDefault(false);
    connect(exportFlatButton, SIGNAL(clicked()), this, SLOT(exportFlatCsv()));

    QPushButton *exportXlsxButton = new QPushButton(tr("Export Excel..."), this);
    exportXlsxButton->setAutoDefault(false);
    connect(exportXlsxButton, SIGNAL(clicked()), this, SLOT(exportXlsx()));

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
    QPushButton *closeButton = buttonBox->button(QDialogButtonBox::Close);
    closeButton->setText(tr("Close"));
    // Enter in a filter widget must not trigger the dialog's default button
    // and close the statistics window; the Close button stays clickable only.
    closeButton->setDefault(false);
    closeButton->setAutoDefault(false);
    connect(buttonBox, SIGNAL(rejected()), this, SLOT(reject()));

    buttonRow->addWidget(exportButton);
    buttonRow->addWidget(exportFlatButton);
    buttonRow->addWidget(exportXlsxButton);
    buttonRow->addStretch();
    buttonRow->addWidget(buttonBox);
    layout->addLayout(buttonRow);

    fitWindowToScreen(this, QSize(1280, 820), QSize(620, 400), 100, 100);
}

QWidget *ReplayStatsResultDialog::buildModePage(const QString &mode, const ReplayModeStats &stats,
                                                const QMap<QString, ReplayModeStats> &versions)
{
    ModePage *page = new ModePage(mode, stats, versions, (m_winnerLog ? 1 : (m_gameLog ? 2 : 0)), this);
    m_modePages.insert(mode, page);
    return page;
}

QString ReplayStatsResultDialog::buildCsv() const
{
    QString out;
    if (m_gameLog)
        out += csvRow(QStringList() << tr("Game Log Folder") << QDir::toNativeSeparators(QDir(m_folder).absolutePath()));
    else if (m_winnerLog)
        out += csvRow(QStringList() << tr("Winner Log Folder") << QDir::toNativeSeparators(QDir(m_folder).absolutePath()));
    else
        out += csvRow(QStringList() << tr("Replay Folder") << QDir::toNativeSeparators(QDir(m_folder).absolutePath()));
    out += csvRow(QStringList() << tr("Exported At") << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    out += "\r\n";

    foreach (const QString &mode, m_modes) {
        const ReplayModeStats stats = m_stats.value(mode);
        const ExportFilters filters = exportFiltersForMode(m_modePages, mode);
        out += csvRow(QStringList() << tr("Mode") << modeTitle(mode)
                                    << ((m_winnerLog || m_gameLog) ? tr("Log Files") : tr("Replay Files")) << QString::number(stats.files)
                                    << tr("Games") << QString::number(stats.games) << tr("Draws") << QString::number(stats.draws)
                                    << tr("Skipped") << QString::number(stats.skipped));
        out += "\r\n";

        appendCampCsv(&out, mode, stats);
        out += "\r\n";
        appendGeneralCsv(&out, mode, stats, filters);
        out += "\r\n";
        if (isHegemonyMode(mode)) {
            appendHegemonyCsv(&out, mode, stats, filters);
            out += "\r\n";
        }

        const QMap<QString, ReplayModeStats> versions = m_versionStats.value(mode);
        const QStringList versionOrder = sortedVersions(versions);
        if (versionOrder.size() <= 1)
            continue;

        const bool logSource = (m_winnerLog || m_gameLog);
        const QString fileCountLabel = logSource ? tr("Log Files") : tr("Replay Files");

        // One summary row per version with both camp win rate figures of that version.
        const QStringList camps = sortedCamps(mode, stats.camps);
        QStringList headers;
        headers << tr("Version") << fileCountLabel << tr("Games") << tr("Draws") << tr("Skipped");
        foreach (const QString &camp, camps)
            headers << tr("%1 Win Rate when Fielded").arg(campLabel(camp))
                    << tr("%1 Share of All Games").arg(campLabel(camp));
        out += csvRow(headers);
        foreach (const QString &version, versionOrder) {
            const ReplayModeStats entry = versions.value(version);
            QStringList row;
            row << versionLabel(version) << QString::number(entry.files) << QString::number(entry.games)
                << QString::number(entry.draws) << QString::number(entry.skipped);
            foreach (const QString &camp, camps) {
                const ReplayTally tally = entry.camps.value(camp);
                row << percentText(tally.wins, tally.games) << percentText(tally.wins, entry.games);
            }
            out += csvRow(row);
        }
        out += "\r\n";

        // Then the full camp and general tables of every version.
        foreach (const QString &version, versionOrder) {
            const ReplayModeStats entry = versions.value(version);
            out += csvRow(QStringList() << tr("Version") << versionLabel(version) << fileCountLabel << QString::number(entry.files)
                                        << tr("Games") << QString::number(entry.games) << tr("Draws") << QString::number(entry.draws)
                                        << tr("Skipped") << QString::number(entry.skipped));
            if (entry.games == 0) {
                out += "\r\n";
                continue;
            }
            out += "\r\n";

            appendCampCsv(&out, mode, entry);
            out += "\r\n";
            appendGeneralCsv(&out, mode, entry, filters);
            out += "\r\n";
            if (isHegemonyMode(mode)) {
                appendHegemonyCsv(&out, mode, entry, filters);
                out += "\r\n";
            }
        }
    }

    return out;
}

QByteArray ReplayStatsResultDialog::buildXlsx() const
{
    const bool logSource = (m_winnerLog || m_gameLog);
    const QString fileCountLabel = logSource ? tr("Log Files") : tr("Replay Files");

    XSheet overview;
    overview.name = tr("Summary");
    overview.title = tr("Win Rate Overview");
    overview.header << tr("Mode") << fileCountLabel << tr("Games") << tr("Draws") << tr("Skipped");
    foreach (const QString &mode, m_modes) {
        const ReplayModeStats stats = m_stats.value(mode);
        XCell modeCell = XCell::textCell(modeTitle(mode));
        modeCell.align = 1;
        QList<XCell> row;
        row << modeCell << XCell::intCell(stats.files) << XCell::intCell(stats.games)
            << XCell::intCell(stats.draws) << XCell::intCell(stats.skipped);
        overview.rows << row;
    }

    QList<XSheet> sheets;
    sheets << overview;

    foreach (const QString &mode, m_modes) {
        const ReplayModeStats stats = m_stats.value(mode);
        const QString base = modeName(mode);
        const bool hegemony = isHegemonyMode(mode);
        const ExportFilters filters = exportFiltersForMode(m_modePages, mode);

        XSheet camp = buildCampXSheet(mode, stats);
        camp.name = base + "-" + tr("Camp");
        sheets << camp;

        XSheet general = buildGeneralXSheet(mode, stats, filters);
        general.name = base + "-" + tr("General");
        sheets << general;

        if (hegemony) {
            XSheet single = buildHegemonySingleXSheet(mode, stats, filters.singleSearch);
            single.name = base + "-" + tr("Single General");
            sheets << single;
            XSheet pairs = buildHegemonyPairXSheet(mode, stats, filters.pairSearch);
            pairs.name = base + "-" + tr("Combo");
            sheets << pairs;
        }

        const QMap<QString, ReplayModeStats> versions = m_versionStats.value(mode);
        if (versions.size() > 1) {
            XSheet versionSheet = buildVersionXSheet(mode, stats, versions, fileCountLabel);
            versionSheet.name = base + "-" + tr("Version");
            sheets << versionSheet;
        }
    }

    // Excel limits sheet names to 31 characters and rejects duplicates.
    QStringList usedNames;
    for (int i = 0; i < sheets.size(); ++i) {
        const QString name = sanitizeSheetName(sheets.at(i).name);
        QString unique = name;
        int suffix = 2;
        while (usedNames.contains(unique)) {
            const QString tail = QString(" (%1)").arg(suffix++);
            unique = name.left(31 - tail.size()) + tail;
        }
        sheets[i].name = unique;
        usedNames << unique;
    }

    XlsxStyles styles;
    QList<QByteArray> sheetXml;
    for (int i = 0; i < sheets.size(); ++i)
        sheetXml << xlsxSheetXml(sheets.at(i), &styles);

    QList<ZipEntry> files;

    QString contentTypes = QString::fromLatin1("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
        "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>");
    for (int i = 0; i < sheets.size(); ++i) {
        contentTypes += QString::fromLatin1("<Override PartName=\"/xl/worksheets/sheet%1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>").arg(i + 1);
    }
    contentTypes += QString::fromLatin1("</Types>");
    files << qMakePair(QString::fromLatin1("[Content_Types].xml"), contentTypes.toUtf8());

    const QString rootRels = QString::fromLatin1("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"xl/workbook.xml\"/>"
        "</Relationships>");
    files << qMakePair(QString::fromLatin1("_rels/.rels"), rootRels.toUtf8());

    QString workbook = QString::fromLatin1("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
        "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"><sheets>");
    for (int i = 0; i < sheets.size(); ++i) {
        workbook += QString::fromLatin1("<sheet name=\"%1\" sheetId=\"%2\" r:id=\"rId%2\"/>")
                        .arg(xlsxEscape(sheets.at(i).name)).arg(i + 1);
    }
    workbook += QString::fromLatin1("</sheets></workbook>");
    files << qMakePair(QString::fromLatin1("xl/workbook.xml"), workbook.toUtf8());

    QString workbookRels = QString::fromLatin1("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">");
    for (int i = 0; i < sheets.size(); ++i) {
        workbookRels += QString::fromLatin1("<Relationship Id=\"rId%1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" Target=\"worksheets/sheet%1.xml\"/>").arg(i + 1);
    }
    workbookRels += QString::fromLatin1("<Relationship Id=\"rId%1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>").arg(sheets.size() + 1);
    workbookRels += QString::fromLatin1("</Relationships>");
    files << qMakePair(QString::fromLatin1("xl/_rels/workbook.xml.rels"), workbookRels.toUtf8());

    files << qMakePair(QString::fromLatin1("xl/styles.xml"), styles.toXml().toUtf8());

    for (int i = 0; i < sheets.size(); ++i)
        files << qMakePair(QString::fromLatin1("xl/worksheets/sheet%1.xml").arg(i + 1), sheetXml.at(i));

    return makeStoredZip(files);
}

QString ReplayStatsResultDialog::buildFlatCsv() const
{
    QString out;
    QStringList header;
    header << tr("Mode") << tr("Version") << tr("Type") << tr("English Name") << tr("Chinese Name")
           << tr("Identity") << tr("Standard Lord") << tr("Pick Rate") << tr("Avg per Game")
           << tr("Games") << tr("Wins") << tr("Win Rate") << tr("Share of All Games");
    out += csvRow(header);

    foreach (const QString &mode, m_modes) {
        const QString modeLabel = modeName(mode);
        const bool hegemony = isHegemonyMode(mode);
        const bool identity = isIdentityMode(mode);
        const ExportFilters filters = exportFiltersForMode(m_modePages, mode);
        const QMap<QString, ReplayModeStats> versions = m_versionStats.value(mode);

        QStringList versionKeys;
        versionKeys << QString();
        if (versions.size() > 1) {
            const QStringList order = sortedVersions(versions);
            foreach (const QString &version, order) {
                if (versions.value(version).games > 0)
                    versionKeys << version;
            }
        }

        foreach (const QString &versionKey, versionKeys) {
            const bool perVersion = !versionKey.isEmpty();
            const ReplayModeStats stats = perVersion ? versions.value(versionKey) : m_stats.value(mode);
            const QString versionText = perVersion ? versionLabel(versionKey) : tr("All Versions");

            foreach (const QString &camp, sortedCamps(mode, stats.camps)) {
                const ReplayTally tally = stats.camps.value(camp);
                out += csvRow(QStringList() << modeLabel << versionText << tr("Camp") << QString() << QString()
                                            << campLabel(camp) << QString() << QString() << QString()
                                            << QString::number(tally.games) << QString::number(tally.wins)
                                            << percentText(tally.wins, tally.games) << percentText(tally.wins, stats.games));
            }

            foreach (const ReplayGeneralTally &tally, sortedGenerals(stats.generals)) {
                if (hegemony ? !passesSingleExportFilter(tally, filters.singleSearch)
                             : !passesGeneralExportFilter(tally, filters))
                    continue;
                out += csvRow(QStringList() << modeLabel << versionText
                                            << (hegemony ? tr("Hegemony Single General") : tr("General"))
                                            << displayGeneralName(tally.name) << chineseGeneralName(mode, tally.name)
                                            << roleLabel(mode, mainRoleOf(tally))
                                            << ((identity && isStandardLord(tally.name)) ? QString::fromUtf8("○") : QString())
                                            << (hegemony ? QString() : percentText(tally.games, stats.games))
                                            << (hegemony ? QString::number(stats.games > 0 ? static_cast<double>(tally.games) / stats.games : 0.0, 'f', 2) : QString())
                                            << QString::number(tally.games) << QString::number(tally.wins)
                                            << percentText(tally.wins, tally.games) << QString());
            }

            if (hegemony) {
                foreach (const ReplayPairTally &pair, sortedPairs(stats.pairs)) {
                    if (!passesPairExportFilter(mode, pair, filters.pairSearch))
                        continue;
                    out += csvRow(QStringList() << modeLabel << versionText << tr("Hegemony Combo")
                                                << (displayGeneralName(pair.first) + " + " + displayGeneralName(pair.second))
                                                << (generalLabel(mode, pair.first) + " + " + generalLabel(mode, pair.second))
                                                << roleLabel(mode, mainRoleOf(pair)) << QString() << QString() << QString()
                                                << QString::number(pair.games) << QString::number(pair.wins)
                                                << percentText(pair.wins, pair.games) << QString());
                }
            }
        }
    }
    return out;
}

void ReplayStatsResultDialog::exportCsv()
{
    const QString defaultName = QDir(m_folder).filePath(
        QString("winrate-%1.csv").arg(QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss")));
    QString filename = QFileDialog::getSaveFileName(this, tr("Export Win Rate Table"), defaultName, tr("CSV files (*.csv)"));
    if (filename.isEmpty())
        return;
    if (!filename.endsWith(".csv", Qt::CaseInsensitive))
        filename += ".csv";

    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, windowTitle(), tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(filename)).arg(file.errorString()));
        return;
    }

    // UTF-8 with a BOM so spreadsheet programs pick the right encoding.
    const QString out = buildCsv();
    file.write("\xEF\xBB\xBF");
    file.write(out.toUtf8());
    file.close();
    if (file.error() != QFile::NoError) {
        QMessageBox::warning(this, windowTitle(), tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(filename)).arg(file.errorString()));
        return;
    }

    QMessageBox::information(this, windowTitle(), tr("Win rate table exported to:\n%1").arg(QDir::toNativeSeparators(filename)));
}

void ReplayStatsResultDialog::exportFlatCsv()
{
    const QString defaultName = QDir(m_folder).filePath(
        QString("winrate-flat-%1.csv").arg(QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss")));
    QString filename = QFileDialog::getSaveFileName(this, tr("Export Win Rate Table"), defaultName, tr("CSV files (*.csv)"));
    if (filename.isEmpty())
        return;
    if (!filename.endsWith(".csv", Qt::CaseInsensitive))
        filename += ".csv";

    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, windowTitle(), tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(filename)).arg(file.errorString()));
        return;
    }

    // UTF-8 with a BOM so spreadsheet programs pick the right encoding.
    file.write("\xEF\xBB\xBF");
    file.write(buildFlatCsv().toUtf8());
    file.close();
    if (file.error() != QFile::NoError) {
        QMessageBox::warning(this, windowTitle(), tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(filename)).arg(file.errorString()));
        return;
    }

    QMessageBox::information(this, windowTitle(), tr("Win rate table exported to:\n%1").arg(QDir::toNativeSeparators(filename)));
}

void ReplayStatsResultDialog::exportXlsx()
{
    const QString defaultName = QDir(m_folder).filePath(
        QString("winrate-%1.xlsx").arg(QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss")));
    QString filename = QFileDialog::getSaveFileName(this, tr("Export Win Rate Table"), defaultName, tr("Excel Workbook (*.xlsx)"));
    if (filename.isEmpty())
        return;
    if (!filename.endsWith(".xlsx", Qt::CaseInsensitive))
        filename += ".xlsx";

    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, windowTitle(), tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(filename)).arg(file.errorString()));
        return;
    }

    const QByteArray data = buildXlsx();
    file.write(data);
    file.close();
    if (file.error() != QFile::NoError) {
        QMessageBox::warning(this, windowTitle(), tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(filename)).arg(file.errorString()));
        return;
    }

    QMessageBox::information(this, windowTitle(), tr("Win rate table exported to:\n%1").arg(QDir::toNativeSeparators(filename)));
}
