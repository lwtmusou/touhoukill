#ifndef _HOTKEYS_H
#define _HOTKEYS_H

#include <QKeySequence>
#include <QList>
#include <QString>

// Central registry of every rebindable in-game hotkey.
//
// The bindings used to be hard coded in RoomScene::keyPressEvent. They are
// stored in the game settings so the configuration dialog can list and change
// them. Actions keep their own id string, which is what gets written to the
// settings file, so renaming an enum value never loses a user binding.
namespace Hotkeys {

enum Action {
    NoAction = -1,

    // Play pane controls
    PaneOk = 0,
    PaneCancel,
    PaneDiscard,
    CardPrev,
    CardNext,
    CardPrevFast,
    CardNextFast,
    ShowDistance,

    // Quick card selection
    SelectSlash,
    SelectJink,
    SelectPeach,
    SelectAnaleptic,
    SelectEquip,
    SelectWeapon,
    SelectArmor,
    SelectHorse,
    SelectTrick,
    SelectAoe,
    SelectNullification,
    SelectSnatch,
    SelectDismantlement,
    SelectDuel,
    SelectLightning,
    SelectIndulgence,
    SelectSupplyShortage,

    // Interface actions
    ChooseSkill,
    SortCards,
    ReverseSelection,
    AdjustItems,
    PauseGame,
    AddRobot,
    FillRobots,
    ToggleChat,

    // Seat targeting (0 is the local player, 1..n are seats)
    Target0,
    Target1,
    Target2,
    Target3,
    Target4,
    Target5,
    Target6,
    Target7,
    Target8,
    Target9,

    // Equipped card slots
    Equip1,
    Equip2,
    Equip3,
    Equip4,

    // Spectating
    SpectatePrev,
    SpectateNext,

    ActionCount
};

// Grouping used by the configuration dialog.
int groupCount();
QString groupName(int group);
QList<Action> groupActions(int group);

QString actionId(Action action);
QString actionName(Action action);

QKeySequence defaultKey(Action action);
QKeySequence key(Action action);
void setKey(Action action, const QKeySequence &sequence);

void resetToDefaults();
void load();
void save();

// Resolves a key press to an action. Bindings without modifiers win over
// nothing else, but an exact modifier match always takes precedence, so
// Ctrl+F7 and F7 can both be bound at the same time.
Action actionForKey(int key, int modifiers);

// Name of the action already bound to this exact key combination, or an empty
// string when the combination is free.
QString conflictOf(Action action, const QKeySequence &sequence);

} // namespace Hotkeys

#endif
