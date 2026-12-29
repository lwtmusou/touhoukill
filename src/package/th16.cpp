#include "th16.h"
#include "clientplayer.h"
#include "engine.h"
#include "general.h"
#include "skill.h"
#include "washout.h"

MishenCard::MishenCard()
{
    will_throw = false;
    handling_method = Card::MethodNone;
}

bool MishenCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    LureTiger *lt = new LureTiger(Card::NoSuit, 0);
    DELETE_OVER_SCOPE(LureTiger, lt)
    return lt->targetFilter(targets, to_select, Self) && !Self->isProhibited(to_select, lt, targets);
}

void MishenCard::onUse(Room *room, const CardUseStruct &card_use) const
{
    if (subcards.length() > 0)
        card_use.from->addBrokenEquips(subcards);
    else
        room->setPlayerProperty(card_use.from, "chained", !card_use.from->isChained());

    LureTiger *lt = new LureTiger(Card::NoSuit, 0);
    lt->setSkillName("mishen");
    if (lt->isAvailable(card_use.from) && !card_use.from->isProhibited(card_use.to.first(), lt)) {
        CardUseStruct u;
        u.card = lt;
        u.from = card_use.from;
        u.to = card_use.to;
        room->useCard(u);
    } else
        delete lt;
}

class Mishen : public ViewAsSkill
{
public:
    Mishen()
        : ViewAsSkill("mishen")
    {
    }

    bool viewFilter(const QList<const Card *> &selected, const Card *to_select) const override
    {
        if (selected.length() > 0)
            return false;
        return to_select->isEquipped() && !Self->isBrokenEquip(to_select->getEffectiveId());
    }

    const Card *viewAs(const QList<const Card *> &cards) const override
    {
        if (Self->isChained() && cards.isEmpty())
            return nullptr;

        MishenCard *c = new MishenCard;
        c->addSubcards(cards);
        return c;
    }
};

// TODO: support multi-target?
class Liji : public ZeroCardViewAsSkill
{
public:
    static QStringList CardNameList;

    static bool canUse(const Player *from, const Player *to, const Card *c, int i = -1)
    {
        Q_UNUSED(i);
        if (Sanguosha->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_PLAY) {
            bool r = false;
            c->setFlags("liji");
            c->setFlags("IgnoreFailed");
            c->setFlags("xunshi");
            r = c->isAvailable(from) && !from->isProhibited(to, c) && c->targetFilter(QList<const Player *>(), to, from);
            c->setFlags("-xunshi");
            c->setFlags("-IgnoreFailed");
            c->setFlags("-liji");
            return r;
        }
        return false;
    }

    Liji()
        : ZeroCardViewAsSkill("liji")
    {
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return !player->isRemoved();
    }

    const Card *viewAs() const override
    {
        return new LijiCard;
    }
};

// beware!! this matches EquipCard::Location
QStringList Liji::CardNameList = {
    "known_both", "iron_chain", "peach", "fire_slash", "lure_tiger",
};

LijiCard::LijiCard() = default;

bool LijiCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    if (targets.length() > 0)
        return false;

    if ((Self != to_select) && !Self->isRemoved()
        && ((Self->getNextAlive(1, true) == to_select) || (Self->getLastAlive(1, true) == to_select))) {
        for (int i = static_cast<int>(EquipCard::WeaponLocation); i <= static_cast<int>(EquipCard::TreasureLocation); ++i) {
            const EquipCard *equip = to_select->getEquip(i);
            if (equip != nullptr && !to_select->isBrokenEquip(equip->getId())) {
                Card *c = Sanguosha->cloneCard(Liji::CardNameList.at(i), Card::NoSuit, 0);
                DELETE_OVER_SCOPE(Card, c)
                if (Liji::canUse(Self, to_select, c, i))
                    return true;
            }
        }
    } else
        return false;

    return false;
}

void LijiCard::onUse(Room *room, const CardUseStruct &card_use) const
{
    auto equips = card_use.to.first()->getEquips();
    QList<int> ids;
    foreach (auto c, equips) {
        int id = c->getEffectiveId();
        if (card_use.to.first()->isBrokenEquip(id))
            ids << id;
        else {
            int l = static_cast<int>(qobject_cast<const EquipCard *>(c->getRealCard())->location());
            Card *e = Sanguosha->cloneCard(Liji::CardNameList.at(l), Card::NoSuit, 0);
            DELETE_OVER_SCOPE(Card, e)
            if (!Liji::canUse(card_use.from, card_use.to.first(), e, l))
                ids << id;
        }
    }

    if (ids.length() == equips.length())
        return;

    int id = room->askForCardChosen(card_use.from, card_use.to.first(), "e", "liji", false, Card::MethodNone, ids);
    card_use.to.first()->addBrokenEquips(QList<int>() << id);

    const EquipCard *e = qobject_cast<const EquipCard *>(Sanguosha->getCard(id)->getRealCard());
    if (e == nullptr)
        return;

    Card *c = Sanguosha->cloneCard(Liji::CardNameList.at(static_cast<int>(e->location())), Card::NoSuit, 0);
    if (c != nullptr) {
        c->setSkillName("liji");
        CardUseStruct cardUse = card_use;
        cardUse.card = c;
        room->useCard(cardUse);
    }
}

