#include "hotkeys.h"
#include "settings.h"

#include <QCoreApplication>
#include <QHash>

namespace {

struct Entry {
    Hotkeys::Action action;
    const char *id;
    const char *name;
    int key;
    int modifiers;
};

// Defaults mirror RoomScene::keyPressEvent before the bindings became
// configurable. Do not reorder: the enum in hotkeys.h drives the dialog layout.
const Entry kEntries[] = {
    { Hotkeys::PaneOk, "pane_ok", "Confirm", Qt::Key_Return, Qt::NoModifier },
    { Hotkeys::PaneCancel, "pane_cancel", "Cancel", Qt::Key_Escape, Qt::NoModifier },
    { Hotkeys::PaneDiscard, "pane_discard", "Discard", Qt::Key_Space, Qt::NoModifier },
    { Hotkeys::CardPrev, "card_prev", "Previous card", Qt::Key_Left, Qt::NoModifier },
    { Hotkeys::CardNext, "card_next", "Next card", Qt::Key_Right, Qt::NoModifier },
    { Hotkeys::CardPrevFast, "card_prev_fast", "Previous card quickly", Qt::Key_Left, Qt::ControlModifier },
    { Hotkeys::CardNextFast, "card_next_fast", "Next card quickly", Qt::Key_Right, Qt::ControlModifier },
    { Hotkeys::ShowDistance, "show_distance", "Show distance", Qt::Key_D, Qt::NoModifier },

    { Hotkeys::SelectSlash, "select_slash", "Select Slash", Qt::Key_S, Qt::NoModifier },
    { Hotkeys::SelectJink, "select_jink", "Select Jink", Qt::Key_J, Qt::NoModifier },
    { Hotkeys::SelectPeach, "select_peach", "Select Peach", Qt::Key_P, Qt::NoModifier },
    { Hotkeys::SelectAnaleptic, "select_analeptic", "Select Analeptic", Qt::Key_O, Qt::NoModifier },
    { Hotkeys::SelectEquip, "select_equip", "Select Equipments", Qt::Key_E, Qt::NoModifier },
    { Hotkeys::SelectWeapon, "select_weapon", "Select Weapon", Qt::Key_W, Qt::NoModifier },
    { Hotkeys::SelectArmor, "select_armor", "Select Armor", Qt::Key_F, Qt::NoModifier },
    { Hotkeys::SelectHorse, "select_horse", "Select Horses", Qt::Key_H, Qt::NoModifier },
    { Hotkeys::SelectTrick, "select_trick", "Select Tricks", Qt::Key_T, Qt::NoModifier },
    { Hotkeys::SelectAoe, "select_aoe", "Select AOE Tricks", Qt::Key_A, Qt::NoModifier },
    { Hotkeys::SelectNullification, "select_nullification", "Select Nullification", Qt::Key_N, Qt::NoModifier },
    { Hotkeys::SelectSnatch, "select_snatch", "Select Snatch", Qt::Key_Q, Qt::NoModifier },
    { Hotkeys::SelectDismantlement, "select_dismantlement", "Select Dismantlement", Qt::Key_C, Qt::NoModifier },
    { Hotkeys::SelectDuel, "select_duel", "Select Duel", Qt::Key_U, Qt::NoModifier },
    { Hotkeys::SelectLightning, "select_lightning", "Select Lightning", Qt::Key_L, Qt::NoModifier },
    { Hotkeys::SelectIndulgence, "select_indulgence", "Select Indulgence", Qt::Key_I, Qt::NoModifier },
    { Hotkeys::SelectSupplyShortage, "select_supply_shortage", "Select Supply Shortage", Qt::Key_B, Qt::NoModifier },

    { Hotkeys::ChooseSkill, "choose_skill", "Choose skill", Qt::Key_F2, Qt::NoModifier },
    { Hotkeys::SortCards, "sort_cards", "Start sorting", Qt::Key_F3, Qt::NoModifier },
    { Hotkeys::ReverseSelection, "reverse_selection", "Reverse selection", Qt::Key_F4, Qt::NoModifier },
    { Hotkeys::AdjustItems, "adjust_items", "Arrange items", Qt::Key_F5, Qt::NoModifier },
    { Hotkeys::PauseGame, "pause_game", "Pause game", Qt::Key_F6, Qt::NoModifier },
    { Hotkeys::AddRobot, "add_robot", "Add a robot", Qt::Key_F7, Qt::NoModifier },
    { Hotkeys::FillRobots, "fill_robots", "Fill with robots", Qt::Key_F7, Qt::ControlModifier },
    { Hotkeys::ToggleChat, "toggle_chat", "Toggle chat box", Qt::Key_F8, Qt::NoModifier },

    { Hotkeys::Target0, "target_0", "Select the local player", Qt::Key_0, Qt::NoModifier },
    { Hotkeys::Target1, "target_1", "Select seat 1", Qt::Key_1, Qt::NoModifier },
    { Hotkeys::Target2, "target_2", "Select seat 2", Qt::Key_2, Qt::NoModifier },
    { Hotkeys::Target3, "target_3", "Select seat 3", Qt::Key_3, Qt::NoModifier },
    { Hotkeys::Target4, "target_4", "Select seat 4", Qt::Key_4, Qt::NoModifier },
    { Hotkeys::Target5, "target_5", "Select seat 5", Qt::Key_5, Qt::NoModifier },
    { Hotkeys::Target6, "target_6", "Select seat 6", Qt::Key_6, Qt::NoModifier },
    { Hotkeys::Target7, "target_7", "Select seat 7", Qt::Key_7, Qt::NoModifier },
    { Hotkeys::Target8, "target_8", "Select seat 8", Qt::Key_8, Qt::NoModifier },
    { Hotkeys::Target9, "target_9", "Select seat 9", Qt::Key_9, Qt::NoModifier },

    { Hotkeys::Equip1, "equip_1", "Select equipment 1", Qt::Key_1, Qt::AltModifier },
    { Hotkeys::Equip2, "equip_2", "Select equipment 2", Qt::Key_2, Qt::AltModifier },
    { Hotkeys::Equip3, "equip_3", "Select equipment 3", Qt::Key_3, Qt::AltModifier },
    { Hotkeys::Equip4, "equip_4", "Select equipment 4", Qt::Key_4, Qt::AltModifier },

    { Hotkeys::SpectatePrev, "spectate_prev", "Previous spectate target", Qt::Key_BracketLeft, Qt::NoModifier },
    { Hotkeys::SpectateNext, "spectate_next", "Next spectate target", Qt::Key_BracketRight, Qt::NoModifier },
};

const int kEntryCount = int(sizeof(kEntries) / sizeof(kEntries[0]));

// Kept in sync with the enum ranges in hotkeys.h.
const char *kGroupNames[] = {
    "Play pane",
    "Quick card selection",
    "Interface",
    "Seat targeting",
    "Equipment slots",
    "Spectating",
};
const int kGroupCount = int(sizeof(kGroupNames) / sizeof(kGroupNames[0]));

struct GroupRange {
    Hotkeys::Action first;
    Hotkeys::Action last;
};

const GroupRange kGroupRanges[] = {
    { Hotkeys::PaneOk, Hotkeys::ShowDistance },
    { Hotkeys::SelectSlash, Hotkeys::SelectSupplyShortage },
    { Hotkeys::ChooseSkill, Hotkeys::ToggleChat },
    { Hotkeys::Target0, Hotkeys::Target9 },
    { Hotkeys::Equip1, Hotkeys::Equip4 },
    { Hotkeys::SpectatePrev, Hotkeys::SpectateNext },
};

// Only the modifiers a user can actually bind. Qt::KeypadModifier is dropped on
// purpose: otherwise pressing the numeric keypad would never match the digit
// bindings, which used to work because the old switch ignored modifiers.
const int kModifierMask = int(Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier | Qt::MetaModifier);

QHash<int, QKeySequence> &storedKeys()
{
    static QHash<int, QKeySequence> map;
    return map;
}

bool &loaded()
{
    static bool value = false;
    return value;
}

void ensureLoaded()
{
    if (loaded())
        return;
    loaded() = true;

    QHash<int, QKeySequence> &map = storedKeys();
    map.clear();
    for (int i = 0; i < kEntryCount; ++i) {
        const Entry &entry = kEntries[i];
        const QString path = QString("Hotkeys/%1").arg(QLatin1String(entry.id));
        if (!Config.contains(path)) {
            map.insert(entry.action, QKeySequence(entry.key | entry.modifiers));
        } else {
            map.insert(entry.action, QKeySequence::fromString(Config.value(path).toString(),
                                                              QKeySequence::PortableText));
        }
    }
}

const Entry *entryOf(Hotkeys::Action action)
{
    for (int i = 0; i < kEntryCount; ++i) {
        if (kEntries[i].action == action)
            return &kEntries[i];
    }
    return nullptr;
}

} // namespace

