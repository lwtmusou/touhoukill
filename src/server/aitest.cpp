#include "aitest.h"

#include "../dialog/aitestmarklist.h"
#include "card.h"
#include "engine.h"
#include "general.h"
#include "room.h"
#include "roomthread.h"
#include "serverplayer.h"
#include "settings.h"
#include "skill.h"
#include "standard.h"
#include "structs.h"
#include "WrappedCard.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSet>

const char *AITest::SetupSkillName = "aitest_setup";
const char *AITest::DrawSkillName = "aitest_draw";

AITest *AITest::instance()
{
    static AITest inst;
    return &inst;
}

static QString seatDrawTag(const ServerPlayer *player)
{
    return "AITest/Draw/" + player->objectName();
}

// Old configs without mode: fall back to the standard role mode for the player count
static QString defaultModeForCount(int n)
{
    switch (n) {
    case 2: return QStringLiteral("02p");
    case 3: return QStringLiteral("03p");
    case 4: return QStringLiteral("04p");
    case 5: return QStringLiteral("05p");
    case 6: return QStringLiteral("06p");
    case 7: return QStringLiteral("07p");
    case 8: return QStringLiteral("08p");
    case 9: return QStringLiteral("09p");
    case 10: return QStringLiteral("10pd");
    default: return QString();
    }
}

// Find a card of the same name in the draw pile (used to look up its type / equip location)
static const Card *engineCardByName(const QString &name)
{
    static QMap<QString, const Card *> samples;
    if (samples.isEmpty()) {
        for (int i = 0; i < Sanguosha->getCardCount(); ++i) {
            const Card *card = Sanguosha->getEngineCard(i);
            if (card == nullptr)
                continue;
            const QString key = card->objectName().toLower();
            if (!samples.contains(key))
                samples.insert(key, card);
        }
    }
    return samples.value(name.toLower(), nullptr);
}

// How many copies of this card the whole draw pile holds (name + suit + rank)
static int cardLimit(const AITest::CardSpec &spec)
{
    int count = 0;
    for (int i = 0; i < Sanguosha->getCardCount(); ++i) {
        const Card *card = Sanguosha->getEngineCard(i);
        if (card == nullptr || card->objectName().compare(spec.name, Qt::CaseInsensitive) != 0)
            continue;
        if (!spec.suit.isEmpty()) {
            if (card->getSuitString() != spec.suit)
                continue;
            if (spec.number > 0 && card->getNumber() != spec.number)
                continue;
        }
        ++count;
    }
    return count;
}

// JSON form of one card: an object {name,suit,number,count,as}; old configs may just write the name
static AITest::CardSpec parseCardSpec(const QJsonValue &value, int default_count = 1)
{
    AITest::CardSpec spec;
    if (value.isObject()) {
        const QJsonObject o = value.toObject();
        spec.name = o.value("name").toString();
        spec.suit = o.value("suit").toString();
        spec.number = o.value("number").toInt(0);
        spec.count = o.value("count").toInt(default_count);
        spec.as = o.value("as").toString();
        spec.shown = o.value("shown").toBool(false);
        spec.broken = o.value("broken").toBool(false);
    } else if (value.isString()) {
        spec.name = value.toString();
        spec.count = default_count;
    }
    return spec;
}

