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

// AI test mode: one JSON file names the mode / seats / generals / HP / hand / equip / judge / marks,
// lays the scene out at the start and then runs the AI as usual. Design notes: workspace/ai-test-mode/DESIGN.md
class AITest
{
public:
        // One specified card: an empty suit means any suit and rank, take a copy of the name at random
    struct CardSpec
    {
        QString name;
        QString suit;
        int number = 0;
        int count = 1;
                // Judge area only: which delayed trick it is treated as when it is not one itself
        QString as;
                // Hand only: shown from the start (still counted in hand, but visible to every player)
        bool shown = false;
                // Equip only: enters the equip area broken
        bool broken = false;
    };

    struct Seat
    {
        QString controller; // human / ai: only takes effect when seats are locked
        QString role;       // lord / loyalist / rebel / renegade; empty keeps the mode's seat-order deal
        QString general;
        QString general2;
        int hp = -1;
        int maxHp = -1;
        int minHp = -1;
        bool drawEnabled = true;
        int resumeRound = -1;
                // Hand: count = -1 means not set (4 by default); when set it is an exact count
        int handCount = -1;
        QList<CardSpec> handSpec;
        QList<CardSpec> equips;
        QList<CardSpec> judge;
                // Mark cards (cards on the general card): pile name -> card list; an empty name means "random cards", count = how many
        QMap<QString, QList<CardSpec> > piles;
        QMap<QString, int> marks;
        QStringList flags;
        QStringList x; // hidden general cards of anyun-type generals
                // Chained when the scene starts; stays until something resets it
        bool chained = false;
    };

    static AITest *instance();

    bool load(const QString &path, QString *error = nullptr);
    bool isLoaded() const { return loaded; }
    int seatCount() const { return seats.size(); }
    QString path() const { return scenePath; }
    QString summary() const { return sceneSummary; }

        // The real game mode the scene uses ("08p" / "hegemony_05" / "03_1v2" / "04_2v2")
    QString roomMode() const { return modeKey; }

        // Whether this seat picks its general at random (no preset general) - handled by the normal choosing flow
    bool isSeatRandom(int index) const;
        // This seat is configured as a bot
    bool isSeatAI(int index) const;
        // This seat has a preset general
    QString seatGeneral(int index) const;
        // The second preset general (double-general mode); empty when that slot is still random
    QString seatGeneral2(int index) const;

        // Place humans/bots on the configured seats by controller (called in prepareForStart, before choosing generals).
        // Does nothing when seat locking is off; the caller leaves seats random.
    void arrangeSeats(Room *room) const;
        // Config row -> real player, indexed by seats. With locked seats this is the seat order;
        // unlocked seats are shuffled, so map humans/bots onto the human / ai rows by the Control column
        // to keep the presets (general, hand) following the player instead of the seat number.
        // The row order frozen by rememberSeatOrder wins once role mode rotates the lord to seat 1.
    QList<ServerPlayer *> playersForSeats(Room *room) const;
        // Freeze the config row -> player mapping right after the seats are arranged (called in prepareForStart
        // before roles are dealt), so the role-mode lord rotation does not shift the rows onto other players
    void rememberSeatOrder(Room *room) const;
        // Whether seat locking is on: an explicit lockSeats wins; without it, one controller entry turns it on
    bool isSeatLocked() const { return seatLocked; }
        // Reset the random sequence from seed (keep system randomness when seed == 0)
    void reseed() const;
        // Write role mode / hegemony options into Config (called before the game starts)
    void applyOptions() const;
        // Per-seat roles from the scene: seats with a role keep it, the rest take the remaining roles
        // in seat order. Returns a list aligned with the room's player order; roles is the mode's role list.
    QStringList seatRoles(Room *room, const QStringList &roles) const;
        // Choose generals (called before startGame; skills are attached in preparePlayers from the final generals)
    void applyGenerals(Room *room) const;
        // Lay out the scene (called after the opening deal, triggered by AITestSetupSkill)
    void applyScene(Room *room) const;

        // Attach the two test TriggerSkills to the room thread
    void installSkills(Room *room);

        // Draw limit: whether a player should stop drawing in the current turn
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
    // Top of the draw pile in draw order: the first entry is drawn first (scenario field "drawPileTop")
    QList<CardSpec> drawPileTop;

    int takeCardFromPile(Room *room, const QString &name, QStringList *missing, QSet<int> *exclude = nullptr) const;
    int takeCardFromPile(Room *room, const CardSpec &spec, QStringList *missing, QSet<int> *exclude = nullptr) const;
};

#endif // AITEST_H