class Houguang : public TriggerSkill
{
public:
    Houguang()
        : TriggerSkill("houguang$")
    {
        events << CardFinished;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        QList<SkillInvokeDetail> d;
        if (use.from->hasLordSkill(this) && use.card != nullptr) {
            foreach (auto p, use.to) {
                if (p->getKingdom() == "tkz" && p->isAlive() && p != use.from && !p->isRemoved())
                    d << SkillInvokeDetail(this, use.from, use.from, nullptr, false, p);
            }
        }

        return d;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (room->askForSkillInvoke(invoke->targets.first(), "houguanghide", "hide")) {
            room->sendLog("#Shenyin1", invoke->targets.first(), objectName(), QList<ServerPlayer *>());

            room->setPlayerCardLimitation(invoke->targets.first(), "use", ".", "lure_tiger", true);
            room->setPlayerProperty(invoke->targets.first(), "removed", true);
        }

        return false;
    }
};

MenfeiCard::MenfeiCard() = default;

bool MenfeiCard::targetFilter(const QList<const Player *> &targets, const Player * /*to_select*/, const Player * /*Self*/) const
{
    return targets.isEmpty();
}

void MenfeiCard::onEffect(const CardEffectStruct &effect) const
{
    effect.to->gainMark("@door");
}

class MenfeiVS : public ZeroCardViewAsSkill
{
public:
    MenfeiVS()
        : ZeroCardViewAsSkill("menfei")
    {
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        if (player->getMark("@door") > 0)
            return false;
        foreach (const Player *p, player->getAliveSiblings()) {
            if (p->getMark("@door") > 0)
                return false;
        }
        return true;
    }

    const Card *viewAs() const override
    {
        return new MenfeiCard;
    }
};

class Menfei : public TriggerSkill
{
public:
    Menfei()
        : TriggerSkill("menfei")
    {
        events << CardFinished;
        view_as_skill = new MenfeiVS;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        ServerPlayer *player = use.from;

        if ((player != nullptr) && player->isAlive() && player->hasSkill(this)) {
            ServerPlayer *target = nullptr;
            foreach (ServerPlayer *p, room->getAlivePlayers()) {
                if (p->getMark("@door") > 0) {
                    target = p;
                    break;
                }
            }
            if (target != nullptr) {
                ServerPlayer *next = qobject_cast<ServerPlayer *>(target->getNextAlive(1));
                if ((next != nullptr) && next != target) {
                    SkillInvokeDetail r(this, player, player, nullptr, true);
                    r.tag["door"] = QVariant::fromValue(next);
                    return QList<SkillInvokeDetail>() << r;
                }
            }
        }

        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        foreach (ServerPlayer *p, room->getAlivePlayers()) {
            if (p->getMark("@door") > 0) {
                room->setPlayerMark(p, "@door", 0);
                break;
            }
        }

        ServerPlayer *next = invoke->tag["door"].value<ServerPlayer *>();
        if (next != nullptr)
            next->gainMark("@door");
        return false;
    }
};

class Houhu : public TriggerSkill
{
public:
    Houhu()
        : TriggerSkill("houhu")
    {
        events << TargetSpecifying;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        if (use.card->getTypeId() == Card::TypeBasic || use.card->isNDTrick()) {
            if (use.card->isKindOf("Jink") || use.card->isKindOf("Nullification"))
                return {};
            ServerPlayer *player = use.from;
            if (use.from != nullptr && player->isAlive() && player->hasSkill(this)) {
                ServerPlayer *target = nullptr;
                foreach (ServerPlayer *p, room->getAlivePlayers()) {
                    if (p->getMark("@door") > 0) {
                        target = p;
                        break;
                    }
                }
                if (target != nullptr) {
                    QList<const Player *> ps;
                    foreach (ServerPlayer *p, use.to)
                        ps << p;

                    if (use.to.contains(target)) {
                        return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player, nullptr, false, target);
                    } else if (!player->isProhibited(target, use.card, ps)) {
                        use.card->setFlags("IgnoreFailed");
                        use.card->setFlags("xunshi");
                        bool can = use.card->targetFilter(ps, target, player);
                        if (use.card->isKindOf("Peach") && target->isWounded())
                            can = true;
                        use.card->setFlags("-xunshi");
                        use.card->setFlags("-IgnoreFailed");
                        if (can)
                            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player, nullptr, false, target);
                    }
                }
            }
        }
        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        if (use.to.contains(invoke->targets.first())) {
            invoke->invoker->drawCards(1);
        } else {
            CardUseStruct use = data.value<CardUseStruct>();

            LogMessage alog;
            alog.type = "#QishuAdd";
            alog.from = invoke->invoker;
            alog.arg = use.card->objectName();
            alog.to = invoke->targets;
            alog.arg2 = objectName();
            room->sendLog(alog);

            use.to << invoke->targets.first();
            room->sortByActionOrder(use.to);
            data = QVariant::fromValue(use);
        }
        return false;
    }
};

class Diexing : public TriggerSkill
{
public:
    Diexing()
        : TriggerSkill("diexing")
    {
        events << Damaged << CardsMoveOneTime;
        setCompulsory();
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> r;
        if (triggerEvent == Damaged) {
            DamageStruct damage = data.value<DamageStruct>();

            if (damage.to != nullptr && damage.to->isAlive() && damage.to->hasSkill(this)) {
                r << SkillInvokeDetail(this, damage.to, damage.to, nullptr, true);
            }
        } else {
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            if (move.from != nullptr && move.from->isAlive() && move.from->hasSkill(this)
                && ((move.to != move.from) || (move.to_place == Player::PlaceTable) || (move.to_place == Player::DiscardPile) || (move.to_place == Player::DrawPile))) {
                int n = 0;
                for (int i = 0; i < move.card_ids.length(); ++i) {
                    if (move.from_places.at(i) == Player::PlaceHand)
                        ++n;
                }
                if (n >= 2) {
                    ServerPlayer *player = qobject_cast<ServerPlayer *>(move.from);
                    if (player != nullptr)
                        r << SkillInvokeDetail(this, player, player, nullptr, true);
                }
            }
        }

        return r;
    }

    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (triggerEvent == Damaged)
            invoke->invoker->drawCards(2, objectName());
        else
            room->recover(invoke->invoker, RecoverStruct());