bool AITest::load(const QString &path, QString *error)
{
    loaded = false;
    seats.clear();
    modeKey.clear();
    roleOptions.clear();
    hegemonyOptions.clear();
    drawPileTop.clear();

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QCoreApplication::translate("AITest", "Cannot open file: %1").arg(path);
        return false;
    }

    QJsonParseError parse_error;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse_error);
    file.close();

    if (parse_error.error != QJsonParseError::NoError) {
        if (error)
            *error = QCoreApplication::translate("AITest", "JSON parse failed (byte %1): %2").arg(parse_error.offset).arg(parse_error.errorString());
        return false;
    }
    if (!doc.isObject()) {
        if (error)
            *error = QCoreApplication::translate("AITest", "The root node must be an object");
        return false;
    }

    QJsonObject root = doc.object();
    seed = root.value("seed").toInt(0);

    QJsonObject role_object = root.value("roleOptions").toObject();
    for (QJsonObject::const_iterator it = role_object.constBegin(); it != role_object.constEnd(); ++it)
        roleOptions.insert(it.key(), it.value().toVariant());

    QJsonObject hegemony_object = root.value("hegemonyOptions").toObject();
    for (QJsonObject::const_iterator it = hegemony_object.constBegin(); it != hegemony_object.constEnd(); ++it)
        hegemonyOptions.insert(it.key(), it.value().toVariant());

    QJsonArray seat_array = root.value("seats").toArray();
    if (seat_array.isEmpty()) {
        if (error)
            *error = QCoreApplication::translate("AITest", "seats must not be empty");
        return false;
    }
    if (seat_array.size() > 10) {
        if (error)
            *error = QCoreApplication::translate("AITest", "seats allows at most 10 entries (currently %1)").arg(seat_array.size());
        return false;
    }

    QStringList problems;
    bool anyController = false;
    const int known_mark_count = sizeof(AITestKnownMarks) / sizeof(AITestKnownMarks[0]);
    const int known_pile_count = sizeof(AITestKnownPiles) / sizeof(AITestKnownPiles[0]);
    for (int i = 0; i < seat_array.size(); ++i) {
        if (!seat_array.at(i).isObject()) {
            problems << QCoreApplication::translate("AITest", "Seat %1 is not an object").arg(i + 1);
            continue;
        }
        QJsonObject o = seat_array.at(i).toObject();
        Seat seat;

        if (o.contains("controller"))
            anyController = true;
        seat.controller = o.value("controller").toString("ai");
        if (seat.controller != "ai" && seat.controller != "human")
            problems << QCoreApplication::translate("AITest", "Seat %1: controller must be ai / human").arg(i + 1);

        seat.role = o.value("role").toString();

        seat.general = o.value("general").toString();
        if (!seat.general.isEmpty() && Sanguosha->getGeneral(seat.general) == nullptr)
            problems << QCoreApplication::translate("AITest", "Seat %1: general does not exist: %2").arg(i + 1).arg(seat.general);

        seat.general2 = o.value("general2").toString();
        if (!seat.general2.isEmpty() && Sanguosha->getGeneral(seat.general2) == nullptr)
            problems << QCoreApplication::translate("AITest", "Seat %1: deputy general does not exist: %2").arg(i + 1).arg(seat.general2);
        if (!seat.general.isEmpty() && seat.general == seat.general2)
            problems << QCoreApplication::translate("AITest", "Seat %1: the two preset generals are the same: %2").arg(i + 1).arg(seat.general);

        seat.hp = o.value("hp").toInt(-1);
        seat.maxHp = o.value("maxHp").toInt(-1);
        seat.minHp = o.value("minHp").toInt(-1);
        seat.chained = o.value("chained").toBool(false);

        QJsonObject draw = o.value("draw").toObject();
        if (!draw.isEmpty()) {
            seat.drawEnabled = draw.value("enabled").toBool(true);
            seat.resumeRound = draw.value("resumeRound").toInt(-1);
        }

        const QJsonValue hand_value = o.value("hand");
        if (hand_value.isObject()) {
            const QJsonObject hand_object = hand_value.toObject();
            seat.handCount = hand_object.value("count").toInt(0);
            foreach (const QJsonValue &v, hand_object.value("cards").toArray()) {
                CardSpec spec = parseCardSpec(v);
                if (spec.name.isEmpty() || spec.count <= 0)
                    continue;
                seat.handSpec << spec;
            }
        } else if (hand_value.isArray()) {
            // Old format: name only, suit and rank random
            const QJsonArray hand_array = hand_value.toArray();
            seat.handCount = hand_array.size();
            foreach (const QJsonValue &v, hand_array) {
                CardSpec spec = parseCardSpec(v);
                if (!spec.name.isEmpty())
                    seat.handSpec << spec;
            }
        }

        foreach (const QJsonValue &v, o.value("equips").toArray()) {
            CardSpec spec = parseCardSpec(v);
            if (!spec.name.isEmpty())
                seat.equips << spec;
        }
        foreach (const QJsonValue &v, o.value("judge").toArray()) {
            CardSpec spec = parseCardSpec(v);
            if (!spec.name.isEmpty())
                seat.judge << spec;
        }
        foreach (const QJsonValue &v, o.value("flags").toArray())
            seat.flags << v.toString();
        foreach (const QJsonValue &v, o.value("x").toArray())
            seat.x << v.toString();
        if (seat.x.size() > 3)
            problems << QCoreApplication::translate("AITest", "Seat %1: at most 3 X (extra general cards), currently %2").arg(i + 1).arg(seat.x.size());

        // Mark cards: {"dream": 2} means 2 random cards; {"dream": [{name,suit,number}, ...]} means specific cards
        QJsonObject piles = o.value("piles").toObject();
        for (QJsonObject::const_iterator it = piles.constBegin(); it != piles.constEnd(); ++it) {
            QList<CardSpec> specs;
            if (it.value().isArray()) {
                foreach (const QJsonValue &v, it.value().toArray()) {
                    CardSpec spec = parseCardSpec(v);
                    if (spec.name.isEmpty() || spec.count <= 0)
                        continue;
                    specs << spec;
                }
            } else {
                CardSpec spec;
                spec.count = it.value().toInt();
                if (spec.count > 0)
                    specs << spec;
            }
            if (specs.isEmpty()) {
                problems << QCoreApplication::translate("AITest", "Seat %1: mark card \"%2\" needs at least one card").arg(i + 1).arg(it.key());
                continue;
            }
            seat.piles.insert(it.key(), specs);
        }

        QJsonObject marks = o.value("marks").toObject();
        for (QJsonObject::const_iterator it = marks.constBegin(); it != marks.constEnd(); ++it)
            seat.marks.insert(it.key(), it.value().toInt());

        // Mark and mark card names may only be what existing skills really use, never invented
        for (QMap<QString, int>::const_iterator it = seat.marks.constBegin(); it != seat.marks.constEnd(); ++it) {
            bool known = false;
            for (int k = 0; k < known_mark_count && !known; ++k)
                known = (it.key() == QLatin1String(AITestKnownMarks[k]));
            if (!known) {
                problems << QCoreApplication::translate("AITest", "Seat %1: mark \"%2\" is not a mark the game knows")
                                .arg(i + 1).arg(it.key());
            }
        }
        for (QMap<QString, QList<CardSpec> >::const_iterator it = seat.piles.constBegin();
             it != seat.piles.constEnd(); ++it) {
            bool known = false;
            for (int k = 0; k < known_pile_count && !known; ++k)
                known = (it.key() == QLatin1String(AITestKnownPiles[k]));
            if (!known) {
                problems << QCoreApplication::translate("AITest", "Seat %1: mark card \"%2\" is not a pile used by existing skills")
                                .arg(i + 1).arg(it.key());
                continue;
            }
            // Specified cards must exist and must not exceed the copies the draw pile holds
            foreach (const CardSpec &spec, it.value()) {
                if (spec.name.isEmpty()) {
                    if (spec.count <= 0)
                        problems << QCoreApplication::translate("AITest", "Seat %1: mark card \"%2\" count must be greater than 0")
                                        .arg(i + 1).arg(it.key());
                    continue;
                }
                const int limit = cardLimit(spec);
                if (limit == 0)
                    problems << QCoreApplication::translate("AITest", "Seat %1: mark cards contain cards the draw pile does not have: %2")
                                    .arg(i + 1).arg(spec.name);
                else if (spec.count > limit)
                    problems << QCoreApplication::translate("AITest", "Seat %1: mark card \"%2\" allows at most %3 cards, %4 configured")
                                    .arg(i + 1).arg(spec.name).arg(limit).arg(spec.count);
            }
        }

        foreach (const QString &name, seat.x) {
            if (Sanguosha->getGeneral(name) == nullptr)
                problems << QCoreApplication::translate("AITest", "Seat %1: general in x does not exist: %2").arg(i + 1).arg(name);
        }

        if (seat.handCount >= 0) {
            int specified = 0;
            foreach (const CardSpec &spec, seat.handSpec)
                specified += spec.count;
            if (specified > seat.handCount)
                problems << QCoreApplication::translate("AITest", "Seat %1: %2 hand cards specified, more than the total of %3")
                                .arg(i + 1).arg(specified).arg(seat.handCount);
        }

        // Actual copies in the draw pile: specified cards must not exceed what really exists
        foreach (const CardSpec &spec, seat.handSpec) {
            const int limit = cardLimit(spec);
            if (limit == 0)
                problems << QCoreApplication::translate("AITest", "Seat %1: hand contains cards the draw pile does not have: %2").arg(i + 1).arg(spec.name);
            else if (spec.count > limit)
                problems << QCoreApplication::translate("AITest", "Seat %1: hand card \"%2\" allows at most %3, %4 configured")
                                .arg(i + 1).arg(spec.name).arg(limit).arg(spec.count);
        }

        // Equip: must be an equip card, one per equip slot
        QSet<int> equip_slots;
        foreach (const CardSpec &spec, seat.equips) {
            if (cardLimit(spec) == 0) {
                problems << QCoreApplication::translate("AITest", "Seat %1: equip area contains cards the draw pile does not have: %2").arg(i + 1).arg(spec.name);
                continue;
            }
            const EquipCard *equip = qobject_cast<const EquipCard *>(engineCardByName(spec.name));
            if (equip == nullptr) {
                problems << QCoreApplication::translate("AITest", "Seat %1: \"%2\" in the equip area is not an equip card").arg(i + 1).arg(spec.name);
            } else if (equip_slots.contains(equip->location())) {
                problems << QCoreApplication::translate("AITest", "Seat %1: more than one card in the same equip slot").arg(i + 1);
            } else {
                equip_slots.insert(equip->location());
            }
        }

        // Judge: must be (or be treated as) a delayed trick, and each name only once
        QSet<QString> judge_tricks;
        foreach (const CardSpec &spec, seat.judge) {
            if (cardLimit(spec) == 0) {
                problems << QCoreApplication::translate("AITest", "Seat %1: judge area contains cards the draw pile does not have: %2").arg(i + 1).arg(spec.name);
                continue;
            }
            const QString trick = spec.as.isEmpty() ? spec.name : spec.as;
            const Card *trick_card = engineCardByName(trick);
            if (trick_card == nullptr || !trick_card->isKindOf("DelayedTrick")) {
                problems << QCoreApplication::translate("AITest", "Seat %1: \"%2\" in the judge area is not a delayed trick; say which one it is treated as")
                                .arg(i + 1).arg(spec.name);
                continue;
            }
            const QString key = trick.toLower();
            if (judge_tricks.contains(key))
                problems << QCoreApplication::translate("AITest", "Seat %1: the judge area cannot hold two delayed tricks of the same name: %2")
                                .arg(i + 1).arg(trick);
            else
                judge_tricks.insert(key);
        }

        seats.append(seat);
    }

    // One card (name + suit + rank) may be placed in only one area of one seat
    QMap<QString, QString> placed_at;
    const auto card_key = [](const AITest::CardSpec &spec) {
        return spec.name.toLower() + QLatin1Char('|') + spec.suit + QLatin1Char('|') + QString::number(spec.number);
    };
    const auto place_card = [&placed_at, &problems, &card_key](const AITest::CardSpec &spec, const QString &where) {
        if (spec.suit.isEmpty())
            return; // old configs only name a card, so the exact copy cannot be told apart
        const QString key = card_key(spec);
        if (placed_at.contains(key)) {
            problems << QCoreApplication::translate("AITest", "\"%1\" appears in both %2 and %3: one card may be placed only once")
                            .arg(Sanguosha->translate(spec.name)).arg(placed_at.value(key)).arg(where);
        } else {
            placed_at.insert(key, where);
        }
    };

    // Top of the draw pile in draw order: the first entry is the first card drawn.
    // The same card may be listed more than once here (one entry per physical copy, which is how the editor
    // saves an expanded count), so repeats inside the top are allowed and the copy limit is checked on the sum
    const QString top_where = QCoreApplication::translate("AITest", "draw pile top");
    QMap<QString, int> top_by_name;
    QMap<QString, int> top_by_triple;
    foreach (const QJsonValue &v, root.value("drawPileTop").toArray()) {
        CardSpec spec = parseCardSpec(v);
        if (spec.name.isEmpty()) {
            problems << QCoreApplication::translate("AITest", "drawPileTop: a card needs a name");
            continue;
        }
        if (spec.count <= 0)
            spec.count = 1;

        const QString name = spec.name.toLower();
        top_by_name[name] += spec.count;
        if (spec.suit.isEmpty()) {
            // Name-only entry: any copy of the name will do, so the sum covers every entry naming it
            CardSpec name_only = spec;
            name_only.suit.clear();
            name_only.number = 0;
            const int limit = cardLimit(name_only);
            if (limit == 0)
                problems << QCoreApplication::translate("AITest", "drawPileTop contains cards the draw pile does not have: %1").arg(spec.name);
            else if (top_by_name.value(name) > limit)
                problems << QCoreApplication::translate("AITest", "drawPileTop: \"%1\" allows at most %2 cards, %3 configured")
                                .arg(spec.name).arg(limit).arg(top_by_name.value(name));
        } else {
            const QString key = card_key(spec);
            top_by_triple[key] += spec.count;
            const int limit = cardLimit(spec);
            if (limit == 0)
                problems << QCoreApplication::translate("AITest", "drawPileTop contains cards the draw pile does not have: %1").arg(spec.name);
            else if (top_by_triple.value(key) > limit)
                problems << QCoreApplication::translate("AITest", "drawPileTop: \"%1\" allows at most %2 cards, %3 configured")
                                .arg(spec.name).arg(limit).arg(top_by_triple.value(key));
        }
        drawPileTop << spec;
    }

    for (int i = 0; i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        const QString prefix = QCoreApplication::translate("AITest", "Seat %1").arg(i + 1);
        foreach (const CardSpec &spec, seat.handSpec)
            place_card(spec, prefix + QCoreApplication::translate("AITest", "hand"));
        foreach (const CardSpec &spec, seat.equips)
            place_card(spec, prefix + QCoreApplication::translate("AITest", "equip area"));
        foreach (const CardSpec &spec, seat.judge)
            place_card(spec, prefix + QCoreApplication::translate("AITest", "judge area"));
        for (QMap<QString, QList<CardSpec> >::const_iterator it = seat.piles.constBegin();
             it != seat.piles.constEnd(); ++it) {
            foreach (const CardSpec &spec, it.value()) {
                if (spec.name.isEmpty())
                    continue;
                place_card(spec, prefix + QCoreApplication::translate("AITest", "mark card \"%1\"").arg(it.key()));
            }
        }
    }
    // Draw pile top repeats are separate copies of the same card, so they only clash with other areas;
    // report a clashing card once no matter how many copies the top lists
    QSet<QString> top_clash_reported;
    foreach (const CardSpec &spec, drawPileTop) {
        if (spec.suit.isEmpty())
            continue;
        const QString key = card_key(spec);
        if (placed_at.contains(key)) {
            if (placed_at.value(key) != top_where && !top_clash_reported.contains(key)) {
                top_clash_reported.insert(key);
                problems << QCoreApplication::translate("AITest", "\"%1\" appears in both %2 and %3: one card may be placed only once")
                                .arg(Sanguosha->translate(spec.name)).arg(placed_at.value(key)).arg(top_where);
            }
        } else {
            placed_at.insert(key, top_where);
        }
    }

    modeKey = root.value("mode").toString();
    if (modeKey.isEmpty())
        modeKey = defaultModeForCount(seats.size());
    if (!Sanguosha->getAvailableModes().contains(modeKey)) {
        problems << QCoreApplication::translate("AITest", "Unknown game mode: %1").arg(modeKey);
    } else if (Sanguosha->getPlayerCount(modeKey) != seats.size()) {
        problems << QCoreApplication::translate("AITest", "Mode %1 needs %2 players, the scene has %3 seats")
                        .arg(modeKey)
                        .arg(Sanguosha->getPlayerCount(modeKey))
                        .arg(seats.size());
    } else if (isHegemonyGameMode(modeKey)) {
        // Hegemony takes its factions from the native choosing flow, so seat roles do not apply
        for (int i = 0; i < seats.size(); ++i) {
            if (!seats.at(i).role.isEmpty())
                problems << QCoreApplication::translate("AITest", "Seat %1: hegemony mode has no seat roles, remove the role field").arg(i + 1);
        }
    } else {
        // Seat roles must be in the mode's role list and must not exceed the copies the mode deals out
        const QStringList role_pool = Sanguosha->getRoleList(modeKey);
        QMap<QString, int> specified;
        for (int i = 0; i < seats.size(); ++i) {
            const QString &role = seats.at(i).role;
            if (role.isEmpty())
                continue;
            if (!role_pool.contains(role))
                problems << QCoreApplication::translate("AITest", "Seat %1: role \"%2\" is not dealt in mode %3")
                                .arg(i + 1).arg(Sanguosha->translate(role)).arg(Sanguosha->getModeName(modeKey));
            else
                specified[role]++;
        }
        for (QMap<QString, int>::const_iterator it = specified.constBegin(); it != specified.constEnd(); ++it) {
            const int limit = role_pool.count(it.key());
            if (it.value() > limit)
                problems << QCoreApplication::translate("AITest", "Role \"%1\" allows at most %2 seats in this mode, %3 specified")
                                .arg(Sanguosha->translate(it.key())).arg(limit).arg(it.value());
        }
    }

    if (!problems.isEmpty()) {
        if (error)
            *error = problems.join("\n");
        return false;
    }

    loaded = true;
    // Seat locking has three states: an explicit lockSeats wins;
    // without it, a single controller entry means locked, otherwise seats are dealt at random
    QJsonValue lock_value = root.value("lockSeats");
    seatLocked = lock_value.isBool() ? lock_value.toBool() : anyController;

    scenePath = path;
    Config.setValue("AITest/Scene", path);
    Config.setValue("AITest/Seats", seats.size());
    Config.setValue("AITest/RoomMode", modeKey);

    // Seat brief: seat number + human/bot + general (random generals get no question mark, to avoid confusion with "unknown")
    QStringList brief;
    for (int i = 0; i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        QString text = QCoreApplication::translate("AITest", "Seat %1 %2")
                           .arg(i + 1)
                           .arg(seat.controller == "human" ? QCoreApplication::translate("AITest", "Player")
                                                           : QCoreApplication::translate("AITest", "Bot"));
        if (!seat.general.isEmpty())
            text += QCoreApplication::translate("AITest", " / %1").arg(Sanguosha->translate(seat.general));
        brief << text;
    }
    sceneSummary = QCoreApplication::translate("AITest", "%1, %2 seats, %3, seed %4, generals %5")
                       .arg(Sanguosha->getModeName(modeKey))
                       .arg(seats.size())
                       .arg(seatLocked ? QCoreApplication::translate("AITest", "Seats locked") : QCoreApplication::translate("AITest", "Seats random"))
                       .arg(seed)
                       .arg(brief.join(" "));
    return true;
}

