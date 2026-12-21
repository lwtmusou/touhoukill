#include "replaystats.h"
#include "protocol.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

using namespace QSanProtocol;

namespace {

// The packet is a JSON array whose fourth field is the command; reading that
// one number lets us skip parsing the JSON of the many packets stats never
// looks at. Works on the raw line so no copy is made for skipped packets.
int peekCommand(const QByteArray &line, int start)
{
    int pos = start;
    if (pos >= line.size() || line.at(pos) != '[')
        return -1;

    ++pos;
    for (int field = 0; field < 3; ++field) {
        const int comma = line.indexOf(',', pos);
        if (comma < 0)
            return -1;
        pos = comma + 1;
    }

    int end = line.indexOf(',', pos);
    if (end < 0)
        end = line.indexOf(']', pos);
    if (end < 0)
        return -1;
    bool ok = false;
    const int command = line.mid(pos, end - pos).trimmed().toInt(&ok);
    return ok ? command : -1;
}

bool readStringArray(const QJsonValue &value, QStringList *out)
{
    if (!value.isArray())
        return false;
    out->clear();
    foreach (const QJsonValue &entry, value.toArray())
        out->append(entry.toString());
    return true;
}

bool isPlaceholderGeneral(const QString &name)
{
    return name.isEmpty() || name == "anjiang" || name.startsWith("sujiang");
}

struct SeatProperties
{
    QString general1;
    QString general2;
    QString role;
};

void applyProperty(SeatProperties *properties, const QString &property, const QString &value)
{
    if (property == "general")
        properties->general1 = value;
    else if (property == "general2")
        properties->general2 = value;
    else if (property == "role")
        properties->role = value;
}

bool isIdentityMode(const QString &mode)
{
    return mode.endsWith("p") || mode.endsWith("pd") || mode.endsWith("pz");
}

bool isHegemonyRole(const QString &role)
{
    return role == "wei" || role == "shu" || role == "wu" || role == "qun" || role == "careerist";
}

// Seat-role pattern each mode hands out (see Engine::getRoles): Z lord,
// C loyalist, N renegade, F rebel. 08pz and 10pz swap the renegade for a
// loyalist; 03_1v2 and 04_2v2 have their own fixed line-ups.
QString identityModeForRoles(const QMap<QString, int> &roleCounts, int seats)
{
    struct Pattern {
        const char *mode;
        const char *roles;
    };
    static const Pattern patterns[] = {
        {"02p", "ZF"},
        {"03p", "ZFN"},
        {"04p", "ZNFF"},
        {"05p", "ZCFFN"},
        {"06p", "ZCFFFN"},
        {"06pd", "ZCFFNN"},
        {"07p", "ZCCFFFN"},
        {"08p", "ZCCFFFFN"},
        {"08pd", "ZCCFFFNN"},
        {"08pz", "ZCCFFFFC"},
        {"09p", "ZCCCFFFFN"},
        {"10p", "ZCCCFFFFFN"},
        {"10pd", "ZCCCFFFFNN"},
        {"10pz", "ZCCCFFFFFC"},
        {"03_1v2", "ZFF"},
        {"04_2v2", "CFFC"}
    };

    const int count = static_cast<int>(sizeof(patterns) / sizeof(patterns[0]));
    for (int i = 0; i < count; ++i) {
        if (qstrlen(patterns[i].roles) != seats)
            continue;
        QMap<QString, int> expected;
        for (const char *c = patterns[i].roles; *c != '\0'; ++c) {
            const QString role = (*c == 'Z') ? QString("lord")
                                 : (*c == 'C') ? QString("loyalist")
                                 : (*c == 'N') ? QString("renegade")
                                               : QString("rebel");
            expected[role]++;
        }
        if (expected == roleCounts)
            return QString::fromLatin1(patterns[i].mode);
    }
    return QString();
}

// The image form of a replay stores the compressed text in the pixels, with a
// four byte length in front; this mirrors Recorder::PNG2TXT.
QByteArray readImageReplay(const QString &filename)
{
    QImage image(filename);
    if (image.isNull())
        return QByteArray();

    image = image.convertToFormat(QImage::Format_ARGB32);
    const uchar *bits = image.bits();
    const qint32 size = *reinterpret_cast<const qint32 *>(bits);
    const int capacity = image.width() * image.height() * 4 - static_cast<int>(sizeof(qint32));
    if (size <= 0 || size > capacity)
        return QByteArray();

    QByteArray compressed(reinterpret_cast<const char *>(bits + sizeof(qint32)), size);
    return qUncompress(compressed);
}

// Reads the date at the start of a winner-log block. Current files write
// "Date: MM/dd hh:mm:ss" (the year comes from the YYYYMM file name); very old
// files write "Date: MM/dd/yy hh:mm:ss".
QDate parseWinnerDate(const QString &line, int yearHint)
{
    const QString rest = line.mid(5).trimmed();    // after "Date:"
    const QString datePart = rest.section(' ', 0, 0);
    const QStringList ymd = datePart.split('/');
    if (ymd.size() < 2)
        return QDate();

    bool monthOk = false;
    bool dayOk = false;
    const int month = ymd.at(0).toInt(&monthOk);
    const int day = ymd.at(1).toInt(&dayOk);
    int year = yearHint;
    if (ymd.size() >= 3) {
        bool yearOk = false;
        year = ymd.at(2).toInt(&yearOk);
        if (!yearOk)
            return QDate();
        if (ymd.at(2).size() <= 2)
            year += (year < 70) ? 2000 : 1900;
    }
    if (!monthOk || !dayOk || year <= 0)
        return QDate();
    const QDate date(year, month, day);
    return date.isValid() ? date : QDate();
}

} // namespace

