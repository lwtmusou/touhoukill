#include "testcards.h"
#include "card.h"
#include "engine.h"

#include <QStringList>

static const QStringList &testCardSourcePackages()
{
    static const QStringList packages = QStringList() << "standard_cards"
                                                      << "standard_ex_cards"
                                                      << "maneuvering"
                                                      << "wash_out";
    return packages;
}

TestCardPackage::TestCardPackage()
    : Package("test_cards", Package::CardPack)
{
}

void TestCardPackage::populateCards()
{
    const QStringList &sources = testCardSourcePackages();
    QList<Card *> source_cards;
    for (int i = 0; i < Sanguosha->getCardCount(); ++i) {
        Card *card = const_cast<Card *>(Sanguosha->getEngineCard(i));
        if (card != nullptr && sources.contains(card->getPackage()))
            source_cards << card;
    }

    foreach (Card *card, source_cards) {
        Card *copy = Card::Clone(card);
        if (copy == nullptr) {
            qWarning("Failed to clone card %s for test_cards", qPrintable(card->objectName()));
            continue;
        }
        copy->clearSubcards();
        copy->setParent(this);
    }
}

ADD_PACKAGE(TestCard)