int Hotkeys::groupCount()
{
    return kGroupCount;
}

QString Hotkeys::groupName(int group)
{
    if (group < 0 || group >= kGroupCount)
        return QString();
    return QCoreApplication::translate("Hotkeys", kGroupNames[group]);
}

QList<Hotkeys::Action> Hotkeys::groupActions(int group)
{
    QList<Action> actions;
    if (group < 0 || group >= kGroupCount)
        return actions;

    const GroupRange &range = kGroupRanges[group];
    for (int value = int(range.first); value <= int(range.last); ++value)
        actions.append(static_cast<Action>(value));
    return actions;
}

QString Hotkeys::actionId(Action action)
{
    const Entry *entry = entryOf(action);
    return entry == nullptr ? QString() : QLatin1String(entry->id);
}

QString Hotkeys::actionName(Action action)
{
    const Entry *entry = entryOf(action);
    return entry == nullptr ? QString() : QCoreApplication::translate("Hotkeys", entry->name);
}

QKeySequence Hotkeys::defaultKey(Action action)
{
    const Entry *entry = entryOf(action);
    if (entry == nullptr)
        return QKeySequence();
    return QKeySequence(entry->key | entry->modifiers);
}

QKeySequence Hotkeys::key(Action action)
{
    ensureLoaded();
    return storedKeys().value(action);
}