QList<QByteArray> ReplayStats::readLines(const QString &filename)
{
    QByteArray raw;
    if (filename.endsWith(".png", Qt::CaseInsensitive)) {
        raw = readImageReplay(filename);
    } else {
        QFile file(filename);
        if (!file.open(QIODevice::ReadOnly))
            return QList<QByteArray>();
        raw = file.readAll();
    }
    return raw.split('\n');
}

bool ReplayStats::parseGame(const QList<QByteArray> &lines, ReplayGameRecord *game)
{
    if (game == nullptr)
        return false;
    *game = ReplayGameRecord();

    QString mode;
    QString selfName;
    QStringList addedOrder;
    QStringList arrangedSeats;
    QHash<QString, SeatProperties> properties;
    SeatProperties pendingSelf;
    QMap<int, QString> patchChunks;
    int patchTotal = -1;
    QString winner;
    QStringList overRoles;
    bool hasGameOver = false;

    foreach (const QByteArray &line, lines) {
        const int space = line.indexOf(' ');
        if (space < 0)
            continue;

        const int start = space + 1;
        const int command = peekCommand(line, start);
        switch (command) {
        case S_COMMAND_SETUP:
        case S_COMMAND_CHECK_VERSION:
        case S_COMMAND_ADD_PLAYER:
        case S_COMMAND_REMOVE_PLAYER:
        case S_COMMAND_ARRANGE_SEATS:
        case S_COMMAND_SET_PROPERTY:
        case S_COMMAND_OMNISCIENT_PATCH:
        case S_COMMAND_GAME_OVER:
            break;
        default:
            continue;
        }

        // Most property packets carry hp, phase, flags and the like; only the
        // few that can name a general or a role are worth parsing.
        if (command == S_COMMAND_SET_PROPERTY && !line.contains("\"general\"") && !line.contains("\"general2\"")
            && !line.contains("\"role\"") && !line.contains("\"objectName\""))
            continue;

        const QByteArray json = line.mid(start).trimmed();
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(json, &error);
        if (error.error != QJsonParseError::NoError || !doc.isArray())
            continue;
        const QJsonArray packet = doc.array();
        if (packet.size() < 4)
            continue;
        const QJsonValue body = packet.at(4);

        if (command == S_COMMAND_SETUP) {
            if (body.isString()) {
                const QStringList fields = body.toString().split(':');
                if (fields.size() > 1)
                    mode = fields.at(1);
            }
        } else if (command == S_COMMAND_CHECK_VERSION) {
            if (body.isString()) {
                // "20201212:TouhouSatsu": server version number then mod name.
                // Used as the version label only when the file name has none.
                const QString raw = body.toString();
                const int colon = raw.indexOf(':');
                game->version = colon > 0 ? raw.left(colon) : raw;
            }
        } else if (command == S_COMMAND_ADD_PLAYER) {
            const QJsonArray info = body.toArray();
            if (!info.isEmpty())
                addedOrder.append(info.at(0).toString());
        } else if (command == S_COMMAND_REMOVE_PLAYER) {
            addedOrder.removeAll(body.toString());
        } else if (command == S_COMMAND_ARRANGE_SEATS) {
            QStringList names;
            if (readStringArray(body, &names))
                arrangedSeats = names;
        } else if (command == S_COMMAND_SET_PROPERTY) {
            const QJsonArray args = body.toArray();
            if (args.size() < 3 || !args.at(0).isString() || !args.at(1).isString() || !args.at(2).isString())
                continue;

            const QString who = args.at(0).toString();
            const QString property = args.at(1).toString();
            const QString value = args.at(2).toString();
            if (who == "MG_SELF") {
                if (property == "objectName") {
                    selfName = value;
                    SeatProperties &bag = properties[selfName];
                    if (!pendingSelf.general1.isEmpty())
                        bag.general1 = pendingSelf.general1;
                    if (!pendingSelf.general2.isEmpty())
                        bag.general2 = pendingSelf.general2;
                    if (!pendingSelf.role.isEmpty())
                        bag.role = pendingSelf.role;
                    pendingSelf = SeatProperties();
                } else if (selfName.isEmpty()) {
                    applyProperty(&pendingSelf, property, value);
                } else {
                    applyProperty(&properties[selfName], property, value);
                }
            } else {
                applyProperty(&properties[who], property, value);
            }
        } else if (command == S_COMMAND_OMNISCIENT_PATCH) {
            const QJsonArray args = body.toArray();
            if (args.size() >= 3) {
                patchChunks.insert(args.at(0).toInt(), args.at(2).toString());
                patchTotal = args.at(1).toInt();
            }
        } else if (command == S_COMMAND_GAME_OVER) {
            const QJsonArray args = body.toArray();
            if (args.size() >= 2) {
                winner = args.at(0).toString();
                QStringList roles;
                if (readStringArray(args.at(1), &roles)) {
                    overRoles = roles;
                    hasGameOver = true;
                }
            }
        }
    }

    game->mode = normalizeMode(mode);
    if (mode.isEmpty() || !hasGameOver)
        return false;

    QStringList seats = arrangedSeats;
    if (seats.isEmpty()) {
        if (!selfName.isEmpty())
            seats.append(selfName);
        foreach (const QString &name, addedOrder) {
            if (!name.isEmpty() && !seats.contains(name))
                seats.append(name);
        }
    }
    if (seats.isEmpty() || seats.size() != overRoles.size())
        return false;

    // The omniscient patch sent right before game over also carries every
    // seat's real general. Games normally reveal that on their own when they
    // end; the patch only fills gaps (a recording without the final reveals).
    QHash<QString, QString> patchRoles;
    QHash<QString, QPair<QString, QString> > patchGenerals;
    if (patchTotal > 0 && patchChunks.size() >= patchTotal) {
        QString payload;
        for (int i = 0; i < patchTotal; ++i)
            payload += patchChunks.value(i);

        const QJsonObject object = QJsonDocument::fromJson(payload.toUtf8()).object();
        foreach (const QJsonValue &entry, object.value("roles").toArray()) {
            const QJsonArray pair = entry.toArray();
            if (pair.size() >= 2)
                patchRoles.insert(pair.at(0).toString(), pair.at(1).toString());
        }
        foreach (const QJsonValue &entry, object.value("generals").toArray()) {
            const QJsonArray pair = entry.toArray();
            if (pair.size() >= 2) {
                const QJsonArray names = pair.at(1).toArray();
                const QString first = names.size() > 0 ? names.at(0).toString() : QString();
                const QString second = names.size() > 1 ? names.at(1).toString() : QString();
                patchGenerals.insert(pair.at(0).toString(), qMakePair(first, second));
            }
        }
    }

    const QStringList winners = winner.split('+', QString::SkipEmptyParts);
    game->winner = winner;
    game->draw = (winner == ".");
    for (int i = 0; i < seats.size(); ++i) {
        const QString name = seats.at(i);
        ReplaySeatRecord seat;
        seat.objectName = name;
        seat.role = overRoles.at(i);

        const SeatProperties bag = properties.value(name);
        if (seat.role.isEmpty())
            seat.role = patchRoles.value(name, bag.role);
        seat.general1 = bag.general1;
        seat.general2 = bag.general2;
        if (isPlaceholderGeneral(seat.general1) && patchGenerals.contains(name))
            seat.general1 = patchGenerals.value(name).first;
        if (isPlaceholderGeneral(seat.general2) && patchGenerals.contains(name))
            seat.general2 = patchGenerals.value(name).second;

        seat.won = !game->draw && (winners.contains(seat.role) || winners.contains(name));
        game->seats.append(seat);
    }

    return true;
}

