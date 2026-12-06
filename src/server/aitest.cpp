#ifdef _MSC_VER
// 同 aitestdialog.cpp：带 BOM 的源码里，窄字符串默认被转成 GBK，Qt 按 UTF-8 读会乱码
#pragma execution_character_set("utf-8")
#endif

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

// 没写 mode 的旧配置：按人数落到标准身份局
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

// 从牌堆里找一张同名牌（用来判断这张牌的类型 / 装备位）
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

// 这张牌在整副牌堆里的实际张数（牌名 + 花色 + 点数）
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

// 一张牌的 JSON 写法：对象 {name,suit,number,count,as}；老配置里也可能只写牌名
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

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QString::fromUtf8("无法打开文件：%1").arg(path);
        return false;
    }

    QJsonParseError parse_error;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse_error);
    file.close();

    if (parse_error.error != QJsonParseError::NoError) {
        if (error)
            *error = QString::fromUtf8("JSON 解析失败（第 %1 字节）：%2").arg(parse_error.offset).arg(parse_error.errorString());
        return false;
    }
    if (!doc.isObject()) {
        if (error)
            *error = QString::fromUtf8("根节点必须是对象");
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
            *error = QString::fromUtf8("seats 不能为空");
        return false;
    }
    if (seat_array.size() > 10) {
        if (error)
            *error = QString::fromUtf8("seats 最多 10 个（当前 %1）").arg(seat_array.size());
        return false;
    }

    QStringList problems;
    bool anyController = false;
    const int known_mark_count = sizeof(AITestKnownMarks) / sizeof(AITestKnownMarks[0]);
    const int known_pile_count = sizeof(AITestKnownPiles) / sizeof(AITestKnownPiles[0]);
    for (int i = 0; i < seat_array.size(); ++i) {
        if (!seat_array.at(i).isObject()) {
            problems << QString::fromUtf8("第 %1 座不是对象").arg(i + 1);
            continue;
        }
        QJsonObject o = seat_array.at(i).toObject();
        Seat seat;

        if (o.contains("controller"))
            anyController = true;
        seat.controller = o.value("controller").toString("ai");
        if (seat.controller != "ai" && seat.controller != "human")
            problems << QString::fromUtf8("第 %1 座 controller 只能是 ai / human").arg(i + 1);

        seat.general = o.value("general").toString();
        if (!seat.general.isEmpty() && Sanguosha->getGeneral(seat.general) == nullptr)
            problems << QString::fromUtf8("第 %1 座武将不存在：%2").arg(i + 1).arg(seat.general);

        seat.general2 = o.value("general2").toString();
        if (!seat.general2.isEmpty() && Sanguosha->getGeneral(seat.general2) == nullptr)
            problems << QString::fromUtf8("第 %1 座副将不存在：%2").arg(i + 1).arg(seat.general2);

        seat.hp = o.value("hp").toInt(-1);
        seat.maxHp = o.value("maxHp").toInt(-1);
        seat.minHp = o.value("minHp").toInt(-1);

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
            // 旧格式：只有牌名，花色点数随机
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
            problems << QString::fromUtf8("第 %1 座 X（额外武将牌）最多 3 张（当前 %2）").arg(i + 1).arg(seat.x.size());

        // 标记牌：{"dream": 2} 表示随机 2 张；{"dream": [{name,suit,number}, ...]} 表示指定的牌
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
                problems << QString::fromUtf8("第 %1 座的标记牌「%2」至少要有一张牌").arg(i + 1).arg(it.key());
                continue;
            }
            seat.piles.insert(it.key(), specs);
        }

        QJsonObject marks = o.value("marks").toObject();
        for (QJsonObject::const_iterator it = marks.constBegin(); it != marks.constEnd(); ++it)
            seat.marks.insert(it.key(), it.value().toInt());

        // 标记 / 标记牌的名字只能是现有技能真正用过的，不能凭空造
        for (QMap<QString, int>::const_iterator it = seat.marks.constBegin(); it != seat.marks.constEnd(); ++it) {
            bool known = false;
            for (int k = 0; k < known_mark_count && !known; ++k)
                known = (it.key() == QLatin1String(AITestKnownMarks[k]));
            if (!known) {
                problems << QString::fromUtf8("第 %1 座的标记「%2」不是游戏内已有的标记")
                                .arg(i + 1).arg(it.key());
            }
        }
        for (QMap<QString, QList<CardSpec> >::const_iterator it = seat.piles.constBegin();
             it != seat.piles.constEnd(); ++it) {
            bool known = false;
            for (int k = 0; k < known_pile_count && !known; ++k)
                known = (it.key() == QLatin1String(AITestKnownPiles[k]));
            if (!known) {
                problems << QString::fromUtf8("第 %1 座的标记牌「%2」不是现有技能用过的牌堆")
                                .arg(i + 1).arg(it.key());
                continue;
            }
            // 指定牌也要真实存在，且不能超过牌堆里的实际张数
            foreach (const CardSpec &spec, it.value()) {
                if (spec.name.isEmpty()) {
                    if (spec.count <= 0)
                        problems << QString::fromUtf8("第 %1 座的标记牌「%2」张数必须大于 0")
                                        .arg(i + 1).arg(it.key());
                    continue;
                }
                const int limit = cardLimit(spec);
                if (limit == 0)
                    problems << QString::fromUtf8("第 %1 座的标记牌里有牌堆中不存在的牌：%2")
                                    .arg(i + 1).arg(spec.name);
                else if (spec.count > limit)
                    problems << QString::fromUtf8("第 %1 座的标记牌「%2」最多 %3 张，配置了 %4 张")
                                    .arg(i + 1).arg(spec.name).arg(limit).arg(spec.count);
            }
        }

        foreach (const QString &name, seat.x) {
            if (Sanguosha->getGeneral(name) == nullptr)
                problems << QString::fromUtf8("第 %1 座 x 里的武将不存在：%2").arg(i + 1).arg(name);
        }

        if (seat.handCount >= 0) {
            int specified = 0;
            foreach (const CardSpec &spec, seat.handSpec)
                specified += spec.count;
            if (specified > seat.handCount)
                problems << QString::fromUtf8("第 %1 座手牌指定了 %2 张，超过总张数 %3")
                                .arg(i + 1).arg(specified).arg(seat.handCount);
        }

        // 牌堆实际张数：指定牌不能超过这副牌里真正存在的数量
        foreach (const CardSpec &spec, seat.handSpec) {
            const int limit = cardLimit(spec);
            if (limit == 0)
                problems << QString::fromUtf8("第 %1 座手牌里有牌堆中不存在的牌：%2").arg(i + 1).arg(spec.name);
            else if (spec.count > limit)
                problems << QString::fromUtf8("第 %1 座手牌「%2」最多 %3 张，配置了 %4 张")
                                .arg(i + 1).arg(spec.name).arg(limit).arg(spec.count);
        }

        // 装备：必须是装备牌，同一装备位只能有一件
        QSet<int> equip_slots;
        foreach (const CardSpec &spec, seat.equips) {
            if (cardLimit(spec) == 0) {
                problems << QString::fromUtf8("第 %1 座装备区里有牌堆中不存在的牌：%2").arg(i + 1).arg(spec.name);
                continue;
            }
            const EquipCard *equip = qobject_cast<const EquipCard *>(engineCardByName(spec.name));
            if (equip == nullptr) {
                problems << QString::fromUtf8("第 %1 座装备区里的「%2」不是装备牌").arg(i + 1).arg(spec.name);
            } else if (equip_slots.contains(equip->location())) {
                problems << QString::fromUtf8("第 %1 座同一个装备位放了多张牌").arg(i + 1);
            } else {
                equip_slots.insert(equip->location());
            }
        }

        // 判定：必须（或被视为）延时锦囊，且同名延时锦囊只能有一张
        QSet<QString> judge_tricks;
        foreach (const CardSpec &spec, seat.judge) {
            if (cardLimit(spec) == 0) {
                problems << QString::fromUtf8("第 %1 座判定区里有牌堆中不存在的牌：%2").arg(i + 1).arg(spec.name);
                continue;
            }
            const QString trick = spec.as.isEmpty() ? spec.name : spec.as;
            const Card *trick_card = engineCardByName(trick);
            if (trick_card == nullptr || !trick_card->isKindOf("DelayedTrick")) {
                problems << QString::fromUtf8("第 %1 座判定区的「%2」不是延时锦囊，需要指定它被视为哪一种")
                                .arg(i + 1).arg(spec.name);
                continue;
            }
            const QString key = trick.toLower();
            if (judge_tricks.contains(key))
                problems << QString::fromUtf8("第 %1 座判定区不能有同名的延时锦囊：%2")
                                .arg(i + 1).arg(trick);
            else
                judge_tricks.insert(key);
        }

        seats.append(seat);
    }

    // 同一张牌（牌名 + 花色点数）只能摆在一个座位的某一个区域里
    QMap<QString, QString> placed_at;
    const auto place_card = [&placed_at, &problems](const AITest::CardSpec &spec, const QString &where) {
        if (spec.suit.isEmpty())
            return; // 老配置只写了牌名，认不出具体是哪一张
        const QString key = spec.name.toLower() + QLatin1Char('|') + spec.suit + QLatin1Char('|')
                            + QString::number(spec.number);
        if (placed_at.contains(key)) {
            problems << QString::fromUtf8("「%1」同时出现在 %2 与 %3：同一张牌只能摆一处")
                            .arg(Sanguosha->translate(spec.name)).arg(placed_at.value(key)).arg(where);
        } else {
            placed_at.insert(key, where);
        }
    };
    for (int i = 0; i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        const QString prefix = QString::fromUtf8("第 %1 座").arg(i + 1);
        foreach (const CardSpec &spec, seat.handSpec)
            place_card(spec, prefix + QString::fromUtf8("手牌"));
        foreach (const CardSpec &spec, seat.equips)
            place_card(spec, prefix + QString::fromUtf8("装备区"));
        foreach (const CardSpec &spec, seat.judge)
            place_card(spec, prefix + QString::fromUtf8("判定区"));
        for (QMap<QString, QList<CardSpec> >::const_iterator it = seat.piles.constBegin();
             it != seat.piles.constEnd(); ++it) {
            foreach (const CardSpec &spec, it.value()) {
                if (spec.name.isEmpty())
                    continue;
                place_card(spec, prefix + QString::fromUtf8("标记牌「%1」").arg(it.key()));
            }
        }
    }

    modeKey = root.value("mode").toString();
    if (modeKey.isEmpty())
        modeKey = defaultModeForCount(seats.size());
    if (!Sanguosha->getAvailableModes().contains(modeKey)) {
        problems << QString::fromUtf8("未知的游戏模式：%1").arg(modeKey);
    } else if (Sanguosha->getPlayerCount(modeKey) != seats.size()) {
        problems << QString::fromUtf8("模式 %1 需要 %2 名玩家，当前配置是 %3 座")
                        .arg(modeKey)
                        .arg(Sanguosha->getPlayerCount(modeKey))
                        .arg(seats.size());
    }

    if (!problems.isEmpty()) {
        if (error)
            *error = problems.join("\n");
        return false;
    }

    loaded = true;
    // 座位锁定三态：lockSeats 显式给出时以它为准；
    // 没写时，只要有一座写了 controller 就当作要锁定，否则座位随机分配
    QJsonValue lock_value = root.value("lockSeats");
    seatLocked = lock_value.isBool() ? lock_value.toBool() : anyController;

    scenePath = path;
    Config.setValue("AITest/Scene", path);
    Config.setValue("AITest/Seats", seats.size());
    Config.setValue("AITest/RoomMode", modeKey);

    // 座位摘要：座位号 + 人/机 + 武将（随机武将不写问号，避免和「未知」混淆）
    QStringList brief;
    for (int i = 0; i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        QString text = QString::fromUtf8("%1号 %2")
                           .arg(i + 1)
                           .arg(seat.controller == "human" ? QString::fromUtf8("玩家")
                                                           : QString::fromUtf8("机器人"));
        if (!seat.general.isEmpty())
            text += QString::fromUtf8("·%1").arg(Sanguosha->translate(seat.general));
        brief << text;
    }
    sceneSummary = QString::fromUtf8("%1，%2 座，%3，种子 %4，武将 %5")
                       .arg(Sanguosha->getModeName(modeKey))
                       .arg(seats.size())
                       .arg(seatLocked ? QString::fromUtf8("座位锁定") : QString::fromUtf8("座位随机"))
                       .arg(seed)
                       .arg(brief.join(" "));
    return true;
}

