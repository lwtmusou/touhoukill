#include "th09.h"
#include "client.h"
#include "engine.h"
#include "general.h"
#include "maneuvering.h"
#include "skill.h"
#include "standard.h"
#include "washout.h"
#include <QCommandLinkButton>
#include <QCoreApplication>
#include <QPointer>

class Shenpan : public TriggerSkill
{
public:
    Shenpan()
        : TriggerSkill("shenpan")
    {
        events << EventPhaseEnd;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        ServerPlayer *player = data.value<ServerPlayer *>();
        if ((player != nullptr) && player->isAlive() && player->hasSkill(this) && player->getPhase() == Player::Draw)
            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        ServerPlayer *target = room->askForPlayerChosen(invoke->invoker, room->getOtherPlayers(invoke->invoker), objectName(), "@shenpan-select", true, true);
        if (target != nullptr)
            invoke->targets << target;
        return target != nullptr;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        room->damage(DamageStruct(objectName(), invoke->invoker, invoke->targets.first(), 1, DamageStruct::Thunder));
        if (invoke->targets.first()->isAlive() && invoke->targets.first()->getHandcardNum() <= invoke->targets.first()->getHp() && invoke->invoker->getCardCount(true) >= 1)
            room->askForDiscard(invoke->invoker, objectName(), 1, 1, false, true);
        return false;
    }
};

class Huiwu : public TriggerSkill
{
public:
    Huiwu()
        : TriggerSkill("huiwu")
    {
        events << TargetConfirmed;
        show_type = "static";
    }

    bool canPreshow() const override
    {
        return false;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        if (use.card->isKindOf("Slash") || (use.card->isNDTrick())) {
            if (use.from == nullptr || use.from->isDead())
                return {};

            QList<SkillInvokeDetail> details;
            foreach (ServerPlayer *to, use.to) {
                if (to->hasSkill(objectName()) && to->hasShownSkill(objectName()) && to != use.from)
                    details << SkillInvokeDetail(this, to, use.from);
            }
            return details;
        }
        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        invoke->invoker->tag["huiwu_owner"] = QVariant::fromValue(invoke->owner);

        if (use.from->askForSkillInvoke(objectName(), data, "fsu0413:" + invoke->owner->objectName() + "::" + use.card->objectName())) {
            room->doAnimate(QSanProtocol::S_ANIMATE_INDICATE, use.from->objectName(), invoke->owner->objectName());

            room->broadcastSkillInvoke(objectName());
            room->notifySkillInvoked(invoke->owner, objectName());
            LogMessage log;
            log.type = "#InvokeOthersSkill";
            log.from = use.from;
            log.to << invoke->owner;
            log.arg = objectName();
            room->sendLog(log);

            return true;
        }
        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        invoke->owner->drawCards(1);
        if (invoke->owner->askForSkillInvoke("huiwu_nullify", data, "dawda:" + invoke->invoker->objectName() + "::" + use.card->objectName())) {
            LogMessage log;
            log.type = "#MengweiNullified";
            log.from = invoke->invoker;
            log.to << invoke->owner;
            log.arg = objectName();
            log.arg2 = use.card->objectName();
            room->sendLog(log);
            use.nullified_list << invoke->owner->objectName();
            data = QVariant::fromValue(use);
        }
        return false;
    }
};

class Huazhong : public TriggerSkill
{
public:
    Huazhong()
        : TriggerSkill("huazhong$")
    {
        events << Damage << FinishJudge;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent event, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;
        if (event == Damage) {
            DamageStruct damage = data.value<DamageStruct>();
            if ((damage.from != nullptr) && damage.from->isAlive() && damage.from->getKingdom() == "zhan") {
                foreach (ServerPlayer *p, room->getOtherPlayers(damage.from)) {
                    if (p->hasLordSkill(objectName())) {
                        for (int i = 0; i < damage.damage; i++)
                            d << SkillInvokeDetail(this, p, damage.from);
                    }
                }
            }
        } else if (event == FinishJudge) {
            JudgeStruct *judge = data.value<JudgeStruct *>();
            if (judge->reason == objectName() && judge->isGood() && !judge->ignore_judge) {
                ServerPlayer *lord = judge->relative_player;
                if (lord != nullptr && lord->isAlive())
                    d << SkillInvokeDetail(this, lord, lord, nullptr, true);
            }
        }
        return d;
    }

    bool cost(TriggerEvent event, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (event == Damage) {
            return invoke->invoker->askForSkillInvoke(objectName(), QVariant::fromValue(invoke->owner));
        } else
            return true;
        return false;
    }

    bool effect(TriggerEvent event, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        if (event == Damage) {
            room->broadcastSkillInvoke(objectName());
            room->notifySkillInvoked(invoke->owner, objectName());
            LogMessage log;
            log.type = "#InvokeOthersSkill";
            log.from = invoke->invoker;
            log.to << invoke->owner;
            log.arg = objectName();
            room->sendLog(log);

            JudgeStruct judge;
            judge.pattern = ".|red";
            judge.who = invoke->invoker;
            judge.reason = objectName();
            judge.good = true;
            judge.relative_player = invoke->owner;
            room->judge(judge);

            invoke->invoker->tag.remove("huazhong");
        } else if (event == FinishJudge) {
            JudgeStruct *judge = data.value<JudgeStruct *>();
            invoke->owner->obtainCard(judge->card);
        }
        return false;
    }
};

class Mingtu : public TriggerSkill
{
public:
    Mingtu()
        : TriggerSkill("mingtu")
    {
        setFrequent();
        events << EnterDying;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant & /*data*/) const override
    {
        QList<SkillInvokeDetail> d;
        foreach (ServerPlayer *komachi, room->findPlayersBySkillName(objectName()))
            d << SkillInvokeDetail(this, komachi, komachi);
        return d;
    }

    //default cost

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        invoke->invoker->drawCards(1);
        return false;
    }
};

class Boming : public TriggerSkill
{
public:
    Boming()
        : TriggerSkill("boming")
    {
        setCompulsory();
        events << DamageCaused;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        DamageStruct damage = data.value<DamageStruct>();
        if (damage.chain || damage.transfer || !damage.by_user || (damage.from == nullptr) || damage.from == damage.to || !damage.from->hasSkill(this))
            return {};
        if ((damage.card != nullptr) && damage.card->isKindOf("Slash") && damage.to->getHp() <= damage.to->dyingThreshold())
            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, damage.from, damage.from, nullptr, true);
        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> /*invoke*/, QVariant &data) const override
    {
        DamageStruct damage = data.value<DamageStruct>();

        QList<ServerPlayer *> logto;
        logto << damage.to;
        damage.damage = damage.damage + 2;
        data = QVariant::fromValue(damage);
        return false;
    }
};

class Weiya : public TriggerSkill
{
public:
    Weiya()
        : TriggerSkill("weiya")
    {
        setCompulsory();
        events << CardUsed << CardResponded;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        ServerPlayer *current = room->getCurrent();
        if ((current == nullptr) || !current->hasSkill(objectName()) || !current->isAlive())
            return {};

        if (triggerEvent == CardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.from != current && (use.card->isKindOf("Nullification") || use.card->isKindOf("BasicCard"))) {
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, current, current, nullptr, true);
            }
        } else if (triggerEvent == CardResponded) {
            CardResponseStruct resp = data.value<CardResponseStruct>();
            if (resp.m_from == current || !resp.m_card->isKindOf("BasicCard") || resp.m_isRetrial)
                return {};
            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, current, current, nullptr, true);
        }
        return {};
    }

    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> /*invoke*/, QVariant &data) const override
    {
        QString weiya_pattern;
        ServerPlayer *current = room->getCurrent();
        if (triggerEvent == CardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card->isKindOf("Nullification")) {
                room->notifySkillInvoked(current, objectName());
                room->sendLog("#weiya_ask", use.from, objectName(), QList<ServerPlayer *>(), use.card->objectName());
                if (room->askForCard(use.from, "nullification", "@weiya:nullification", data) != nullptr)
                    return false;
                room->sendLog("#weiya", use.from, objectName(), QList<ServerPlayer *>(), use.card->objectName());
                room->setPlayerFlag(use.from, "nullifiationNul");
            } else if (use.card->isKindOf("BasicCard")) {
                weiya_pattern = use.card->objectName();
                if (use.card->isKindOf("Slash"))
                    weiya_pattern = "slash";
                else if (use.card->isKindOf("Jink"))
                    weiya_pattern = "jink";
                else if (use.card->isKindOf("Analeptic"))
                    weiya_pattern = "analeptic";
                else if (use.card->isKindOf("Peach"))
                    weiya_pattern = "peach";
                room->notifySkillInvoked(current, objectName());
                room->sendLog("#weiya_ask", use.from, objectName(), QList<ServerPlayer *>(), use.card->objectName());
                if (room->askForCard(use.from, weiya_pattern, "@weiya:" + use.card->objectName(), data) != nullptr)
                    return false;
                room->sendLog("#weiya", use.from, objectName(), QList<ServerPlayer *>(), use.card->objectName());
                use.nullified_list << "_ALL_TARGETS";
                data = QVariant::fromValue(use);
            }
        } else if (triggerEvent == CardResponded) {
            CardResponseStruct resp = data.value<CardResponseStruct>();
            const Card *card_star = data.value<CardResponseStruct>().m_card;
            weiya_pattern = card_star->objectName();
            if (card_star->isKindOf("Slash"))
                weiya_pattern = "slash";
            else if (card_star->isKindOf("Jink"))
                weiya_pattern = "jink";
            else if (card_star->isKindOf("Analeptic"))
                weiya_pattern = "analeptic";
            else if (card_star->isKindOf("Peach"))
                weiya_pattern = "peach";
            room->notifySkillInvoked(current, objectName());
            room->sendLog("#weiya_ask", resp.m_from, objectName(), QList<ServerPlayer *>(), card_star->objectName());
            if (room->askForCard(resp.m_from, weiya_pattern, "@weiya:" + card_star->objectName(), data) != nullptr)
                return false;
            room->sendLog("#weiya", resp.m_from, objectName(), QList<ServerPlayer *>(), card_star->objectName());
            resp.m_isNullified = true;
            data = QVariant::fromValue(resp);
        }
        return false;
    }
};

class FanhuaVS : public OneCardViewAsSkill
{
public:
    explicit FanhuaVS(const QString &base)
        : OneCardViewAsSkill(base)
    {
        response_or_use = true;
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return Slash::IsAvailable(player) && !player->hasFlag(objectName());
    }

    bool isEnabledAtResponse(const Player *player, const QString &pattern) const override
    {
        if (!player->hasFlag(objectName())) {
            Slash *card = new Slash(Card::SuitToBeDecided, -1);
            DELETE_OVER_SCOPE(Slash, card)
            const CardPattern *cardPattern = Sanguosha->getPattern(pattern);

            return cardPattern != nullptr && cardPattern->match(player, card);
        }
        return false;
    }

    bool viewFilter(const Card *to_select) const override
    {
        QList<const Player *> ps = Self->getAliveSiblings();
        ps << Self;

        foreach (const Player *p, ps) {
            QList<const Card *> cards = p->getEquips() + p->getJudgingArea();
            foreach (const Card *c, cards) {
                if (c->getSuit() == to_select->getSuit()) {
                    Slash *s = new Slash(Card::SuitToBeDecided, -1);
                    DELETE_OVER_SCOPE(Slash, s);

                    s->setSkillName(objectName());
                    s->setShowSkill(objectName());
                    s->addSubcard(to_select);
                    if (s->isAvailable(Self))
                        return true;
                }
            }
        }

        return false;
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        Slash *s = new Slash(Card::SuitToBeDecided, -1);
        s->setSkillName(objectName());
        s->setShowSkill(objectName());
        s->addSubcard(originalCard);
        return s;
    }
};

class Fanhua : public TriggerSkill
{
public:
    Fanhua()
        : TriggerSkill("fanhua")
    {
        view_as_skill = new FanhuaVS(objectName());
        events = {PreCardUsed, CardResponded, EventPhaseChanging};
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == PreCardUsed || triggerEvent == CardResponded) {
            const Card *c = nullptr;
            ServerPlayer *p = nullptr;
            if (triggerEvent == PreCardUsed) {
                CardUseStruct use = data.value<CardUseStruct>();
                c = use.card;
                p = use.from;
            } else if (triggerEvent == CardResponded) {
                CardResponseStruct resp = data.value<CardResponseStruct>();
                c = resp.m_card;
                p = resp.m_from;
            }

            if (c != nullptr && p != nullptr && c->getSkillName() == objectName()) {
                room->setPlayerFlag(p, objectName());
            }
        }
        if (triggerEvent == EventPhaseChanging) {
            PhaseChangeStruct change = data.value<PhaseChangeStruct>();
            if (change.to == Player::Start || change.to == Player::Judge || change.to == Player::Draw || change.to == Player::Play || change.to == Player::Discard
                || change.to == Player::Finish) {
                if (change.player->hasFlag(objectName()))
                    room->setPlayerFlag(change.player, "-" + objectName());
            }
        }
    }
};