// Role mode / hegemony options: written into Config, the rules read them during settlement
void AITest::applyOptions() const
{
    if (roleOptions.contains("ruleMode")) {
        Config.RoleRuleMode = roleOptions.value("ruleMode").toString();
        if (Config.RoleRuleMode != "reform")
            Config.RoleRuleMode = "classic";
        Config.setValue("RoleRuleMode", Config.RoleRuleMode);
    }
    if (roleOptions.contains("renegadeWin")) {
        Config.RoleRuleRenegadeWin = roleOptions.value("renegadeWin").toBool();
        Config.setValue("RoleRuleRenegadeWin", Config.RoleRuleRenegadeWin);
    }
    // Old scenes had a master switch for the loyalist reward; without it a disabled master
    // switch means neither sub-option applies
    const bool legacy_loyalist_kill = !roleOptions.contains("loyalistKill") || roleOptions.value("loyalistKill").toBool();
    if (roleOptions.contains("loyalistDraw")) {
        Config.RoleRuleLoyalistDraw = roleOptions.value("loyalistDraw").toBool();
        Config.setValue("RoleRuleLoyalistDraw", Config.RoleRuleLoyalistDraw);
    }
    if (roleOptions.contains("loyalistRecover")) {
        Config.RoleRuleLoyalistRecover = roleOptions.value("loyalistRecover").toBool();
        Config.setValue("RoleRuleLoyalistRecover", Config.RoleRuleLoyalistRecover);
    }
    if (!legacy_loyalist_kill) {
        Config.RoleRuleLoyalistDraw = false;
        Config.RoleRuleLoyalistRecover = false;
        Config.setValue("RoleRuleLoyalistDraw", false);
        Config.setValue("RoleRuleLoyalistRecover", false);
    }
    if (roleOptions.contains("renegadeKill")) {
        Config.RoleRuleRenegadeKill = roleOptions.value("renegadeKill").toBool();
        Config.setValue("RoleRuleRenegadeKill", Config.RoleRuleRenegadeKill);
    }
    if (roleOptions.contains("lordEnhance")) {
        Config.RoleRuleLordEnhance = roleOptions.value("lordEnhance").toBool();
        Config.setValue("RoleRuleLordEnhance", Config.RoleRuleLordEnhance);
    }
    if (roleOptions.contains("rearInitialDraw")) {
        Config.RoleRuleRearInitialDraw = roleOptions.value("rearInitialDraw").toBool();
        Config.setValue("RoleRuleRearInitialDraw", Config.RoleRuleRearInitialDraw);
    }
    if (roleOptions.contains("loyalistDrawNum")) {
        Config.RoleRuleLoyalistDrawNum = qBound(1, roleOptions.value("loyalistDrawNum").toInt(), 10);
        Config.setValue("RoleRuleLoyalistDrawNum", Config.RoleRuleLoyalistDrawNum);
    }
    if (roleOptions.contains("loyalistRecoverNum")) {
        Config.RoleRuleLoyalistRecoverNum = qBound(1, roleOptions.value("loyalistRecoverNum").toInt(), 10);
        Config.setValue("RoleRuleLoyalistRecoverNum", Config.RoleRuleLoyalistRecoverNum);
    }
    if (roleOptions.contains("renegadeKillHp")) {
        Config.RoleRuleRenegadeKillLoseHp = qBound(1, roleOptions.value("renegadeKillHp").toInt(), 10);
        Config.setValue("RoleRuleRenegadeKillLoseHp", Config.RoleRuleRenegadeKillLoseHp);
    }
    for (int i = 1; i <= 4; i++) {
        const QString key = QString("initialDrawLast%1").arg(i);
        if (!roleOptions.contains(key))
            continue;
        const int value = qBound(0, roleOptions.value(key).toInt(), 10);
        if (i == 1)
            Config.RoleInitialDrawLast1 = value;
        else if (i == 2)
            Config.RoleInitialDrawLast2 = value;
        else if (i == 3)
            Config.RoleInitialDrawLast3 = value;
        else
            Config.RoleInitialDrawLast4 = value;
        Config.setValue("RoleInitialDrawLast" + QString::number(i), value);
    }
    if (roleOptions.contains("renegadeWinLoyalist")) {
        Config.RoleRenegadeWinLoyalistNum = roleOptions.value("renegadeWinLoyalist").toInt();
        Config.setValue("RoleRenegadeWinLoyalistNum", Config.RoleRenegadeWinLoyalistNum);
    }
    if (roleOptions.contains("renegadeWinRebel")) {
        Config.RoleRenegadeWinRebelNum = roleOptions.value("renegadeWinRebel").toInt();
        Config.setValue("RoleRenegadeWinRebelNum", Config.RoleRenegadeWinRebelNum);
    }
    if (hegemonyOptions.contains("firstShow")) {
        Config.HegemonyFirstShowReward = hegemonyOptions.value("firstShow").toString();
        Config.setValue("HegemonyFirstShowReward", Config.HegemonyFirstShowReward);
    }
    if (hegemonyOptions.contains("companion")) {
        Config.HegemonyCompanionReward = hegemonyOptions.value("companion").toString();
        Config.setValue("HegemonyCompanionReward", Config.HegemonyCompanionReward);
    }
    if (hegemonyOptions.contains("halfHpDraw")) {
        Config.HegemonyHalfHpReward = hegemonyOptions.value("halfHpDraw").toString();
        Config.setValue("HegemonyHalfHpReward", Config.HegemonyHalfHpReward);
    }
    if (hegemonyOptions.contains("careeristKill")) {
        Config.HegemonyCareeristKillReward = hegemonyOptions.value("careeristKill").toString();
        Config.setValue("HegemonyCareeristKillReward", Config.HegemonyCareeristKillReward);
    }
}