bool ReplayStats::readGame(const QString &filename, ReplayGameRecord *game)
{
    const QList<QByteArray> lines = readLines(filename);
    if (lines.isEmpty())
        return false;
    return parseGame(lines, game);
}

QList<ReplayWinnerGame> ReplayStats::parseWinnerLog(const QList<QByteArray> &lines, int yearHint)
{
    QList<ReplayWinnerGame> games;

    // First split the file into "Date:" blocks, keeping each header line.
    QList<QStringList> blocks;
    QStringList blockHeaders;
    QStringList rows;
    QString header;
    bool inBlock = false;
    foreach (const QByteArray &rawLine, lines) {
        QString line = QString::fromUtf8(rawLine).trimmed();
        if (line.startsWith(QChar(0xFEFF)))
            line = line.mid(1);
        if (line.isEmpty())
            continue;
        if (line.startsWith("Date:")) {
            if (inBlock) {
                blocks.append(rows);
                blockHeaders.append(header);
            }
            rows.clear();
            header = line;
            inBlock = true;
        } else if (inBlock) {
            rows.append(line);
        }
    }
    if (inBlock) {
        blocks.append(rows);
        blockHeaders.append(header);
    }

    for (int blockIndex = 0; blockIndex < blocks.size(); ++blockIndex) {
        const QStringList &block = blocks.at(blockIndex);
        if (block.isEmpty())
            continue;

        ReplayWinnerGame game;
        const QDate date = parseWinnerDate(blockHeaders.at(blockIndex), yearHint);
        if (date.isValid())
            game.date = date.toString(Qt::ISODate);
        QMap<QString, int> roleCounts;
        bool hasHegemonyRole = false;
        bool anyWin = false;
        bool allDraw = true;
        bool valid = true;

        foreach (const QString &row, block) {
            // "general role seat human/robot win/lose/draw"
            const QStringList fields = row.split(' ', QString::SkipEmptyParts);
            if (fields.size() != 5) {
                valid = false;
                break;
            }

            ReplaySeatRecord seat;
            const QStringList generals = fields.at(0).split('|');
            seat.general1 = generals.value(0);
            seat.general2 = generals.value(1);
            seat.role = fields.at(1);
            const QString result = fields.at(4);
            seat.won = (result == "win");
            if (seat.won)
                anyWin = true;
            if (result != "draw")
                allDraw = false;
            if (isHegemonyRole(seat.role))
                hasHegemonyRole = true;
            roleCounts[seat.role]++;
            game.seats.append(seat);
        }
        if (!valid)
            continue;

        const int seats = block.size();
        if (hasHegemonyRole) {
            if (seats < 2 || seats > 10)
                continue;
            game.mode = QString("hegemony_%1").arg(seats, 2, 10, QLatin1Char('0'));
        } else {
            game.mode = identityModeForRoles(roleCounts, seats);
        }
        if (game.mode.isEmpty())
            continue;

        game.draw = allDraw;
        // A block where nobody won and nobody drew has no usable result: old
        // servers logged every seat as "lose" when a hegemony team won with
        // several players (the winner string joins object names, the check
        // was on the role), and a few 2016/2017 identity blocks look the same.
        game.questionable = !allDraw && !anyWin;
        games.append(game);
    }

    return games;
}

