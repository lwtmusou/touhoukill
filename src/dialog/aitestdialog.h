#ifndef AITESTDIALOG_H
#define AITESTDIALOG_H

#include <QDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QSet>
#include <QStringList>
#include <QVector>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QPushButton;
class QShowEvent;
class QSpinBox;
class QTableWidget;
class QVBoxLayout;

// Mark cards: cards of one pile. An empty cards list means "count cards at random", non-empty means exact
struct AITestPileSpec
{
    QJsonArray cards;
    int count = 1;
};

// Setup entry of the "custom test" mode: edit the seat scene visually instead of writing JSON by hand
class AITestDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AITestDialog(QWidget *parent = nullptr);
    static AITestDialog *getInstance(QWidget *parent = nullptr);

        // The server settings page owns the switch; the table splits the general column in two
        // only while double generals are on
    void setDoubleGeneral(bool on);
        // Card packages unticked in the server dialog; the card pickers only offer cards from the ticked packs
    void setCardPackageBanList(const QStringList &banned_packages);

        // Directory holding presets and custom scenes
    static QString sceneDir();

protected:
        // Right-click a general in the combo box to delete a remembered one (random / chosen cannot be deleted)
    bool eventFilter(QObject *watched, QEvent *event) override;
        // Every open starts from a fresh "all random" scene
    void showEvent(QShowEvent *event) override;

private slots:
    void loadPreset(int index);
    void reloadPresets();
    void onModeChanged(int index);
    void setSeatCount(int count);
    void addSeat();
    void removeSeat();
    void moveSeatUp();
    void moveSeatDown();
    void onGeneralChanged(int row, int comboIndex);
    void saveAs();
    void importScene();
    void deletePreset();
    void apply();
    void refreshSummary();

private:
    struct SeatRow
    {
        QComboBox *controller = nullptr;
        QComboBox *role = nullptr;
        QComboBox *general = nullptr;
        QComboBox *general2 = nullptr;
        QSpinBox *hp = nullptr;
        QSpinBox *maxHp = nullptr;
        QSpinBox *minHp = nullptr;
        QCheckBox *draw = nullptr;
        QSpinBox *resume = nullptr;
        QPushButton *hand = nullptr;
        QPushButton *equips = nullptr;
        QPushButton *judge = nullptr;
        QCheckBox *chained = nullptr;
        QPushButton *marks = nullptr;
        QPushButton *extra = nullptr;

        int handCount = -1;      // -1 = not set (the engine default of 4)
        QJsonArray handSpec;     // [{name,suit,number,count}]
        QJsonArray equipSpec;    // [{name,suit,number}]
        QJsonArray judgeSpec;    // [{name,suit,number,as}]
        QStringList extraGenerals;
        QMap<QString, int> markValues;
        QMap<QString, AITestPileSpec> pileValues; // mark cards: pile name -> specific cards / random count
    };

    void buildUi();
    void newScene(int count = 5, const QString &modeType = QStringLiteral("normal"));
    void clearSeats();
    void appendSeatRow(const QJsonObject &seat);
    void renumberSeats();
    void moveSeat(int delta);
    QJsonObject collectSeat(int index) const;
    QJsonObject collectScene() const;
    bool writeScene(const QString &path);
    // Prompts for a file and saves; false when cancelled or failed
    bool saveSceneAs();
    void refreshSeatButton(int index);
    void updateXColumn();
    // Show "General 1 / General 2" and the second column only in double-general mode
    void updateGeneralColumns();
    void pickGeneral(int row, QComboBox *box);
    void refreshModeUi();
        // Roles the current mode deals out, in a fixed order; empty in hegemony
    QStringList roleChoices() const;
        // Rebuild a role combo: Auto plus this mode's roles, selecting current when it is still offered
    void fillRoleCombo(QComboBox *combo, const QString &current, bool keep_unknown);
        // Rebuild every seat's role combo after a mode / count change; roles gone from the mode fall back to Auto
    void refreshRoleCombos();
        // Renegade count combo: rebuilt from the player count (6 may have two, 8 / 10 may also have none)
    void refreshRenegadeCombo(bool reset = false);
    int renegadeCount() const;
        // Cards already used by "another seat / another area" (name + suit and rank); hidden in the card picker.
        // region: 0 hand / 1 equip / 2 judge / 3 mark card / 4 draw pile top
    QSet<QString> usedCardKeys(int exceptSeat, int exceptRegion) const;
        // The seat table is fixed at the height of 10 seats, so the window does not jump when the count changes
    void fixWindowSize();

    QString modeType() const;   // normal / 1v2 / 2v2 / hegemony
    QString modeKey() const;    // the mode key handed to the engine
    bool isHegemony() const;

    static QStringList stringListOf(const QJsonValue &value);

    void editHand(int index);
    void editCardSlot(int index, int slot); // slot: 0 equip / 1 judge
    void editMarks(int index);
    void editExtras(int index);
    void editDeckTop();
    void refreshDeckTopButton();

        // Only a real preset file can be deleted; the built-in entries are not files
    void updatePresetButtons();

    QComboBox *preset_combo;
    QComboBox *mode_combo;
    QComboBox *count_combo;
    QLabel *preset_info;
    QTableWidget *table;
    QSpinBox *seed_spin;
    QCheckBox *seed_lock;
    QCheckBox *lock_check;
    QLabel *summary_label;
    QPushButton *delete_preset_button = nullptr;
    QVBoxLayout *main_layout = nullptr;

    QGroupBox *role_box;
    QComboBox *renegade_combo;
    QSpinBox *renegade_loyalist;
    QSpinBox *renegade_rebel;

    QGroupBox *hegemony_box;
    QComboBox *hegemony_first;
    QComboBox *hegemony_companion;
    QComboBox *hegemony_half;
    QComboBox *hegemony_careerist;

    QVector<SeatRow> rows;
    QJsonArray deckTopSpec;
    QPushButton *deck_top_button = nullptr;
    bool loading = false;
    bool double_general = false;
    // Scene as loaded/last saved; Apply asks to save as when the scene no longer matches it
    QJsonObject baseline_scene;
    QStringList banned_card_packages;
};

#endif // AITESTDIALOG_H
