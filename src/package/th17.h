#ifndef THKILL_TH17_H
#define THKILL_TH17_H

#include "card.h"
#include "package.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

class LunniCard : public SkillCard
{
    Q_OBJECT

public:
    Q_INVOKABLE LunniCard();

    void onUse(Room *room, const CardUseStruct &card_use) const override;
    void onEffect(const CardEffectStruct &effect) const override;
};

class JunzhenCard : public SkillCard
{
    Q_OBJECT

public:
    Q_INVOKABLE JunzhenCard();

    bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const override;
    bool targetFixed(const Player *Self) const override;
    void onUse(Room *room, const CardUseStruct &card_use) const override;
    void use(Room *room, const CardUseStruct &card_use) const override;

    bool feasible(const Player *Self, const Player *target) const;
};

class LiaoguCard : public SkillCard
{
    Q_OBJECT

public:
    Q_INVOKABLE LiaoguCard();

    bool targetFixed(const Player *Self) const override;
    bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const override;
    bool targetsFeasible(const QList<const Player *> &targets, const Player *Self) const override;

    void use(Room *room, const CardUseStruct &card_use) const override;
};

class WeiyiCard : public SkillCard
{
    Q_OBJECT

public:
    Q_INVOKABLE WeiyiCard();

    bool targetsFeasible(const QList<const Player *> &targets, const Player *Self) const override;
    bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const override;
    void use(Room *room, const CardUseStruct &card_use) const override;
};

class YucanSelectCard : public SkillCard
{
    Q_OBJECT

public:
    Q_INVOKABLE YucanSelectCard();

public:
    bool targetsFeasible(const QList<const Player *> &targets, const Player *Self) const override;
    bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self, int &maxVotes) const override;
    void onUse(Room *room, const CardUseStruct &card_use) const override;

    bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const override;
};

class YucanCard : public SkillCard
{
    Q_OBJECT

public:
    Q_INVOKABLE YucanCard();

    // Card interface

    QList<int> do_yucan(Room *room, ServerPlayer *eat) const;

    bool targetsFeasible(const QList<const Player *> &targets, const Player *Self) const override;
    bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const override;
    const Card *validate(CardUseStruct &cardUse) const override;
    const Card *validateInResponse(ServerPlayer *user) const override;
};

class YucanDialog : public QDialog
{
    Q_OBJECT

public:
    static YucanDialog *getInstance();

public slots:
    void popup();
    void selectCard(QAbstractButton *button);

private:
    explicit YucanDialog();

    QVBoxLayout *create();
    QAbstractButton *createButton(const Card *card);
    QButtonGroup *group;
    QHash<QString, const Card *> map;

    static QString object_name;

signals:
    void onButtonClick();
};

class HuiranCard : public SkillCard
{
    Q_OBJECT

public:
    Q_INVOKABLE HuiranCard();

    bool targetFilter(const QList<const Player *> &targets, const Player *to_select, const Player *Self) const override;
    void onUse(Room *room, const CardUseStruct &card_use) const override;
};

class TH17Package : public Package
{
    Q_OBJECT

public:
    TH17Package();
};

#endif // TH16_H