QList<ReplayWinnerGame> ReplayStats::parseGameLog(const QList<QByteArray> &lines)
{
    QList<ReplayWinnerGame> games;
    foreach (const QByteArray &rawLine, lines) {
        const QByteArray line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(line, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject())
            continue;

        const QJsonObject object = doc.object();
        const QString mode = normalizeMode(object.value("mode").toString());
        if (mode.isEmpty())
            continue;

        ReplayWinnerGame game;
        game.mode = mode;
        game.version = object.value("version").toString().trimmed();
        game.draw = object.value("draw").toBool(false) || object.value("winner").toString() == ".";
        bool anyWin = false;
        bool valid = true;
        const QJsonArray players = object.value("players").toArray();
        foreach (const QJsonValue &entry, players) {
            const QJsonObject player = entry.toObject();
            ReplaySeatRecord seat;
            seat.objectName = player.value("name").toString();
            seat.role = player.value("role").toString();
            seat.general1 = player.value("general").toString();
            seat.general2 = player.value("general2").toString();
            const QString result = player.value("result").toString();
            seat.won = (result == "win");
            if (seat.won)
                anyWin = true;
            if (player.contains("human"))
                seat.robot = !player.value("human").toBool(true);
            if (seat.role.isEmpty()) {
                valid = false;
                break;
            }
            game.seats.append(seat);
        }
        if (!valid || game.seats.isEmpty())
            continue;

        // A game where nobody won and nobody drew has no usable result.
        game.questionable = !game.draw && !anyWin;
        games.append(game);
    }
    return games;
}

QString ReplayStats::normalizeMode(const QString &mode)
{
    if (!mode.startsWith("hegemony_"))
        return mode;

    bool ok = false;
    const int count = mode.mid(9).toInt(&ok);
    if (!ok || count <= 0)
        return mode;
    return QString("hegemony_%1").arg(count, 2, 10, QLatin1Char('0'));
}

QString ReplayStats::canonicalGeneralName(const QString &name)
{
    // Removed generals are not counted in any statistic.
    if (name == "yuyuko_xwm" || name == "yuyuko_xwm_hegemony")
        return QString();

    // shirasawa is the old name of keine_sp; both the standard and the
    // hegemony variant are merged under the current name.
    if (name == "shirasawa")
        return QString("keine_sp");
    if (name == "shirasawa_hegemony")
        return QString("keine_sp_hegemony");
    return name;
}

QString ReplayStats::versionFromFilename(const QString &filename)
{
    const QString name = QFileInfo(filename).fileName();
    if (!name.startsWith('V'))
        return QString();

    const int space = name.indexOf(' ');
    const QString token = (space < 0) ? name : name.left(space);
    if (token.size() < 2 || !token.at(1).isDigit())
        return QString();
    for (int i = 1; i < token.size(); ++i) {
        const QChar c = token.at(i);
        if (!c.isDigit() && c != '.')
            return QString();
    }
    return token;
}

namespace {

struct VersionRelease
{
    int year;
    int month;
    int day;
    const char *version;
};

// Release dates of the versions the game reported as its version name: the
// return value of Engine::getVersionName up to 2022-09-16, and from then on
// VERSIONNUMBER / VERSION in QSanguosha.pro. Sorted by release date.
const VersionRelease kVersionReleases[] = {
    {2015, 12, 11, "V0.7"},
    {2015, 12, 12, "V0.70"},
    {2016, 1, 8, "V0.80"},
    {2016, 1, 23, "V0.71"},
    {2016, 1, 24, "V0.80"},
    {2016, 3, 19, "V0.80alpha"},
    {2016, 7, 27, "V0.80beta"},
    {2016, 12, 10, "V0.80"},
    {2017, 1, 15, "V0.8.1"},
    {2017, 2, 20, "V0.8.2"},
    {2017, 3, 25, "V0.8.3"},
    {2017, 5, 7, "V0.8.4"},
    {2017, 5, 29, "V0.8.5"},
    {2017, 8, 14, "V0.8.6"},
    {2017, 11, 25, "V0.8.7"},
    {2018, 2, 10, "V0.8.8"},
    {2018, 4, 14, "V0.8.9"},
    {2018, 9, 2, "V0.8.10"},
    {2018, 10, 8, "V0.8.11"},
    {2018, 11, 11, "V0.8.12"},
    {2018, 12, 8, "V0.8.13"},
    {2018, 12, 12, "V0.9.0"},
    {2018, 12, 25, "V0.9.1"},
    {2019, 2, 3, "V0.9.2"},
    {2019, 8, 30, "V0.9.3"},
    {2019, 10, 11, "V0.9.4"},
    {2020, 3, 15, "V0.9.5"},
    {2020, 3, 31, "V0.9.6"},
    {2020, 9, 13, "V0.9.7"},
    {2020, 9, 26, "V0.9.8"},
    {2020, 10, 29, "V0.9.9"},
    {2020, 12, 12, "V0.10.0"},
    {2021, 2, 21, "V0.10.1"},
    {2021, 3, 30, "V0.10.2"},
    {2021, 10, 6, "V0.10.3"},
    {2022, 3, 27, "V0.10.4"},
    {2022, 3, 27, "V0.10.5"},
    {2022, 9, 16, "V0.10.7"},
    {2022, 12, 11, "V0.10.8"},
    {2024, 7, 21, "V0.10.9"},
    {2024, 7, 27, "V0.10.10"},
    {2025, 7, 5, "V0.10.11"}
};

} // namespace

QString ReplayStats::versionForDate(const QDate &date)
{
    if (!date.isValid())
        return QString();

    QString version;
    const int count = static_cast<int>(sizeof(kVersionReleases) / sizeof(kVersionReleases[0]));
    for (int i = 0; i < count; ++i) {
        const VersionRelease &release = kVersionReleases[i];
        if (QDate(release.year, release.month, release.day) > date)
            break;
        version = QString::fromLatin1(release.version);
    }
    return version;
}