        return false;
    }
};

class LinsaVS : public OneCardViewAsSkill
{
public:
    LinsaVS()
        : OneCardViewAsSkill("linsa")
    {
        filter_pattern = ".|diamond|.|hand";
        response_or_use = true;
    }

    bool isEnabledAtResponse(const Player *player, const QString &pattern) const override
    {
        KnownBoth *card = new KnownBoth(Card::SuitToBeDecided, -1);
        DELETE_OVER_SCOPE(KnownBoth, card)
        const CardPattern *cardPattern = Sanguosha->getPattern(pattern);

        return cardPattern != nullptr && cardPattern->match(player, card)
            && Sanguosha->currentRoomState()->getCurrentCardUseReason() == CardUseStruct::CARD_USE_REASON_RESPONSE_USE;
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        KnownBoth *card = new KnownBoth(Card::SuitToBeDecided, -1);
        card->addSubcard(originalCard);
        card->setSkillName(objectName());
        return card;
    }
};

class Linsa : public TriggerSkill
{
public:
    Linsa()
        : TriggerSkill("linsa")
    {
        events << CardFinished;
        view_as_skill = new LinsaVS;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room * /*room*/, const QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        if (!use.card->isKindOf("KnownBoth") || (use.from == nullptr) || !use.from->hasSkill(this) || use.from->isDead())
            return {};

        QList<SkillInvokeDetail> d;
        foreach (ServerPlayer *p, use.to) {
            if (p != use.from) {
                foreach (const Card *c, p->getCards("s")) {
                    if (c->getSuit() == use.card->getSuit() && use.from->canDiscard(p, c->getId())) {
                        d << SkillInvokeDetail(this, use.from, use.from, nullptr, false, p);
                        break;
                    }
                }
            }
        }
        return d;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        ServerPlayer *target = invoke->targets.first();
        DummyCard *dummy = new DummyCard;

        foreach (const Card *c, target->getCards("s")) {
            if (c->getSuit() == use.card->getSuit() && use.from->canDiscard(target, c->getId()))
                dummy->addSubcard(c->getId());
        }

        if (dummy->getSubcards().isEmpty()) {
            delete dummy;
            return false;
        }
        room->throwCard(dummy, target, invoke->invoker);
        delete dummy;

        return false;
    }
};

class Shengyu : public TriggerSkill
{
public:
    static const QString ShengyuPattern;

    Shengyu()
        : TriggerSkill("shengyu")
    {
        events = {EventPhaseStart, EventPhaseChanging};
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == EventPhaseChanging) {
            PhaseChangeStruct change = data.value<PhaseChangeStruct>();
            if (change.from == Player::Play && change.player->hasFlag(objectName())) {
                change.player->setFlags("-" + objectName());
                foreach (ServerPlayer *p, room->getAllPlayers())
                    room->removePlayerCardLimitation(p, "use", ShengyuPattern + "$0", objectName(), true);
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        if (triggerEvent == EventPhaseStart) {
            ServerPlayer *p = data.value<ServerPlayer *>();
            if (p->isAlive() && p->hasSkill(this) && p->getPhase() == Player::Play)
                return {SkillInvokeDetail(this, p, p)};
        }

        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        LogMessage l;
        l.type = "#shengyu";
        l.to = room->getAllPlayers();
        room->sendLog(l);

        invoke->invoker->setFlags(objectName());
        foreach (ServerPlayer *p, room->getAllPlayers())
            room->setPlayerCardLimitation(p, "use", ShengyuPattern, objectName(), false);

        return false;
    }
};

const QString Shengyu::ShengyuPattern
    = QStringLiteral("Slash+^ThunderSlash+^FireSlash+^IronSlash+^PowerSlash+^LightSlash,Jink+^LightJink+^ChainJink,Analeptic+^MagicAnaleptic,Peach+^SuperPeach");

class ModaoVS : public OneCardViewAsSkill
{
public:
    explicit ModaoVS(const QString &base)
        : OneCardViewAsSkill(base)
    {
        response_pattern = "@@modao";
        filter_pattern = ".|club";
        response_or_use = true;
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        BoneHealing *bh = new BoneHealing(Card::SuitToBeDecided, -1);
        bh->addSubcard(originalCard);
        bh->setSkillName(objectName());
        bh->setShowSkill(objectName());
        return bh;
    }
};

class Modao : public TriggerSkill
{
public:
    Modao()
        : TriggerSkill("modao")
    {
        view_as_skill = new ModaoVS(objectName());
        events = {CardFinished, CardUsed};
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;

        if (triggerEvent == CardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.from != nullptr && use.card != nullptr && use.from->tag.contains(objectName() + "bh")
                && use.card->getSkillName(false) == objectName())
                d << SkillInvokeDetail(this, use.from, use.from, nullptr, true, nullptr, false);
        } else if (triggerEvent == CardFinished) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card != nullptr && use.card->isKindOf("Slash") && use.from != nullptr) {
                foreach (ServerPlayer *p, room->getAllPlayers()) {
                    if (p->hasSkill(this))
                        d << SkillInvokeDetail(this, p, p);
                }
            }
        }

        return d;
    }

    bool cost(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        if (triggerEvent == CardUsed) {
            invoke->tag[objectName()] = invoke->invoker->tag[objectName() + "bh"];
            return true;
        } else {
            QList<int> ids;
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card != nullptr) {
                if (use.card->isVirtualCard())
                    ids = use.card->getSubcards();
                else
                    ids << use.card->getId();
            }

            const QString tag_name = objectName() + "bh";
            if (!ids.isEmpty())
                invoke->invoker->tag[tag_name] = IntList2VariantList(ids);
            else
                invoke->invoker->tag.remove(tag_name);

            const Card *used = room->askForUseCard(invoke->invoker, "@@modao", "modao-bh", -1, Card::MethodUse, true, objectName());
            if (used == nullptr)
                invoke->invoker->tag.remove(tag_name);
            return used != nullptr;
        }

        return false;
    }

    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (triggerEvent == CardUsed) {
            invoke->invoker->tag.remove(objectName() + "bh");
            QList<int> ids = VariantList2IntList(invoke->tag[objectName()].toList());
            QList<int> obtainIds;
            foreach (int id, ids) {
                if (room->getCardPlace(id) == Player::DiscardPile)
                    obtainIds << id;
            }

            if (!obtainIds.isEmpty()) {
                DummyCard dc(obtainIds);
                room->obtainCard(invoke->invoker, &dc);
            }
        }

        return false;
    }
};