class FanhuaLimit : public TargetModSkill
{
public:
    FanhuaLimit()
        : TargetModSkill("#fanhua-mod")
    {
    }

    int getDistanceLimit(const Player *from, const Card *card) const override
    {
        if (from->hasSkill("fanhua") && card->getSkillName() == "fanhua")
            return 1000;
        else
            return 0;
    }
};

class Judu : public TriggerSkill
{
public:
    Judu()
        : TriggerSkill("judu")
    {
        events << Damage;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        DamageStruct damage = data.value<DamageStruct>();
        if ((damage.from != nullptr) && damage.from->hasSkill(this) && damage.to->isAlive() && damage.to != damage.from)
            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, damage.from, damage.from);
        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        DamageStruct damage = data.value<DamageStruct>();
        QVariant _data = QVariant::fromValue(damage.to);
        return invoke->invoker->askForSkillInvoke(objectName(), _data);
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        DamageStruct damage = data.value<DamageStruct>();
        room->doAnimate(QSanProtocol::S_ANIMATE_INDICATE, invoke->invoker->objectName(), damage.to->objectName());
        JudgeStruct judge;
        judge.reason = objectName();
        judge.who = invoke->invoker;
        judge.good = true;
        judge.pattern = ".|black|2~9";

        room->judge(judge);

        if (judge.isGood() && !judge.ignore_judge) {
            room->loseHp(damage.to);
        }
        return false;
    }
};

class Henyi : public TriggerSkill
{
public:
    Henyi()
        : TriggerSkill("henyi")
    {
        events << EventPhaseEnd << DamageCaused << DamageDone << EventPhaseChanging;
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == DamageDone) {
            DamageStruct damage = data.value<DamageStruct>();
            if (!damage.to->hasFlag("henyi"))
                damage.to->setFlags("henyi");
        } else if (triggerEvent == EventPhaseChanging) {
            PhaseChangeStruct phase_change = data.value<PhaseChangeStruct>();
            if (phase_change.from == Player::NotActive) { //Player::Play
                foreach (ServerPlayer *p, room->getAllPlayers()) {
                    if (p->hasFlag("henyi"))
                        p->setFlags("-henyi");
                }
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        if (triggerEvent == EventPhaseEnd) {
            ServerPlayer *player = data.value<ServerPlayer *>();
            if (player->getPhase() == Player::Play) {
                QList<SkillInvokeDetail> d;
                foreach (ServerPlayer *src, room->getAllPlayers()) {
                    if (src->hasFlag("henyi") && src->hasSkill(this)) {
                        ArcheryAttack *card = new ArcheryAttack(Card::NoSuit, 0);
                        card->deleteLater();
                        if (card->isAvailable(src) && !src->isCardLimited(card, Card::MethodUse))
                            d << SkillInvokeDetail(this, src, src);
                    }
                }
                return d;
            }
        } else if (triggerEvent == DamageCaused) {
            DamageStruct damage = data.value<DamageStruct>();
            if ((damage.card != nullptr) && damage.card->getSkillName() == "henyi" && damage.to->isCurrent() && (damage.from != nullptr))
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, damage.from, damage.from, nullptr, true, nullptr, false);
        }
        return {};
    }

    bool cost(TriggerEvent triggerEvent, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        if (triggerEvent == EventPhaseEnd)
            return invoke->invoker->askForSkillInvoke(objectName(), data);
        return true;
    }

    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        if (triggerEvent == EventPhaseEnd) {
            ArcheryAttack *card = new ArcheryAttack(Card::NoSuit, 0);
            card->setSkillName("_henyi");
            CardUseStruct carduse;
            carduse.card = card;
            carduse.from = invoke->invoker;
            room->useCard(carduse);
        } else if (triggerEvent == DamageCaused) { //need not check weather damage.from has this skill
            DamageStruct damage = data.value<DamageStruct>();
            room->sendLog("#TriggerSkill", invoke->invoker, objectName());
            room->notifySkillInvoked(invoke->invoker, objectName());
            room->doAnimate(QSanProtocol::S_ANIMATE_INDICATE, damage.from->objectName(), damage.to->objectName());
            RecoverStruct recov;
            room->recover(damage.from, recov);
        }
        return false;
    }
};

ToupaiCard::ToupaiCard() = default;

bool ToupaiCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    return targets.length() < 2 && to_select != Self && !to_select->isKongcheng();
}

void ToupaiCard::use(Room *room, const CardUseStruct &card_use) const
{
    ServerPlayer *source = card_use.from;
    const QList<ServerPlayer *> &targets = card_use.to;

    foreach (ServerPlayer *p, targets) {
        if (!p->isKongcheng()) {
            room->showAllCards(p, source);
            room->getThread()->delay(1000);
            room->clearAG(source);

            QList<int> ids;
            QList<int> able;
            QList<int> disable;
            foreach (const Card *c, p->getCards("hs")) {
                int id = c->getEffectiveId();
                ids << id;
                if (c->isKindOf("BasicCard") && source->canDiscard(p, id))
                    able << id;
                else
                    disable << id;
            }
            if (!able.isEmpty()) {
                room->fillAG(ids, source, disable, p->getShownHandcards());
                int id = room->askForAG(source, able, true, objectName());
                room->clearAG(source);
                if (id > -1)
                    room->throwCard(id, p, source);
            }
        }
    }
}

class ToupaiVS : public ZeroCardViewAsSkill
{
public:
    ToupaiVS()
        : ZeroCardViewAsSkill("toupai")
    {
        response_pattern = "@@toupai";
    }

    const Card *viewAs() const override
    {
        ToupaiCard *card = new ToupaiCard;
        return card;
    }
};

class Toupai : public PhaseChangeSkill
{
public:
    Toupai()
        : PhaseChangeSkill("toupai")
    {
        view_as_skill = new ToupaiVS;
    }

    bool canPreshow() const override
    {
        return true;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        ServerPlayer *aya = data.value<ServerPlayer *>();
        if (aya->getPhase() == Player::Draw && aya->hasSkill(this)) {
            foreach (ServerPlayer *p, room->getOtherPlayers(aya)) {
                if (!p->isKongcheng())
                    return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, aya, aya);
            }
        }
        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        return room->askForUseCard(invoke->invoker, "@@toupai", "@toupai") != nullptr;
    }

    bool onPhaseChange(ServerPlayer * /*target*/) const override
    {
        return true;
    }
};

class Qucai : public TriggerSkill
{
public:
    Qucai()
        : TriggerSkill("qucai")
    {
        events << CardUsed << CardResponded << CardsMoveOneTime;
        setFrequent();
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        ServerPlayer *player = room->getCurrent();
        if ((player == nullptr) || player->isDead() || !player->hasSkill(this))
            return {};
        if (triggerEvent == CardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card->isRed() && use.from != player)
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
        } else if (triggerEvent == CardResponded) {
            CardResponseStruct response = data.value<CardResponseStruct>();
            if ((response.m_from != nullptr) && player != response.m_from && response.m_isUse && (response.m_card != nullptr) && response.m_card->isRed())
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
        } else if (triggerEvent == CardsMoveOneTime) {
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            ServerPlayer *from = qobject_cast<ServerPlayer *>(move.from);
            if ((from != nullptr) && player != from && (move.reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_DISCARD) {
                foreach (int id, move.card_ids) {
                    if (Sanguosha->getCard(id)->isRed()) {
                        Player::Place from_place = move.from_places.at(move.card_ids.indexOf(id));
                        if (from_place == Player::PlaceHand || from_place == Player::PlaceEquip)
                            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
                    }
                }
            }
        }
        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        invoke->invoker->drawCards(1);
        return false;
    }
};

class Feixiang : public TriggerSkill
{
public:
    Feixiang()
        : TriggerSkill("feixiang")
    {
        events << AskForRetrial;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant & /*data*/) const override
    {
        QList<SkillInvokeDetail> d;
        foreach (ServerPlayer *tenshi, room->findPlayersBySkillName(objectName())) {
            foreach (ServerPlayer *p, room->getAllPlayers()) {
                if (!p->isNude()) {
                    d << SkillInvokeDetail(this, tenshi, tenshi);
                    break;
                }
            }
        }
        return d;
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        JudgeStruct *judge = data.value<JudgeStruct *>();
        QList<ServerPlayer *> targets;
        foreach (ServerPlayer *p, room->getAlivePlayers()) {
            if (!p->isNude())
                targets << p;
        }

        QString prompt = "@feixiang-playerchosen:" + judge->who->objectName() + ":" + judge->reason;
        invoke->invoker->tag["feixiang_judge"] = data;
        ServerPlayer *target = room->askForPlayerChosen(invoke->invoker, targets, objectName(), prompt, true, true);
        if (target != nullptr) {
            invoke->targets << target;
            return true;
        }
        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        JudgeStruct *judge = data.value<JudgeStruct *>();
        ServerPlayer *target = invoke->targets.first();
        int card_id = room->askForCardChosen(invoke->invoker, target, "hes", objectName());
        room->showCard(target, card_id);
        Card *card = Sanguosha->getCard(card_id);
        if (!target->isCardLimited(card, Card::MethodResponse))
            room->retrial(card, target, judge, objectName(), true);
        return false;
    }
};

class Dizhen : public TriggerSkill
{
public:
    Dizhen()
        : TriggerSkill("dizhen")
    {
        events << TargetSpecified;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        if (use.from != nullptr && use.card != nullptr && use.card->isKindOf("Slash") && use.from->hasSkill(this)) {
            QList<SkillInvokeDetail> d;
            foreach (ServerPlayer *p, use.to)
                d << SkillInvokeDetail(this, use.from, use.from, nullptr, false, p);

            return d;
        }

        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        JudgeStruct judge;
        judge.reason = objectName();
        judge.who = invoke->invoker;
        judge.good = true;
        judge.pattern = ".|red";

        room->judge(judge);
        ServerPlayer *target = invoke->targets.first();
        if (judge.isGood() && !judge.ignore_judge && invoke->invoker->isAlive() && target->isAlive() && !target->isKongcheng()) {
            QList<int> ids;
            foreach (const Card *card, target->getHandcards())
                ids << card->getEffectiveId();

            int card_id = room->doGongxin(invoke->invoker, target, ids, "dizhen", false);
            if (card_id == -1)
                return false;
            QStringList select;
            select << "put";
            if (invoke->invoker->canDiscard(target, card_id))
                select << "discard";
            QString result = room->askForChoice(invoke->invoker, objectName(), select.join("+"));
            if (result == "discard")
                room->throwCard(card_id, target, invoke->invoker);
            else {
                invoke->invoker->setFlags("Global_GongxinOperator");
                CardMoveReason reason(CardMoveReason::S_REASON_PUT, invoke->invoker->objectName(), QString(), objectName(), QString());
                room->moveCardTo(Sanguosha->getCard(card_id), target, nullptr, Player::DrawPile, reason, target->getShownHandcards().contains(card_id));
                invoke->invoker->setFlags("-Global_GongxinOperator");
            }
            invoke->invoker->tag.remove("dizhen");
        }
        return false;
    }
};

TianrenCard::TianrenCard() = default;

bool TianrenCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    Slash *slash = new Slash(Card::NoSuit, 0);
    slash->deleteLater();
    return slash->targetFilter(targets, to_select, Self);
}

const Card *TianrenCard::validate(CardUseStruct &cardUse) const
{
    cardUse.m_isOwnerUse = false;
    ServerPlayer *lord = cardUse.from;
    QList<ServerPlayer *> targets = cardUse.to;
    Room *room = lord->getRoom();

    room->notifySkillInvoked(lord, "tianren");
    LogMessage log;
    log.from = lord;
    log.to = targets;
    log.type = "#UseCard";
    log.card_str = toString();
    room->sendLog(log);

    const Card *slash = nullptr;
    QList<ServerPlayer *> lieges = room->getLieges("zhan", lord);
    foreach (ServerPlayer *target, targets)
        target->setFlags("tianrenTarget");
    foreach (ServerPlayer *liege, lieges) {
        try {
            slash = room->askForCard(liege, "slash", "@tianren-slash:" + lord->objectName(), QVariant(), Card::MethodResponse, lord, false, QString(), true);
        } catch (TriggerEvent triggerEvent) {
            if (triggerEvent == TurnBroken) {
                foreach (ServerPlayer *target, targets)
                    target->setFlags("-tianrenTarget");
            }
            throw triggerEvent;
        }

        if (slash != nullptr) {
            room->setCardFlag(slash, "CardProvider_" + liege->objectName());
            foreach (ServerPlayer *target, targets)
                target->setFlags("-tianrenTarget");

            return slash;
        }
    }
    foreach (ServerPlayer *target, targets)
        target->setFlags("-tianrenTarget");
    room->setPlayerFlag(lord, "Global_tianrenFailed");
    return nullptr;
}