void AITest::reseed() const
{
    if (loaded && seed != 0)
        qsrand(static_cast<uint>(seed));
}

// Map players onto config rows by the Control column: humans fill human rows in order, bots fill ai rows in order,
// whichever kind runs short is covered by the other. Index i of the returned list is the player for seats[i].
static QList<ServerPlayer *> matchSeats(const QList<ServerPlayer *> &players, const QVector<AITest::Seat> &seats)
{
    QList<ServerPlayer *> humans, robots;
    foreach (ServerPlayer *player, players) {
        if (player->getState() == "robot")
            robots << player;
        else
            humans << player;
    }

    QList<ServerPlayer *> ordered;
    int hi = 0, ri = 0;
    for (int i = 0; i < seats.size(); ++i) {
        const bool want_human = (seats.at(i).controller == QLatin1String("human"));
        if (want_human && hi < humans.size())
            ordered << humans.at(hi++);
        else if (!want_human && ri < robots.size())
            ordered << robots.at(ri++);
        else if (hi < humans.size())
            ordered << humans.at(hi++);
        else if (ri < robots.size())
            ordered << robots.at(ri++);
    }
    return ordered;
}

void AITest::arrangeSeats(Room *room) const
{
    if (!loaded || !seatLocked)
        return;

    QList<ServerPlayer *> players = room->getPlayers();
    if (players.size() != seats.size())
        return; // player count does not match the config: keep the join order, do not move anyone

    // Humans and bots each keep their order and fill the seats the config names;
    // whichever kind runs short is covered by the other, so every seat gets a player
    QList<ServerPlayer *> target = matchSeats(players, seats);
    if (target.size() != players.size())
        return;

    // Swap in place; swapSeat recomputes seat numbers and broadcasts the full order to every client
    for (int i = 0; i < target.size(); ++i) {
        QList<ServerPlayer *> current = room->getPlayers();
        if (current.at(i) == target.at(i))
            continue;
        room->swapSeat(current.at(i), target.at(i));
    }
}