QDate ReplayStats::releaseDateForVersion(const QString &version)
{
    const int count = static_cast<int>(sizeof(kVersionReleases) / sizeof(kVersionReleases[0]));
    for (int i = 0; i < count; ++i) {
        const VersionRelease &release = kVersionReleases[i];
        if (version == QLatin1String(release.version))
            return QDate(release.year, release.month, release.day);
    }
    return QDate();
}

QString ReplayStats::campOf(const QString &mode, const QString &role)
{
    if (mode == "03_1v2") {
        if (role == "lord")
            return "landlord";
        if (role == "rebel")
            return "peasant";
        return role;
    }
    if (mode == "04_2v2")
        return role;
    if (isIdentityMode(mode)) {
        if (role == "lord" || role == "loyalist")
            return "lord+loyalist";
        return role;
    }
    return role;
}

ReplayStatsCollector::ReplayStatsCollector(const QStringList &modes)
    : m_scannedFiles(0)
{
    foreach (const QString &mode, modes) {
        const QString canonical = ReplayStats::normalizeMode(mode);
        if (m_stats.contains(canonical))
            continue;
        m_modes.append(canonical);
        ReplayModeStats stats;
        stats.mode = canonical;
        m_stats.insert(canonical, stats);
    }
}

bool ReplayStatsCollector::addFile(const QString &filename)
{
    const QList<QByteArray> lines = ReplayStats::readLines(filename);
    if (lines.isEmpty())
        return false;

    ReplayGameRecord game;
    const bool complete = ReplayStats::parseGame(lines, &game);
    const QString mode = ReplayStats::normalizeMode(game.mode);
    if (mode.isEmpty() || !m_stats.contains(mode))
        return false;

    QString version = ReplayStats::versionFromFilename(filename);
    if (version.isEmpty())
        version = game.version;
    if (version.isEmpty())
        version = "?";

    ReplayModeStats &stats = m_stats[mode];
    ReplayModeStats &versionStats = m_versionStats[mode][version];
    stats.files++;
    versionStats.files++;
    ++m_scannedFiles;
    if (!complete) {
        stats.skipped++;
        versionStats.skipped++;
        return true;
    }
    if (game.draw) {
        stats.draws++;
        versionStats.draws++;
        return true;
    }

    addGame(game, stats);
    addGame(game, versionStats);
    return true;
}

namespace {

// The year of a winner log file name: YYYYMM.txt (current) or YYYYMMDD.txt
// (2016-2017 files), optionally prefixed with "Heg". 0 when the name does not
// have one of these forms.
int winnerLogYear(const QString &filename)
{
    QString base = QFileInfo(filename).completeBaseName();
    if (base.startsWith("Heg", Qt::CaseInsensitive))
        base = base.mid(3);
    if (base.size() != 6 && base.size() != 8)
        return 0;
    for (int i = 0; i < base.size(); ++i) {
        if (!base.at(i).isDigit())
            return 0;
    }
    return base.left(4).toInt();
}

} // namespace

bool ReplayStatsCollector::addWinnerFile(const QString &filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QList<ReplayWinnerGame> games =
        ReplayStats::parseWinnerLog(file.readAll().split('\n'), winnerLogYear(filename));
    QSet<QString> touchedModes;
    QMap<QString, QSet<QString> > touchedVersions;
    foreach (const ReplayWinnerGame &game, games) {
        if (game.mode.isEmpty() || !m_stats.contains(game.mode))
            continue;
        addWinnerGame(game, m_stats[game.mode]);
        // Winner logs have no version field either. Use the game date: the
        // version is the latest one released on or before that day. A block
        // without a usable date (or before the first known release) is
        // grouped as unknown.
        const QDate date = QDate::fromString(game.date, Qt::ISODate);
        QString version = ReplayStats::versionForDate(date);
        if (version.isEmpty())
            version = "?";
        addWinnerGame(game, m_versionStats[game.mode][version]);
        touchedModes.insert(game.mode);
        touchedVersions[game.mode].insert(version);
    }

    if (touchedModes.isEmpty())
        return false;

    foreach (const QString &mode, touchedModes) {
        m_stats[mode].files++;
        foreach (const QString &version, touchedVersions.value(mode))
            m_versionStats[mode][version].files++;
    }
    ++m_scannedFiles;
    return true;
}

bool ReplayStatsCollector::addGameLogFile(const QString &filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QList<ReplayWinnerGame> games = ReplayStats::parseGameLog(file.readAll().split('\n'));
    QSet<QString> touchedModes;
    QMap<QString, QSet<QString> > touchedVersions;
    foreach (const ReplayWinnerGame &game, games) {
        if (game.mode.isEmpty() || !m_stats.contains(game.mode))
            continue;
        addWinnerGame(game, m_stats[game.mode]);
        // Older game-log lines have no version; group them as unknown.
        const QString version = game.version.isEmpty() ? QString("?") : game.version;
        addWinnerGame(game, m_versionStats[game.mode][version]);
        touchedModes.insert(game.mode);
        touchedVersions[game.mode].insert(version);
    }

    if (touchedModes.isEmpty())
        return false;

    foreach (const QString &mode, touchedModes) {
        m_stats[mode].files++;
        foreach (const QString &version, touchedVersions.value(mode))
            m_versionStats[mode][version].files++;
    }
    ++m_scannedFiles;
    return true;
}

void ReplayStatsCollector::addWinnerGame(const ReplayWinnerGame &game, ReplayModeStats &stats)
{
    if (game.questionable) {
        stats.skipped++;
        return;
    }
    if (game.draw) {
        stats.draws++;
        return;
    }

    ReplayGameRecord record;
    record.mode = game.mode;
    record.seats = game.seats;
    addGame(record, stats);
}