void Hotkeys::setKey(Action action, const QKeySequence &sequence)
{
    ensureLoaded();
    storedKeys().insert(action, sequence);
}

void Hotkeys::resetToDefaults()
{
    loaded() = true; // skip reading the stored values
    QHash<int, QKeySequence> &map = storedKeys();
    map.clear();
    for (int i = 0; i < kEntryCount; ++i)
        map.insert(kEntries[i].action, QKeySequence(kEntries[i].key | kEntries[i].modifiers));
}

void Hotkeys::load()
{
    loaded() = false;
    ensureLoaded();
}

void Hotkeys::save()
{
    ensureLoaded();
    const QHash<int, QKeySequence> &map = storedKeys();
    for (int i = 0; i < kEntryCount; ++i) {
        const Entry &entry = kEntries[i];
        const QString path = QString("Hotkeys/%1").arg(QLatin1String(entry.id));
        Config.setValue(path, map.value(entry.action).toString(QKeySequence::PortableText));
    }
    Config.sync();
}

Hotkeys::Action Hotkeys::actionForKey(int key, int modifiers)
{
    if (key == 0 || key == Qt::Key_unknown)
        return NoAction;

    ensureLoaded();
    const QHash<int, QKeySequence> &map = storedKeys();
    const int pressedModifiers = modifiers & kModifierMask;

    // An exact modifier match wins, so Ctrl+F7 (fill robots) can coexist with
    // plain F7 (add a robot).
    for (int i = 0; i < kEntryCount; ++i) {
        const Action action = kEntries[i].action;
        const QKeySequence sequence = map.value(action);
        if (sequence.isEmpty())
            continue;
        const int combined = sequence[0];
        if ((combined & ~kModifierMask) == key && (combined & kModifierMask) == pressedModifiers)
            return action;
    }

    // Bindings without modifiers ignore the pressed modifiers, which reproduces
    // the historical behaviour (Shift+S selected a Slash as well).
    for (int i = 0; i < kEntryCount; ++i) {
        const Action action = kEntries[i].action;
        const QKeySequence sequence = map.value(action);
        if (sequence.isEmpty())
            continue;
        const int combined = sequence[0];
        if ((combined & ~kModifierMask) == key && (combined & kModifierMask) == 0)
            return action;
    }

    return NoAction;
}

QString Hotkeys::conflictOf(Action action, const QKeySequence &sequence)
{
    if (sequence.isEmpty())
        return QString();

    ensureLoaded();
    const int combined = sequence[0];
    const QHash<int, QKeySequence> &map = storedKeys();

    for (int i = 0; i < kEntryCount; ++i) {
        const Action other = kEntries[i].action;
        if (other == action)
            continue;
        const QKeySequence candidate = map.value(other);
        if (candidate.isEmpty())
            continue;
        if (candidate[0] == combined)
            return actionName(other);
    }

    return QString();
}