void AITest::rememberSeatOrder(Room *room) const
{
    if (!loaded)
        return;
    QList<ServerPlayer *> ordered = room->getPlayers();
    if (ordered.size() != seats.size())
        return;
    // Locked seats were just arranged into row order; unlocked ones map by the Control column
    if (!seatLocked)
        ordered = matchSeats(ordered, seats);

    QStringList names;
    foreach (ServerPlayer *player, ordered)
        names << player->objectName();
    room->setTag("AITest/RowPlayers", names);
}

QList<ServerPlayer *> AITest::playersForSeats(Room *room) const
{
    QList<ServerPlayer *> players = room->getPlayers();
    if (!loaded || players.size() != seats.size())
        return players;

    // The row order frozen at room start wins: role mode rotates the lord to seat 1 afterwards (adjustSeats),
    // which must not move the scene rows onto other players
    const QStringList frozen = room->getTag("AITest/RowPlayers").toStringList();
    if (frozen.size() == seats.size()) {
        QMap<QString, ServerPlayer *> by_name;
        foreach (ServerPlayer *player, players)
            by_name.insert(player->objectName(), player);
        QList<ServerPlayer *> ordered;
        foreach (const QString &name, frozen) {
            if (by_name.contains(name))
                ordered << by_name.value(name);
        }
        if (ordered.size() == players.size())
            return ordered;
    }

    // Locked seats: arrangeSeats has already put humans/bots on the configured seats, so take them in seat order
    if (seatLocked)
        return players;

    // Unlocked: seats were qShuffled, so taking players by seat number would land the presets on someone else;
    // map players by the Control column instead: human rows get humans, ai rows get bots
    QList<ServerPlayer *> ordered = matchSeats(players, seats);
    return ordered.size() == players.size() ? ordered : players;
}

