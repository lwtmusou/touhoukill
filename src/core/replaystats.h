#ifndef _REPLAY_STATS_H
#define _REPLAY_STATS_H

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

// One seat of a finished game, as a recorded replay can tell it.
struct ReplaySeatRecord
{
    QString objectName;
    QString role;
    QString general1;
    QString general2;
    bool won;
    bool robot;     // server game log only; unknown (false) for replays

    ReplaySeatRecord() : won(false), robot(false) {}
};

struct ReplayGameRecord
{
    QString mode;
    QString version;    // server version number from the CHECK_VERSION packet, if recorded
    QString winner;
    bool draw;
    QList<ReplaySeatRecord> seats;

    ReplayGameRecord() : draw(false) {}
};

// One finished game taken from a server winner log (etc/winner/*.txt).
struct ReplayWinnerGame
{
    QString mode;       // inferred from the seat count and roles; empty if unknown
    QString version;    // version label in the server game log (games.jsonl); empty in old logs
    QString date;       // yyyy-MM-dd from a winner log's "Date:" line, when known
    bool draw;
    bool questionable;  // no winner and no draw: unreliable result, counted as skipped
    QList<ReplaySeatRecord> seats;

    ReplayWinnerGame() : draw(false), questionable(false) {}
};

// Reads recorded replays and sums up win rates. Everything here only depends on
// Qt Core/Gui; the dialog adds names, labels and translations.
class ReplayStats
{
public:
    // Lines of a replay file (.txt, or the compressed .png image form). An
    // unreadable file gives an empty list.
    static QList<QByteArray> readLines(const QString &filename);

    // Parses the packets of a replay. Returns false when the record is not a
    // complete game (no setup, no game over, or seats and roles out of step);
    // game->mode is filled as soon as the setup line has been seen.
    static bool parseGame(const QList<QByteArray> &lines, ReplayGameRecord *game);

    static bool readGame(const QString &filename, ReplayGameRecord *game);

    // Splits a server winner log (etc/winner/YYYYMM.txt or HegYYYYMM.txt) into
    // games. Each "Date:" block is one game; its mode is inferred from the
    // seat count and the roles, and its date from the "Date:" header (the year
    // is taken from the file name when the header has none, hence yearHint).
    // Blocks of unknown modes are left out.
    static QList<ReplayWinnerGame> parseWinnerLog(const QList<QByteArray> &lines, int yearHint = 0);

    // Version label ("V0.10.5") in effect on the given date, taken from the
    // release dates of the versions. Empty before the earliest known release.
    static QString versionForDate(const QDate &date);

    // Release date of a version label, invalid when the label is not known.
    static QDate releaseDateForVersion(const QString &version);

    // Reads the structured server game log (etc/winner/games.jsonl, one JSON
    // object per finished game). The mode, generals, human/robot flags and
    // per-seat results are all taken as recorded, so nothing has to be
    // inferred. Malformed lines are skipped.
    static QList<ReplayWinnerGame> parseGameLog(const QList<QByteArray> &lines);

    // Canonical mode key: the legacy "hegemony_8" becomes "hegemony_08".
    static QString normalizeMode(const QString &mode);

    // Canonical general name used by the statistics: old names of renamed
    // generals map to the current name, and removed generals return an empty
    // string so they are left out of every tally.
    static QString canonicalGeneralName(const QString &name);

    // Version label carried by an auto-saved replay file name, e.g. "V0.10.7"
    // from "V0.10.7 古明地恋(反贼)-20210123222713.txt". Empty when the
    // name does not start with a version token.
    static QString versionFromFilename(const QString &filename);

    // Camp a seat belongs to. Identity games fold the lord and the loyalists
    // into "lord+loyalist"; 03_1v2 separates "landlord" and "peasant"; 04_2v2
    // keeps "loyalist" and "rebel" as two teams; hegemony keeps the role
    // (kingdom or careerist) as it is.
    static QString campOf(const QString &mode, const QString &role);
};

struct ReplayTally
{
    int games;
    int wins;

    ReplayTally() : games(0), wins(0) {}
};

struct ReplayGeneralTally
{
    QString name;
    int games;
    int wins;
    QMap<QString, ReplayTally> byRole;

