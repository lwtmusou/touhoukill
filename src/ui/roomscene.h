#ifndef _ROOM_SCENE_H
#define _ROOM_SCENE_H

#include "SkinBank.h"
#include "TablePile.h"
#include "aux-skills.h"
#include "card.h"
#include "chatwidget.h"
#include "client.h"
#include "clientlogbox.h"
#include "dashboard.h"
#include "photo.h"
#include "qsanbutton.h"
#include "sprite.h"

class Window;
class Button;
class CardContainer;
class GuanxingBox;
class QSanButton;
class QGroupBox;
struct RoomLayout;
class BubbleChatBox;
class ChooseGeneralBox;
class ChooseOptionsBox;
class ChooseTriggerOrderBox;
class PlayerCardBox;

#include <QCommandLinkButton>
#include <QDialog>
#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QGraphicsWidget>
#include <QHBoxLayout>
#include <QMainWindow>
#include <QMutex>
#include <QSpinBox>
#include <QStack>
#include <QTableWidget>
#include <QTextEdit>
#include <QThread>

class ScriptExecutor : public QDialog
{
    Q_OBJECT

public:
    explicit ScriptExecutor(QWidget *parent);

public slots:
    void doScript();
};

class DeathNoteDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DeathNoteDialog(QWidget *parent);

protected:
    void accept() override;

private:
    QComboBox *killer;
    QComboBox *victim;
};

class DamageMakerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DamageMakerDialog(QWidget *parent);

protected:
    void accept() override;

private:
    QComboBox *damage_source;
    QComboBox *damage_target;
    QComboBox *damage_nature;
    QSpinBox *damage_point;

    void fillComboBox(QComboBox *ComboBox);

private slots:
    void disableSource();
};

class KOFOrderBox : public QGraphicsPixmapItem
{
public:
    KOFOrderBox(bool self, QGraphicsScene *scene);
    void revealGeneral(const QString &name);
    void killPlayer(const QString &general_name);

private:
    QSanSelectableItem *avatars[3];
    int revealed;
};

class ReplayerControlBar : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit ReplayerControlBar(Dashboard *dashboard);
    static QString FormatTime(int secs);
    QRectF boundingRect() const override;

public slots:
    void setTime(int secs);
    void setSpeed(qreal speed);

signals:
    void omniscient_toggled();

protected:
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    static const int S_BUTTON_GAP = 3;
    static const int S_BUTTON_WIDTH = 25;
    static const int S_BUTTON_HEIGHT = 21;

private:
    QLabel *time_label;
    QString duration_str;
    qreal speed;
};

class TimeLabel : public QGraphicsObject
{
    Q_OBJECT

public:
    TimeLabel();
    QRectF boundingRect() const override;
    void initializeLabel();
    void startCounting();

public slots:
    void updateTimerLabel();

protected:
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    // Widget For Timer Label
    QLabel *time_label;
    QTimer *timer;
};

class CommandLinkDoubleClickButton : public QCommandLinkButton
{
    Q_OBJECT

public:
    explicit CommandLinkDoubleClickButton(QWidget *parent = Q_NULLPTR);
    explicit CommandLinkDoubleClickButton(const QString &text, QWidget *parent = Q_NULLPTR);
    explicit CommandLinkDoubleClickButton(const QString &text, const QString &description, QWidget *parent = Q_NULLPTR);
    ~CommandLinkDoubleClickButton() override;

signals:
    void double_clicked(QPrivateSignal);

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;
};

class RoomScene : public QGraphicsScene
{
    Q_OBJECT
public:
    // Perspective source types for UI layer
    enum PerspectiveSource
    {
        PerspectiveSourceNone = 0,
        PerspectiveSourceSpectate
    };

    explicit RoomScene(QMainWindow *main_window);
    ~RoomScene() override;
    void changeTextEditBackground();
    void adjustItems();
    void showIndicator(const QString &from, const QString &to);
    void showPromptBox();
    static void FillPlayerNames(QComboBox *ComboBox, bool add_none);
    void updateTable();
    inline QMainWindow *mainWindow()
    {
        return main_window;
    }

    void changeTableBg();
    void changeTableBg(const QString &tableBgImage_path);

