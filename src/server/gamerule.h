#ifndef _GAME_RULE_H
#define _GAME_RULE_H

#include "skill.h"

class GameRule : public TriggerSkill
{
    Q_OBJECT

public:
    explicit GameRule(QObject *parent);
    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override;
    int getPriority() const override;
    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override;

private:
    void onPhaseProceed(ServerPlayer *player) const;
    void rewardAndPunish(ServerPlayer *killer, ServerPlayer *victim) const;
    void changeGeneral1v1(ServerPlayer *player) const;
    void changeGeneralXMode(ServerPlayer *player) const;
    QString getWinner(ServerPlayer *victim) const;
};

// Reform-mode starting hand count for the last seats; -1 when the rule does not apply.
int reformRearInitialDraw(const Room *room, int seat);
// Reform-mode lord enhancement: whether a damage victim triggers the first-round bonus.
bool roleReformLordEnhanceActive(const Room *room, const Player *player);
// Reform-mode lord enhancement: skills granted to the lord during the first round.
QList<const Skill *> roleReformLordSkills();
// Reform-mode lord enhancement: refresh the lord's first-round mark and skill at the start of a round.
void updateRoleReformLordFirstRoundMark(Room *room, ServerPlayer *lord);

class HulaoPassMode : public GameRule
{
    Q_OBJECT

public:
    explicit HulaoPassMode(QObject *parent);
    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override;
};

#endif
