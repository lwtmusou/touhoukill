#include "recordconverter.h"
#include "cardtablerepository.h"

#include "card.h"
#include "engine.h"
#include "protocol.h"
#include "settings.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <QVariantList>

using namespace QSanProtocol;

namespace {

struct CardDesc
{
    QString cls;
    int suit;
    int num;
};

int suitFromName(const QString &name)
{
    if (name == QLatin1String("Spade"))
        return Card::Spade;
    if (name == QLatin1String("Club"))
        return Card::Club;
    if (name == QLatin1String("Heart"))
        return Card::Heart;
    if (name == QLatin1String("Diamond"))
        return Card::Diamond;
    if (name == QLatin1String("NoSuitBlack"))
        return Card::NoSuitBlack;
    if (name == QLatin1String("NoSuitRed"))
        return Card::NoSuitRed;
    if (name == QLatin1String("NoSuit"))
        return Card::NoSuit;
    return -1;
}

QVector<CardDesc> parseOldTable(const QStringList &rows)
{
    QVector<CardDesc> result;
    result.reserve(rows.size());
    for (int i = 0; i < rows.size(); i++) {
        const QString row = rows.at(i);
        if (row.isEmpty())
            continue;
        const QStringList parts = row.split(QLatin1Char('|'));
        CardDesc desc;
        desc.cls = parts.value(0);
        desc.suit = suitFromName(parts.value(1));
        bool ok = false;
        desc.num = parts.value(2).toInt(&ok);
        if (!ok)
            desc.num = -1;
        result.append(desc);
    }
    return result;
}

// The card table this client actually built, in the same order the engine uses
// to hand out ids.  objectName is left out on purpose: the constructors derive
// it from the class name ("Slash" -> "slash", "ExNihilo" -> "ex_nihilo"), so it
// cannot be recovered from the sources the old tables were extracted from.
QVector<CardDesc> currentTable()
{
    QVector<CardDesc> result;
    const int total = Sanguosha->getCardCount();
    result.reserve(total);
    for (int i = 0; i < total; i++) {
        const Card *card = Sanguosha->getEngineCard(i);
        CardDesc desc;
        if (card == nullptr) {
            desc.suit = -1;
            desc.num = -1;
        } else {
            desc.cls = card->getClassName();
            desc.suit = int(card->getSuit());
            desc.num = card->getNumber();
        }
        result.append(desc);
    }
    return result;
}

QString cardKey(const CardDesc &desc)
{
    return desc.cls + QLatin1Char('/') + QString::number(desc.suit)
           + QLatin1Char('/') + QString::number(desc.num);
}

bool compatible(const CardDesc &old, const CardDesc &candidate)
{
    if (old.cls != candidate.cls)
        return false;
    if (old.suit >= 0 && candidate.suit != old.suit)
        return false;
    if (old.num >= 0 && candidate.num != old.num)
        return false;
    return true;
}

QVector<int> buildIdMap(const QVector<CardDesc> &oldTable, const QVector<CardDesc> &newTable)
{
    QVector<int> mapping(oldTable.size(), -1);
    QVector<bool> used(newTable.size(), false);

    // Round one: the tables are usually the same list with a few cards inserted,
    // so a card that still sits at its old position is the safest match.  This
    // also keeps the 22 equipment cards whose extracted entry has no suit or
    // number (the engine knows them) on their own index.
    const int common = qMin(oldTable.size(), newTable.size());
    for (int i = 0; i < common; i++) {
        if (!compatible(oldTable.at(i), newTable.at(i)))
            continue;
        mapping[i] = i;
        used[i] = true;
    }

    QHash<QString, QList<int> > buckets;
    for (int i = 0; i < newTable.size(); i++)
        buckets[cardKey(newTable.at(i))].append(i);

    // Round two: class, suit and number all known.
    for (int i = 0; i < oldTable.size(); i++) {
        if (mapping.at(i) >= 0)
            continue;
        const CardDesc &old = oldTable.at(i);
        if (old.suit < 0 || old.num < 0)
            continue;
        QList<int> &bucket = buckets[cardKey(old)];
        while (!bucket.isEmpty()) {
            const int j = bucket.takeFirst();
            if (used.at(j))
                continue;
            mapping[i] = j;
            used[j] = true;
            break;
        }
    }

    // Round three: same class plus whatever is known about suit and number.
    for (int i = 0; i < oldTable.size(); i++) {
        if (mapping.at(i) >= 0)
            continue;
        const CardDesc &old = oldTable.at(i);
        if (old.suit >= 0 && old.num >= 0)
            continue;
        for (int j = 0; j < newTable.size(); j++) {
            if (used.at(j))
                continue;
            if (!compatible(old, newTable.at(j)))
                continue;
            mapping[i] = j;
            used[j] = true;
            break;
        }
    }

    // Round four: same class, closest suit and number.  Only a handful of cards
    // end up here (ten in the 2017/2018 tables changed suit or number since).
    for (int i = 0; i < oldTable.size(); i++) {
        if (mapping.at(i) >= 0)
            continue;
        const CardDesc &old = oldTable.at(i);
        int best = -1;
        int bestDist = 0;
        int firstOfClass = -1;
        for (int j = 0; j < newTable.size(); j++) {
            const CardDesc &candidate = newTable.at(j);
            if (candidate.cls != old.cls)
                continue;
            if (firstOfClass < 0)
                firstOfClass = j;
            if (used.at(j))
                continue;
            const int dist = (candidate.suit != old.suit ? 10 : 0)
                             + (candidate.num != old.num ? 1 : 0);
            if (best < 0 || dist < bestDist) {
                best = j;
                bestDist = dist;
            }
        }
        if (best >= 0) {
            mapping[i] = best;
            used[best] = true;
        } else {
            mapping[i] = firstOfClass;
        }
    }

    return mapping;
}

bool isNumberValue(const QVariant &value)
{
    switch (value.type()) {
    case QVariant::Int:
    case QVariant::UInt:
    case QVariant::LongLong:
    case QVariant::ULongLong:
    case QVariant::Double:
        return true;
    default:
        return false;
    }
}

// An id the table cannot address means the table predates that card, so the
// caller counts it and tries a different build.
int mapId(int id, const QVector<int> &mapping, int *out_of_range)
{
    if (id < 0)
        return id;
    if (id >= mapping.size()) {
        if (out_of_range != nullptr)
            (*out_of_range)++;
        return Card::S_UNKNOWN_CARD_ID;
    }
    return mapping.at(id);
}

class BodyRewriter
{
public:
    BodyRewriter(const QVector<int> &mapping, int *out_of_range)
        : m_mapping(mapping)
        , m_outOfRange(out_of_range)
        , changed(0)
    {
    }