    bool isPerspectiveSwitched() const
    {
        return m_isPerspectiveSwitched;
    }

    bool isPerspectiveInputLocked() const
    {
        return m_perspectiveInputLocked;
    }

    // Switches this client's view to another seat. A replay has no server to
    // answer the request, so it is handled locally there.
    void switchPerspective(const QString &targetName);

    inline bool isCancelButtonEnabled() const
    {
        return cancel_button != nullptr && cancel_button->isEnabled();
    }

    bool m_skillButtonSank;

    const QRectF &getTableRect() const
    {
        return m_tableRect;
    }

    inline Dashboard *getDashboard()
    {
        return dashboard;
    }

    void addHeroSkinContainer(ClientPlayer *player, HeroSkinContainer *heroSkinContainer);
    HeroSkinContainer *findHeroSkinContainer(const QString &generalName) const;
    QSet<HeroSkinContainer *> getHeroSkinContainers();

    bool game_started; // from private to public

public slots:
    void addPlayer(ClientPlayer *player);
    void removePlayer(const QString &player_name);
    void loseCards(int moveId, QList<CardsMoveStruct> moves);
    void getCards(int moveId, QList<CardsMoveStruct> moves);
    void keepLoseCardLog(const CardsMoveStruct &move);
    void keepGetCardLog(const CardsMoveStruct &move);
    // choice dialog
    void chooseGeneral(const QStringList &generals, const bool single_result, const bool can_convert, const bool pair,
                       const QStringList &preselected);
    void chooseSuit(const QStringList &suits);
    void chooseCard(const ClientPlayer *playerName, const QString &flags, const QString &reason, bool handcard_visible, Card::HandlingMethod method, const QList<int> &disabled_ids,
                    bool enableEmptyCard);
    void chooseKingdom(const QStringList &kingdoms);
    void chooseOption(const QString &skillName, const QStringList &options);
    void chooseOrder(QSanProtocol::Game3v3ChooseOrderCommand reason);
    void chooseRole(const QString &scheme, const QStringList &roles);
    void chooseDirection();
    void chooseTriggerOrder(const QVariantList &options, bool optional);

    void toggleOmniscientView();

    void bringToFront(QGraphicsItem *item);
    void arrangeSeats(const QList<const ClientPlayer *> &seats);
    void toggleDiscards();
    void enableTargets(const Card *card);
    void useSelectedCard();
    void updateStatus(Client::Status oldStatus, Client::Status newStatus);
    void killPlayer(const QString &who);
    void revivePlayer(const QString &who);
    void setDashboardShadow(const QString &who);
    void showServerInformation();
    void surrender();
    void saveReplayRecord();
    void saveReplayRecord(const bool auto_save, const bool network_only = false);
    void makeDamage();
    void makeKilling();
    void makeReviving();
    void doScript();
    void viewGenerals(const QString &reason, const QStringList &names);

    void handleGameEvent(const QVariant &arg);

    void doOkButton();
    void doCancelButton();
    void doDiscardButton();
    void highlightSkillButton(const QString &skill_name, bool highlight);
    bool isHighlightStatus(Client::Status status);
    void setLordBGM(const QString &lord = QString());
    void setLordBackdrop(const QString &lord = QString());
    void anyunSelectSkill(); //for anyun
    void addlog(const QStringList &l); //for client test
    void doSkinChange(const QString &generalName, int skinIndex);
    inline QPointF tableCenterPos()
    {
        return m_tableCenterPos;
    }