int AITest::takeCardFromPile(Room *room, const QString &name, QStringList *missing, QSet<int> *exclude) const
{
    QList<int> &pile = room->getDrawPile();
    for (int i = 0; i < pile.size(); ++i) {
        if (exclude != nullptr && exclude->contains(pile.at(i)))
            continue;
        const Card *card = Sanguosha->getEngineCard(pile.at(i));
        if (card != nullptr && card->objectName().compare(name, Qt::CaseInsensitive) == 0)
            return pile.at(i);
    }
    if (missing != nullptr && !missing->contains(name))
        *missing << name;
    return -1;
}

// Take one exact card by name + suit + rank; an empty suit degrades to any copy of that name
int AITest::takeCardFromPile(Room *room, const CardSpec &spec, QStringList *missing, QSet<int> *exclude) const
{
    QList<int> &pile = room->getDrawPile();
    if (!spec.suit.isEmpty()) {
        for (int i = 0; i < pile.size(); ++i) {
            if (exclude != nullptr && exclude->contains(pile.at(i)))
                continue;
            const Card *card = Sanguosha->getEngineCard(pile.at(i));
            if (card == nullptr || card->objectName().compare(spec.name, Qt::CaseInsensitive) != 0)
                continue;
            if (card->getSuitString() != spec.suit)
                continue;
            if (spec.number > 0 && card->getNumber() != spec.number)
                continue;
            return pile.at(i);
        }
    }
    return takeCardFromPile(room, spec.name, missing, exclude);
}

bool AITest::isSeatRandom(int index) const
{
    return index >= 0 && index < seats.size() && seats.at(index).general.isEmpty();
}

bool AITest::isSeatAI(int index) const
{
    return index < 0 || index >= seats.size() || seats.at(index).controller != QLatin1String("human");
}

QString AITest::seatGeneral(int index) const
{
    if (index < 0 || index >= seats.size())
        return QString();
    return seats.at(index).general;
}

QString AITest::seatGeneral2(int index) const
{
    if (index < 0 || index >= seats.size())
        return QString();
    return seats.at(index).general2;
}

// Per-seat roles: a seat with a role keeps it, the other seats share the remaining roles in seat order
QStringList AITest::seatRoles(Room *room, const QStringList &roles) const
{
    QList<ServerPlayer *> players = room->getPlayers();
    if (!loaded || players.size() != seats.size())
        return roles;

    // Config row -> player follows the same mapping as the rest of the scene (with locked seats this is the seat order)
    const QList<ServerPlayer *> ordered = playersForSeats(room);
    QStringList remaining = roles;
    QMap<ServerPlayer *, QString> fixed;
    for (int i = 0; i < seats.size() && i < ordered.size(); ++i) {
        const QString &role = seats.at(i).role;
        if (role.isEmpty())
            continue;
        if (remaining.removeOne(role))
            fixed.insert(ordered.at(i), role);
    }

    QStringList result;
    foreach (ServerPlayer *player, players) {
        if (fixed.contains(player))
            result << fixed.value(player);
        else if (!remaining.isEmpty())
            result << remaining.takeFirst();
    }
    return result;
}

void AITest::applyGenerals(Room *room) const
{
    if (!loaded)
        return;

    // Only assign generals to seats that preset one; seats marked "random" go through the normal choosing
    QList<ServerPlayer *> players = playersForSeats(room);
    for (int i = 0; i < players.size() && i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        if (seat.general.isEmpty())
            continue;

        room->setPlayerProperty(players.at(i), "general", seat.general);
        if (Config.Enable2ndGeneral && !seat.general2.isEmpty())
            room->setPlayerProperty(players.at(i), "general2", seat.general2);
    }
}