class TianrenVS : public ZeroCardViewAsSkill
{
public:
    TianrenVS()
        : ZeroCardViewAsSkill("tianren$")
    {
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        Slash *card = new Slash(Card::SuitToBeDecided, -1);
        DELETE_OVER_SCOPE(Slash, card)
        return card->isAvailable(player) && hasZhanGenerals(player) && (!player->hasFlag("Global_tianrenFailed"));
    }

    static bool hasZhanGenerals(const Player *player)
    {
        foreach (const Player *p, player->getAliveSiblings()) {
            if (p->getKingdom() == "zhan")
                return true;
        }
        return false;
    }

    bool isEnabledAtResponse(const Player *player, const QString &pattern) const override
    {
        Slash *card = new Slash(Card::SuitToBeDecided, -1);
        DELETE_OVER_SCOPE(Slash, card)
        const CardPattern *cardPattern = Sanguosha->getPattern(pattern);

        return hasZhanGenerals(player) && (cardPattern != nullptr && cardPattern->match(player, card))
            && (Sanguosha->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_RESPONSE_USE) && (!player->hasFlag("Global_tianrenFailed"));
    }

    const Card *viewAs() const override
    {
        return new TianrenCard;
    }
};

class Tianren : public TriggerSkill
{
public:
    Tianren()
        : TriggerSkill("tianren$")
    {
        events << CardAsked;
        view_as_skill = new TianrenVS;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        CardAskedStruct s = data.value<CardAskedStruct>();
        ServerPlayer *player = s.player;
        if (!player->hasLordSkill(objectName()))
            return {};

        const CardPattern *cardPattern = Sanguosha->getPattern(s.pattern);
        if (cardPattern == nullptr)
            return {};

        QString prompt = s.prompt;
        if (prompt.startsWith("@tianren"))
            return {};

        bool isslash = false;
        Slash slash(Card::SuitToBeDecided, -1);
        Jink jink(Card::SuitToBeDecided, -1);
        Card *dummy = nullptr;

        if (cardPattern->match(s.player, &slash)) {
            isslash = true;
            dummy = &slash;
        } else if (cardPattern->match(s.player, &jink)) {
            isslash = false;
            dummy = &jink;
        }

        if (dummy == nullptr)
            return {};

        if (player->isCardLimited(dummy, s.method))
            return {};

        if (!room->getLieges("zhan", player).isEmpty()) {
            SkillInvokeDetail d(this, player, player);
            d.tag["isSlash"] = isslash;
            return QList<SkillInvokeDetail>() << d;
        }
        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        // CardAskedStruct s = data.value<CardAskedStruct>();
        // QString pattern = s.pattern;
        //for ai  to add global flag
        //slashsource or jinksource
        if (invoke->tag.value("isSlash").toBool())
            room->setTag("tianren_slash", true);
        else
            room->setTag("tianren_slash", false);
        return invoke->invoker->askForSkillInvoke(objectName(), data);
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        QString pattern = data.value<CardAskedStruct>().pattern;
        if (invoke->tag.value("isSlash").toBool())
            pattern = "slash";
        else
            pattern = "jink";
        QVariant tohelp = QVariant::fromValue((ServerPlayer *)invoke->invoker);
        foreach (ServerPlayer *liege, room->getLieges("zhan", invoke->invoker)) {
            const Card *resp = room->askForCard(liege, pattern, "@tianren-" + pattern + ":" + invoke->invoker->objectName(), tohelp, Card::MethodResponse, invoke->invoker, false,
                                                QString(), true);
            if (resp != nullptr) {
                room->provide(resp, liege);
                return true;
            }
        }
        return false;
    }
};

class LeiyuVS : public OneCardViewAsSkill
{
public:
    LeiyuVS()
        : OneCardViewAsSkill("leiyu")
    {
        response_or_use = true;
    }

    bool isEnabledAtResponse(const Player *player, const QString &pattern) const override
    {
        ThunderSlash *card = new ThunderSlash(Card::SuitToBeDecided, -1);
        DELETE_OVER_SCOPE(ThunderSlash, card)
        const CardPattern *cardPattern = Sanguosha->getPattern(pattern);

        return cardPattern != nullptr && cardPattern->match(player, card);
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return Slash::IsAvailable(player);
    }

    bool viewFilter(const Card *to_select) const override
    {
        if (to_select->getSuit() == Card::Spade || to_select->getSuit() == Card::Heart) {
            if (Sanguosha->currentRoomState()->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_PLAY) {
                Slash *slash = new Slash(Card::SuitToBeDecided, -1);
                slash->addSubcard(to_select->getEffectiveId());
                slash->deleteLater();
                return slash->isAvailable(Self);
            }
            return true;
        }

        return false;
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        ThunderSlash *slash = new ThunderSlash(originalCard->getSuit(), originalCard->getNumber());
        slash->addSubcard(originalCard);
        slash->setSkillName(objectName());
        return slash;
    }
};

class Leiyu : public TriggerSkill
{
public:
    Leiyu()
        : TriggerSkill("leiyu")
    {
        events << DamageInflicted;
        view_as_skill = new LeiyuVS;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        DamageStruct damage = data.value<DamageStruct>();
        if (damage.nature == DamageStruct::Thunder && damage.to->hasSkill(this))
            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, damage.to, damage.to);
        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        DamageStruct damage = data.value<DamageStruct>();
        room->sendLog("#leiyu", invoke->invoker, objectName(), QList<ServerPlayer *>(), QString::number(damage.damage));
        room->notifySkillInvoked(invoke->invoker, objectName());
        room->drawCards(invoke->invoker, 2, objectName());
        return true;
    }
};

ShizaiCard::ShizaiCard()
{
    target_fixed = true;
}

void ShizaiCard::use(Room *room, const CardUseStruct &card_use) const
{
    ServerPlayer *source = card_use.from;

    JudgeStruct j;
    j.good = false;
    j.pattern = ".";
    j.play_animation = false;
    j.reason = "shizai";
    j.who = source;
    room->judge(j);
}

class ShizaiVS : public ZeroCardViewAsSkill
{
public:
    ShizaiVS()
        : ZeroCardViewAsSkill("shizai")
    {
    }

    const Card *viewAs() const override
    {
        return new ShizaiCard;
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return !player->hasUsed("ShizaiCard");
    }
};

class Shizai : public TriggerSkill
{
public:
    Shizai()
        : TriggerSkill("shizai")
    {
        events << CardUsed << FinishJudge;
        view_as_skill = new ShizaiVS;
    }

    void record(TriggerEvent triggerEvent, Room * /*room*/, QVariant &data) const override
    {
        if (triggerEvent == FinishJudge) {
            JudgeStruct *j = data.value<JudgeStruct *>();
            if (j->reason == objectName()) {
                if (j->card->isRed())
                    j->who->setFlags(objectName() + "Red");
                else if (j->card->isBlack())
                    j->who->setFlags(objectName() + "Black");
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        if (triggerEvent == CardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            bool invoke = false;
            if (use.from != nullptr && use.card != nullptr) {
                if (use.card->isBlack() && use.from->hasFlag(objectName() + "Black"))
                    invoke = true;
                else if (use.card->isRed() && use.from->hasFlag(objectName() + "Red"))
                    invoke = true;
            }

            if (invoke) {
                invoke = false;
                foreach (ServerPlayer *p, room->getAllPlayers()) {
                    if (!p->isChained()) {
                        invoke = true;
                        break;
                    }
                }
            }

            if (invoke)
                return {SkillInvokeDetail(this, use.from, use.from, nullptr, true, nullptr, false)};
        }

        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        QList<ServerPlayer *> ts;

        foreach (ServerPlayer *p, room->getAllPlayers()) {
            if (!p->isChained())
                ts << p;
        }

        if (ts.isEmpty())
            return false;

        invoke->targets << room->askForPlayerChosen(invoke->invoker, ts, objectName(), "@@shizai-chain", false, true);
        return true;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        room->setPlayerProperty(invoke->targets.first(), "chained", !invoke->targets.first()->isChained());
        return false;
    }
};

KuaizhaoCard::KuaizhaoCard()
{
    will_throw = true;
}

bool KuaizhaoCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    return targets.isEmpty() && to_select != Self && Self->inMyAttackRange(to_select);
}

void KuaizhaoCard::onEffect(const CardEffectStruct &effect) const
{
    Room *room = effect.to->getRoom();
    room->showAllCards(effect.to);

    int basicNum = 0;
    QList<int> blackBasicNdtrick;
    QList<const Card *> hcs = effect.to->getHandcards();
    foreach (const Card *c, hcs) {
        if (c->getTypeId() == Card::TypeBasic)
            ++basicNum;
        if ((c->isNDTrick() || c->getTypeId() == Card::TypeBasic) && c->isBlack())
            blackBasicNdtrick << c->getEffectiveId();
    }

    if (basicNum == 0)
        return;

    basicNum = qMin(basicNum, 2);

    int blackBasicNdtrickUsedCount = 0;
    if (!blackBasicNdtrick.isEmpty()) {
        QString prop = IntList2StringList(blackBasicNdtrick).join("+");
        room->setPlayerProperty(effect.from, "kuaizhao_black", prop);
        room->setPlayerProperty(effect.from, "kuaizhao_used", QString());

        for (; blackBasicNdtrickUsedCount < basicNum; ++blackBasicNdtrickUsedCount) {
            QStringList usedList = effect.from->property("kuaizhao_used").toString().split("+");
            bool allUsed = true;
            foreach (int id, blackBasicNdtrick) {
                const Card *c = Sanguosha->getCard(id);
                bool thisUsed = false;
                foreach (const QString &used, usedList) {
                    if (c->isKindOf(used.toUtf8().constData())) {
                        thisUsed = true;
                        break;
                    }
                }
                if (!thisUsed) {
                    allUsed = false;
                    break;
                }
            }

            if (allUsed)
                break;

            int prompt = 2;
            if (blackBasicNdtrickUsedCount != 0)
                prompt = 3;
            if (room->askForUseCard(effect.from, "@@kuaizhao-card2",
                                    "@kuaizhao-card" + QString::number(prompt) + ":::" + QString::number(basicNum - blackBasicNdtrickUsedCount) + ":" + QString::number(basicNum),
                                    prompt, Card::MethodUse, false)
                == nullptr)
                break;
        }
    }

    room->setPlayerProperty(effect.from, "kuaizhao_black", QString());

    if (blackBasicNdtrickUsedCount == 0)
        effect.from->drawCards(basicNum, "kuaizhao");
}

class KuaizhaoVS : public OneCardViewAsSkill
{
public:
    KuaizhaoVS()
        : OneCardViewAsSkill("kuaizhao")
    {
    }

    bool isEnabledAtPlay(const Player * /*player*/) const override
    {
        return false;
    }

    bool isEnabledAtResponse(const Player * /*player*/, const QString &pattern) const override
    {
        return pattern.startsWith("@@kuaizhao-card");
    }

    QString getExpandPile() const override
    {
        QList<int> blackList = StringList2IntList(Self->property("kuaizhao_black").toString().split("+"));
        if (!blackList.isEmpty())
            return "*kuaizhao_black";

        return {};
    }