class Xunfo : public TriggerSkill
{
public:
    Xunfo()
        : TriggerSkill("xunfo")
    {
        events << CardsMoveOneTime << HpRecover;
        setCompulsory();
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room *room, const QVariant &data) const override
    {
        bool triggerFlag = false;

        if (triggerEvent == CardsMoveOneTime) {
            CardsMoveOneTimeStruct move = data.value<CardsMoveOneTimeStruct>();
            const int basicReason = move.reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON;
            const bool fromDrawPile = move.from_places.contains(Player::DrawPile);
            if (((basicReason == CardMoveReason::S_REASON_DRAW
                  && move.reason.m_extraData.toString() != "xunfo"
                  && move.reason.m_extraData.toString() != "initialDraw")
                 || (basicReason == CardMoveReason::S_REASON_GOTCARD && fromDrawPile))
                && move.to != nullptr && move.to->isLord())
                triggerFlag = true;
        } else {
            RecoverStruct recover = data.value<RecoverStruct>();
            if (recover.to->isLord())
                triggerFlag = true;
        }

        QList<SkillInvokeDetail> r;

        if (!triggerFlag)
            return r;

        foreach (ServerPlayer *p, room->getAllPlayers()) {
            if (p->isAlive() && p->hasSkill(this) && p->getHandcardNum() < 5)
                r << SkillInvokeDetail(this, p, p, nullptr, true);
        }

        return r;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        invoke->invoker->drawCards(1, "xunfo");
        return false;
    }
};

class ZhensheVS : public OneCardViewAsSkill
{
public:
    ZhensheVS()
        : OneCardViewAsSkill("zhenshe")
    {
        filter_pattern = ".|heart";
        response_or_use = true;
    }

    bool isEnabledAtPlay(const Player *player) const override
    {
        return !player->hasFlag("zhenshe");
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        SavingEnergy *se = new SavingEnergy(Card::SuitToBeDecided, -1);
        se->addSubcard(originalCard);
        se->setSkillName(objectName());
        se->setShowSkill(objectName());
        return se;
    }
};

class Zhenshe : public TriggerSkill
{
public:
    Zhenshe()
        : TriggerSkill("zhenshe")
    {
        events << PreCardUsed << EventPhaseChanging;
        view_as_skill = new ZhensheVS;
    }

    void record(TriggerEvent e, Room *room, QVariant &data) const override
    {
        if (e == EventPhaseChanging) {
            PhaseChangeStruct change = data.value<PhaseChangeStruct>();
            if (change.from == Player::Play && change.player->hasFlag("zhenshe")) {
                room->setPlayerFlag(change.player, "-zhenshe");
            }
        }

        if (e == PreCardUsed) {
            CardUseStruct use = data.value<CardUseStruct>();
            if (use.card->getSkillName() == objectName())
                room->setPlayerFlag(use.from, "zhenshe");
        }
    }
};

class Puti : public TriggerSkill
{
public:
    Puti()
        : TriggerSkill("puti")
    {
        events << EventPhaseStart << EventPhaseChanging;
    }

    void record(TriggerEvent triggerEvent, Room *room, QVariant &data) const override
    {
        if (triggerEvent == EventPhaseChanging) {
            PhaseChangeStruct change = data.value<PhaseChangeStruct>();
            if (change.from == Player::Play) {
                if (change.player->isCardLimited("use", "puti"))
                    room->removePlayerCardLimitation(change.player, "use", "Slash$1", "puti");
            }
        }
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent e, const Room * /*room*/, const QVariant &data) const override
    {
        if (e == EventPhaseStart) {
            ServerPlayer *player = data.value<ServerPlayer *>();
            if (!player->hasSkill(this) || player->isDead() || player->getPhase() != Player::Play)
                return {};
            return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, player, player);
        }