    void showPile(const QList<int> &card_ids, const QString &name, const ClientPlayer *target);
    QString getCurrentShownPileName();
    void hidePile();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    //this method causes crashes
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    QMutex m_roomMutex;
    QMutex m_zValueMutex;

private:
    void _getSceneSizes(QSize &minSize, QSize &maxSize);
    bool _shouldIgnoreDisplayMove(CardsMoveStruct &movement);
    bool _processCardsMove(CardsMoveStruct &move, bool isLost);
    bool _m_isMouseButtonDown;
    bool _m_isInDragAndUseMode;
    const QSanRoomSkin::RoomLayout *_m_roomLayout;
    const QSanRoomSkin::PhotoLayout *_m_photoLayout;
    const QSanRoomSkin::CommonLayout *_m_commonLayout;
    const QSanRoomSkin *_m_roomSkin;
    QGraphicsItem *_m_last_front_item;
    double _m_last_front_ZValue;
    GenericCardContainer *_getGenericCardContainer(Player::Place place, Player *player);
    const ClientPlayer *dashboardPlayer() const;
    void refreshItem2PlayerMap();
    void applyPerspectiveInputLock(bool locked);
    void cycleSpectate(int step);
    QMap<int, QList<QList<CardItem *>>> _m_cardsMoveStash;
    Button *add_robot;
    Button *fill_robots;
    Button *return_to_main_menu;
    QList<Photo *> photos;
    QMap<QString, Photo *> name2photo;
    Dashboard *dashboard;
    TablePile *m_tablePile;
    QMainWindow *main_window;
    QSanButton *ok_button;
    QSanButton *cancel_button;
    QSanButton *discard_button;
    QSanButton *trust_button;
    QMenu *miscellaneous_menu;
    QMenu *change_general_menu;
    Window *prompt_box;
    Window *pindian_box;
    CardItem *pindian_from_card;
    CardItem *pindian_to_card;
    QGraphicsItem *control_panel;
    QMap<PlayerCardContainer *, const ClientPlayer *> item2player;
    QDialog *m_choiceDialog; // Dialog for choosing generals, suits, card/equip, or kingdoms

    QGraphicsRectItem *pausing_item;
    QGraphicsSimpleTextItem *pausing_text;

    QList<QGraphicsPixmapItem *> role_items;
    CardContainer *card_container;
    CardContainer *pileContainer;
    bool m_isPerspectiveSwitched = false;
    bool m_perspectiveInputLocked = false;
    PerspectiveSource m_perspectiveSource = PerspectiveSourceNone;
    QString m_perspectiveTargetName;
    // Our own hua-shen look, saved while the dashboard shows the watched seat.
    QString m_selfHuashenGen;
    QString m_selfHuashenSkill;
    QString m_selfHuashenGen2;
    QString m_selfHuashenSkill2;

    QList<QSanSkillButton *> m_skillButtons;

    ResponseSkill *response_skill;
    ShowOrPindianSkill *showorpindian_skill;
    DiscardSkill *discard_skill;
    YijiViewAsSkill *yiji_skill;
    ChoosePlayerSkill *choose_skill;

    QList<const Player *> selected_targets;

    GuanxingBox *guanxing_box;
    ChooseGeneralBox *m_chooseGeneralBox;
    ChooseOptionsBox *m_chooseOptionsBox;
    ChooseTriggerOrderBox *m_chooseTriggerOrderBox;
    PlayerCardBox *m_playerCardBox;
    QList<CardItem *> gongxin_items;

    ClientLogBox *log_box;
    QTextEdit *chat_box;
    QLineEdit *chat_edit;
    QGraphicsProxyWidget *chat_box_widget;
    QGraphicsProxyWidget *log_box_widget;
    QGraphicsProxyWidget *chat_edit_widget;
    QGraphicsTextItem *prompt_box_widget;
    ChatWidget *chat_widget;
    QPixmap m_rolesBoxBackground;
    QGraphicsPixmapItem *m_rolesBox;
    QGraphicsTextItem *m_pileCardNumInfoTextBox;
    QGraphicsPixmapItem *m_tableBg;
    QString image_path;
    QString bgm_path;
    int m_tablew;
    int m_tableh;

    TimeLabel *time_label_widget;

    QMap<QString, BubbleChatBox *> m_bubbleChatBoxs;

    // for 3v3 & 1v1 mode
    QSanSelectableItem *selector_box;
    QList<CardItem *> general_items;
    QList<CardItem *> up_generals;
    QList<CardItem *> down_generals;
    CardItem *to_change;
    QList<QGraphicsRectItem *> arrange_rects;
    QList<CardItem *> arrange_items;
    Button *arrange_button;
    KOFOrderBox *enemy_box;
    KOFOrderBox *self_box;
    QPointF m_tableCenterPos;
    ReplayerControlBar *m_replayControl;