    bool viewFilter(const Card *to_select) const override
    {
        if (Sanguosha->getCurrentCardUsePattern() == "@@kuaizhao-card1")
            return !Self->isJilei(to_select);

        QList<int> blackList = StringList2IntList(Self->property("kuaizhao_black").toString().split("+"));
        QStringList usedList = Self->property("kuaizhao_used").toString().split("+");

        if (blackList.contains(to_select->getEffectiveId())) {
            Card *c = Sanguosha->cloneCard(to_select->getClassName());
            DELETE_OVER_SCOPE(Card, c)
            c->setSkillName("_" + objectName());
            c->setCanRecast(false);
            if (c->isAvailable(Self)) {
                bool used = false;
                foreach (const QString &s, usedList) {
                    if (to_select->isKindOf(s.toUtf8().constData())) {
                        used = true;
                        break;
                    }
                }

                return !used;
            }
        }

        return false;
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        if (Sanguosha->getCurrentCardUsePattern() == "@@kuaizhao-card1") {
            KuaizhaoCard *c = new KuaizhaoCard;
            c->addSubcard(originalCard);
            return c;
        }

        Card *c = Sanguosha->cloneCard(originalCard->getClassName());
        c->setSkillName("_" + objectName());
        c->setCanRecast(false);
        return c;
    }
};

class Kuaizhao : public TriggerSkill
{
public:
    Kuaizhao()
        : TriggerSkill("kuaizhao")
    {
        events = {EventPhaseEnd, PreCardUsed};
        view_as_skill = new KuaizhaoVS;
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == PreCardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card->getSkillName() == objectName() && use.card->isVirtualCard() && use.card->subcardsLength() == 0 && use.from != nullptr) {
                if (use.m_addHistory) {
                    room->addPlayerHistory(use.from, use.card->getClassName(), -1);
                    use.m_addHistory = false;
                    data = QVariant::fromValue(use);
                }

                QString type = use.card->getClassName();
                if (use.card->isKindOf("Slash"))
                    type = "Slash";
                else if (use.card->isKindOf("Analeptic"))
                    type = "Analeptic";
                else if (use.card->isKindOf("Peach"))
                    type = "Peach";

                QStringList usedProp = use.from->property("kuaizhao_used").toString().split("+");
                usedProp << type;
                room->setPlayerProperty(use.from, "kuaizhao_used", usedProp.join("+"));
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent e, const Room * /*room*/, const QVariant &data) const override
    {
        if (e == EventPhaseEnd) {
            ServerPlayer *p = data.value<ServerPlayer *>();
            if (p->getPhase() == Player::Draw && p->isAlive() && p->hasSkill(this))
                return {SkillInvokeDetail(this, p, p)};
        }
        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        return room->askForUseCard(invoke->invoker, "@@kuaizhao-card1", "@kuaizhao-card1", 1, Card::MethodDiscard, true, objectName()) != nullptr;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> /*invoke*/, QVariant & /*data*/) const override
    {
        return false;
    }
};

class Duanjiao : public AttackRangeSkill
{
public:
    Duanjiao()
        : AttackRangeSkill("duanjiao")
    {
    }

    int getFixed(const Player *target, bool /*include_weapon*/) const override
    {
        if (isHegemonyGameMode(ServerInfo.GameMode)) {
            if (target->hasSkill("duanjiao") && target->hasShownSkill("duanjiao"))
                return 3;
        } else if (target->hasSkill("duanjiao"))
            return 3;

        return -1;
    }
};

class Nengwu : public TriggerSkill
{
public:
    Nengwu()
        : TriggerSkill("nengwu")
    {
        events << HpRecover << CardsMoveOneTime;
    }

    static QList<ServerPlayer *> nengwuTargets(ServerPlayer *player, bool draw, TriggerEvent e)
    {
        QList<ServerPlayer *> targets;
        foreach (ServerPlayer *p, player->getRoom()->getOtherPlayers(player)) {
            if (e == CardsMoveOneTime && draw && player->getHandcardNum() > p->getHandcardNum())
                targets << p;
            else if (e == HpRecover && draw && player->getHp() > p->getHp())
                targets << p;
            else if (e == CardsMoveOneTime && !draw && player->getHandcardNum() < p->getHandcardNum() && player->canDiscard(p, "hs"))
                targets << p;
            else if (e == Damaged && !draw && player->getHp() < p->getHp() && player->canDiscard(p, "hs"))
                targets << p;
        }
        return targets;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;
        if (triggerEvent == HpRecover) {
            RecoverStruct r = data.value<RecoverStruct>();
            if (r.to->hasSkill(this) && !r.to->isCurrent() && !nengwuTargets(r.to, true, triggerEvent).isEmpty())
                d << SkillInvokeDetail(this, r.to, r.to);
        } else if (triggerEvent == CardsMoveOneTime) {
            if (room->getTag("FirstRound").toBool())
                return {};
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            ServerPlayer *playerTo = qobject_cast<ServerPlayer *>(move.to);
            if (playerTo != nullptr && playerTo->isAlive() && playerTo->hasSkill(this) && move.to_place == Player::PlaceHand && !playerTo->isCurrent()
                && !nengwuTargets(playerTo, true, triggerEvent).isEmpty()) {
                d << SkillInvokeDetail(this, playerTo, playerTo);
            }
        }
        return d;
    }

    bool cost(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        QList<ServerPlayer *> targets = nengwuTargets(invoke->invoker, true, triggerEvent);

        ServerPlayer *target = room->askForPlayerChosen(invoke->invoker, targets, "nengwudraw", "@nengwu-draw", true, true);
        if (target != nullptr) {
            room->notifySkillInvoked(invoke->invoker, objectName());
            invoke->targets << target;
            return true;
        }
        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        invoke->targets.first()->drawCards(1);
        return false;
    }
};

class Nengwu2 : public TriggerSkill
{
public:
    Nengwu2()
        : TriggerSkill("#nengwu2")
    {
        events << CardsMoveOneTime << Damaged;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;
        if (triggerEvent == Damaged) {
            ServerPlayer *player = data.value<DamageStruct>().to;
            if (player->hasSkill("nengwu") && player->isAlive() && !player->isCurrent() && !Nengwu::nengwuTargets(player, false, triggerEvent).isEmpty())
                d << SkillInvokeDetail(this, player, player);
        } else if (triggerEvent == CardsMoveOneTime) {
            if (room->getTag("FirstRound").toBool())
                return {};
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            ServerPlayer *playerFrom = qobject_cast<ServerPlayer *>(move.from);
            if (playerFrom != nullptr && playerFrom->isAlive() && playerFrom->hasSkill("nengwu") && move.from_places.contains(Player::PlaceHand) && !playerFrom->isCurrent()
                && !Nengwu::nengwuTargets(playerFrom, false, triggerEvent).isEmpty()) {
                d << SkillInvokeDetail(this, playerFrom, playerFrom);
            }
        }
        return d;
    }

    bool cost(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        QList<ServerPlayer *> targets = Nengwu::nengwuTargets(invoke->invoker, false, triggerEvent);

        ServerPlayer *target = room->askForPlayerChosen(invoke->invoker, targets, "nengwudiscard", "@nengwu-discard", true, true);
        if (target != nullptr) {
            room->notifySkillInvoked(invoke->invoker, "nengwu");
            invoke->targets << target;
            return true;
        }
        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        room->throwCard(room->askForCardChosen(invoke->invoker, invoke->targets.first(), "hs", objectName(), false, Card::MethodDiscard), invoke->targets.first(), invoke->invoker);
        return false;
    }
};

class Xiwang : public TriggerSkill
{
public:
    Xiwang()
        : TriggerSkill("xiwang$")
    {
        events << CardUsed << CardResponded;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        ServerPlayer *current = room->getCurrent();
        if ((current == nullptr) || current->getKingdom() != "zhan" || current->isDead())
            return {};
        if (current->isKongcheng())
            return {};

        ServerPlayer *player = nullptr;
        if (triggerEvent == CardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card->getSuit() == Card::Heart)
                player = use.from;
        } else if (triggerEvent == CardResponded) {
            CardResponseStruct s = data.value<CardResponseStruct>();
            if (s.m_card->getSuit() == Card::Heart)
                player = s.m_from;
        }

        if (player == nullptr || player == current)
            return {};

        QList<SkillInvokeDetail> d;
        foreach (ServerPlayer *p, room->getOtherPlayers(current)) {
            if (p->hasLordSkill(objectName()))
                d << SkillInvokeDetail(this, p, current);
        }
        return d;
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        ServerPlayer *current = invoke->invoker;
        if (current->isKongcheng())
            return false;
        ServerPlayer *lord = invoke->owner;
        current->tag["xiwang_target"] = QVariant::fromValue(lord); // for ai
        const Card *card = room->askForCard(current, ".|.|.|hand", "@xiwang:" + lord->objectName(), data, Card::MethodNone);
        if (card != nullptr) {
            room->notifySkillInvoked(lord, objectName());
            QList<ServerPlayer *> logto;
            logto << lord;
            room->sendLog("#InvokeOthersSkill", current, objectName(), logto);

            current->tag["xiwang_id"] = QVariant::fromValue(card->getEffectiveId());
            return true;
        }
        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        ServerPlayer *lord = invoke->owner;
        int card_id = invoke->invoker->tag["xiwang_id"].toInt();
        invoke->invoker->tag.remove("xiwang_id");
        room->obtainCard(lord, card_id, false);
        return false;
    }
};

NianliDialog *NianliDialog::getInstance(const QString &object)
{
    static QPointer<NianliDialog> instance;

    if (!instance.isNull() && instance->objectName() != object)
        delete instance;

    if (instance.isNull()) {
        instance = new NianliDialog(object);
        connect(qApp, &QCoreApplication::aboutToQuit, instance.data(), &NianliDialog::deleteLater);
    }

    return instance;
}

NianliDialog::NianliDialog(const QString &object)
    : object_name(object)
{
    setObjectName(object);
    setWindowTitle(Sanguosha->translate(object));
    group = new QButtonGroup(this);

    layout = new QVBoxLayout;
    setLayout(layout);

    connect(group, SIGNAL(buttonClicked(QAbstractButton *)), this, SLOT(selectCard(QAbstractButton *)));
}

void NianliDialog::popup()
{
    Self->tag.remove(object_name);

    if (Sanguosha->currentRoomState()->getCurrentCardUseReason() != CardUseStruct::CARD_USE_REASON_PLAY) {
        emit onButtonClick();
        return;
    }

    foreach (QAbstractButton *button, group->buttons()) {
        layout->removeWidget(button);
        group->removeButton(button);
        delete button;
    }

    static const QStringList cardNamesInitial = {"slash", "snatch"};
    QStringList card_names;
    foreach (const QString &card_name, cardNamesInitial) {
        if (!Self->hasUsed("nianli" + card_name))
            card_names << card_name;
    }

    if (card_names.isEmpty()) {
        emit onButtonClick();
        return;
    }

    foreach (const QString &card_name, card_names) {
        QCommandLinkButton *button = new QCommandLinkButton;
        button->setText(Sanguosha->translate(card_name));
        button->setObjectName(card_name);
        group->addButton(button);

        bool can = true;
        Card *c = Sanguosha->cloneCard(card_name);
        c->setSkillName("nianli");
        if (Self->isCardLimited(c, Card::MethodUse) || !c->isAvailable(Self))
            can = false;

        button->setEnabled(can);
        button->setToolTip(c->getDescription());
        layout->addWidget(button);
        delete c;
    }

    if (group->buttons().length() == 1) {
        Self->tag[object_name] = QVariant::fromValue(group->buttons().constFirst()->objectName());
        emit onButtonClick();
        return;
    }

    exec();
}

void NianliDialog::selectCard(QAbstractButton *button)
{
    Self->tag[object_name] = QVariant::fromValue(button->objectName());
    emit onButtonClick();
    accept();
}

NianliCard::NianliCard()
{
    will_throw = false;
    handling_method = Card::MethodNone;
}

bool NianliCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    Card *new_card = Sanguosha->cloneCard(user_string, Card::SuitToBeDecided, 0);
    DELETE_OVER_SCOPE(Card, new_card)
    new_card->setSkillName("nianli");
    if (new_card->targetFixed(Self))
        return false;
    return (new_card != nullptr) && new_card->targetFilter(targets, to_select, Self) && !Self->isProhibited(to_select, new_card, targets);
}

bool NianliCard::targetFixed(const Player *Self) const
{
    Card *new_card = Sanguosha->cloneCard(user_string, Card::SuitToBeDecided, 0);
    DELETE_OVER_SCOPE(Card, new_card)
    new_card->setSkillName("nianli");
    return (new_card != nullptr) && new_card->targetFixed(Self);
}

bool NianliCard::targetsFeasible(const QList<const Player *> &targets, const Player *Self) const
{
    Card *new_card = Sanguosha->cloneCard(user_string, Card::SuitToBeDecided, 0);
    DELETE_OVER_SCOPE(Card, new_card)
    new_card->setSkillName("nianli");
    return (new_card != nullptr) && new_card->targetsFeasible(targets, Self);
}

const Card *NianliCard::validate(CardUseStruct &card_use) const
{
    QString to_use = user_string;
    QList<int> ids = card_use.from->getRoom()->getNCards(2);

    Card *use_card = Sanguosha->cloneCard(to_use, Card::SuitToBeDecided, 0);
    use_card->setSkillName("nianli");
    use_card->addSubcards(ids);
    use_card->deleteLater();
    return use_card;
}

class NianliVS : public ZeroCardViewAsSkill
{
public:
    NianliVS()
        : ZeroCardViewAsSkill("nianli")
    {
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        // I decided to not use NianliCard for history since it is not AI friendly
        // We can record history in Nianli::record
        // return !player->hasUsed("NianliCard");

        bool nianlislash = player->hasUsed("nianlislash");
        bool nianlisnatch = player->hasUsed("nianlisnatch");
        bool nianlicard = player->hasUsed("NianliCard");

        return (!nianlislash || !nianlisnatch) && !nianlicard;
    }