        return {};
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        ServerPlayer *player = invoke->invoker;
        int acquired = 0;
        QList<int> throwIds;
        while (acquired < 1) {
            int id = room->drawCard();
            CardsMoveStruct move(id, nullptr, Player::PlaceTable, CardMoveReason(CardMoveReason::S_REASON_TURNOVER, player->objectName()));
            move.reason.m_skillName = "puti";
            room->moveCardsAtomic(move, true);
            room->getThread()->delay();
            Card *card = Sanguosha->getCard(id);
            if (card->getTypeId() == Card::TypeTrick) {
                acquired = acquired + 1;
                CardsMoveStruct move2(id, player, Player::PlaceHand, CardMoveReason(CardMoveReason::S_REASON_GOTBACK, player->objectName()));
                room->moveCardsAtomic(move2, true);

                if (!room->askForDiscard(player, "puti", 1, 1, true, false, "@puti-discard1")) {
                    LogMessage l;
                    l.type = "#puti";
                    l.from = player;
                    room->sendLog(l);
                    room->setPlayerCardLimitation(player, "use", "Slash", "puti", true);
                }
                if (!throwIds.isEmpty()) {
                    CardMoveReason reason(CardMoveReason::S_REASON_NATURAL_ENTER, player->objectName(), "puti", QString());
                    DummyCard dummy(throwIds);
                    room->throwCard(&dummy, reason, nullptr);
                    throwIds.clear();
                }
            } else
                throwIds << id;
        }

        return false;
    }
};

class Zangfa : public TriggerSkill
{
public:
    Zangfa()
        : TriggerSkill("zangfa")
    {
        events << TargetSpecifying;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        if (!use.card->isNDTrick() || use.card->isKindOf("Nullification"))
            return {};

        QList<const Player *> ps;
        foreach (ServerPlayer *p, use.to)
            ps << p;

        bool invoke = false;
        use.card->setFlags("IgnoreFailed");
        use.card->setFlags("xunshi");
        foreach (ServerPlayer *q, room->getAlivePlayers()) {
            if (!use.to.contains(q) && use.from != nullptr && !use.from->isProhibited(q, use.card, ps) && use.card->targetFilter(ps, q, use.from)) {
                invoke = true;
                break;
            }
        }
        use.card->setFlags("-xunshi");
        use.card->setFlags("-IgnoreFailed");
        if (!invoke)
            return {};

        QList<SkillInvokeDetail> d;
        QList<ServerPlayer *> invokers = room->findPlayersBySkillName(objectName());
        foreach (ServerPlayer *p, invokers) {
            if (p->isAlive() && (p == use.from || use.to.contains(p)))
                d << SkillInvokeDetail(this, p, p);
        }
        return d;
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        QList<ServerPlayer *> listt;
        CardUseStruct use = data.value<CardUseStruct>();
        QList<const Player *> ps;
        foreach (ServerPlayer *p, use.to)
            ps << p;
        use.card->setFlags("IgnoreFailed");
        use.card->setFlags("xunshi");
        foreach (ServerPlayer *q, room->getAlivePlayers()) {
            if (!use.to.contains(q) && !use.from->isProhibited(q, use.card, ps) && use.card->targetFilter(ps, q, use.from))
                listt << q;
        }
        use.card->setFlags("-xunshi");
        use.card->setFlags("-IgnoreFailed");
        invoke->invoker->tag["zangfa_use"] = data;
        ServerPlayer *target = room->askForPlayerChosen(invoke->invoker, listt, objectName(), "@zangfa:" + use.card->objectName(), true, true);
        //player->tag.remove("huanshi_source");
        if (target != nullptr) {
            invoke->targets << target;
            return true;
        }
        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        use.to << invoke->targets.first();
        room->sortByActionOrder(use.to);
        data = QVariant::fromValue(use);
        return false;
    }
};

GakungWuCard::GakungWuCard()
{
    will_throw = false;
    handling_method = Card::MethodNone;
}

bool GakungWuCard::targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const
{
    QStringList l = Self->property((m_skillName + "availability").toLatin1().constData()).toString().split('+');
    return targets.isEmpty() && l.contains(to_select->objectName());
}

void GakungWuCard::onUse(Room *room, const CardUseStruct &card_use) const
{
    if (subcards.length() > 0)
        card_use.from->addBrokenEquips(subcards);
    else
        room->setPlayerProperty(card_use.from, "chained", !card_use.from->isChained());

    card_use.from->tag[m_skillName] = QVariant::fromValue<ServerPlayer *>(card_use.to.first());
}

GuwuCard::GuwuCard()
{
    m_skillName = "guwu";
}

class GakungWuVs : public ViewAsSkill
{
public:
    GakungWuVs(const QString &name, const QString &cardName)
        : ViewAsSkill(name)
        , cardName(cardName)
    {
        response_pattern = "@@" + name;
    }

    bool viewFilter(const QList<const Card *> &selected, const Card *to_select) const override
    {
        if (selected.length() > 0)
            return false;
        return to_select->isEquipped() && !Self->isBrokenEquip(to_select->getEffectiveId());
    }

    const Card *viewAs(const QList<const Card *> &cards) const override
    {
        if (Self->isChained() && cards.isEmpty())
            return nullptr;

        Card *c = Sanguosha->cloneSkillCard(cardName);
        if (c != nullptr) {
            c->addSubcards(cards);
            return c;
        }

        return nullptr;
    }

private:
    QString cardName;
};

class GakungWu : public TriggerSkill
{
public:
    GakungWu(const QString &name, const QString &cardName)
        : TriggerSkill(name)
    {
        events << CardUsed; //TargetSpecifying;
        view_as_skill = new GakungWuVs(name, cardName);
    }

