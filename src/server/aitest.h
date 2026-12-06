#ifndef AITEST_H
#define AITEST_H

#include <QList>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>

class Room;
class ServerPlayer;

// AI 测试模式：用一份 JSON 指定模式/座位/武将/体力/手牌/装备/判定/标记，
// 开局时按配置摆好局面，之后照常跑 AI。设计说明见 workspace/ai-test-mode/DESIGN.md
class AITest
{
public:
    // 一张指定牌：suit 为空表示不限花色点数，随机取同名牌
    struct CardSpec
    {
        QString name;
        QString suit;
        int number = 0;
        int count = 1;
        // 判定区专用：本身不是延时锦囊时，被视为哪一种延时锦囊
        QString as;
        // 手牌专用：开局即明置（仍计入手牌数，但所有玩家可见）
        bool shown = false;
        // 装备专用：以横置状态放进装备区
        bool broken = false;
    };

    struct Seat
    {
        QString controller; // human / ai：仅在座位锁定时生效
        QString general;
        QString general2;
        int hp = -1;
        int maxHp = -1;
        int minHp = -1;
        bool drawEnabled = true;
        int resumeRound = -1;
        // 手牌：count = -1 表示未设置（默认 4 张）；改配时为精确张数
        int handCount = -1;
        QList<CardSpec> handSpec;
        QList<CardSpec> equips;
        QList<CardSpec> judge;
        // 标记牌（武将牌上的牌）：牌堆名 -> 牌列表；空 name 表示「随机牌」，count = 张数
        QMap<QString, QList<CardSpec> > piles;
        QMap<QString, int> marks;
        QStringList flags;
        QStringList x; // anyun 类武将的隐藏武将牌
    };

    static AITest *instance();

    bool load(const QString &path, QString *error = nullptr);
    bool isLoaded() const { return loaded; }
    int seatCount() const { return seats.size(); }
    QString path() const { return scenePath; }
    QString summary() const { return sceneSummary; }

    // 局面使用的真实游戏模式（"08p" / "hegemony_05" / "03_1v2" / "04_2v2"）
    QString roomMode() const { return modeKey; }

    // 该座是否「随机」选将（没预设武将）——由正常选将流程处理
    bool isSeatRandom(int index) const;
    // 该座配置为机器人
    bool isSeatAI(int index) const;
    // 该座预设了武将
    QString seatGeneral(int index) const;

    // 按 controller 把人/机器人摆到指定座位（prepareForStart 里、选将之前调用）。
    // 未启用座位锁定时什么都不做，座位由调用方随机。
    void arrangeSeats(Room *room) const;
    // 配置行 → 实际玩家，按 seats 的下标返回。锁定座位时就是座位顺序；
    // 未锁定时座位被打乱，按「控制列」把真人/机器人分别对到 human / ai 行，
    // 保证武将、手牌这些预设内容跟着玩家走，而不是跟着座位号走。
    QList<ServerPlayer *> playersForSeats(Room *room) const;
    // 座位锁定是否生效：显式 lockSeats 优先；未写时，只要有一座写了 controller 就算启用
    bool isSeatLocked() const { return seatLocked; }
    // 按 seed 重置随机序列（seed == 0 时保持系统随机）
    void reseed() const;
    // 身份局 / 国战选项写进 Config（开局前调用）
    void applyOptions() const;
    // 选将（startGame 之前调用，技能会在 preparePlayers 里按最终武将挂上）
    void applyGenerals(Room *room) const;
    // 局面（初始发牌之后调用，由 AITestSetupSkill 触发）
    void applyScene(Room *room) const;

    // 把两个测试用 TriggerSkill 挂到房间线程上
    void installSkills(Room *room);

    // 摸牌限制：查询某个玩家当前回合是否应当停止摸牌
    bool shouldSkipDraw(Room *room, const ServerPlayer *player) const;

    static const char *SetupSkillName;
    static const char *DrawSkillName;

private:
    AITest() {}

    bool loaded = false;
    bool seatLocked = false;
    QString scenePath;
    QString sceneSummary;
    QString modeKey;
    int seed = 0;
    QVector<Seat> seats;

    QMap<QString, QVariant> roleOptions;
    QMap<QString, QVariant> hegemonyOptions;

    int takeCardFromPile(Room *room, const QString &name, QStringList *missing, QSet<int> *exclude = nullptr) const;
    int takeCardFromPile(Room *room, const CardSpec &spec, QStringList *missing, QSet<int> *exclude = nullptr) const;
};

#endif // AITEST_H