// 身份局 / 国战选项：写进 Config，游戏规则在结算时直接读这些值
void AITest::applyOptions() const
{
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

// 按「控制列」把玩家对到配置行：真人按当前顺序填 human 行、机器人按当前顺序填 ai 行，
// 某一类不够用时由另一类补位。返回的列表下标 i 就是 seats[i] 对应的玩家。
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
        return; // 人数与配置不符：保持加入顺序，不做搬动

    // 真人与机器人各自按原有顺序，依次填进配置指定的座位；
    // 某一类不够用时由另一类补位，保证每个座位都有人
    QList<ServerPlayer *> target = matchSeats(players, seats);
    if (target.size() != players.size())
        return;

    // 就地交换；swapSeat 会重算座位号并把完整顺序广播给所有客户端
    for (int i = 0; i < target.size(); ++i) {
        QList<ServerPlayer *> current = room->getPlayers();
        if (current.at(i) == target.at(i))
            continue;
        room->swapSeat(current.at(i), target.at(i));
    }
}

QList<ServerPlayer *> AITest::playersForSeats(Room *room) const
{
    QList<ServerPlayer *> players = room->getPlayers();
    if (!loaded || players.size() != seats.size())
        return players;
    // 锁定座位：arrangeSeats 已经把人/机器人摆到配置行对应的座位，按座位顺序取即可
    if (seatLocked)
        return players;

    // 未锁定：座位被 qShuffle 打乱过，按座位号取人会让预设内容落到别人身上，
    // 这里改成按「控制列」对玩家：human 行给真人、ai 行给机器人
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

// 按「牌名 + 花色 + 点数」精确取牌；花色为空则退化为同名牌任意一张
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

void AITest::applyGenerals(Room *room) const
{
    if (!loaded)
        return;

    // 只给预设了武将的座位定将；标了「随机」的座位留给正常选将流程
    QList<ServerPlayer *> players = playersForSeats(room);
    for (int i = 0; i < players.size() && i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        if (seat.general.isEmpty())
            continue;

        room->setPlayerProperty(players.at(i), "general", seat.general);
        if (!seat.general2.isEmpty())
            room->setPlayerProperty(players.at(i), "general2", seat.general2);
    }
}

void AITest::applyScene(Room *room) const
{
    if (!loaded)
        return;

    // 配置行 → 玩家：未锁定座位时按控制列对人，保证预设内容跟着玩家走
    QList<ServerPlayer *> players = playersForSeats(room);
    QStringList missing;

    // 初始发牌是随机的，点名的牌可能正好落在别人手里：先把所有手牌收回牌堆，
    // 再按配置重发；没配手牌的座位稍后原样放回自己的起手牌。
    // 收牌必须走 moveCardsToEndOfDrawpile（会通知客户端、从玩家牌表里移除）；
    // returnToDrawPile 只改 room 的 owner/place 映射、不动玩家的牌表，
    // 结果就是服务端和客户端都还留着原来那 4 张起手牌，看起来像「先摸 4 张，再额外摸预设张数」。
    QVector<QList<int> > kept_hands(players.size());
    QList<int> all_hand_ids;
    bool any_hand_config = false;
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
    // 没有座位配置手牌时完全不动手牌，免得白收一遍、玩家看到手牌闪一下
    if (any_hand_config && !all_hand_ids.isEmpty())
        room->moveCardsToEndOfDrawpile(all_hand_ids, false);

    // 先把所有座位点名的牌从牌堆里预留出来：同一张牌只会落在一个座位，
    // 也不会在给前面座位随机补牌时被顺手摸走
    QVector<QList<int> > hand_ids(seats.size());
    QVector<QList<int> > equip_ids(seats.size());
    QVector<QList<QPair<int, QString> > > judge_ids(seats.size());
    QVector<QMap<QString, QList<int> > > pile_ids(seats.size());
    // 明置手牌 / 横置装备：等牌真正到位之后再统一打标记
    QVector<QList<int> > shown_ids(seats.size());
    QVector<QList<int> > broken_ids(seats.size());
    QSet<int> reserved;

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

        // 标记牌：指定的牌精确取；随机牌从剩下的牌堆里拿，跳过别人点名的牌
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

    // 被点名的牌已经不再属于原手牌；剩下的原起手牌锁住，随机补牌与标记牌都不许动
    const QSet<int> specified_ids = reserved;
    for (int i = 0; i < kept_hands.size(); ++i) {
        foreach (int id, kept_hands.at(i)) {
            if (!specified_ids.contains(id))
                reserved.insert(id);
        }
    }

    // 从牌堆里拿一张没被预留的牌塞给玩家，用于随机补足起手张数
    const auto give_random_card = [&room, &reserved](ServerPlayer *player) {
        QList<int> &pile = room->getDrawPile();
        for (int k = 0; k < pile.size(); ++k) {
            const int id = pile.at(k);
            if (reserved.contains(id))
                continue;
            CardsMoveStruct move(id, nullptr, player, Player::DrawPile, Player::PlaceHand,
                                 CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
            move.reason.m_extraData = "aitest";
            room->moveCardsAtomic(move, false);
            reserved.insert(id);
            return true;
        }
        return false;
    };

    for (int i = 0; i < players.size() && i < seats.size(); ++i) {
        const Seat &seat = seats.at(i);
        ServerPlayer *player = players.at(i);

        // 体力：先上限，再当前，再下限（下限映射为 dyingFactor）
        if (seat.maxHp > 0)
            room->setPlayerProperty(player, "maxhp", seat.maxHp);
        if (seat.hp >= 0)
            room->setPlayerProperty(player, "hp", seat.hp);
        if (seat.minHp > 0)
            player->setDyingFactor(seat.minHp - 1);

        // 手牌：配了就精确等值；指定牌之外由随机牌补足。
        // 没配手牌的座位，把收回牌堆的原起手牌放回去。
        if (seat.handCount >= 0) {
            int given = 0;
            foreach (int id, hand_ids.at(i)) {
                CardsMoveStruct move(id, nullptr, player, Player::DrawPile, Player::PlaceHand,
                                     CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
                move.reason.m_extraData = "aitest";
                room->moveCardsAtomic(move, false);
                ++given;
            }

            while (given < seat.handCount) {
                if (!give_random_card(player))
                    break;
                ++given;
            }
        } else if (any_hand_config && i < kept_hands.size()) {
            // 没配手牌的座位：把收回牌堆的原起手牌放回去（没配任何手牌时根本没收回，跳过）
            QList<int> restore;
            foreach (int id, kept_hands.at(i)) {
                if (!specified_ids.contains(id))
                    restore << id;
            }
            if (!restore.isEmpty()) {
                CardsMoveStruct move(restore, nullptr, player, Player::DrawPile, Player::PlaceHand,
                                     CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
                move.reason.m_extraData = "aitest";
                room->moveCardsAtomic(move, false);
            }
            // 自己的起手牌被别的座位点名拿走的，补一张随机牌，保持原来的起手张数
            int given = restore.size();
            while (given < kept_hands.at(i).size()) {
                if (!give_random_card(player))
                    break;
                ++given;
            }
        }

        foreach (int id, equip_ids.at(i)) {
            CardsMoveStruct move(id, nullptr, player, Player::DrawPile, Player::PlaceEquip,
                                 CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
            move.reason.m_extraData = "aitest";
            room->moveCardsAtomic(move, false);
        }

        for (int k = 0; k < judge_ids.at(i).size(); ++k) {
            const int id = judge_ids.at(i).at(k).first;
            const QString as = judge_ids.at(i).at(k).second;
            const Card *engine_card = Sanguosha->getEngineCard(id);

            // 本身不是延时锦囊：把这张牌转化成指定的延时锦囊再放进判定区
            // （与「梦晓」等技能的转化写法一致：替换牌面 + 广播更新）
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

            CardsMoveStruct move(id, nullptr, player, Player::DrawPile, Player::PlaceDelayedTrick,
                                 CardMoveReason(CardMoveReason::S_REASON_DRAW, player->objectName()));
            move.reason.m_extraData = "aitest";
            room->moveCardsAtomic(move, false);
        }

        // 标记牌：把预留好的牌放进武将牌上的牌堆（addToPile 自带从牌堆移出的动作）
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
            // 暗云在 GameStart 已经随机拿了三张，这里改成指定值：
            // 先把不在名单里的化身技能退掉，再覆盖隐藏武将列表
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
            // 未配置 X：随机三张游戏外武将牌，避开本局已在场的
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

        // 明置手牌 / 横置装备：必须在牌真正到手、进装备区之后调用。
        // 这两个接口自己会校验牌主、广播 S_COMMAND_SET_* 并写日志，
        // 客户端据此把牌挪到「明置」区、给装备叠横置遮罩。
        if (!shown_ids.at(i).isEmpty())
            player->addToShownHandCards(shown_ids.at(i));
        if (!broken_ids.at(i).isEmpty())
            player->addBrokenEquips(broken_ids.at(i));

        // 摸牌开关：未配置就不写 tag，等于正常摸牌
        if (!seat.drawEnabled)
            room->setTag(seatDrawTag(player), QString::number(seat.resumeRound));
    }

    if (!missing.isEmpty())
        qWarning("[aitest] 牌堆里找不到这些牌，已跳过: %s", qPrintable(missing.join(", ")));

    // 全人机方案（没有任何座位配置为玩家）：实际坐着真人的座位开局交给 AI 托管，
    // 玩家转为观战；客户端随时可取消托管接管这一座。
    // 只要方案里有一个玩家座位，就说明真人是来打的，不自动托管。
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

// 初始发牌之后统一摆局面（此时所有座位的手牌都已发完）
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

// 按配置关掉摸牌：DrawNCards 事件里把张数改成 0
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