    virtual bool cardMatch(const Card *c) const = 0;

    bool canAddTarget(const CardUseStruct &use) const
    {
        bool flag = false;
        QList<const Player *> ps;
        foreach (ServerPlayer *p, use.to)
            ps << p;
        use.card->setFlags("IgnoreFailed");
        use.card->setFlags("xunshi");
        foreach (ServerPlayer *p, use.from->getRoom()->getAllPlayers()) {
            if (!use.to.contains(p) && use.card->isKindOf("Peach") && p->isWounded() && !use.from->isProhibited(p, use.card, ps)) {
                flag = true;
                break;
            }
            if (!use.to.contains(p) && use.card->targetFilter(ps, p, use.from) && !use.from->isProhibited(p, use.card, ps)) {
                flag = true;
                break;
            }
        }
        use.card->setFlags("-xunshi");
        use.card->setFlags("-IgnoreFailed");

        return flag;
    }

    bool canchain(const Player *p) const
    {
        if (!p->isChained())
            return true;

        foreach (const Card *c, p->getEquips()) {
            const EquipCard *ec = qobject_cast<const EquipCard *>(c->getRealCard());
            if (ec != nullptr && !p->isBrokenEquip(ec->getId()))
                return true;
        }

        return false;
    }

    QStringList extraTargetNames(const CardUseStruct &use) const
    {
        QStringList r;
        QList<const Player *> ps;
        foreach (ServerPlayer *p, use.to)
            ps << p;

        use.card->setFlags("IgnoreFailed");
        use.card->setFlags("xunshi");
        foreach (ServerPlayer *p, use.from->getRoom()->getAllPlayers()) {
            if (!use.to.contains(p) && use.card->targetFilter(ps, p, use.from) && !use.from->isProhibited(p, use.card, ps))
                r << p->objectName();
            else if (!use.to.contains(p) && use.card->isKindOf("Peach") && p->isWounded() && !use.from->isProhibited(p, use.card, ps)) {
                r << p->objectName();
            }
        }
        use.card->setFlags("-xunshi");
        use.card->setFlags("-IgnoreFailed");

        return r;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent /*triggerEvent*/, const Room *room, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> d;
        CardUseStruct use = data.value<CardUseStruct>();
        if (room->getCurrent() == use.from && use.from->isAlive() && use.from->getPhase() != Player::NotActive && use.card != nullptr && cardMatch(use.card) && canAddTarget(use)) {
            foreach (ServerPlayer *p, use.to) {
                if (use.from->getNextAlive() == p || use.from->getLastAlive() == p) {
                    foreach (ServerPlayer *p, room->findPlayersBySkillName(objectName())) {
                        if (canchain(p))
                            d << SkillInvokeDetail(this, p, p);
                    }
                }
            }
        }

        return d;
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        QStringList l = extraTargetNames(use);
        room->setPlayerProperty(invoke->invoker, (objectName() + "availability").toLatin1().constData(), l.join('+'));
        invoke->invoker->tag[objectName()] = data; //for ai
        if (room->askForUseCard(invoke->invoker, "@@" + objectName(), "@" + objectName() + "-invoke", -1, Card::MethodNone, true, objectName()) != nullptr) {
            invoke->targets << invoke->invoker->tag[objectName()].value<ServerPlayer *>();
            invoke->invoker->tag.remove(objectName());
            return true;
        }

        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant &data) const override
    {
        CardUseStruct use = data.value<CardUseStruct>();
        use.to.append(invoke->targets);
        room->sortByActionOrder(use.to);
        data = QVariant::fromValue<CardUseStruct>(use);

        //log notice
        room->sendLog("#InvokeSkill", invoke->invoker, objectName());
        room->notifySkillInvoked(invoke->invoker, objectName());

        foreach (ServerPlayer *p, invoke->targets)
            room->doAnimate(QSanProtocol::S_ANIMATE_INDICATE, invoke->invoker->objectName(), p->objectName());

        LogMessage alog;
        alog.type = "#Kuangwu";
        alog.from = use.from;
        alog.arg2 = use.card->objectName();
        alog.to = invoke->targets;
        alog.arg = objectName();
        room->sendLog(alog);

        return false;
    }
};

class Guwu : public GakungWu
{
public:
    Guwu()
        : GakungWu("guwu", "GuwuCard")
    {
    }

    bool cardMatch(const Card *c) const override
    {
        return c->isNDTrick();
    }
};

MiZhiungHteiCard::MiZhiungHteiCard() = default;

bool MiZhiungHteiCard::targetFilter(const QList<const Player *> &p, const Player *to_select, const Player *Self) const
{
    AllianceFeast *af = new AllianceFeast(Card::NoSuit, 0);
    DELETE_OVER_SCOPE(AllianceFeast, af)
    af->setSkillName(m_skillName);
    return !Self->isProhibited(to_select, af, p);
}

void MiZhiungHteiCard::onUse(Room * /*room*/, const CardUseStruct &card_use) const
{
    AllianceFeast *af = new AllianceFeast(Card::NoSuit, 0);
    af->setSkillName(m_skillName);
    CardUseStruct u = card_use;
    u.card = af;
    card_use.from->tag[m_skillName] = QVariant::fromValue<CardUseStruct>(u);
}

MingheCard::MingheCard()
{
    m_skillName = "minghe";
}