    const Card *viewAs() const override
    {
        QString name = Self->tag.value("nianli", QString()).toString();
        if (!name.isEmpty()) {
            NianliCard *card = new NianliCard;
            card->setUserString(name);
            return card;
        }

        return nullptr;
    }
};

class Nianli : public TriggerSkill
{
public:
    Nianli()
        : TriggerSkill("nianli")
    {
        events = {TargetSpecified, PreCardUsed};
        view_as_skill = new NianliVS;
    }

    QDialog *getDialog() const override
    {
        return NianliDialog::getInstance("nianli");
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == PreCardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card->getSkillName() == objectName()) {
                if (use.card->isKindOf("Slash"))
                    room->addPlayerHistory(use.from, "nianlislash");
                else
                    room->addPlayerHistory(use.from, "nianlisnatch");

                if (!use.from->hasUsed("NianliCard"))
                    room->addPlayerHistory(use.from, "NianliCard");
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        if (triggerEvent == TargetSpecified) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card->getSkillName() == objectName() && use.from != nullptr && use.from->isAlive() && !use.card->isBlack() && !use.card->isRed())
                return {SkillInvokeDetail(this, use.from, use.from)};
        }
        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        QStringList prompt = {QString(), QString(), QString(), QString(), QString()};
        if (use.card->isKindOf("Slash")) {
            prompt[3] = "slash";
            prompt[4] = "snatch";
        } else {
            prompt[3] = "snatch";
            prompt[4] = "slash";
        }
        prompt[0] = "losehp";

        if (room->askForSkillInvoke(invoke->invoker, this, data, prompt.join(":"))) {
            room->loseHp(invoke->invoker, 1);
            LogMessage l;
            l.type = "#nianliextra";
            l.arg = objectName();
            l.arg2 = prompt[4];
            l.from = invoke->invoker;
            room->sendLog(l);
            return true;
        }

        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        room->addPlayerHistory(invoke->invoker, "NianliCard", -invoke->invoker->usedTimes("NianliCard"));

        CardUseStruct use = data.value<CardUseStruct>();

        if (use.card->isKindOf("Slash")) {
            if (invoke->invoker->hasUsed("nianlisnatch"))
                room->addPlayerHistory(invoke->invoker, "nianlisnatch", -invoke->invoker->usedTimes("nianlisnatch"));
        } else {
            if (invoke->invoker->hasUsed("nianlislash"))
                room->addPlayerHistory(invoke->invoker, "nianlislash", -invoke->invoker->usedTimes("nianlislash"));
        }

        if (invoke->invoker->isAlive() && !invoke->invoker->isNude()) {
            CardUseStruct use = data.value<CardUseStruct>();

            QStringList prompt = {QString(), QString(), QString(), QString(), QString()};
            if (use.card->isKindOf("Slash")) {
                prompt[3] = "slash";
                prompt[4] = "snatch";
            } else {
                prompt[3] = "snatch";
                prompt[4] = "slash";
            }

            prompt[0] = "@nianli-discard";
            const Card *c = room->askForCard(invoke->invoker, ".", prompt.join(":"), data, Card::MethodNone);
            if (c != nullptr) {
                CardsMoveStruct move;
                move.card_ids = {c->getEffectiveId()};
                move.from = invoke->invoker;
                move.to_place = Player::DrawPile;
                room->moveCardsAtomic(move, true);
            }
        }

        return false;
    }
};

class Shenmi : public TriggerSkill
{
public:
    Shenmi()
        : TriggerSkill("shenmi")
    {
        setFrequent();
        events << AfterDrawNCards;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        DrawNCardsStruct dc = data.value<DrawNCardsStruct>();
        if (dc.player->hasSkill(this))
            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, dc.player, dc.player);
        return {};
    }

    //default cost

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        room->askForGuanxing(invoke->invoker, room->getNCards(3), Room::GuanxingUpOnly, objectName());
        return false;
    }
};

class Chongshen : public TriggerSkill
{
public:
    Chongshen()
        : TriggerSkill("chongshen$")
    {
        setCompulsory();
        events = {NumOfEvents};
        show_type = "static";
    }

    void record(TriggerEvent /*triggerEvent*/, Room *room, QVariant & /*data*/) const override
    {
        foreach (ServerPlayer *sumireko, room->getAllPlayers()) {
            QSet<QString> distance1;
            if (sumireko->isCurrent() && sumireko->hasLordSkill(this) && sumireko->isAlive()) {
                foreach (ServerPlayer *others, room->getOtherPlayers(sumireko)) {
                    foreach (ServerPlayer *others2, room->getLieges("zhan", sumireko)) {
                        if (others2->inMyAttackRange(others)) {
                            distance1 << others->objectName();
                            break;
                        }
                    }
                }
            }

            QSet<QString> previousDistance1 = sumireko->tag["Chongshen_distance1"].toStringList().toSet();
            QSet<QString> added = distance1 - previousDistance1;
            QSet<QString> removed = previousDistance1 - distance1;

            if (!(added.isEmpty() && removed.isEmpty()))
                room->notifySkillInvoked(sumireko, objectName());

            foreach (const QString &remove, removed) {
                ServerPlayer *p = room->findPlayerByObjectName(remove, true);
                room->setFixedDistance(sumireko, p, -1);
            }
            foreach (const QString &add, added) {
                ServerPlayer *p = room->findPlayerByObjectName(add, true);
                room->setFixedDistance(sumireko, p, 1);
            }

            QStringList distance1List = distance1.toList();
            sumireko->tag["Chongshen_distance1"] = distance1List;
        }
    }
};

class Jianshe : public TriggerSkill
{
public:
    Jianshe()
        : TriggerSkill("jianshe")
    {
        events << EventPhaseStart;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        ServerPlayer *player = data.value<ServerPlayer *>();
        if (player == nullptr || !player->isAlive() || player->getPhase() != Player::Finish)
            return {};

        QList<SkillInvokeDetail> d;
        foreach (ServerPlayer *skiller, room->findPlayersBySkillName(objectName())) {
            if (skiller != player && skiller->canDiscard(skiller, "hes"))
                d << SkillInvokeDetail(this, skiller, skiller);
        }
        return d;
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        ServerPlayer *current = data.value<ServerPlayer *>();
        bool r = false;
        r = (room->askForCard(invoke->invoker, ".|.|.|hand,equipped", "@jianshe-discard:" + current->objectName(), QVariant::fromValue(current), Card::MethodDiscard, nullptr,
                              false, objectName())
             != nullptr);
        if (r) {
            room->doAnimate(QSanProtocol::S_ANIMATE_INDICATE, invoke->invoker->objectName(), current->objectName());
            invoke->targets << current;
        }
        return r;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        ServerPlayer *target = invoke->targets.first();
        const Card *giveCard = nullptr;

        if (!target->isNude())
            //giveCard = room->askForCard(target, "@@jianshe", "@jianshe-hint:" + invoke->invoker->objectName(),data, Card::MethodNone);
            giveCard = room->askForExchange(target, "jianshe", 1, 1, true, "@jianshe-hint:" + invoke->invoker->objectName(), true);

        if (giveCard != nullptr)
            invoke->invoker->obtainCard(giveCard, false);
        else {
            room->drawCards(target, 1, objectName());
            room->loseHp(target);
        }
        return false;
    }
};

YsJieCard::YsJieCard() = default;

bool YsJieCard::targetFilter(const QList<const Player *> & /*targets*/, const Player *to_select, const Player * /*Self*/) const
{
    return to_select->getHandcardNum() < to_select->getLostHp();
}

void YsJieCard::use(Room *room, const CardUseStruct &card_use) const
{
    //sortByActionOrder
    foreach (ServerPlayer *p, card_use.to)
        room->loseHp(p, 1);
}

class YsJie : public ZeroCardViewAsSkill
{
public:
    YsJie()
        : ZeroCardViewAsSkill("ysjie")
    {
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return !player->hasUsed("YsJieCard");
    }

    const Card *viewAs() const override
    {
        return new YsJieCard;
    }
};

class Yishen : public TriggerSkill
{
public:
    Yishen()
        : TriggerSkill("yishen$")
    {
        setCompulsory();
        events << TargetConfirmed;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;
        CardUseStruct use = data.value<CardUseStruct>();
        if (use.card->isKindOf("Slash") && use.from != nullptr && use.from->isAlive()) {
            foreach (ServerPlayer *p, use.to) {
                if (use.from != p && p->hasLordSkill(this)) {
                    foreach (ServerPlayer *t, room->getOtherPlayers(p)) {
                        if (t->getKingdom() == "zhan" && use.from != t && use.from->inMyAttackRange(t))
                            d << SkillInvokeDetail(this, p, p, nullptr, true, use.from);
                    }
                }
            }
        }
        return d;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        ServerPlayer *player = invoke->invoker;
        CardUseStruct use = data.value<CardUseStruct>();
        use.from->tag["yishen_target"] = QVariant::fromValue(player);
        QString prompt = "@yishen-discard:" + player->objectName() + ":" + use.card->objectName();
        const Card *card = room->askForCard(use.from, ".|.|.|hand,equipped", prompt, data);
        if (card == nullptr) {
            use.nullified_list << player->objectName();
            data = QVariant::fromValue(use);
        }
        return false;
    }
};

MengxiangTargetCard::MengxiangTargetCard()
{
    m_skillName = "mengxiang";
}

bool MengxiangTargetCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    return targets.length() < Self->getMark("mengxiang") && !to_select->isKongcheng();
}

void MengxiangTargetCard::use(Room *room, const CardUseStruct &card_use) const
{
    const QList<ServerPlayer *> &targets = card_use.to;
    foreach (ServerPlayer *p, targets)
        room->setPlayerMark(p, "mengxiangtarget", 1);
}

MengxiangCard::MengxiangCard()
{
    will_throw = false;
}

bool MengxiangCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    const Card *oc = Sanguosha->getCard(subcards.first());
    return oc->targetFilter(targets, to_select, Self) && !Self->isProhibited(to_select, oc, targets);
}

bool MengxiangCard::targetFixed(const Player *Self) const
{
    const Card *oc = Sanguosha->getCard(subcards.first());
    return oc->targetFixed(Self);
}

bool MengxiangCard::targetsFeasible(const QList<const Player *> &targets, const Player *Self) const
{
    const Card *oc = Sanguosha->getCard(subcards.first());
    if (oc->canRecast() && targets.length() == 0)
        return false;
    return oc->targetsFeasible(targets, Self);
}

const Card *MengxiangCard::validate(CardUseStruct &use) const
{
    Room *room = use.from->getRoom();
    const Card *card = Sanguosha->getCard(subcards.first());

    LogMessage mes;
    mes.type = "$mengxiang";
    mes.from = use.from;
    mes.to << room->getCardOwner(subcards.first());
    mes.arg = "mengxiang";
    mes.card_str = card->toString();
    room->sendLog(mes);

    return card;
}

class MengxiangVS : public ViewAsSkill
{
public:
    MengxiangVS()
        : ViewAsSkill("mengxiang")
    {
        expand_pile = "*mengxiang_temp";
    }

    bool viewFilter(const QList<const Card *> &selected, const Card *to_select) const override
    {
        if (Sanguosha->getCurrentCardUsePattern() == "@@mengxiang-card2") {
            if ((to_select->isKindOf("Jink") || to_select->isKindOf("Nullification")))
                return false;
            if (to_select->isKindOf("Peach") && !to_select->isAvailable(Self))
                return false;
            return selected.isEmpty() && StringList2IntList(Self->property("mengxiang_temp").toString().split("+")).contains(to_select->getId());
        }
        return false;
    }

    bool isEnabledAtPlay(const Player * /*player*/) const override
    {
        return false;
    }

    bool isEnabledAtResponse(const Player * /*player*/, const QString &pattern) const override
    {
        return pattern.startsWith("@@mengxiang");
    }

    const Card *viewAs(const QList<const Card *> &cards) const override
    {
        if (Sanguosha->getCurrentCardUsePattern() == "@@mengxiang-card2") {
            if (cards.length() == 1) {
                MengxiangCard *card = new MengxiangCard;
                card->addSubcards(cards);
                return card;
            }
        } else {
            if (cards.length() == 0)
                return new MengxiangTargetCard;
        }

        return nullptr;
    }
};

class Mengxiang : public TriggerSkill
{
public:
    Mengxiang()
        : TriggerSkill("mengxiang")
    {
        events << EventPhaseChanging << EventPhaseEnd << CardsMoveOneTime << CardUsed;
        view_as_skill = new MengxiangVS;
    }

