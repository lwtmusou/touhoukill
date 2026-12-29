#ifndef _WRAPPED_CARD_H
#define _WRAPPED_CARD_H

#include "card.h"

// This is a wrapper class around a card. Each card id should have one and only one WrappedCard
// copy in each room after game initialization is done. Each room's WrappedCards are isolated,
// but inside the room they are shared and synced between server/client.
//
// WrappedCard's internal card is only intended to provide CardEffect (the card face). The suit,
// number should not be modified to refelct the updated suit/number of WrappedCard. The modified
// suit/number/flags/... are maintained in WrappedCard's own member variables.
//
// All WrappedCard's member function that takes a Card as parameter will take over the Card passed
// in, meaning that the caller is responsible for allocating the memory, but WrappedCard is responsible
// for destroying it. No caller should ever delete any card that has been passed in to any member function
// of WrappedCard that takes Card * as parameter (unless the parameter is (const Card *)).
//
// WrappedCard should never have any subcard!!! It's a concrete, single piece card in the room no matter when.

class WrappedCard : public Card
{
    Q_OBJECT

public:
    Q_INVOKABLE explicit WrappedCard(Card *card);
    ~WrappedCard() override;

    inline void setId(int id) override
    {
        m_id = id;
        Q_ASSERT(m_card != nullptr);
        m_card->setId(id);
    }

    inline void setNumber(int number) override
    {
        m_number = number;
        Q_ASSERT(m_card != nullptr);
        m_card->setNumber(number);
    }

    inline void setSuit(Suit suit) override
    {
        m_suit = suit;
        Q_ASSERT(m_card != nullptr);
        m_card->setSuit(suit);
    }

    inline void setSkillName(const QString &skillName) override
    {
        m_skillName = skillName;
        Q_ASSERT(m_card != nullptr);
        m_card->setSkillName(skillName);
    }

    // Set the internal card to be the new card, update everything related
    // to CardEffect including objectName.
    void takeOver(Card *card);
    void copyEverythingFrom(Card *card);
    void setModified(bool modified)
    {
        m_isModified = modified;
    }

    // Inherited member functions
    inline void onNullified(ServerPlayer *target) const override
    {
        Q_ASSERT(m_card != nullptr);
        m_card->onNullified(target);
    }
    inline bool isModified() const override
    {
        return m_isModified;
    }
    inline QString getClassName() const override
    {
        Q_ASSERT(m_card != nullptr);
        Q_ASSERT(m_card->metaObject() != nullptr);
        return m_card->getClassName();
    }

    inline const Card *getRealCard() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card;
    }

    inline bool isMute() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->isMute();
    }

    inline bool willThrow() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->willThrow();
    }

    inline bool canRecast() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->canRecast();
    }

    inline bool canDamage() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->canDamage();
    }

    inline bool canRecover() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->canRecover();
    }

    inline Card::HandlingMethod getHandlingMethod() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->getHandlingMethod();
    }

    inline bool hasPreAction() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->hasPreAction();
    }

    inline bool hasPostAction() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->hasPostAction();
    }

    inline bool hasEffectValue() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->hasEffectValue();
    }

    inline QString getPackage() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->getPackage();
    }

    inline bool isVirtualCard() const override
    {
        return false;
    }
    //inline virtual bool isEquipped() const{ return m_card->isEquipped(); }
    inline QString getCommonEffectName() const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->getCommonEffectName();
    }

    inline bool matchTypeOrName(const QString &pattern) const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->matchTypeOrName(pattern);
    }

    void setFlags(const QString &flag) const override;
    inline void addSubcard(int /*card_id*/) override
    {
        Q_ASSERT(false);
    }
    inline void addSubcard(const Card * /*card*/) override
    {
        Q_ASSERT(false);
    }
    inline void addSubcards(const QList<const Card *> & /*cards*/) override
    {
        Q_ASSERT(false);
    }
    inline void addSubcards(const QList<int> & /*subcards_list*/) override
    {
        Q_ASSERT(false);
    }
    // inline virtual QList<int> getSubcards() const;
    // inline virtual void clearSubcards();
    // inline virtual QString subcardString() const;
    // inline virtual int subcardsLength() const;

    inline QString getType() const override
    {
        return m_card->getType();
    }
    inline QString getSubtype() const override
    {
        return m_card->getSubtype();
    }
    inline CardType getTypeId() const override
    {
        return m_card->getTypeId();
    }
    inline QString toString(bool hidden = false) const override
    {
        Q_UNUSED(hidden)
        return QString::number(m_id);
    }
    inline bool isNDTrick() const override
    {
        return m_card->isNDTrick();
    }

    // card target selection
    inline bool targetFixed(const Player *Self) const override
    {
        return m_card->targetFixed(Self);
    }
    inline bool targetsFeasible(const QList<const Player *> &targets, const Player *Self) const override
    {
        return m_card->targetsFeasible(targets, Self);
    }

    // @todo: the following two functions should be merged into one.
    inline bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const override
    {
        return m_card->targetFilter(targets, to_select, Self);
    }

    inline bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self, int &maxVotes) const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->targetFilter(targets, to_select, Self, maxVotes);
    }

    inline bool isAvailable(const Player *player) const override
    {
        return m_card->isAvailable(player);
    }

    inline const Card *validate(CardUseStruct &cardUse) const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->validate(cardUse);
    }

    inline const Card *validateInResponse(ServerPlayer *user) const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->validateInResponse(user);
    }

    inline void doPreAction(Room *room, const CardUseStruct &cardUse) const override
    {
        Q_ASSERT(m_card != nullptr);
        m_card->doPreAction(room, cardUse);
    }

    inline void doPostAction(Room *room, const CardUseStruct &cardUse) const override
    {
        Q_ASSERT(m_card != nullptr);
        m_card->doPostAction(room, cardUse);
    }

    inline void onUse(Room *room, const CardUseStruct &cardUse) const override
    {
        Q_ASSERT(m_card != nullptr);
        m_card->onUse(room, cardUse);
    }

    inline void use(Room *room, const CardUseStruct &card_use) const override
    {
        Q_ASSERT(m_card != nullptr);
        m_card->use(room, card_use);
    }

    inline void onEffect(const CardEffectStruct &effect) const override
    {
        Q_ASSERT(m_card != nullptr);
        m_card->onEffect(effect);
    }

    inline bool isCancelable(const CardEffectStruct &effect) const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->isCancelable(effect);
    }

    inline bool isKindOf(const char *cardType) const override
    {
        Q_ASSERT(m_card != nullptr);
        return m_card->isKindOf(cardType);
    }

protected:
    Card *m_card;
    mutable bool m_isModified;
};

#endif