    struct _MoveCardsClassifier
    {
        inline explicit _MoveCardsClassifier(const CardsMoveStruct &move)
        {
            m_card_ids = move.card_ids;
        }
        inline bool operator==(const _MoveCardsClassifier &other) const
        {
            return m_card_ids == other.m_card_ids;
        }
        inline bool operator<(const _MoveCardsClassifier &other) const
        {
            int common = qMin(m_card_ids.size(), other.m_card_ids.size());
            for (int i = 0; i < common; ++i) {
                if (m_card_ids[i] != other.m_card_ids[i])
                    return m_card_ids[i] < other.m_card_ids[i];
            }
            return m_card_ids.size() < other.m_card_ids.size();
        }
        QList<int> m_card_ids;
    };

    QMap<_MoveCardsClassifier, CardsMoveStruct> m_move_cache;

    // @todo: this function shouldn't be here. But it's here anyway, before someone find a better
    // home for it.
    QString _translateMovement(const CardsMoveStruct &move);

    void useCard(const Card *card);
    void fillTable(QTableWidget *table, const QList<const ClientPlayer *> &players);
    void chooseSkillButton();

    void selectTarget(int order, bool multiple);
    void selectNextTarget(bool multiple);
    void unselectAllTargets(const QGraphicsItem *except = nullptr);
    void updateTargetsEnablity(const Card *card = nullptr);

    void callViewAsSkill();
    void cancelViewAsSkill();

    void freeze();
    void addRestartButton(QDialog *dialog);
    QGraphicsItem *createDashboardButtons();
    void createReplayControlBar();

    void fillGenerals1v1(const QStringList &names);
    void fillGenerals3v3(const QStringList &names);

    void showPindianBox(const QString &from_name, int from_id, const QString &to_name, int to_id, const QString &reason);
    void setChatBoxVisible(bool show);
    QRect getBubbleChatBoxShowArea(const QString &who) const;

    // animation related functions
    typedef void (RoomScene::*AnimationFunc)(const QString &, const QStringList &);
    QGraphicsObject *getAnimationObject(const QString &name) const;
    static const int S_DATA_PERSPECTIVE_ANIMATION = 9531;
    void clearPerspectiveSensitiveAnimations();

    void doMovingAnimation(const QString &name, const QStringList &args);
    void doAppearingAnimation(const QString &name, const QStringList &args);
    void doLightboxAnimation(const QString &name, const QStringList &args);
    void doHuashen(const QString &name, const QStringList &args);
    void doIndicate(const QString &name, const QStringList &args);
    void doBattleArray(const QString &name, const QStringList &args);
    EffectAnimation *animations;
    bool pindian_success;

    // re-layout attempts

    void _dispersePhotos(QList<Photo *> &photos, QRectF disperseRegion, Qt::Orientation orientation, Qt::Alignment align);

    void _cancelAllFocus();
    // for miniscenes
    int _m_currentStage;

    QRectF _m_infoPlane;
    QRectF m_tableRect;
    QSet<HeroSkinContainer *> m_heroSkinContainers;

private slots:
    void fillCards(const QList<int> &card_ids, const QList<int> &disabled_ids = QList<int>(), const QList<int> &shownHandcard_ids = QList<int>());
    void updateSkillButtons();
    void clearSkillButtons();
    ClientPlayer *skillOwner();
    bool viewAsSkillAvailable(const ViewAsSkill *skill, Client::Status status) const;
    void acquireSkill(const ClientPlayer *player, const QString &skill_name, const bool &head = true);
    void refreshPerspectiveSkills();
    void updateSelectedTargets();
    void updateTrustButton();
    void onSkillActivated();
    void onSkillDeactivated();
    void doTimeout();
    // Counts an unanswered request and reports when the seat has been idle long enough
    // to be handed to the AI. Any click, key press or chat keystroke clears the streak.
    bool noteTimeout();
    // A nullification question reaches everyone, so its silence bar is higher than the
    // ordinary one and it keeps its own streak.
    bool isNullificationPrompt() const;
    // Local server and no other human seat: nobody is waiting for us to finish the countdown.
    bool isSinglePlayerGame() const;
    void resetTimeoutStreak();