    bool canPreshow() const override
    {
        return true;
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == CardsMoveOneTime) {
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            ServerPlayer *player = qobject_cast<ServerPlayer *>(move.from);
            if (player != nullptr && player->getPhase() == Player::Discard && ((move.reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_DISCARD)
                && move.to_place == Player::DiscardPile) {
                room->setPlayerMark(player, objectName(), player->getMark(objectName()) + move.card_ids.length());
            }
        }
        if (triggerEvent == EventPhaseChanging) {
            PhaseChangeStruct phase_change = data.value<PhaseChangeStruct>();
            if (phase_change.from == Player::NotActive) {
                foreach (ServerPlayer *p, room->getAllPlayers()) {
                    room->setPlayerMark(p, objectName(), 0);
                }
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        if (triggerEvent == EventPhaseChanging) {
            PhaseChangeStruct change = data.value<PhaseChangeStruct>();
            if (change.player->hasSkill(this) && change.to == Player::Play && !change.player->isSkipped(change.to)) {
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, change.player, change.player);
            }
        } else if (triggerEvent == EventPhaseEnd) {
            ServerPlayer *player = data.value<ServerPlayer *>();
            if (player->isAlive() && player->hasFlag(objectName()) && player->getMark(objectName()) > 0 && player->getPhase() == Player::Discard) {
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
            }
        }
        return {};
    }

    bool cost(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (triggerEvent == EventPhaseChanging) {
            return invoke->invoker->askForSkillInvoke(this);
        } else if (triggerEvent == EventPhaseEnd) {
            room->askForUseCard(invoke->invoker, "@@mengxiang-card1", "@mengxiang");

            foreach (ServerPlayer *player, room->getAllPlayers()) {
                if (player->getMark("mengxiangtarget") == 1) {
                    invoke->targets << player;
                    player->removeMark("mengxiangtarget");
                }
            }
            return !invoke->targets.isEmpty();
        }
        return false;
    }

    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (triggerEvent == EventPhaseChanging) {
            invoke->invoker->skip(Player::Play);
            invoke->invoker->setFlags(objectName());
        } else if (triggerEvent == EventPhaseEnd) {
            foreach (ServerPlayer *p, invoke->targets) {
                if (p->isDead())
                    continue;
                QList<int> ids;
                foreach (const Card *c, p->getHandcards())
                    ids << c->getEffectiveId();

                if (!ids.isEmpty()) {
                    // Flag mengxiangtarget is only for DashBoard UI
                    foreach (ServerPlayer *t, room->getAllPlayers()) {
                        if (t == p)
                            room->setPlayerFlag(t, "mengxiangtarget");
                        else
                            room->setPlayerFlag(t, "-mengxiangtarget");
                    }

                    room->setPlayerProperty(invoke->invoker, "mengxiang_temp", IntList2StringList(ids).join("+"));
                    const Card *c = room->askForUseCard(invoke->invoker, "@@mengxiang-card2", "@mengxiang_use:" + p->objectName());
                    room->setPlayerProperty(invoke->invoker, "mengxiang_temp", QString());

                    if (c != nullptr && p->isAlive()) {
                        const Card *originalCard = Sanguosha->getCard(c->getEffectiveId());
                        if (originalCard->getTypeId() != Card::TypeBasic)
                            p->drawCards(1, objectName());
                    }
                }
            }
        }
        return false;
    }
};

JishiCard::JishiCard()
{
    target_fixed = true;
    will_throw = false;
}

void JishiCard::use(Room *room, const CardUseStruct &card_use) const
{
    ServerPlayer *source = card_use.from;

    int x = subcards.length();
    CardsMoveStruct move;
    move.card_ids = subcards;
    move.to_place = Player::DrawPile;
    room->moveCardsAtomic(move, false);
    if (x > 1)
        room->askForGuanxing(source, room->getNCards(x), Room::GuanxingUpOnly, "jishi");
}

class JishiVS : public ViewAsSkill
{
public:
    JishiVS()
        : ViewAsSkill("jishi")
    {
        response_pattern = "@@jishi";
        expand_pile = "*jishi_temp";
    }

    bool viewFilter(const QList<const Card *> & /*selected*/, const Card *to_select) const override
    {
        return StringList2IntList(Self->property("jishi_temp").toString().split("+")).contains(to_select->getId());
    }

    const Card *viewAs(const QList<const Card *> &cards) const override //
    {
        if (cards.isEmpty())
            return nullptr;

        JishiCard *card = new JishiCard;
        card->addSubcards(cards);
        return card;
    }
};

class Jishi : public TriggerSkill
{
public:
    Jishi()
        : TriggerSkill("jishi")
    {
        events << CardsMoveOneTime;
        view_as_skill = new JishiVS;
    }

    bool canPreshow() const override
    {
        return true;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        if (triggerEvent == CardsMoveOneTime) {
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            if ((move.reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_DISCARD && move.to_place == Player::DiscardPile) {
                foreach (int id, move.card_ids) {
                    if (room->getCardPlace(move.card_ids.first()) != Player::DiscardPile)
                        continue;

                    if (move.from_places.at(move.card_ids.indexOf(id)) == Player::PlaceHand) {
                        ServerPlayer *player = qobject_cast<ServerPlayer *>(move.from);
                        if (player != nullptr && player->isAlive() && player->hasSkill(this))
                            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
                    } else if (move.origin_from_places.at(move.card_ids.indexOf(id)) == Player::PlaceHand) {
                        ServerPlayer *player = qobject_cast<ServerPlayer *>(move.origin_from);
                        if (player != nullptr && player->isAlive() && player->hasSkill(this))
                            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
                    }
                }
            }
        }
        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
        QList<int> ids;
        foreach (int id, move.card_ids) {
            if (room->getCardPlace(move.card_ids.first()) != Player::DiscardPile)
                continue;

            if (move.from_places.at(move.card_ids.indexOf(id)) == Player::PlaceHand)
                ids << id;
            else if (move.origin_from_places.at(move.card_ids.indexOf(id)) == Player::PlaceHand)
                ids << id;
        }
        if (ids.isEmpty())
            return false;

        invoke->invoker->tag["jishi_tempcards"] = IntList2VariantList(ids);
        room->setPlayerProperty(invoke->invoker, "jishi_temp", IntList2StringList(ids).join("+"));
        room->askForUseCard(invoke->invoker, "@@jishi", "@jishi");
        room->setPlayerProperty(invoke->invoker, "jishi_temp", QString());

        return false;
    }
};

MianLingCard::MianLingCard()
{
    will_throw = false;
}

bool MianLingCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    const Card *oc = Sanguosha->getCard(subcards.first());
    return oc->targetFilter(targets, to_select, Self) && !Self->isProhibited(to_select, oc, targets);
}

bool MianLingCard::targetFixed(const Player *Self) const
{
    const Card *oc = Sanguosha->getCard(subcards.first());
    return oc->targetFixed(Self);
}

bool MianLingCard::targetsFeasible(const QList<const Player *> &targets, const Player *Self) const
{
    const Card *oc = Sanguosha->getCard(subcards.first());
    if (oc->canRecast() && targets.length() == 0)
        return false;
    return oc->targetsFeasible(targets, Self);
}

const Card *MianLingCard::validate(CardUseStruct & /*cardUse*/) const
{
    const Card *c = Sanguosha->getCard(subcards.first());
    c->setFlags("mianling");
    return c;
}

const Card *MianLingCard::validateInResponse(ServerPlayer * /*user*/) const
{
    const Card *c = Sanguosha->getCard(subcards.first());
    c->setFlags("mianling");
    return c;
}

class MianlingVS : public ViewAsSkill
{
public:
    MianlingVS()
        : ViewAsSkill("mianling")
    {
        expand_pile = "qsmian";
        // response_or_use = true;
    }

    bool viewFilter(const QList<const Card *> &selected, const Card *to_select) const override
    {
        if (!Self->getPile("qsmian").contains(to_select->getId()))
            return false;

        if (Sanguosha->getCurrentCardUsePattern() == "@@mianling!")
            return Self->getPile("qsmian").length() - selected.length() > 1 + Self->getAliveSiblings().length();
        else {
            if (selected.length() != 0)
                return false;
            if (Sanguosha->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_PLAY)
                return to_select->isAvailable(Self);

            Card *c = Sanguosha->cloneCard(to_select->objectName());
            DELETE_OVER_SCOPE(Card, c)
            const CardPattern *cardPattern = Sanguosha->getPattern(Sanguosha->getCurrentCardUsePattern());
            return cardPattern != nullptr && cardPattern->match(Self, c);
        }
    }

    const Card *viewAs(const QList<const Card *> &cards) const override
    {
        if (Sanguosha->getCurrentCardUsePattern() == "@@mianling!") {
            if (Self->getPile("qsmian").length() - cards.length() == 1 + Self->getAliveSiblings().length()) {
                DummyCard *dc = new DummyCard;
                dc->addSubcards(cards);
                return dc;
            }
        } else if (cards.length() == 1) {
            MianLingCard *ml = new MianLingCard;
            ml->addSubcards(cards);
            return ml;
        }

        return nullptr;
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        foreach (int id, player->getPile("qsmian")) {
            if (Sanguosha->getCard(id)->isAvailable(player))
                return true;
        }

        return false;
    }

    bool isEnabledAtResponse(const Player *player, const QString &pattern) const override
    {
        if (pattern == "@@mianling!")
            return true;

        foreach (int id, player->getPile("qsmian")) {
            Card *card = Sanguosha->cloneCard(Sanguosha->getCard(id)->objectName());
            DELETE_OVER_SCOPE(Card, card)
            const CardPattern *cardPattern = Sanguosha->getPattern(pattern);

            if ((cardPattern != nullptr && cardPattern->match(player, card)) && Sanguosha->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_RESPONSE_USE)
                return true;
        }

        return false;
    }

    bool isEnabledAtNullification(const ServerPlayer *player) const override
    {
        foreach (int id, player->getPile("qsmian")) {
            if (Sanguosha->getCard(id)->isKindOf("Nullification"))
                return true;
        }

        return false;
    }
};

class Mianling : public TriggerSkill
{
public:
    Mianling()
        : TriggerSkill("mianling")
    {
        view_as_skill = new MianlingVS;
        events << BeforeCardsMove << CardFinished;
        related_pile = "qsmian";
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        if (triggerEvent == BeforeCardsMove) {
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            if (move.reason.m_reason == CardMoveReason::S_REASON_DRAW && move.reason.m_extraData.toString() != "initialDraw") {
                ServerPlayer *marisa = qobject_cast<ServerPlayer *>(move.to);
                if (marisa != nullptr && marisa->hasSkill(this))
                    return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, marisa, marisa, nullptr, true);
            }
        } else if (triggerEvent == CardFinished) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card != nullptr && use.card->hasFlag("mianling") && use.from != nullptr && use.from->isAlive())
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, use.from, use.from, nullptr, true);
        }

        return {};
    }

    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        if (triggerEvent == BeforeCardsMove) {
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            QList<int> c = room->getNCards(move.card_ids.length());
            invoke->invoker->addToPile("qsmian", c);

            if (invoke->invoker->getPile("qsmian").length() > room->getAlivePlayers().length()) {
                int n = invoke->invoker->getPile("qsmian").length() - room->getAlivePlayers().length();

                DummyCard dc;
                const Card *e = room->askForCard(invoke->invoker, "@@mianling!", "@mianling-exchange:::" + QString::number(n), QVariant(), Card::MethodNone);
                if (e == nullptr) {
                    QList<int> m = invoke->invoker->getPile("qsmian");
                    qShuffle(m);
                    m = m.mid(1, n);
                    dc.addSubcards(m);
                    e = &dc;
                }

                room->throwCard(e, nullptr);
            }
        } else {
            if (!room->askForDiscard(invoke->invoker, "mianling", 1, 1, true, true, "@mianling-discard"))
                room->loseHp(invoke->invoker);
        }

        return false;
    }
};

class Ximshang : public TriggerSkill
{
public:
    Ximshang()
        : TriggerSkill("ximshang")
    {
        events << CardsMoveOneTime << EventPhaseStart;
        global = true; // BE WARE! this skill should record even if no one actually has this skill
    }