    ReplayGeneralTally() : games(0), wins(0) {}
};

// A two-general line-up of one hegemony seat (both generals held by the same
// player in the same game). Generals from different games are never paired.
// games / wins / byRole are split by the faction of the seat that held them.
struct ReplayPairTally
{
    QString first;
    QString second;
    QString role;               // faction of the first appearance (old snapshots)
    int games;
    int wins;
    QMap<QString, ReplayTally> byRole;

    ReplayPairTally() : games(0), wins(0) {}
};

struct ReplayModeStats
{
    QString mode;
    int files;      // replay files of this mode found on disk
    int games;      // finished, decisive games counted
    int draws;      // finished games without a winner (left out of the rates)
    int skipped;    // files of this mode that are not a complete game
    QMap<QString, ReplayTally> camps;
    QMap<QString, ReplayGeneralTally> generals;
    QMap<QString, ReplayPairTally> pairs;   // hegemony modes only

    ReplayModeStats() : files(0), games(0), draws(0), skipped(0) {}
};

class ReplayStatsCollector
{
public:
    explicit ReplayStatsCollector(const QStringList &modes);

    // Feeds one replay file. Returns true when the file belongs to one of the
    // selected modes.
    bool addFile(const QString &filename);

    // Feeds one server winner log file. Returns true when it contained games
    // of the selected modes.
    bool addWinnerFile(const QString &filename);

    // Feeds the structured server game log (games.jsonl). Returns true when it
    // contained games of the selected modes.
    bool addGameLogFile(const QString &filename);

    QStringList selectedModes() const { return m_modes; }
    QMap<QString, ReplayModeStats> stats() const { return m_stats; }
    // Per-mode stats split by replay version (mode -> version -> stats). The
    // key "?" collects entries whose version could not be determined. Legacy
    // winner text logs carry no version and leave this map empty; the server
    // game log is split by the version recorded in each line.
    QMap<QString, QMap<QString, ReplayModeStats> > versionStats() const { return m_versionStats; }
    // Files (replays or winner logs) that contributed to the selected modes.
    int scannedFiles() const { return m_scannedFiles; }

private:
    void addGame(const ReplayGameRecord &game, ReplayModeStats &stats);
    void addWinnerGame(const ReplayWinnerGame &game, ReplayModeStats &stats);

    QStringList m_modes;
    QMap<QString, ReplayModeStats> m_stats;
    QMap<QString, QMap<QString, ReplayModeStats> > m_versionStats;
    int m_scannedFiles;
};

// One counted result kept in the client's cache folder so it can be reopened
// later without scanning again.
struct ReplayStatsSnapshot
{
    QString file;
    QString savedAt;
    qint64 timestamp;
    bool winnerLog;
    bool gameLog;       // structured server game log (games.jsonl)
    QString folder;
    int scannedFiles;
    QStringList modes;
    QMap<QString, ReplayModeStats> stats;
    QMap<QString, QMap<QString, ReplayModeStats> > versionStats;
    QString fingerprint;

    ReplayStatsSnapshot() : timestamp(0), winnerLog(false), gameLog(false), scannedFiles(0) {}

    int totalGames() const;
};

class ReplayStatsStore
{
public:
    // Folder under the game directory that holds the saved results.
    static QString cacheDir();
    // Saved results, newest first. Unreadable files are skipped.
    static QList<ReplayStatsSnapshot> loadAll();
    // Fills savedAt, timestamp, fingerprint and file, then writes the file.
    static bool save(ReplayStatsSnapshot *snapshot);
    static bool remove(const ReplayStatsSnapshot &snapshot);

    // Identity of a counted result: source kind, modes and all numbers. The
    // folder and time are left out, so reading the same numbers again from
    // another folder still counts as a duplicate.
    // sourceKind: 0 = saved replays, 1 = server winner text logs, 2 = server
    // game log (games.jsonl).
    static QString fingerprint(int sourceKind, const QStringList &modes,
                               const QMap<QString, ReplayModeStats> &stats,
                               const QMap<QString, QMap<QString, ReplayModeStats> > &versionStats);
};

#endif