    void startInXs();
    void hideAvatars();
    void changeHp(const QString &who, int delta, DamageStruct::Nature nature, bool losthp);
    void changeMaxHp(const QString &who, int delta);
    void moveFocus(const QStringList &who, QSanProtocol::Countdown);
    void setEmotion(const QString &who, const QString &emotion);
    void setEmotion(const QString &who, const QString &emotion, bool permanent);
    void showSkillInvocation(const QString &who, const QString &skill_name);
    void doAnimation(int name, const QStringList &args);
    void showOwnerButtons(bool owner);
    void showPlayerCards();
    void showKnownHandCards(const QString &player_name);
    // Teammate hand as cards laid out on the table, with a close button (03_1v2 / 04_2v2)
    void showTeamHandPile(const QString &player_name);
    void showTeamHandCards();
    void updateRolesBox();
    void updateRoles(const QString &roles);
    void addSkillButton(const Skill *skill, bool head = true); //bool from_left = false

    void resetPiles();
    void removeLightBox();

    void showCard(const QString &player_name, int card_id);
    void viewDistance();

    void speak();

    void onGameStart();
    void onGameOver();
    void onStandoff();

    void appendChatEdit(const QString &txt);
    void appendChatBox(QString txt);
    void showBubbleChatBox(const QString &who, const QString &line);

    //animations
    void onEnabledChange();

    void takeAmazingGrace(ClientPlayer *taker, int card_id, bool move_cards);

    void attachSkill(const QString &skill_name, bool from_left);
    void detachSkill(const QString &skill_name, bool head);

    void doGongxin(const QList<int> &card_ids, bool enable_heart, const QList<int> &enabled_ids, const QList<int> &shownHandcard_ids = QList<int>());

    void startAssign();

    void doPindianAnimation();

    // 3v3 mode & 1v1 mode
    void fillGenerals(const QStringList &names);
    void takeGeneral(const QString &who, const QString &name, const QString &rule);
    void recoverGeneral(int index, const QString &name);
    void startGeneralSelection();
    void selectGeneral();
    void startArrange(const QString &to_arrange);
    void toggleArrange();
    void finishArrange();
    void changeGeneral(const QString &general);
    void revealGeneral(bool self, const QString &general);

    void trust();
    void skillInvalidityChange(ClientPlayer *player);

    void onPerspectiveChanged(const QString &targetName, const QList<int> &handCardIds, const QVariantMap &piles);
    void onSpectateMuteConfirm(const QString &targetName);
    void onSpectateMuteChanged(bool muted, const QString &sourceName);
    void onSpectateDenied(int reason, const QString &targetName, int banSeconds);

    // Perspective view
    void enterPerspectiveView(const QString &targetName, PerspectiveSource source, bool lockInput);
    void exitPerspectiveView();
    // Turns the photo list so the watched player reads as the one on the dashboard: his
    // next seat lands bottom-right and the ring keeps its real order. His own photo is the
    // spare card, and it is moved onto our seat because it now carries our face.
    void rotatePhotosForTarget(Photo *targetPhoto);

private:
    // Unanswered requests in a row. Cleared by any click or key press, so only a seat
    // nobody is sitting at reaches the auto-trust threshold.
    int m_timeoutStreak;
    // The same count kept apart for nullification questions, which use their own bar.
    int m_nullificationStreak;
    // Request token whose countdown was already handled, so the dashboard bar and the
    // client's own countdown cannot both answer the same question.
    unsigned int m_lastTimeoutSerial;
    // Photo order from before the first spectate of this round, so leaving can restore it.
    QList<Photo *> m_photosBeforeSpectate;
    // The card that stands in for us while watching; remembered so leaving never depends
    // on a name lookup that a half-finished enter could have broken.
    Photo *m_spectateHostPhoto;

signals:
    void restart();
    void return_to_start();
    void cancel_role_box_expanding();
    // Replaying with the omniscient switch flipped needs a fresh client: hidden
    // cards can only be revealed while the record is being fed in again.
    void replay_omniscient_toggled();
};

extern RoomScene *RoomSceneInstance;

#endif