void ReplayStatsCollector::addGame(const ReplayGameRecord &game, ReplayModeStats &stats)
{
    stats.games++;

    QSet<QString> seenCamps;
    QSet<QString> wonCamps;
    foreach (const ReplaySeatRecord &seat, game.seats) {
        const QString camp = ReplayStats::campOf(game.mode, seat.role);
        if (!camp.isEmpty()) {
            seenCamps.insert(camp);
            if (seat.won)
                wonCamps.insert(camp);
        }

        QStringList generals;
        if (!isPlaceholderGeneral(seat.general1)) {
            const QString general = ReplayStats::canonicalGeneralName(seat.general1);
            if (!general.isEmpty())
                generals.append(general);
        }
        if (!isPlaceholderGeneral(seat.general2)) {
            const QString general = ReplayStats::canonicalGeneralName(seat.general2);
            if (!general.isEmpty() && !generals.contains(general))
                generals.append(general);
        }

        foreach (const QString &general, generals) {
            ReplayGeneralTally &tally = stats.generals[general];
            if (tally.name.isEmpty())
                tally.name = general;
            tally.games++;
            if (seat.won)
                tally.wins++;

            ReplayTally &roleTally = tally.byRole[seat.role];
            roleTally.games++;
            if (seat.won)
                roleTally.wins++;
        }

        // Hegemony: the two generals of this seat form a pair only inside this
        // very game; nothing is combined across games.
        if (game.mode.startsWith("hegemony_") && generals.size() == 2) {
            QString first = generals.at(0);
            QString second = generals.at(1);
            if (second < first)
                qSwap(first, second);
            ReplayPairTally &pair = stats.pairs[first + "|" + second];
            if (pair.first.isEmpty()) {
                pair.first = first;
                pair.second = second;
                pair.role = seat.role;
            }
            pair.games++;
            pair.byRole[seat.role].games++;
            if (seat.won) {
                pair.wins++;
                pair.byRole[seat.role].wins++;
            }
        }
    }

    foreach (const QString &camp, seenCamps)
        stats.camps[camp].games++;
    foreach (const QString &camp, wonCamps)
        stats.camps[camp].wins++;
}

namespace {

QJsonObject tallyToJson(const ReplayTally &tally)
{
    QJsonObject object;
    object.insert("games", tally.games);
    object.insert("wins", tally.wins);
    return object;
}

ReplayTally tallyFromJson(const QJsonObject &object)
{
    ReplayTally tally;
    tally.games = object.value("games").toInt();
    tally.wins = object.value("wins").toInt();
    return tally;
}

QJsonObject modeStatsToJson(const ReplayModeStats &stats)
{
    QJsonObject object;
    object.insert("files", stats.files);
    object.insert("games", stats.games);
    object.insert("draws", stats.draws);
    object.insert("skipped", stats.skipped);

    QJsonObject camps;
    for (QMap<QString, ReplayTally>::const_iterator it = stats.camps.constBegin(); it != stats.camps.constEnd(); ++it)
        camps.insert(it.key(), tallyToJson(it.value()));
    object.insert("camps", camps);

    QJsonObject generals;
    for (QMap<QString, ReplayGeneralTally>::const_iterator it = stats.generals.constBegin();
         it != stats.generals.constEnd(); ++it) {
        const ReplayGeneralTally &tally = it.value();
        QJsonObject entry;
        entry.insert("games", tally.games);
        entry.insert("wins", tally.wins);
        QJsonObject byRole;
        for (QMap<QString, ReplayTally>::const_iterator rit = tally.byRole.constBegin();
             rit != tally.byRole.constEnd(); ++rit)
            byRole.insert(rit.key(), tallyToJson(rit.value()));
        entry.insert("byRole", byRole);
        generals.insert(it.key(), entry);
    }
    object.insert("generals", generals);

    QJsonObject pairs;
    for (QMap<QString, ReplayPairTally>::const_iterator it = stats.pairs.constBegin();
         it != stats.pairs.constEnd(); ++it) {
        const ReplayPairTally &pair = it.value();
        QJsonObject entry;
        entry.insert("first", pair.first);
        entry.insert("second", pair.second);
        entry.insert("role", pair.role);
        entry.insert("games", pair.games);
        entry.insert("wins", pair.wins);
        QJsonObject pairByRole;
        for (QMap<QString, ReplayTally>::const_iterator rit = pair.byRole.constBegin();
             rit != pair.byRole.constEnd(); ++rit)
            pairByRole.insert(rit.key(), tallyToJson(rit.value()));
        entry.insert("byRole", pairByRole);
        pairs.insert(it.key(), entry);
    }
    object.insert("pairs", pairs);
    return object;
}

ReplayModeStats modeStatsFromJson(const QJsonObject &object, const QString &mode)
{
    ReplayModeStats stats;
    stats.mode = mode;
    stats.files = object.value("files").toInt();
    stats.games = object.value("games").toInt();
    stats.draws = object.value("draws").toInt();
    stats.skipped = object.value("skipped").toInt();

    const QJsonObject camps = object.value("camps").toObject();
    for (QJsonObject::const_iterator it = camps.constBegin(); it != camps.constEnd(); ++it)
        stats.camps.insert(it.key(), tallyFromJson(it.value().toObject()));

    const QJsonObject generals = object.value("generals").toObject();
    for (QJsonObject::const_iterator it = generals.constBegin(); it != generals.constEnd(); ++it) {
        const QString name = ReplayStats::canonicalGeneralName(it.key());
        if (name.isEmpty())
            continue;
        const QJsonObject entry = it.value().toObject();
        ReplayGeneralTally &tally = stats.generals[name];
        if (tally.name.isEmpty())
            tally.name = name;
        tally.games += entry.value("games").toInt();
        tally.wins += entry.value("wins").toInt();
        const QJsonObject byRole = entry.value("byRole").toObject();
        for (QJsonObject::const_iterator rit = byRole.constBegin(); rit != byRole.constEnd(); ++rit) {
            const ReplayTally part = tallyFromJson(rit.value().toObject());
            ReplayTally &roleTally = tally.byRole[rit.key()];
            roleTally.games += part.games;
            roleTally.wins += part.wins;
        }
    }

    const QJsonObject pairs = object.value("pairs").toObject();
    for (QJsonObject::const_iterator it = pairs.constBegin(); it != pairs.constEnd(); ++it) {
        const QJsonObject entry = it.value().toObject();
        ReplayPairTally pair;
        pair.first = ReplayStats::canonicalGeneralName(entry.value("first").toString());
        pair.second = ReplayStats::canonicalGeneralName(entry.value("second").toString());
        if (pair.first.isEmpty() || pair.second.isEmpty() || pair.first == pair.second)
            continue;
        if (pair.second < pair.first)
            qSwap(pair.first, pair.second);
        pair.role = entry.value("role").toString();
        pair.games = entry.value("games").toInt();
        pair.wins = entry.value("wins").toInt();
        const QJsonObject byRole = entry.value("byRole").toObject();
        for (QJsonObject::const_iterator rit = byRole.constBegin(); rit != byRole.constEnd(); ++rit)
            pair.byRole.insert(rit.key(), tallyFromJson(rit.value().toObject()));
        if (pair.byRole.isEmpty() && !pair.role.isEmpty()) {
            // Snapshots written before pairs were split by faction.
            ReplayTally legacy;
            legacy.games = pair.games;
            legacy.wins = pair.wins;
            pair.byRole.insert(pair.role, legacy);
        }
        ReplayPairTally &target = stats.pairs[pair.first + "|" + pair.second];
        if (target.first.isEmpty()) {
            target.first = pair.first;
            target.second = pair.second;
            target.role = pair.role;
        }
        target.games += pair.games;
        target.wins += pair.wins;
        for (QMap<QString, ReplayTally>::const_iterator rit = pair.byRole.constBegin();
             rit != pair.byRole.constEnd(); ++rit) {
            ReplayTally &roleTally = target.byRole[rit.key()];
            roleTally.games += rit.value().games;
            roleTally.wins += rit.value().wins;
        }
    }
    return stats;
}

} // namespace