class MiZhiungHteiVs : public ZeroCardViewAsSkill
{
public:
    MiZhiungHteiVs(const QString &name, const QString &cardName)
        : ZeroCardViewAsSkill(name)
        , cardName(cardName)
    {
        response_pattern = "@@" + name;
    }

    const Card *viewAs() const override
    {
        return Sanguosha->cloneSkillCard(cardName);
    }

private:
    QString cardName;
};

// Use Tianxie record (global)
class MiZhiungHtei : public TriggerSkill
{
public:
    MiZhiungHtei(const QString &name, const QString &cardName)
        : TriggerSkill(name)
    {
        events << Damaged << PostCardEffected;
        view_as_skill = new MiZhiungHteiVs(name, cardName);
    }

    virtual void afEffect(Room *room, ServerPlayer *target) const = 0;

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        if (triggerEvent == Damaged) {
            DamageStruct damage = data.value<DamageStruct>();
            if (damage.to->hasSkill(this) && damage.to->isAlive()) {
                AllianceFeast *af = new AllianceFeast(Card::NoSuit, 0);
                DELETE_OVER_SCOPE(AllianceFeast, af)
                if (af->isAvailable(damage.to))
                    return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, damage.to, damage.to);
            }
        } else {
            CardEffectStruct effect = data.value<CardEffectStruct>();
            if (effect.card != nullptr && effect.card->isKindOf("AllianceFeast") && effect.card->getSkillName() == objectName() && effect.from != nullptr
                && effect.card->hasFlag("tianxieEffected_" + effect.to->objectName()) && effect.to->getHp() > effect.from->getHp())
                return QList<SkillInvokeDetail>() << SkillInvokeDetail(this, effect.from, effect.from, effect.to, true, nullptr, false);
        }

        return {};
    }

    bool cost(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (triggerEvent == Damaged)
            return room->askForUseCard(invoke->invoker, "@@" + objectName(), "@" + objectName() + "-invoke", -1, Card::MethodUse, true, objectName()) != nullptr;
        else
            return true;
    }

    bool effect(TriggerEvent triggerEvent, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (triggerEvent == Damaged) {
            CardUseStruct use = invoke->invoker->tag[objectName()].value<CardUseStruct>();
            room->useCard(use);
        } else
            afEffect(room, invoke->targets.first());

        return false;
    }
};

class Minghe : public MiZhiungHtei
{
public:
    Minghe()
        : MiZhiungHtei("minghe", "MingheCard")
    {
    }

    void afEffect(Room *room, ServerPlayer *target) const override
    {
        LogMessage l;
        l.type = "#minghe";
        l.from = target;
        room->sendLog(l);
        room->setPlayerCardLimitation(target, "use", ".", objectName(), true);
    }
};

KuangwuCard::KuangwuCard()
{
    m_skillName = "kuangwu";
}

class Kuangwu : public GakungWu
{
public:
    Kuangwu()
        : GakungWu("kuangwu", "KuangwuCard")
    {
    }

    bool cardMatch(const Card *c) const override
    {
        return c->isKindOf("BasicCard");
    }
};

ZhutiCard::ZhutiCard()
{
    m_skillName = "zhuti";
}

class Zhuti : public MiZhiungHtei
{
public:
    Zhuti()
        : MiZhiungHtei("zhuti", "ZhutiCard")
    {
    }

    void afEffect(Room *room, ServerPlayer *target) const override
    {
        room->loseHp(target);
    }
};

HuazhaoCard::HuazhaoCard()
{
    will_throw = false;
    handling_method = Card::MethodNone;
    target_fixed = true;
}

void HuazhaoCard::use(Room * /*room*/, const CardUseStruct &card_use) const
{
    ServerPlayer *source = card_use.from;

    source->tag["huazhaoid"] = getEffectiveId();
}

class HuazhaoVS : public OneCardViewAsSkill
{
public:
    HuazhaoVS()
        : OneCardViewAsSkill("huazhao")
    {
        response_pattern = "@@huazhao";
        filter_pattern = ".|.|.|spring";
        expand_pile = "spring";
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        HuazhaoCard *c = new HuazhaoCard;
        c->addSubcard(originalCard);
        return c;
    }
};

class Huazhao : public TriggerSkill
{
public:
    Huazhao()
        : TriggerSkill("huazhao")
    {
        events << AfterDrawInitialCards << EventPhaseStart;
        view_as_skill = new HuazhaoVS;
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        QList<SkillInvokeDetail> r;

        ServerPlayer *target = nullptr;
        if (triggerEvent == AfterDrawInitialCards) {
            DrawNCardsStruct st = data.value<DrawNCardsStruct>();
            if (st.isInitial)
                target = st.player;
        } else {
            ServerPlayer *player = data.value<ServerPlayer *>();
            if (player->getPhase() == Player::Start)
                target = player;
        }

        if (target != nullptr && target->isAlive() && target->hasSkill(this))
            r << SkillInvokeDetail(this, target, target);

        return r;
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (invoke->invoker->getPile("spring").isEmpty()) {
            if (invoke->invoker->askForSkillInvoke(this))
                return true;
        } else {
            if (room->askForUseCard(invoke->invoker, "@@huazhao", "@huazhao", -1, Card::MethodNone, true, objectName()) != nullptr)
                return true;
        }

        return false;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        if (invoke->invoker->getPile("spring").isEmpty()) {
            invoke->invoker->addToPile("spring", room->getNCards(4));
        } else {
            bool ok = false;
            int id = invoke->invoker->tag["huazhaoid"].toInt(&ok);
            const Card *card = Sanguosha->getCard(id);
            if (ok && card != nullptr)
                invoke->invoker->obtainCard(card, false);

            invoke->invoker->tag.remove("huazhaoid");
        }

        return false;
    }
};