void AITest::applyScene(Room *room) const
{
    if (!loaded)
        return;

    // Config row -> player: with unlocked seats map by the Control column, so the presets follow the player
    QList<ServerPlayer *> players = playersForSeats(room);
    QStringList missing;

    // The opening deal is random, so a named card may sit in someone else's hand: take every hand back into the draw pile,
    // deal again according to the config, and seats without a hand config get their own opening hand back later.
    // Taking cards back must go through moveCardsToEndOfDrawpile (it notifies clients and removes them from the player's card list);
    // returnToDrawPile only changes the room's owner/place mapping and leaves the player's card list alone,
    // so both server and client keep the original 4 opening cards, which looks like "draw 4 first, then extra preset cards".
    QVector<QList<int> > kept_hands(players.size());
    QList<int> all_hand_ids;
    // Top cards of the draw pile may currently sit in someone's opening hand as well, so they take the same deal-again path
    bool any_hand_config = !drawPileTop.isEmpty();
    foreach (const Seat &seat, seats) {
        if (seat.handCount >= 0) {
            any_hand_config = true;
            break;
        }
    }
    for (int i = 0; i < players.size(); ++i) {
        foreach (const Card *card, players.at(i)->getCards("h"))
            kept_hands[i] << card->getId();
        all_hand_ids << kept_hands.at(i);
    }
    // When no seat configures a hand, leave hands completely alone, so nothing is taken back and the hand does not flicker
    if (any_hand_config && !all_hand_ids.isEmpty())
        room->moveCardsToEndOfDrawpile(all_hand_ids, false);

    // Reserve the cards every seat names from the draw pile first: one card lands with only one seat,
    // and it cannot be swept up while filling random cards for earlier seats
    QVector<QList<int> > hand_ids(seats.size());
    QVector<QList<int> > equip_ids(seats.size());
    QVector<QList<QPair<int, QString> > > judge_ids(seats.size());
    QVector<QMap<QString, QList<int> > > pile_ids(seats.size());
    // Shown hands / broken equips: mark them all once the cards are really in place
    QVector<QList<int> > shown_ids(seats.size());
    QVector<QList<int> > broken_ids(seats.size());
    QSet<int> reserved;

    // Draw pile top cards are reserved first so no seat or random fill may take them
    QList<int> top_ids;
    foreach (const CardSpec &spec, drawPileTop) {
        for (int k = 0; k < spec.count; ++k) {
            const int id = takeCardFromPile(room, spec, &missing, &reserved);
            if (id < 0)
                break;
            reserved.insert(id);
            top_ids << id;
        }
    }

    for (int i = 0; i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        foreach (const CardSpec &spec, seat.handSpec) {
            for (int k = 0; k < spec.count; ++k) {
                const int id = takeCardFromPile(room, spec, &missing, &reserved);
                if (id < 0)
                    break;
                reserved.insert(id);
                hand_ids[i] << id;
                if (spec.shown)
                    shown_ids[i] << id;
            }
        }
        foreach (const CardSpec &spec, seat.equips) {
            const int id = takeCardFromPile(room, spec, &missing, &reserved);
            if (id < 0)
                continue;
            reserved.insert(id);
            equip_ids[i] << id;
            if (spec.broken)
                broken_ids[i] << id;
        }
        foreach (const CardSpec &spec, seat.judge) {
            const int id = takeCardFromPile(room, spec, &missing, &reserved);
            if (id < 0)
                continue;
            reserved.insert(id);
            judge_ids[i] << qMakePair(id, spec.as);
        }

        // Mark cards: named cards are taken exactly; random cards come from the rest of the pile, skipping cards others named
        for (QMap<QString, QList<CardSpec> >::const_iterator it = seat.piles.constBegin();
             it != seat.piles.constEnd(); ++it) {
            foreach (const CardSpec &spec, it.value()) {
                for (int k = 0; k < spec.count; ++k) {
                    int id = -1;
                    if (!spec.name.isEmpty()) {
                        id = takeCardFromPile(room, spec, &missing, &reserved);
                    } else {
                        QList<int> &pile = room->getDrawPile();
                        for (int j = 0; j < pile.size(); ++j) {
                            if (!reserved.contains(pile.at(j))) {
                                id = pile.at(j);
                                break;
                            }
                        }
                    }
                    if (id < 0)
                        break;
                    reserved.insert(id);
                    pile_ids[i][it.key()] << id;
                }
            }
        }
    }

    // The named cards no longer belong to the original hand; the remaining opening cards are locked and neither random fills nor mark cards may touch them
    const QSet<int> specified_ids = reserved;
    for (int i = 0; i < kept_hands.size(); ++i) {
        foreach (int id, kept_hands.at(i)) {
            if (!specified_ids.contains(id))
                reserved.insert(id);
        }
    }

    // Pick a card the draw pile has not reserved, to fill the opening hand at random
    const auto take_random_card = [&room, &reserved]() -> int {
        QList<int> &pile = room->getDrawPile();
        for (int k = 0; k < pile.size(); ++k) {
            const int id = pile.at(k);
            if (reserved.contains(id))
                continue;
            reserved.insert(id);
            return id;
        }
        return -1;
    };
    // Hand cards of one seat are moved in one batch: the client logs a single "draw N cards"
    // line instead of one per card, and the AI face/keep evaluation runs once instead of per card.
    const auto give_hand_cards = [&room](ServerPlayer *player, const QList<int> &ids) {
        if (ids.isEmpty())
            return;
        CardsMoveStruct move(ids, nullptr, player, Player::DrawPile, Player::PlaceHand,
                             CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
        move.reason.m_extraData = "aitest";
        room->moveCardsAtomic(move, false);
    };

    // Hegemony derives max HP from the factions, not from the two-general scheme
    const bool hegemony = isHegemonyGameMode(room->getMode());

    for (int i = 0; i < players.size() && i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        ServerPlayer *player = players.at(i);

        // HP: the pair scheme from the server settings decides the max HP by default, so a seat
        // starts from the same value the normal game would give it; a number in the scene
        // overrides it. Hegemony has its own formula, so it keeps the value the game start set
        // unless the scene names a number.
        int max_hp = seat.maxHp;
        if (max_hp <= 0 && !hegemony)
            max_hp = player->getGeneralMaxHp();
        if (max_hp > 0 && max_hp != player->getMaxHp()) {
            room->setPlayerProperty(player, "maxhp", max_hp);
            // A changed max HP takes the current HP with it, but only while the scene does not
            // spell the current HP out itself
            if (seat.hp < 0)
                room->setPlayerProperty(player, "hp", max_hp);
        }
        if (seat.hp >= 0)
            room->setPlayerProperty(player, "hp", seat.hp);
        if (seat.minHp > 0)
            player->setDyingFactor(seat.minHp - 1);

        // Hand: an exact match when configured; random cards fill in beyond the named ones.
        // Seats without a hand config get their opening cards back from the draw pile.
        if (seat.handCount >= 0) {
            QList<int> all_ids = hand_ids.at(i);
            while (all_ids.size() < seat.handCount) {
                const int id = take_random_card();
                if (id < 0)
                    break;
                all_ids << id;
            }
            give_hand_cards(player, all_ids);
        } else if (any_hand_config && i < kept_hands.size()) {
            // Seats without a hand config: put the opening cards back (nothing was taken when nothing was configured, skip)
            QList<int> all_ids;
            foreach (int id, kept_hands.at(i)) {
                if (!specified_ids.contains(id))
                    all_ids << id;
            }
            // Opening cards taken by another seat's naming are replaced with random ones, keeping the original hand size
            while (all_ids.size() < kept_hands.at(i).size()) {
                const int id = take_random_card();
                if (id < 0)
                    break;
                all_ids << id;
            }
            give_hand_cards(player, all_ids);
        }

        if (!equip_ids.at(i).isEmpty()) {
            CardsMoveStruct move(equip_ids.at(i), nullptr, player, Player::DrawPile, Player::PlaceEquip,
                                 CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
            move.reason.m_extraData = "aitest";
            room->moveCardsAtomic(move, false);
        }

        QList<int> judge_move_ids;
        for (int k = 0; k < judge_ids.at(i).size(); ++k) {
            const int id = judge_ids.at(i).at(k).first;
            const QString as = judge_ids.at(i).at(k).second;
            const Card *engine_card = Sanguosha->getEngineCard(id);

            // Not a delayed trick itself: convert the card into the named delayed trick before putting it in the judge area
            // (same approach as conversion skills like "Mengxiao": replace the card face and broadcast the update)
            if (!as.isEmpty() && engine_card != nullptr
                && as.compare(engine_card->objectName(), Qt::CaseInsensitive) != 0) {
                Card *trick = Sanguosha->cloneCard(as);
                if (trick == nullptr)
                    continue;
                WrappedCard *wrapped = Sanguosha->getWrappedCard(id);
                const Card::Suit old_suit = wrapped->getSuit();
                const int old_number = wrapped->getNumber();
                wrapped->takeOver(trick);
                wrapped->setSuit(old_suit);
                wrapped->setNumber(old_number);
                room->broadcastUpdateCard(room->getPlayers(), id, wrapped);
            }

            judge_move_ids << id;
        }
        if (!judge_move_ids.isEmpty()) {
            CardsMoveStruct move(judge_move_ids, nullptr, player, Player::DrawPile, Player::PlaceDelayedTrick,
                                 CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
            move.reason.m_extraData = "aitest";
            room->moveCardsAtomic(move, false);
        }

        // Mark cards: put the reserved cards into the pile on the general card (addToPile removes them from the draw pile itself)
        for (QMap<QString, QList<int> >::const_iterator it = pile_ids.at(i).constBegin();
             it != pile_ids.at(i).constEnd(); ++it) {
            if (!it.value().isEmpty())
                player->addToPile(it.key(), it.value(), true);
        }

        for (QMap<QString, int>::const_iterator it = seat.marks.constBegin(); it != seat.marks.constEnd(); ++it)
            room->setPlayerMark(player, it.key(), it.value());

        foreach (const QString &flag, seat.flags)
            room->setPlayerFlag(player, flag);

        if (!seat.x.isEmpty()) {
            // Anyun already took three at random in GameStart; override with the configured ones:
            // drop the avatar skills not on the list first, then overwrite the hidden general list
            foreach (const QString &old_name, player->getHiddenGenerals()) {
                if (seat.x.contains(old_name))
                    continue;
                const General *old_general = Sanguosha->getGeneral(old_name);
                if (old_general == nullptr)
                    continue;
                foreach (const Skill *skill, old_general->getSkillList(true, true))
                    player->loseSkill(skill->objectName());
            }
            player->setHiddenGenerals(seat.x);
        } else if (player->hasSkill("anyun")) {
            // X not configured: three random out-of-game general cards, avoiding those already in this round
            QStringList pool = Sanguosha->getLimitedGeneralNames();
            foreach (const QString &banned, Config.value("Banlist/Roles", QStringList()).toStringList())
                pool.removeAll(banned);
            foreach (ServerPlayer *other, room->getPlayers()) {
                pool.removeAll(other->getGeneralName());
                if (other->getGeneral2() != nullptr)
                    pool.removeAll(other->getGeneral2Name());
            }
            QStringList picked;
            for (int k = 0; k < 3 && !pool.isEmpty(); ++k) {
                int idx = qrand() % pool.size();
                picked << pool.at(idx);
                pool.removeAt(idx);
            }
            player->setHiddenGenerals(picked);
        }

        // Shown hands / broken equips: must be called after the cards really arrive and enter the equip area.
        // Both interfaces check the owner themselves, broadcast S_COMMAND_SET_* and write the log,
        // and the client moves the cards to the "shown" area and overlays the broken mask on equips.
        if (!shown_ids.at(i).isEmpty())
            player->addToShownHandCards(shown_ids.at(i));
        if (!broken_ids.at(i).isEmpty())
            player->addBrokenEquips(broken_ids.at(i));

        // Chained from the start: go through setPlayerProperty so the property is broadcast and the client draws the chain icon
        if (seat.chained)
            room->setPlayerProperty(player, "chained", true);

        // Draw switch: without a config no tag is written, which means normal drawing
        if (!seat.drawEnabled)
            room->setTag(seatDrawTag(player), QString::number(seat.resumeRound));
    }

    // Move the specified top cards to the front of the draw pile in the listed order:
    // the first entry ends up first, so it is the first card drawn
    if (!top_ids.isEmpty()) {
        QList<int> &pile = room->getDrawPile();
        foreach (int id, top_ids)
            pile.removeOne(id);
        for (int k = top_ids.size() - 1; k >= 0; --k)
            pile.prepend(top_ids.at(k));
    }

    if (!missing.isEmpty())
        qWarning("[aitest] cards not found in the draw pile, skipped: %s", qPrintable(missing.join(", ")));

    // All-bot scenes (no seat configured as a player): seats that actually hold a human are handed to the AI at the start,
    // and the player switches to spectating; the client can take the seat back at any time.
    // As long as one seat is a player seat, the human is here to play, so no auto-pilot.
    bool any_human = false;
    foreach (const Seat &seat, seats) {
        if (seat.controller == QLatin1String("human")) {
            any_human = true;
            break;
        }
    }
    if (!any_human) {
        for (int i = 0; i < players.size() && i < seats.size(); ++i) {
            ServerPlayer *player = players.at(i);
            if (player->getState() != QLatin1String("robot"))
                room->trustCommand(player, QVariant());
        }
    }
}

bool AITest::shouldSkipDraw(Room *room, const ServerPlayer *player) const
{
    QVariant tag = room->getTag(seatDrawTag(player));
    if (!tag.isValid() || tag.toString().isEmpty())
        return false;

    int resume_round = tag.toInt();
    if (resume_round <= 0)
        return true;

    return room->getTag("Global_RoundCount").toInt() < resume_round;
}

// Lay out the scene once the opening deal is done (every seat's hand has been dealt)
class AITestSetupSkill : public TriggerSkill
{
public:
    AITestSetupSkill()
        : TriggerSkill(AITest::SetupSkillName)
    {
        events << AfterDrawInitialCards;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> details;
        if (!AITest::instance()->isLoaded())
            return details;
        if (room->getTag("AITestApplied").toBool())
            return details;

        ServerPlayer *player = data.value<DrawNCardsStruct>().player;
        if (player == nullptr)
            return details;

        details << SkillInvokeDetail(this, player, player, nullptr, true);
        return details;
    }

    bool effect(TriggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> /*invoke*/, QVariant & /*data*/) const override
    {
        room->setTag("AITestApplied", true);
        AITest::instance()->applyScene(room);
        return false;
    }
};

// Turn drawing off as configured: rewrite the count to 0 in the DrawNCards event
class AITestDrawSkill : public TriggerSkill
{
public:
    AITestDrawSkill()
        : TriggerSkill(AITest::DrawSkillName)
    {
        events << DrawNCards;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> details;
        if (!AITest::instance()->isLoaded())
            return details;

        DrawNCardsStruct draw = data.value<DrawNCardsStruct>();
        if (draw.player == nullptr || draw.isInitial)
            return details;
        if (!AITest::instance()->shouldSkipDraw(const_cast<Room *>(room), draw.player))
            return details;

        details << SkillInvokeDetail(this, draw.player, draw.player, nullptr, true);
        return details;
    }

    bool effect(TriggerEvent, Room * /*room*/, QSharedPointer<SkillInvokeDetail> /*invoke*/, QVariant &data) const override
    {
        DrawNCardsStruct draw = data.value<DrawNCardsStruct>();
        draw.n = 0;
        data = QVariant::fromValue(draw);
        return false;
    }
};

void AITest::installSkills(Room *room)
{
    if (!loaded)
        return;

    room->getThread()->addTriggerSkill(new AITestSetupSkill);
    room->getThread()->addTriggerSkill(new AITestDrawSkill);
}