int ReplayStatsSnapshot::totalGames() const
{
    int games = 0;
    foreach (const ReplayModeStats &entry, stats)
        games += entry.games;
    return games;
}

QString ReplayStatsStore::cacheDir()
{
    return QDir(QDir::currentPath()).absoluteFilePath("winrate_cache");
}

// Fingerprint form of a mode's stats: the saved JSON without the pair faction
// breakdown, so results saved before pairs carried a per-faction split keep
// matching the same replays.
QJsonObject fingerprintModeStatsToJson(const ReplayModeStats &stats)
{
    QJsonObject object = modeStatsToJson(stats);
    QJsonObject pairs = object.value("pairs").toObject();
    for (QJsonObject::iterator it = pairs.begin(); it != pairs.end(); ++it) {
        QJsonObject entry = it.value().toObject();
        entry.remove("byRole");
        it.value() = entry;
    }
    object.insert("pairs", pairs);
    return object;
}

// Source kinds shared with the statistics dialog: 0 = saved replays,
// 1 = server winner text logs, 2 = structured server game log (games.jsonl).
static QString sourceKindName(int sourceKind)
{
    if (sourceKind == 2)
        return "games";
    if (sourceKind == 1)
        return "winner";
    return "replays";
}

static int snapshotSourceKind(const ReplayStatsSnapshot &snapshot)
{
    if (snapshot.gameLog)
        return 2;
    if (snapshot.winnerLog)
        return 1;
    return 0;
}

QString ReplayStatsStore::fingerprint(int sourceKind, const QStringList &modes,
                                      const QMap<QString, ReplayModeStats> &stats,
                                      const QMap<QString, QMap<QString, ReplayModeStats> > &versionStats)
{
    QJsonObject root;
    root.insert("source", sourceKindName(sourceKind));

    QStringList sortedModes = modes;
    qSort(sortedModes);

    QJsonArray modeArray;
    foreach (const QString &mode, sortedModes)
        modeArray.append(mode);
    root.insert("modes", modeArray);

    QJsonObject statsObject;
    foreach (const QString &mode, sortedModes) {
        if (stats.contains(mode))
            statsObject.insert(mode, fingerprintModeStatsToJson(stats.value(mode)));
    }
    root.insert("stats", statsObject);

    QJsonObject versionObject;
    for (QMap<QString, QMap<QString, ReplayModeStats> >::const_iterator it = versionStats.constBegin();
         it != versionStats.constEnd(); ++it) {
        QJsonObject versions;
        for (QMap<QString, ReplayModeStats>::const_iterator vit = it.value().constBegin();
             vit != it.value().constEnd(); ++vit)
            versions.insert(vit.key(), fingerprintModeStatsToJson(vit.value()));
        versionObject.insert(it.key(), versions);
    }
    root.insert("versionStats", versionObject);

    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha1).toHex());
}