    void run(int cmd, QVariant &body);

    int changed;

private:
    void mapInPlace(QVariant &value)
    {
        if (!isNumberValue(value))
            return;
        const int id = value.toInt();
        const int mapped = mapId(id, m_mapping, m_outOfRange);
        if (mapped != id) {
            value = mapped;
            changed++;
        }
    }

    void mapListInPlace(QVariant &value)
    {
        if (value.type() != QVariant::List)
            return;
        QVariantList list = value.toList();
        for (int i = 0; i < list.size(); i++)
            mapInPlace(list[i]);
        value = list;
    }

    const QVector<int> &m_mapping;
    int *m_outOfRange;
};

void BodyRewriter::run(int cmd, QVariant &body)
{
    if (body.type() != QVariant::List)
        return;
    QVariantList list = body.toList();

    switch (cmd) {
    case S_COMMAND_CHOOSE_CARD:
        if (list.size() >= 6)
            mapListInPlace(list[5]);
        break;
    case S_COMMAND_SHOW_CARD:
        if (list.size() == 2)
            mapInPlace(list[1]);
        break;
    case S_COMMAND_SHOW_ALL_CARDS:
        if (list.size() >= 3)
            mapListInPlace(list[2]);
        break;
    case S_COMMAND_CARD_FLAG:
        if (list.size() >= 1)
            mapInPlace(list[0]);
        break;
    case S_COMMAND_SKILL_YIJI:
    case S_COMMAND_SKILL_GUANXING:
        if (list.size() >= 1)
            mapListInPlace(list[0]);
        break;
    case S_COMMAND_SKILL_GONGXIN:
        if (list.size() >= 4) {
            mapListInPlace(list[2]);
            mapListInPlace(list[3]);
        }
        break;
    case S_COMMAND_GET_CARD:
    case S_COMMAND_LOSE_CARD:
        if (list.size() >= 2) {
            for (int i = 1; i < list.size(); i++) {
                if (list.at(i).type() != QVariant::List)
                    continue;
                QVariantList move = list.at(i).toList();
                if (move.isEmpty())
                    continue;
                if (isNumberValue(move.at(0))) {
                    // Pre-2019 builds sent a plain count for face-down moves.
                    // The current parser only accepts an id list, so the whole
                    // command would otherwise be discarded and the cards would
                    // never appear to move.
                    const int count = qMax(0, move.at(0).toInt());
                    QVariantList expanded;
                    for (int k = 0; k < count; k++)
                        expanded.append(int(Card::S_UNKNOWN_CARD_ID));
                    move[0] = expanded;
                    changed++;
                } else {
                    mapListInPlace(move[0]);
                }
                list[i] = move;
            }
        }
        break;
    case S_COMMAND_LOG_EVENT:
        if (!list.isEmpty()) {
            const int event = list.at(0).toInt();
            if (event == S_GAME_EVENT_JUDGE_RESULT && list.size() >= 2) {
                mapInPlace(list[1]);
            } else if (event == S_GAME_EVENT_REVEAL_PINDIAN && list.size() >= 5) {
                mapInPlace(list[2]);
                mapInPlace(list[4]);
            }
        }
        break;
    case S_COMMAND_UPDATE_CARD:
        if (list.size() >= 1)
            mapInPlace(list[0]);
        break;
    case S_COMMAND_FILL_AMAZING_GRACE:
        // Older builds omitted the shown hand cards list.  The handler wants
        // three fields and otherwise returns early, leaving the pile empty for
        // the following TAKE_AMAZING_GRACE to crash on.
        while (list.size() < 3) {
            list.append(QVariant(QVariantList()));
            changed++;
        }
        for (int i = 0; i < qMin(3, list.size()); i++)
            mapListInPlace(list[i]);
        break;
    case S_COMMAND_TAKE_AMAZING_GRACE:
        if (list.size() >= 2)
            mapInPlace(list[1]);
        break;
    case S_COMMAND_SYNCHRONIZE_DISCARD_PILE:
    case S_COMMAND_AVAILABLE_CARDS: {
        QVariant whole = list;
        mapListInPlace(whole);
        list = whole.toList();
        break;
    }
    case S_COMMAND_SET_SHOWN_HANDCARD:
    case S_COMMAND_SET_BROKEN_EQUIP:
    case S_COMMAND_SET_KNOWN_CARDS:
        if (list.size() >= 2)
            mapListInPlace(list[1]);
        break;
    default:
        break;
    }

    body = list;
}

// Field count the current client reads out of each event, and what to append.
bool padEvent(QVariant &body)
{
    if (body.type() != QVariant::List)
        return false;
    QVariantList list = body.toList();
    if (list.isEmpty() || !isNumberValue(list.at(0)))
        return false;

    int expected = 0;
    QVariantList defaults;
    switch (list.at(0).toInt()) {
    case S_GAME_EVENT_DETACH_SKILL:
    case S_GAME_EVENT_ACQUIRE_SKILL:
    case S_GAME_EVENT_ADD_SKILL:
    case S_GAME_EVENT_LOSE_SKILL:
        expected = 4;
        defaults << true;
        break;
    case S_GAME_EVENT_HUASHEN:
        expected = 6;
        defaults << QString() << QString();
        break;
    case S_GAME_EVENT_SKIN_CHANGED:
        expected = 5;
        defaults << true;
        break;
    default:
        return false;
    }

    const int missing = expected - list.size();
    if (missing <= 0)
        return false;
    const QVariantList tail = defaults.mid(defaults.size() - missing);
    for (int i = 0; i < tail.size(); i++)
        list.append(tail.at(i));
    body = list;
    return true;
}

// Clear huashen skill names this build no longer knows.  The paint code feeds
// the name straight into getSkill()->getDescription(), while an empty name is
// skipped safely, so only the skill is dropped and the portrait stays.
bool blankHuashenSkill(QVariant &body, const QSet<QString> &knownSkills)
{
    if (body.type() != QVariant::List)
        return false;
    QVariantList list = body.toList();
    if (list.isEmpty() || !isNumberValue(list.at(0)))
        return false;
    if (list.at(0).toInt() != S_GAME_EVENT_HUASHEN)
        return false;

    bool changed = false;
    const int indexes[] = { 3, 5 };
    for (int k = 0; k < 2; k++) {
        const int index = indexes[k];
        if (index >= list.size())
            continue;
        if (list.at(index).type() != QVariant::String)
            continue;
        const QString name = list.at(index).toString();
        if (name.isEmpty() || knownSkills.contains(name))
            continue;
        list[index] = QString();
        changed = true;
    }
    if (changed)
        body = list;
    return changed;
}

// A dead skill name reached Player::addSkill(), which dereferences the result of
// Sanguosha->getSkill() without checking it.  Such packets are dropped whole.
bool referencesDeadSkill(int cmd, const QVariant &body, const QSet<QString> &knownSkills)
{
    if (cmd == S_COMMAND_LOG_EVENT) {
        if (body.type() != QVariant::List)
            return false;
        const QVariantList list = body.toList();
        if (list.size() < 3 || !isNumberValue(list.at(0)))
            return false;
        const int event = list.at(0).toInt();
        if (event != S_GAME_EVENT_ACQUIRE_SKILL && event != S_GAME_EVENT_ADD_SKILL)
            return false;
        const QVariant name = list.at(2);
        if (name.type() != QVariant::String)
            return false;
        return !knownSkills.contains(name.toString());
    }

    if (cmd == S_COMMAND_ATTACH_SKILL) {
        if (body.type() != QVariant::String)
            return false;
        return !knownSkills.contains(body.toString());
    }

    return false;
}

QString tempPathFor(const QString &filename)
{
    QString base = QFileInfo(filename).completeBaseName();
    if (base.size() > 40)
        base = base.left(40);
    const QByteArray digest = QCryptographicHash::hash(filename.toUtf8(), QCryptographicHash::Md5);
    const QString suffix = QString::fromLatin1(digest.toHex().left(8));
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    return QDir(dir).filePath(QString("QSanguosha-Replay-%1-%2.txt").arg(base, suffix));
}

} // namespace