ChuntengCard::ChuntengCard()
{
    will_throw = false;
    handling_method = Card::MethodNone;
}

void ChuntengCard::onEffect(const CardEffectStruct &effect) const
{
    CardMoveReason r(CardMoveReason::S_REASON_GIVE, effect.from->objectName(), effect.to->objectName(), "chunteng", QString());
    Room *room = effect.from->getRoom();
    room->obtainCard(effect.to, this, r, false);

    if (room->askForSkillInvoke(effect.to, "chunteng_discard", QVariant::fromValue<CardEffectStruct>(effect), "weiMaoYaoJiaPromptZiFuChuanAAAAA:" + effect.from->objectName())) {
        DummyCard d;
        d.addSubcards(effect.from->getPile("spring"));
        CardMoveReason r2(CardMoveReason::S_REASON_PUT, effect.to->objectName(), QString(), "chunteng", QString());
        room->throwCard(&d, r2, nullptr);
    }
}

class ChuntengVS : public OneCardViewAsSkill
{
public:
    ChuntengVS()
        : OneCardViewAsSkill("chunteng")
    {
        expand_pile = "spring";
        response_pattern = "@@chunteng";
    }

    bool viewFilter(const Card *to_select) const override
    {
        return Self->getPile("spring").contains(to_select->getId());
    }

    const Card *viewAs(const Card *originalCard) const override
    {
        Card *c = new ChuntengCard;
        c->addSubcard(originalCard);

        return c;
    }
};

class Chunteng : public TriggerSkill
{
public:
    Chunteng()
        : TriggerSkill("chunteng")
    {
        events << CardUsed << CardResponded;
        view_as_skill = new ChuntengVS;
        related_pile = "spring";
    }

    QList<SkillInvokeDetail> triggerable(TriggerEvent triggerEvent, const Room * /*room*/, const QVariant &data) const override
    {
        CardUseStruct u;

        if (triggerEvent == CardUsed) {
            u = data.value<CardUseStruct>();
        } else if (triggerEvent == CardResponded) {
            CardResponseStruct resp = data.value<CardResponseStruct>();
            u.card = resp.m_card;
            u.from = resp.m_from;
            u.to << resp.m_who;
        }

        if (u.card != nullptr && u.from != nullptr && u.from->isAlive() && u.from->hasSkill(this) && !u.from->getPile("spring").isEmpty()) {
            QList<int> ids = u.from->getPile("spring");
            foreach (int id, ids) {
                const Card *c = Sanguosha->getCard(id);
                if (c->getSuit() == u.card->getSuit()) {
                    SkillInvokeDetail d(this, u.from, u.from);
                    d.tag["u"] = QVariant::fromValue(u);
                    return {d};
                }
            }
        }

        return {};
    }

    bool cost(TriggerEvent /*triggerEvent*/, Room *room, QSharedPointer<SkillInvokeDetail> invoke, QVariant & /*data*/) const override
    {
        invoke->invoker->tag["chunteng_use"] = invoke->tag["u"];
        return room->askForUseCard(invoke->invoker, "@@chunteng", "@chunteng2", -1, Card::MethodNone, true, objectName()) != nullptr;
    }

    bool effect(TriggerEvent /*triggerEvent*/, Room * /*room*/, QSharedPointer<SkillInvokeDetail> /*invoke*/, QVariant & /*data*/) const override
    {
        return false;
    }
};

TH16Package::TH16Package()
    : Package("th16")
{
    General *okina = new General(this, "okina$", "tkz", 4);
    okina->addSkill(new Mishen);
    okina->addSkill(new Liji);
    okina->addSkill(new Houguang);

    General *satono = new General(this, "satono", "tkz", 3);
    satono->addSkill(new Guwu);
    satono->addSkill(new Minghe);

    General *mai = new General(this, "mai", "tkz", 3);
    mai->addSkill(new Kuangwu);
    mai->addSkill(new Zhuti);

    General *narumi = new General(this, "narumi", "tkz");
    narumi->addSkill(new Puti);
    narumi->addSkill(new Zangfa);

    General *aun = new General(this, "aun", "tkz", 3);
    aun->addSkill(new Xunfo);
    aun->addSkill(new Zhenshe);

    General *nemuno = new General(this, "nemuno", "tkz", 4);
    nemuno->addSkill(new Shengyu);
    nemuno->addSkill(new Modao);

    General *eternity = new General(this, "eternity", "tkz", 3);
    eternity->addSkill(new Diexing);
    eternity->addSkill(new Linsa);

    General *okinasp = new General(this, "okina_sp", "tkz");
    okinasp->addSkill(new Menfei);
    okinasp->addSkill(new Houhu);

    General *lili = new General(this, "lilywhite_sp", "tkz");
    lili->addSkill(new Chunteng);
    lili->addSkill(new Huazhao);

    addMetaObject<MishenCard>();
    addMetaObject<LijiCard>();
    addMetaObject<MenfeiCard>();
    addMetaObject<HuazhaoCard>();
    addMetaObject<ChuntengCard>();
    //addMetaObject<LinsaCard>();
    addMetaObject<GuwuCard>();
    addMetaObject<MingheCard>();
    addMetaObject<KuangwuCard>();
    addMetaObject<ZhutiCard>();
}

ADD_PACKAGE(TH16)