QList<ReplayStatsSnapshot> ReplayStatsStore::loadAll()
{
    QList<ReplayStatsSnapshot> list;
    QDir dir(cacheDir());
    if (!dir.exists())
        return list;

    const QFileInfoList entries = dir.entryInfoList(QStringList() << "*.json", QDir::Files | QDir::Readable, QDir::Time);
    foreach (const QFileInfo &info, entries) {
        QFile file(info.absoluteFilePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject())
            continue;
        const QJsonObject root = doc.object();
        if (root.value("version").toInt() != 1)
            continue;

        ReplayStatsSnapshot snapshot;
        snapshot.file = info.absoluteFilePath();
        snapshot.savedAt = root.value("savedAt").toString();
        snapshot.timestamp = static_cast<qint64>(root.value("timestamp").toDouble());
        if (snapshot.timestamp <= 0)
            snapshot.timestamp = info.lastModified().toMSecsSinceEpoch();
        if (snapshot.savedAt.isEmpty())
            snapshot.savedAt = info.lastModified().toString("yyyy-MM-dd hh:mm:ss");
        const QString source = root.value("source").toString();
        snapshot.winnerLog = (source == "winner");
        snapshot.gameLog = (source == "games");
        snapshot.folder = root.value("folder").toString();
        snapshot.scannedFiles = root.value("scannedFiles").toInt(-1);
        foreach (const QJsonValue &mode, root.value("modes").toArray())
            snapshot.modes.append(mode.toString());

        const QJsonObject statsObject = root.value("stats").toObject();
        for (QJsonObject::const_iterator it = statsObject.constBegin(); it != statsObject.constEnd(); ++it) {
            const ReplayModeStats entry = modeStatsFromJson(it.value().toObject(), it.key());
            snapshot.stats.insert(it.key(), entry);
            if (!snapshot.modes.contains(it.key()))
                snapshot.modes.append(it.key());
        }
        if (snapshot.stats.isEmpty())
            continue;

        const QJsonObject versionObject = root.value("versionStats").toObject();
        for (QJsonObject::const_iterator it = versionObject.constBegin(); it != versionObject.constEnd(); ++it) {
            const QJsonObject versions = it.value().toObject();
            QMap<QString, ReplayModeStats> perVersion;
            for (QJsonObject::const_iterator vit = versions.constBegin(); vit != versions.constEnd(); ++vit)
                perVersion.insert(vit.key(), modeStatsFromJson(vit.value().toObject(), it.key()));
            snapshot.versionStats.insert(it.key(), perVersion);
        }

        // Always recompute from the loaded numbers instead of trusting the
        // stored string: earlier versions hashed with an older formula, and
        // their results should still match a fresh scan of the same data.
        snapshot.fingerprint = fingerprint(snapshotSourceKind(snapshot), snapshot.modes, snapshot.stats, snapshot.versionStats);
        list.append(snapshot);
    }

    std::sort(list.begin(), list.end(), [](const ReplayStatsSnapshot &a, const ReplayStatsSnapshot &b) {
        if (a.timestamp != b.timestamp)
            return a.timestamp > b.timestamp;
        return a.file < b.file;
    });
    return list;
}

bool ReplayStatsStore::save(ReplayStatsSnapshot *snapshot)
{
    if (snapshot == nullptr)
        return false;
    if (!QDir().mkpath(cacheDir()))
        return false;

    snapshot->timestamp = QDateTime::currentMSecsSinceEpoch();
    snapshot->savedAt = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    snapshot->fingerprint = fingerprint(snapshotSourceKind(*snapshot), snapshot->modes, snapshot->stats, snapshot->versionStats);

    QDir dir(cacheDir());
    QString file = dir.filePath(QString("winrate-%1.json").arg(snapshot->timestamp));
    while (QFile::exists(file)) {
        ++snapshot->timestamp;
        file = dir.filePath(QString("winrate-%1.json").arg(snapshot->timestamp));
    }
    snapshot->file = QFileInfo(file).absoluteFilePath();

    QJsonObject root;
    root.insert("version", 1);
    root.insert("savedAt", snapshot->savedAt);
    root.insert("timestamp", static_cast<double>(snapshot->timestamp));
    root.insert("source", sourceKindName(snapshot->gameLog ? 2 : (snapshot->winnerLog ? 1 : 0)));
    root.insert("folder", snapshot->folder);
    root.insert("scannedFiles", snapshot->scannedFiles);
    QJsonArray modes;
    foreach (const QString &mode, snapshot->modes)
        modes.append(mode);
    root.insert("modes", modes);
    root.insert("fingerprint", snapshot->fingerprint);
    QJsonObject statsObject;
    foreach (const QString &mode, snapshot->modes) {
        if (snapshot->stats.contains(mode))
            statsObject.insert(mode, modeStatsToJson(snapshot->stats.value(mode)));
    }
    root.insert("stats", statsObject);
    QJsonObject versionObject;
    for (QMap<QString, QMap<QString, ReplayModeStats> >::const_iterator it = snapshot->versionStats.constBegin();
         it != snapshot->versionStats.constEnd(); ++it) {
        QJsonObject versions;
        for (QMap<QString, ReplayModeStats>::const_iterator vit = it.value().constBegin();
             vit != it.value().constEnd(); ++vit)
            versions.insert(vit.key(), modeStatsToJson(vit.value()));
        versionObject.insert(it.key(), versions);
    }
    root.insert("versionStats", versionObject);

    QFile out(file);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    out.close();
    return out.error() == QFile::NoError;
}

bool ReplayStatsStore::remove(const ReplayStatsSnapshot &snapshot)
{
    if (snapshot.file.isEmpty())
        return false;
    return QFile::remove(snapshot.file);
}