    void record(TriggerEvent e, Room *r, QVariant &d) const override
    {
        if (e == CardsMoveOneTime) {
            if (r->getCurrent() != nullptr && r->getCurrent()->isAlive() && r->getCurrent()->getPhase() != Player::NotActive) {
                CardsMoveOneTimeStruct m = d.value<CardsMoveOneTimeStruct>();
                if (m.from != nullptr && (m.from_places.contains(Player::PlaceHand) || m.from_places.contains(Player::PlaceEquip)))
                    m.from->setFlags("ximshanglost");

                if (m.to_place == Player::DiscardPile) {
                    foreach (int id, m.card_ids) {
                        const Card *c = Sanguosha->getCard(id);
                        bool flag = false;
                        switch (c->getSuit()) {
                        case Card::Spade: // 0
                        case Card::Club: // 1
                        case Card::Heart: // 2
                        case Card::Diamond: // 3
                            flag = true;
                            break;
                        default:
                            break;
                        }
                        if (flag) {
                            // BE WARE! check this when changing enum Card::Suit
                            int m = r->getCurrent()->getMark("ximshangsuits");
                            m = m | (1 << static_cast<int>(c->getSuit()));
                            r->getCurrent()->setMark("ximshangsuits", m);
                        }
                    }
                }
            }
        } else {
            ServerPlayer *p = d.value<ServerPlayer *>();
            if (p->getPhase() == Player::NotActive) {
                p->setMark("ximshangsuits", 0);
                foreach (ServerPlayer *sp, r->getAlivePlayers())
                    sp->setFlags("-ximshanglost");
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent e, const Room *r, const QVariant &d) const override
    {
        QList<SkillInvokeDetail> ret;
        if (e == EventPhaseStart) {
            ServerPlayer *p = d.value<ServerPlayer *>();

            // magic number: 1 << 0 | 1 << 1 | 1 << 2 | 1 << 3 == 15
            // BE WARE! Since this matches Card::Suit, be sure to check this when changing Card::Suit
            if (p != nullptr && p->isAlive() && p->getPhase() == Player::Finish && p->getMark("ximshangsuits") == 15) {
                foreach (ServerPlayer *sp, r->getAlivePlayers()) {
                    if (sp->hasSkill(this) && sp->hasFlag("ximshanglost"))
                        ret << SkillInvokeDetail(this, sp, sp);
                }
            }
        }

        return ret;
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *r, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        ServerPlayer *t = r->askForPlayerChosen(invoke->invoker, r->getAlivePlayers(), "ximshang", "@ximshang-select", true, true);
        if (t != nullptr) {
            invoke->targets << t;
            return true;
        }

        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        room->damage(DamageStruct("ximshang", invoke->invoker, invoke->targets.first()));
        return false;
    }
};

QString YucanDialog::object_name = "yucan";

YucanDialog *YucanDialog::getInstance()
{
    static QPointer<YucanDialog> instance;

    if (instance == nullptr) {
        instance = new YucanDialog;
        connect(qApp, &QCoreApplication::aboutToQuit, instance.data(), &YucanDialog::deleteLater);
    }

    return instance;
}

YucanDialog::YucanDialog()
{
    setObjectName(object_name);
    setWindowTitle(Sanguosha->translate(object_name));
    group = new QButtonGroup(this);

    setLayout(create());

    connect(group, SIGNAL(buttonClicked(QAbstractButton *)), this, SLOT(selectCard(QAbstractButton *)));
}

void YucanDialog::popup()
{
    Self->tag.remove(object_name);

    QString pattern = Sanguosha->currentRoomState()->getCurrentCardUsePattern();

    if (pattern == "@@yucan-card1!") {
        emit onButtonClick();
        return;
    }

    QSet<QString> validPatterns;
    QStringList ban_list = Sanguosha->getBanPackages();
    QList<const Card *> cards = Sanguosha->findChildren<const Card *>();

    foreach (const Card *card, cards) {
        if (!ban_list.contains(card->getPackage()) && card->getTypeId() == Card::TypeBasic)
            validPatterns << card->objectName();
    }

    Card::HandlingMethod method = Card::MethodUse;

    const CardPattern *cardPattern = Sanguosha->getPattern(pattern);
    bool play = (Sanguosha->currentRoomState()->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_PLAY);

    const Player *user = Self;

    QSet<QString> checkedPatterns;
    foreach (const QString &str, validPatterns) {
        Card *card = Sanguosha->cloneCard(str);
        DELETE_OVER_SCOPE(Card, card)
        if (((play && card->isAvailable(user)) || (!play && cardPattern != nullptr && cardPattern->match(user, card))) && !user->isCardLimited(card, method))
            checkedPatterns << str;
    }

    if (checkedPatterns.isEmpty()) { // not available
        emit onButtonClick();
        return;
    }

    QStringList availablePatterns;
    foreach (QAbstractButton *button, group->buttons()) {
        Card *card = Sanguosha->cloneCard(button->objectName());
        DELETE_OVER_SCOPE(Card, card)
        bool available = true;
        if (card->isKindOf("Peach"))
            available = card->isAvailable(user);

        bool checked = checkedPatterns.contains(card->objectName());
        bool enabled = available && checked;
        button->setEnabled(enabled);
        if (enabled)
            availablePatterns << card->objectName();
    }

    if (availablePatterns.length() == 1) {
        Self->tag[object_name] = availablePatterns.first();
        emit onButtonClick();
        return;
    }

    exec();
}

void YucanDialog::selectCard(QAbstractButton *button)
{
    const Card *card = map.value(button->objectName());
    Self->tag[object_name] = QVariant::fromValue(card->objectName());

    emit onButtonClick();
    accept();
}

QVBoxLayout *YucanDialog::create()
{
    QVBoxLayout *l = new QVBoxLayout;

    QStringList ban_list = Sanguosha->getBanPackages();
    QList<const Card *> cards = Sanguosha->findChildren<const Card *>();

    foreach (const Card *card, cards) {
        if (card->getTypeId() == Card::TypeBasic && !map.contains(card->objectName()) && !ban_list.contains(card->getPackage())) {
            Card *c = Sanguosha->cloneCard(card->objectName());
            c->setSkillName(object_name);
            c->setParent(this);

            l->addWidget(createButton(c));
        }
    }

    return l;
}

QAbstractButton *YucanDialog::createButton(const Card *card)
{
    QCommandLinkButton *button = new QCommandLinkButton(Sanguosha->translate(card->objectName()));
    button->setObjectName(card->objectName());
    button->setToolTip(card->getDescription());

    map.insert(card->objectName(), card);
    group->addButton(button);

    return button;
}

YucanCard::YucanCard()
{
    will_throw = false;
    handling_method = Card::MethodUse;
    target_fixed = false;
    m_skillName = "yucan";
}

// The shown cards may belong to several players, so the skill must move their "in use" state to the table itself:
// the engine's Card::onUse infers the owner from from=nullptr, while the closing Card::use always starts from the user,
// leaving ghost cards across players whose mapping changed but the card never left the hand.
static void yucanMoveShownToTable(Room *room, const QList<int> &cards, ServerPlayer *user, const QString &skill_name)
{
    CardMoveReason reason(CardMoveReason::S_REASON_USE, user->objectName(), QString(), skill_name, QString());
    foreach (int id, cards) {
        ServerPlayer *owner = room->getCardOwner(id);
        if (owner != nullptr)
            room->moveCardTo(Sanguosha->getCard(id), owner, nullptr, Player::PlaceTable, reason, true);
    }
}

QList<int> YucanCard::do_yucan(Room *room, ServerPlayer *eat) const
{
    room->setPlayerFlag(eat, getSkillName());

    foreach (ServerPlayer *p, room->getAllPlayers())
        p->tag[getSkillName()] = 0;

    QList<ServerPlayer *> ps;

    if (room->askForUseCard(eat, "@@" + getSkillName() + "-card1!", getSkillName() + "-chooseplayer:::" + user_string, 1, Card::MethodNone, false) != nullptr) {
        foreach (ServerPlayer *p, room->getAllPlayers()) {
            int i = p->tag[getSkillName()].toInt();
            for (int n = 0; n < i; ++n)
                ps << p;
        }
    } else {
        foreach (ServerPlayer *p, room->getAllPlayers()) {
            int i = qMin(p->getHandcardNum(), 3 - ps.length());
            for (int n = 0; n < i; ++n)
                ps << p;

            if (ps.length() >= 3)
                break;
        }
    }

    Q_ASSERT(ps.length() == 3);

    room->sortByActionOrder(ps);

    QList<int> ids;

    QMultiMap<ServerPlayer *, int> idm;

    bool selfasked = false;

    foreach (ServerPlayer *p, ps) {
        if (p != eat) {
            room->doAnimate(QSanProtocol::S_ANIMATE_INDICATE, eat->objectName(), p->objectName());

            QList<int> idP = idm.values(p);
            int id = room->askForCardChosen(eat, p, "hs", getSkillName(), false, Card::MethodNone, idP);
            room->showCard(p, id);
            idm.insertMulti(p, id);
            ids << id;
        } else if (!selfasked) {
            int n = ps.count(eat);
            const Card *c = room->askForExchange(eat, objectName(), n, n, false, getSkillName() + "-showself:::" + QString::number(n));
            foreach (int id, c->getSubcards()) {
                room->showCard(eat, id);
                idm.insertMulti(eat, id);
                ids << id;
            }
            delete c;
            selfasked = true;
        }
    }

    bool isBasicCard = true;
    bool isNotBasicCard = true;

    foreach (int id, ids) {
        const Card *c = Sanguosha->getCard(id);
        if (c->getTypeId() == Card::TypeBasic)
            isNotBasicCard = false;
        else
            isBasicCard = false;
    }

    if (isBasicCard || isNotBasicCard)
        return ids;

    return {};
}

bool YucanCard::targetsFeasible(const QList<const Player *> &targets, const Player *Self) const
{
    if (user_string == nullptr)
        return false;
    Card *card = Sanguosha->cloneCard(user_string.split("+").first(), Card::NoSuit, 0);
    if (card == nullptr)
        return false;
    DELETE_OVER_SCOPE(Card, card)
    card->setSkillName(getSkillName());
    if (card->canRecast() && targets.length() == 0)
        return false;
    if (card->targetFixed(Self))
        return true;
    return card->targetsFeasible(targets, Self);
}

bool YucanCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    if (user_string == nullptr)
        return false;
    Card *card = Sanguosha->cloneCard(user_string.split("+").first(), Card::NoSuit, 0);
    if (card == nullptr)
        return false;
    DELETE_OVER_SCOPE(Card, card)
    card->setSkillName(getSkillName());
    if (card->targetFixed(Self))
        return false;
    return card->targetFilter(targets, to_select, Self) && !Self->isProhibited(to_select, card, targets);
}

const Card *YucanCard::validate(CardUseStruct &card_use) const
{
    ServerPlayer *xihua_general = card_use.from;
    Room *room = xihua_general->getRoom();
    QString to_use = user_string;

    LogMessage log;
    log.type = card_use.to.isEmpty() ? "#XihuaNoTarget" : "#Xihua";
    log.from = xihua_general;
    log.to = card_use.to;
    log.arg = to_use;
    log.arg2 = getSkillName();
    room->sendLog(log);

    QList<int> cards = do_yucan(room, xihua_general);
    if (cards.length() == 3) {
        yucanMoveShownToTable(room, cards, xihua_general, getSkillName());

        Card *use_card = Sanguosha->cloneCard(to_use);
        use_card->setSkillName(getSkillName());
        use_card->setShowSkill(getSkillName());
        use_card->addSubcards(cards);
        return use_card;
    }

    return nullptr;
}

const Card *YucanCard::validateInResponse(ServerPlayer *user) const
{
    Room *room = user->getRoom();

    LogMessage log;
    log.type = "#XihuaNoTarget";
    log.from = user;
    log.arg = user_string;
    log.arg2 = getSkillName();
    room->sendLog(log);

    QList<int> cards = do_yucan(room, user);
    if (cards.length() == 3) {
        yucanMoveShownToTable(room, cards, user, getSkillName());

        Card *use_card = Sanguosha->cloneCard(user_string);
        use_card->setSkillName(getSkillName());
        use_card->setShowSkill(getSkillName());
        use_card->addSubcards(cards);
        return use_card;
    }

    return nullptr;
}

YucanSelectCard::YucanSelectCard()
{
    m_skillName = "_yucan";
}

bool YucanSelectCard::targetsFeasible(const QList<const Player *> &targets, const Player * /*Self*/) const
{
    if (targets.length() != 3)
        return false;
    QHash<const Player *, int> map;

    foreach (const Player *sp, targets)
        map[sp]++;
    foreach (const Player *sp, map.keys()) {
        if (map[sp] > sp->getHandcardNum())
            return false;
    }

    return true;
}

bool YucanSelectCard::targetFilter(const QList<const Player *> & /*targets*/, const Player * /*to_select*/, const Player * /*Self*/) const
{
    Q_ASSERT(false);
    return false;
}

bool YucanSelectCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player * /*Self*/, int &maxVotes) const
{
    if (to_select->isKongcheng())
        return false;
    int i = 0;

    foreach (const Player *player, targets) {
        if (player == to_select)
            i++;
    }

    maxVotes = qMax(3 - targets.size(), 0) + i;
    return maxVotes > 0;
}

void YucanSelectCard::onUse(Room * /*room*/, const CardUseStruct &card_use) const
{
    foreach (ServerPlayer *p, card_use.to)
        p->tag[getSkillName()] = p->tag[getSkillName()].toInt() + 1;
}