QString RecordConverter::clientVersion()
{
    return Sanguosha->getVersionNumber();
}

QString RecordConverter::recordVersion(const QString &filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();

    QTextStream stream(&file);
    stream.setCodec("UTF-8");

    // The version packet sits within the first handful of lines, but a couple of
    // builds emitted player setup first, so allow a few hundred.
    for (int i = 0; i < 400 && !stream.atEnd(); i++) {
        const QString line = stream.readLine();
        const int space = line.indexOf(QLatin1Char(' '));
        if (space < 0)
            continue;
        const QString rest = line.mid(space + 1);
        if (!rest.startsWith(QLatin1Char('[')) || !rest.contains(QLatin1String(",74,")))
            continue;

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(rest.toUtf8(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isArray())
            continue;
        const QVariantList packet = doc.toVariant().toList();
        if (packet.size() < 5 || packet.at(3).toInt() != S_COMMAND_CHECK_VERSION)
            continue;

        QString tag = packet.at(4).toString();
        const int colon = tag.indexOf(QLatin1Char(':'));
        if (colon >= 0)
            tag = tag.left(colon);
        return tag.trimmed();
    }

    return QString();
}

namespace {

struct Attempt
{
    Attempt()
        : rewritten(0)
        , dropped(0)
        , out_of_range(0)
        , anchors(0)
        , anchor_hits(0)
    {
    }

    QString path;       // the rewritten file, empty when nothing was written
    QString reject;     // why this table was refused, empty when it was accepted
    int rewritten;
    int dropped;
    int out_of_range;   // ids the table does not reach
    int anchors;        // UPDATE_CARD packets that carry a card name
    int anchor_hits;    // ... whose name matches the entry the id maps onto
};

// What the record itself says about the table it was played at.
struct RecordLayout
{
    RecordLayout()
        : added(0)
        , total(0)
        , renegades(-1)
    {
    }

    QString mode;       // the game mode named in S_COMMAND_SETUP
    int added;          // S_COMMAND_ADD_PLAYER packets, the recorder excluded
    int total;          // seats, the recorder included; 0 until a game over packet
    int renegades;      // -1 when the record carries no game over packet
};

// Reads the few packets that describe the room.  A record whose mode this build
// does not know cannot be laid out at all: Engine::getPlayerCount() answers -1,
// RoomScene then creates no seat photos, every player_added finds nothing to
// fill, and updateTable() indexes its seat table with -1.
RecordLayout scanLayout(const QString &filename)
{
    RecordLayout layout;

    QFile input(filename);
    if (!input.open(QIODevice::ReadOnly | QIODevice::Text))
        return layout;

    QTextStream reader(&input);
    reader.setCodec("UTF-8");

    while (!reader.atEnd()) {
        const QString line = reader.readLine();
        const int space = line.indexOf(QLatin1Char(' '));
        if (space < 0)
            continue;
        const QString rest = line.mid(space + 1);
        if (!rest.startsWith(QLatin1Char('[')))
            continue;

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(rest.toUtf8(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isArray())
            continue;

        const QVariantList packet = doc.toVariant().toList();
        if (packet.size() < 5)
            continue;

        const int cmd = packet.at(3).toInt();
        if (cmd == S_COMMAND_ADD_PLAYER) {
            layout.added++;
        } else if (cmd == S_COMMAND_SETUP) {
            const QStringList fields = packet.at(4).toString().split(QLatin1Char(':'));
            // The setup string is name:mode:timeout:nullification:packages:flags.
            // Counting from the right keeps working when the room name holds colons.
            const int mode_index = fields.size() - 5;
            if (mode_index >= 0)
                layout.mode = fields.at(mode_index);
        } else if (cmd == S_COMMAND_GAME_OVER) {
            const QVariantList body = packet.at(4).toList();
            if (body.size() >= 2 && body.at(1).type() == QVariant::List) {
                const QVariantList roles = body.at(1).toList();
                int renegades = 0;
                for (int i = 0; i < roles.size(); i++) {
                    if (roles.at(i).toString() == QLatin1String("renegade"))
                        renegades++;
                }
                layout.renegades = renegades;
                layout.total = roles.size();
            }
        }
    }

    // add player packets cover everyone but the recorder.
    if (layout.total == 0)
        layout.total = layout.added + 1;

    return layout;
}

// Picks a mode this build can lay out.  Returns an empty string when the mode
// already works (nothing to rewrite) or when the record does not say enough.
QString normalizedGameMode(const RecordLayout &layout)
{
    if (layout.mode.isEmpty() || Sanguosha->getPlayerCount(layout.mode) > 0)
        return QString();
    if (layout.total < 2 || layout.total > 10)
        return QString();

    const QString prefix = QString("%1p").arg(layout.total, 2, 10, QLatin1Char('0'));

    QStringList suffixes;
    if (layout.renegades == 0)
        suffixes << "z";
    else if (layout.renegades == 2)
        suffixes << "d";
    else
        suffixes << QString() << "d" << "z";

    for (int i = 0; i < suffixes.size(); i++) {
        const QString candidate = prefix + suffixes.at(i);
        if (Sanguosha->getPlayerCount(candidate) == layout.total)
            return candidate;
    }

    return QString();
}

// Rewrites \a filename using one build's table.  A temporary file is written
// even when the result is refused, because a partly wrong table still beats
// playing the record untouched: the packet repairs are the same either way.
Attempt convertWith(const QString &filename, const QVector<CardDesc> &oldTable,
                    const QVector<CardDesc> &newTable, const QSet<QString> &knownSkills,
                    const QString &current, const QString &forcedMode)
{
    Attempt attempt;

    QFile input(filename);
    if (!input.open(QIODevice::ReadOnly | QIODevice::Text))
        return attempt;

    const QString outPath = tempPathFor(filename);
    QFile output(outPath);
    if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return attempt;

    const QVector<int> mapping = buildIdMap(oldTable, newTable);

    QTextStream reader(&input);
    reader.setCodec("UTF-8");
    QTextStream writer(&output);
    writer.setCodec("UTF-8");

    int rewritten = 0;
    int dropped = 0;
    BodyRewriter rewriter(mapping, &attempt.out_of_range);

    while (!reader.atEnd()) {
        const QString line = reader.readLine();
        const int space = line.indexOf(QLatin1Char(' '));
        if (space < 0) {
            writer << line << '\n';
            continue;
        }
        const QString stamp = line.left(space);
        const QString rest = line.mid(space + 1);
        if (!rest.startsWith(QLatin1Char('['))) {
            writer << line << '\n';
            continue;
        }

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(rest.toUtf8(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isArray()) {
            writer << line << '\n';
            continue;
        }

        QVariantList packet = doc.toVariant().toList();
        if (packet.size() < 5) {
            writer << line << '\n';
            continue;
        }

        const int cmd = packet.at(3).toInt();
        QVariant bodyValue = packet.at(4);

        if (referencesDeadSkill(cmd, bodyValue, knownSkills)) {
            dropped++;
            continue;
        }

        bool touched = false;
        if (cmd == S_COMMAND_LOG_EVENT) {
            // Both helpers key off body[0], which is an event type only for this
            // command.  A card update whose first id happens to be 10 would look
            // like a huashen event otherwise.
            touched = padEvent(bodyValue);
            if (blankHuashenSkill(bodyValue, knownSkills))
                touched = true;
        }

        if (cmd == S_COMMAND_CHECK_VERSION) {
            const QString tag = bodyValue.toString();
            const int colon = tag.indexOf(QLatin1Char(':'));
            const QString mod = colon >= 0 ? tag.mid(colon + 1) : QString("TouhouSatsu");
            const QString replaced = current + QLatin1Char(':') + mod;
            if (replaced != tag) {
                bodyValue = replaced;
                touched = true;
            }
        } else if (cmd == S_COMMAND_UPDATE_CARD) {
            if (isNumberValue(bodyValue)) {
                // Very old builds sent the bare id instead of a one element list.
                const int id = bodyValue.toInt();
                const int mapped = mapId(id, mapping, &attempt.out_of_range);
                if (mapped != id) {
                    bodyValue = mapped;
                    touched = true;
                }
            } else {
                const int before = rewriter.changed;
                rewriter.run(cmd, bodyValue);
                if (rewriter.changed != before)
                    touched = true;

                // The packet carries the card name beside its id.  A table that
                // maps the id onto another card is the wrong table for this
                // record, and the name is the only evidence of that.
                const QVariantList fields = bodyValue.toList();
                if (fields.size() >= 4 && fields.at(3).type() == QVariant::String) {
                    const QString name = fields.at(3).toString();
                    const int id = fields.at(0).toInt();
                    if (!name.isEmpty() && id >= 0 && id < newTable.size()) {
                        attempt.anchors++;
                        if (newTable.at(id).cls.compare(name, Qt::CaseInsensitive) == 0)
                            attempt.anchor_hits++;
                    }
                }
            }
        } else if (cmd == S_COMMAND_SETUP && !forcedMode.isEmpty()) {
            const QStringList fields = bodyValue.toString().split(QLatin1Char(':'));
            const int mode_index = fields.size() - 5;
            if (mode_index >= 0 && fields.at(mode_index) != forcedMode) {
                QStringList replaced = fields;
                replaced[mode_index] = forcedMode;
                bodyValue = replaced.join(QLatin1Char(':'));
                touched = true;
            }
        } else {
            const int before = rewriter.changed;
            rewriter.run(cmd, bodyValue);
            if (rewriter.changed != before)
                touched = true;
        }

        if (!touched) {
            writer << line << '\n';
            continue;
        }

        packet[4] = bodyValue;
        const QJsonDocument rebuilt(QJsonArray::fromVariantList(packet));
        writer << stamp << ' ' << QString::fromUtf8(rebuilt.toJson(QJsonDocument::Compact)) << '\n';
        rewritten++;
    }

    input.close();
    output.close();

    if (attempt.out_of_range > 0) {
        attempt.reject = QString("%1 card ids out of range").arg(attempt.out_of_range);
    } else if (attempt.anchors >= 20 && attempt.anchor_hits * 100 < attempt.anchors * 60) {
        attempt.reject = QString("card names matched %1 of %2")
                             .arg(attempt.anchor_hits)
                             .arg(attempt.anchors);
    }

    attempt.rewritten = rewritten;
    attempt.dropped = dropped;
    attempt.path = outPath;
    return attempt;
}

} // namespace

QString RecordConverter::prepare(const QString &filename, bool *converted, QString *summary)
{
    if (converted != nullptr)
        *converted = false;
    if (summary != nullptr)
        summary->clear();

    const QString version = recordVersion(filename);
    const QString current = clientVersion();

    // Some records name a room mode this build never implemented (older custom
    // scenarios did).  Their seats cannot be laid out at all, so that one packet
    // is worth rewriting even when the build dates match.
    const RecordLayout layout = scanLayout(filename);
    const QString forcedMode = normalizedGameMode(layout);

    // A record from this very build needs no rewrite.  One whose version packet
    // is missing or damaged still gets the packet repairs below, and the newest
    // table then acts as an identity mapping.
    if (!version.isEmpty() && version == current && forcedMode.isEmpty())
        return filename;

    const QVector<CardDesc> newTable = currentTable();
    if (newTable.isEmpty())
        return filename;

    QSet<QString> knownSkills;
    const QStringList skillNames = Sanguosha->getSkillNames();
    for (int i = 0; i < skillNames.size(); i++)
        knownSkills.insert(skillNames.at(i));

    // The pack next to the executable may carry tables this binary was not built
    // with; refresh() is a stat call unless the file actually changed.
    CardTableRepository::refresh();
    const QString start = version.isEmpty() ? CardTableRepository::newestVersion() : version;
    const QStringList candidates = CardTableRepository::candidatesFor(start);
    if (candidates.isEmpty())
        return filename;

    const QString label = version.isEmpty() ? QString("unknown") : version;

    Attempt first;
    QStringList rejected;
    for (int i = 0; i < candidates.size(); i++) {
        const QString date = candidates.at(i);
        const QVector<CardDesc> oldTable = parseOldTable(CardTableRepository::tableFor(date));
        if (oldTable.isEmpty())
            continue;

        const Attempt attempt = convertWith(filename, oldTable, newTable, knownSkills, current, forcedMode);
        if (attempt.path.isEmpty())
            continue;

        if (attempt.reject.isEmpty()) {
            if (converted != nullptr)
                *converted = true;
            if (summary != nullptr) {
                summary->append(QString("build %1 -> %2: %3 packets rewritten, %4 dropped")
                                    .arg(label, current)
                                    .arg(attempt.rewritten)
                                    .arg(attempt.dropped));
                if (i > 0)
                    summary->append(QString(", table %1 after %2 older ones were rejected")
                                        .arg(date)
                                        .arg(i));
                if (!forcedMode.isEmpty())
                    summary->append(QString(", mode %1 laid out as %2").arg(layout.mode, forcedMode));
            }
            return attempt.path;
        }

        if (first.path.isEmpty())
            first = attempt;
        rejected.append(QString("%1: %2").arg(date, attempt.reject));
    }

    // Every table was refused.  Playing the untranslated record would run into
    // the very crashes the rewrite exists to prevent, so the closest attempt is
    // still the safest thing to hand over.
    if (!first.path.isEmpty()) {
        if (converted != nullptr)
            *converted = true;
        if (summary != nullptr) {
            summary->append(QString("build %1 -> %2: %3 packets rewritten, %4 dropped, no table validated (%5)")
                                .arg(label, current)
                                .arg(first.rewritten)
                                .arg(first.dropped)
                                .arg(rejected.join(QLatin1String("; "))));
        }
        return first.path;
    }

    return filename;
}

bool RecordConverter::needsModeRewrite(const QString &filename)
{
    return !normalizedGameMode(scanLayout(filename)).isEmpty();
}
