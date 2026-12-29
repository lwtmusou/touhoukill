#ifndef _TESTCARDS_H
#define _TESTCARDS_H

#include "package.h"

// Experimental card pack: a copy of every physical card from the four
// regular card packs, with a few cards using different use conditions.
class TestCardPackage : public Package
{
    Q_OBJECT

public:
    TestCardPackage();

    // Clone cards from the regular card packs into this package. Called by
    // Engine::addPackage after the source packages have been loaded.
    void populateCards();
};

#endif