class YucanVS : public ZeroCardViewAsSkill
{
public:
    explicit YucanVS(const QString &base)
        : ZeroCardViewAsSkill(base)
    {
    }

    static QStringList responsePatterns()
    {
        const CardPattern *pattern = Sanguosha->getPattern(Sanguosha->currentRoomState()->getCurrentCardUsePattern());

        Card::HandlingMethod method = Card::MethodUse;
        if (Sanguosha->currentRoomState()->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_RESPONSE)
            method = Card::MethodResponse;

        QStringList checkedPatterns;
        QList<const Card *> cards = Sanguosha->findChildren<const Card *>();
        QStringList ban_list = Sanguosha->getBanPackages();
        foreach (const Card *card, cards) {
            if ((card->isNDTrick() || card->isKindOf("BasicCard")) && !ban_list.contains(card->getPackage())) {
                QString p = card->objectName();
                if (!checkedPatterns.contains(p) && (pattern != nullptr && pattern->match(Self, card)) && !Self->isCardLimited(card, method))
                    checkedPatterns << p;
            }
        }
        return checkedPatterns;
    }

    static bool enoughHandcards(const Player *player)
    {
        int total = 0;
        foreach (const Player *p, player->getAliveSiblings())
            total += p->getHandcardNum();

        return total >= 3;
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return !player->hasFlag(objectName()) && enoughHandcards(player);
    }

    bool isEnabledAtResponse(const Player *player, const QString &pattern) const override
    {
        if (pattern == "@@" + objectName() + "-card1!")
            return true;

        if (player->hasFlag(objectName()) || !enoughHandcards(player))
            return false;

        return !responsePatterns().isEmpty();
    }

    const Card *viewAs() const override
    {
        QString pattern = Sanguosha->getCurrentCardUsePattern();
        if (pattern == "@@" + objectName() + "-card1!")
            return new YucanSelectCard;

        // The card name must fall inside what the current timing allows: on active use the dialog picks it,
        // on response only names matching the current pattern can be taken, not the name chosen last time.
        QStringList checkedPatterns = responsePatterns();
        QString tagged = Self->tag.value(objectName()).toString();
        QString name;

        if (checkedPatterns.isEmpty())
            name = tagged;
        else if (checkedPatterns.contains(tagged))
            name = tagged;
        else if (checkedPatterns.length() == 1)
            name = checkedPatterns.first();
        else
            return nullptr;

        if (name.isEmpty())
            return nullptr;

        YucanCard *card = new YucanCard;
        card->setUserString(name);
        card->setSkillName(objectName());
        card->setShowSkill(objectName());
        return card;
    }
};

class Yucan : public TriggerSkill
{
public:
    Yucan()
        : TriggerSkill("yucan")
    {
        view_as_skill = new YucanVS(objectName());
        events = {EventPhaseStart};
    }

    QDialog *getDialog() const override
    {
        return YucanDialog::getInstance();
    }

    void record(TriggerEvent /*triggerEvent*/, Room *room, QVariant &data) const override
    {
        ServerPlayer *p = data.value<ServerPlayer *>();
        if (p->getPhase() == Player::NotActive) {
            foreach (ServerPlayer *a, room->getAllPlayers()) {
                if (a->hasFlag(objectName()))
                    room->setPlayerFlag(a, "-" + objectName());
            }
        }
    }
};

HuiranCard::HuiranCard()
{
    handling_method = Card::MethodNone;
}

bool HuiranCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player * /*Self*/) const
{
    return targets.length() < 2 && !to_select->isKongcheng();
}

void HuiranCard::onUse(Room * /*room*/, const CardUseStruct &card_use) const
{
    foreach (ServerPlayer *p, card_use.to)
        p->setFlags(getSkillName() + "selected");
}

class HuiranVS : public ZeroCardViewAsSkill
{
public:
    explicit HuiranVS(const QString &base)
        : ZeroCardViewAsSkill(base)
    {
        response_pattern = "@@huiran";
    }

    const Card *viewAs() const override
    {
        return new HuiranCard;
    }
};

class Huiran : public TriggerSkill
{
public:
    Huiran()
        : TriggerSkill("huiran")
    {
        view_as_skill = new HuiranVS(objectName());
        events = {EventPhaseEnd};
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        ServerPlayer *p = data.value<ServerPlayer *>();
        if (p->getPhase() == Player::Play && !p->hasFlag(objectName()) && p->isAlive() && p->hasSkill(this))
            return {SkillInvokeDetail(this, p, p)};

        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        foreach (ServerPlayer *p, room->getAllPlayers())
            p->setFlags("-" + objectName() + "selected");

        bool select = room->askForUseCard(invoke->invoker, "@@huiran", "huiran-select", -1, Card::MethodNone, true, objectName()) != nullptr;
        if (!select)
            return false;

        foreach (ServerPlayer *p, room->getAllPlayers()) {
            if (p->hasFlag(objectName() + "selected"))
                invoke->targets << p;
        }

        room->sortByActionOrder(invoke->targets);

        return !invoke->targets.isEmpty();
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        foreach (ServerPlayer *p, invoke->targets) {
            int id = -1;
            if (p == invoke->invoker) {
                const Card *c = room->askForExchange(p, objectName(), 1, 1, false, "huiran-discard");
                id = c->getEffectiveId();
                delete c;
            } else {
                id = room->askForCardChosen(invoke->invoker, p, "hs", objectName());
            }

            p->addToShownHandCards({id});
        }

        return false;
    }
};

class HuiranRecord : public TriggerSkill
{
public:
    explicit HuiranRecord(const QString &b = "huiran")
        : TriggerSkill("#" + b + "-record")
        , b(b)
    {
        events = {DamageDone, EventPhaseStart};
        global = true;
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == DamageDone) {
            DamageStruct damage = data.value<DamageStruct>();
            if (damage.from != nullptr)
                damage.from->setFlags(b);
        } else if (triggerEvent == EventPhaseStart) {
            ServerPlayer *p = data.value<ServerPlayer *>();
            if (p->getPhase() == Player::NotActive) {
                foreach (ServerPlayer *a, room->getAllPlayers())
                    a->setFlags("-" + b);
            }
        }
    }

private:
    QString b;
};

YuyanCard::YuyanCard() = default;

void YuyanCard::onEffect(const CardEffectStruct &effect) const
{
    Room *room = effect.to->getRoom();
    room->askForDiscard(effect.to, getSkillName(), 1, 1, false, true);

    Analeptic *ana = new Analeptic(Card::NoSuit, 0);
    ana->setSkillName("_" + getSkillName());

    bool selfa = ana->isAvailable(effect.from);
    bool othera = ana->isAvailable(effect.to);

    if (!selfa && !othera) {
        delete ana;
        return;
    }

    bool selfchoice = selfa;

    if (selfa && othera)
        selfchoice = room->askForSkillInvoke(effect.from, getSkillName(), "drink::" + effect.to->objectName());

    CardUseStruct use;
    use.card = ana;
    use.from = (selfchoice ? effect.from : effect.to);
    room->useCard(use);
}

class Yuyan : public OneCardViewAsSkill
{
public:
    Yuyan()
        : OneCardViewAsSkill("yuyan")
    {
        filter_pattern = ".!";
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return !player->hasUsed("YuyanCard");
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        YuyanCard *c = new YuyanCard;
        c->addSubcard(originalCard);
        return c;
    }
};

class Zuimeng : public TriggerSkill
{
public:
    Zuimeng()
        : TriggerSkill("zuimeng")
    {
        events = {EventPhaseChanging};
        setFrequent();
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;
        PhaseChangeStruct change = data.value<PhaseChangeStruct>();
        if (change.to == Player::NotActive && !change.player->tag.value("touhou-extra", false).toBool() && !room->getThread()->hasExtraTurn()) {
            bool drank = false;
            foreach (ServerPlayer *p, room->getAllPlayers()) {
                if (p->getMark("drank") > 0 || p->getMark("magic_drank") > 0) {
                    drank = true;
                    break;
                }
            }

            if (drank) {
                foreach (ServerPlayer *p, room->getAllPlayers()) {
                    if (p->hasSkill(this))
                        d << SkillInvokeDetail(this, p, p);
                }
            }
        }

        return d;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        invoke->invoker->gainAnExtraTurn();
        return false;
    }
};

class Cuihua : public TriggerSkill
{
public:
    Cuihua()
        : TriggerSkill("cuihua$")
    {
        events = {MarkChanged};
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;
        MarkChangeStruct m = data.value<MarkChangeStruct>();
        if ((m.name == "drank" || m.name == "magic_drank") && m.num < 0 && m.player->getMark(m.name) == 0 && m.player->getKingdom() == "zhan" && m.player->isAlive()) {
            foreach (ServerPlayer *p, room->getOtherPlayers(m.player)) {
                if (p->hasLordSkill(this) && p->isAlive() && p != m.player)
                    d << SkillInvokeDetail(this, p, m.player);
            }
        }

        return d;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        invoke->owner->drawCards(1, objectName());
        return false;
    }
};

TH09Package::TH09Package()
    : Package("th09")
{
    General *suika = new General(this, "suika$", "zhan", 3);
    suika->addSkill(new Yuyan);
    suika->addSkill(new Zuimeng);
    suika->addSkill(new Cuihua);

    General *shikieiki = new General(this, "shikieiki$", "zhan", 3);
    shikieiki->addSkill(new Shenpan);
    shikieiki->addSkill(new Huiwu);
    shikieiki->addSkill(new Huazhong);

    General *komachi = new General(this, "komachi", "zhan", 4);
    komachi->addSkill(new Boming);
    komachi->addSkill(new Mingtu);

    General *yuka = new General(this, "yuka", "zhan", 4);
    yuka->addSkill(new Weiya);
    yuka->addSkill(new Fanhua);
    yuka->addSkill(new FanhuaLimit);
    related_skills.insertMulti("fanhua", "#fanhua-mod");

    General *medicine = new General(this, "medicine", "zhan", 3);
    medicine->addSkill(new Judu);
    medicine->addSkill(new Henyi);

    General *aya_sp = new General(this, "aya_sp", "zhan", 4);
    aya_sp->addSkill(new Toupai);
    aya_sp->addSkill(new Qucai);

    General *tenshi = new General(this, "tenshi$", "zhan", 4);
    tenshi->addSkill(new Feixiang);
    tenshi->addSkill(new Dizhen);
    tenshi->addSkill(new Tianren);

    General *iku = new General(this, "iku", "zhan", 4);
    iku->addSkill(new Leiyu);
    iku->addSkill(new Shizai);

    General *hatate = new General(this, "hatate", "zhan", 4);
    hatate->addSkill(new Kuaizhao);
    hatate->addSkill(new Duanjiao);

    General *kokoro = new General(this, "kokoro$", "zhan", 4);
    kokoro->addSkill(new Nengwu);
    kokoro->addSkill(new Nengwu2);
    related_skills.insertMulti("nengwu", "#nengwu2");
    kokoro->addSkill(new Xiwang);

    General *sumireko = new General(this, "sumireko$", "zhan", 4);
    sumireko->addSkill(new Nianli);
    sumireko->addSkill(new Shenmi);
    sumireko->addSkill(new Chongshen);

    General *sumireko_sp = new General(this, "sumireko_sp", "zhan", 4);
    sumireko_sp->addSkill(new Mengxiang);
    sumireko_sp->addSkill(new Jishi);

    General *yorigamis = new General(this, "yorigamis$", "zhan", 4);
    yorigamis->addSkill(new Jianshe);
    yorigamis->addSkill(new YsJie);
    yorigamis->addSkill(new Yishen);

    General *kokorosp = new General(this, "kokoro_sp", "zhan", 3);
    kokorosp->addSkill(new Mianling);
    kokorosp->addSkill(new Ximshang);

    General *yuma = new General(this, "yuma", "zhan", 4);
    yuma->addSkill(new Yucan);
    yuma->addSkill(new Huiran);
    yuma->addSkill(new HuiranRecord);
    related_skills.insertMulti("huiran", "#huiran-record");

    addMetaObject<ToupaiCard>();
    addMetaObject<TianrenCard>();
    addMetaObject<NianliCard>();
    addMetaObject<MengxiangCard>();
    addMetaObject<MengxiangTargetCard>();
    addMetaObject<JishiCard>();
    addMetaObject<MianLingCard>();
    addMetaObject<KuaizhaoCard>();
    addMetaObject<ShizaiCard>();
    addMetaObject<YsJieCard>();
    addMetaObject<YucanSelectCard>();
    addMetaObject<YucanCard>();
    addMetaObject<HuiranCard>();
    addMetaObject<YuyanCard>();
}

ADD_PACKAGE(TH09)
