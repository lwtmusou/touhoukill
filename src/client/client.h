#ifndef _CLIENT_H
#define _CLIENT_H

#include "card.h"
#include "clientplayer.h"
#include "clientstruct.h"
#include "protocol.h"
#include "skill.h"
#include "socket.h"

#include <QPointer>
#include <QSet>

class Recorder;
class Replayer;
class QTextDocument;

class Client : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Client::Status status READ getStatus WRITE setStatus)
    Q_ENUMS(Status)

public:
    enum Status
    {
        NotActive = 0x0000,
        Responding = 0x0001,
        Playing = 0x0002,
        Discarding = 0x0003,
        Exchanging = 0x0004,
        ExecDialog = 0x0005,
        AskForSkillInvoke = 0x0006,
        AskForAG = 0x0007,
        AskForPlayerChoose = 0x0008,
        AskForYiji = 0x0009,
        AskForGuanxing = 0x000A,
        AskForGongxin = 0x000B,
        AskForShowOrPindian = 0x000C,
        AskForGeneralTaken = 0x000D,
        //AskForGeneralChosen = 0x01000D,
        AskForArrangement = 0x000E,
        AskForChoice = 0x000F,
        AskForTriggerOrder = 0x0010,
        AskForCardChosen = 0x0011,
        //AskForSuit = 0x0012,

        RespondingUse = 0x0101,
        RespondingForDiscard = 0x0201,
        RespondingNonTrigger = 0x0301,

        ClientStatusBasicMask = 0x00FF
    };

    explicit Client(QObject *parent, const QString &filename = QString());

    // cheat functions
    void requestCheatGetOneCard(int card_id);
    void requestCheatChangeGeneral(const QString &name, bool isSecondaryHero = false);
    void requestCheatKill(const QString &killer, const QString &victim);
    void requestCheatDamage(const QString &source, const QString &target, DamageStruct::Nature nature, int points);
    void requestCheatRevive(const QString &name);
    void requestCheatRunScript(const QString &script);

    // other client requests
    void requestSurrender();
    void requestPerspectiveSwitch(const QString &targetName, bool acceptMute = false);
    // Replays have no server: apply the switch here and refresh the scene.
    void switchPerspectiveLocally(const QString &targetName);
    QString perspectiveTargetName() const { return m_perspectiveTargetName; }
    bool isPerspectiveActive() const { return !m_perspectiveTargetName.isEmpty(); }
    // A general this client has seen on the given seat, even if the card is face down
    // again. Empty when we never got a look at it.
    QString knownGeneral(const QString &playerName, bool head) const;
    bool perspectiveHandVisible() const { return m_perspectiveHandVisible; }

    // Teammate sharing (03_1v2 / 04_2v2). The teammate's hand lands in the ordinary
    // known-card store, so the existing "view hand cards" dialog needs no changes.
    // 03_1v2 has two peasants and 04_2v2 two per side, so the list is short but a
    // viewer may still hold more than one partner in a future mode.
    QStringList teamTargets() const { return m_teamTargets.values(); }
    bool isTeamTarget(const QString &name) const { return m_teamTargets.contains(name); }
    QStringList teamPoolNames() const { return m_teamPools.keys(); }
    QStringList teamPoolOf(const QString &mateName) const { return m_teamPools.value(mateName); }
    // Kept so a dialog opened after the pick still shows it: the two seats answer
    // at the same time and either order has to work.
    QString teamPickOf(const QString &mateName) const { return m_teamPicks.value(mateName); }
    void recommendGeneral(const QString &mateName, const QString &generalName);
    bool isTrackedHandTarget(const QString &name) const;
    bool hasOmniscientPatch() const { return !m_omniscientPayload.isEmpty(); }
    QString omniscientPayload() const { return m_omniscientPayload; }
    // Replay-only: show every card that was hidden when the record was made.
    bool hasOmniscientData() const { return !m_omniscientSequence.isEmpty(); }
    bool omniscientView() const { return m_omniscientView; }
    void setOmniscientView(bool on);
    bool isGameOver() const { return m_isGameOver; }

    // Spectate permissions
    void updateSpectateSettings(bool handVisible, bool roleVisible, bool allowSpectate, bool allowSpeak);
    void kickSpectator(const QString &viewerName);
    bool spectateHandVisible() const { return m_spectateHandVisible; }
    bool spectateRoleVisible() const { return m_spectateRoleVisible; }
    bool spectateAllowSpectate() const { return m_spectateAllowSpectate; }
    bool spectateAllowSpeak() const { return m_spectateAllowSpeak; }
    bool isSpectateMuted() const { return m_spectateMuted; }
    QStringList spectateViewers() const { return m_spectateViewers; }

    void disconnectFromHost();
    void replyToServer(QSanProtocol::CommandType command, const QVariant &arg = QVariant());
    void requestServer(QSanProtocol::CommandType command, const QVariant &arg = QVariant());
    void notifyServer(QSanProtocol::CommandType command, const QVariant &arg = QVariant());
    void onPlayerResponseCard(const Card *card, const QList<const Player *> &targets = QList<const Player *>());
    void setStatus(Status status);
    Status getStatus() const;
    int alivePlayerCount() const;
    void onPlayerInvokeSkill(bool invoke);
    void onPlayerDiscardCards(const Card *card);
    void onPlayerReplyYiji(const Card *card, const Player *to);
    void onPlayerReplyGuanxing(const QList<int> &up_cards, const QList<int> &down_cards);
    void onPlayerAssignRole(const QList<QString> &names, const QList<QString> &roles);
    QList<const ClientPlayer *> getPlayers() const;
    void speakToServer(const QString &text);
    ClientPlayer *getPlayer(const QString &name);
    bool save(const QString &filename) const;
    QList<QByteArray> getRecords() const;
    QString getReplayPath() const;
    void setLines(const QString &skill_name);
    Replayer *getReplayer() const;
    QString getPlayerName(const QString &str);
    QString getSkillNameToInvoke() const;

    QTextDocument *getLinesDoc() const;
    QTextDocument *getPromptDoc() const;

    typedef void (Client::*Callback)(const QVariant &);

    void checkVersion(const QVariant &server_version);
    void setup(const QVariant &setup_str);
    void networkDelayTest(const QVariant &);
    void addPlayer(const QVariant &player_info);
    void removePlayer(const QVariant &player_name);
    void startInXs(const QVariant &);
    void arrangeSeats(const QVariant &seats);
    void activate(const QVariant &playerId);
    void startGame(const QVariant &);
    void hpChange(const QVariant &change_str);
    void maxhpChange(const QVariant &change_str);
    void resetPiles(const QVariant &);
    void setPileNumber(const QVariant &pile_str);
    void synchronizeDiscardPile(const QVariant &discard_pile);
    void gameOver(const QVariant &);
    void loseCards(const QVariant &);
    void getCards(const QVariant &);
    void updateProperty(const QVariant &);
    void killPlayer(const QVariant &player_arg);
    void revivePlayer(const QVariant &player_arg);
    void setDashboardShadow(const QVariant &player_arg);
    void warn(const QVariant &);
    void setMark(const QVariant &mark_str);
    void showCard(const QVariant &show_str);
    void log(const QVariant &log_str);
    void speak(const QVariant &speak_data);
    void heartbeat(const QVariant &);
    void addHistory(const QVariant &history);
    void moveFocus(const QVariant &focus);
    void setEmotion(const QVariant &set_str);
    void skillInvoked(const QVariant &invoke_str);
    void animate(const QVariant &animate_str);
    void cardLimitation(const QVariant &limit);
    void disableShow(const QVariant &args);
    void perspectiveSync(const QVariant &arg);
    // JsonArray is a QVariantList, spelled out here so this header needs no json.h
    void applyModifiedCardInfo(const QVariantList &modifiedCards);
    void teamPool(const QVariant &arg);
    void teamPick(const QVariant &arg);
    void teamRecommend(const QVariant &arg);
    void spectateSettingsSync(const QVariant &arg);
    void spectateViewers(const QVariant &arg);
    void spectateMute(const QVariant &arg);
    void spectateDenied(const QVariant &arg);
    void omniscientPatch(const QVariant &arg);
    void setNullification(const QVariant &str);
    void enableSurrender(const QVariant &enabled);
    void exchangeKnownCards(const QVariant &players);
    void setKnownCards(const QVariant &set_str);
    void viewGenerals(const QVariant &str);
    void setFixedDistance(const QVariant &set_str);
    void updateStateItem(const QVariant &state_str);
    void setAvailableCards(const QVariant &pile);
    void setCardFlag(const QVariant &pattern_str);
    void updateCard(const QVariant &arg);
    void setPlayerSkillInvalidity(const QVariant &arg);
    void setShownHandCards(const QVariant &card_str);
    void setBrokenEquips(const QVariant &card_str);
    void setHiddenGenerals(const QVariant &arg);
    void setShownHiddenGeneral(const QVariant &arg);

    void fillAG(const QVariant &cards_str);
    void takeAG(const QVariant &take_str);
    void clearAG(const QVariant &);

    //interactive server callbacks
    void askForCardOrUseCard(const QVariant &);
    void askForAG(const QVariant &);
    void askForSinglePeach(const QVariant &);
    void askForCardShow(const QVariant &);
    void askForSkillInvoke(const QVariant &);
    void askForChoice(const QVariant &);
    void askForDiscard(const QVariant &);
    void askForExchange(const QVariant &);
    void askForSuit(const QVariant &);
    void askForKingdom(const QVariant &arg = QVariant());
    void askForNullification(const QVariant &);
    void askForPindian(const QVariant &);
    void askForCardChosen(const QVariant &);
    void askForPlayerChosen(const QVariant &);
    void askForGeneral(const QVariant &);
    void askForYiji(const QVariant &);
    void askForGuanxing(const QVariant &);
    void showAllCards(const QVariant &);
    void askForGongxin(const QVariant &);
    void askForAssign(const QVariant &); // Assign roles at the beginning of game
    void askForSurrender(const QVariant &);
    void askForLuckCard(const QVariant &);
    void askForTriggerOrder(const QVariant &);
    void handleGameEvent(const QVariant &);
    //3v3 & 1v1
    void askForOrder(const QVariant &);
    void askForRole3v3(const QVariant &);
    void askForDirection(const QVariant &);

    // 3v3 & 1v1 methods
    void fillGenerals(const QVariant &generals);
    void askForGeneral3v3(const QVariant &);
    void takeGeneral(const QVariant &take_str);
    void startArrange(const QVariant &to_arrange);

    void recoverGeneral(const QVariant &);
    void revealGeneral(const QVariant &);

    void attachSkill(const QVariant &skill);

    inline virtual RoomState *getRoomState()
    {
        return &_m_roomState;
    }
    inline virtual Card *getCard(int cardId) const
    {
        return _m_roomState.getCard(cardId);
    }
    // True when the server we talk to runs on this machine, which is how a single-player
    // game is set up: there is no other human on the far end of that countdown.
    bool isLocalConnection() const;

    inline void setCountdown(QSanProtocol::Countdown countdown)
    {
        m_mutexCountdown.lock();
        m_countdown = countdown;
        m_mutexCountdown.unlock();
    }

    inline QSanProtocol::Countdown getCountdown()
    {
        m_mutexCountdown.lock();
        QSanProtocol::Countdown countdown = m_countdown;
        m_mutexCountdown.unlock();
        return countdown;
    }
    // Identifies the request the countdown belongs to, so a timeout is only acted on once.
    inline unsigned int lastServerSerial() const
    {
        return _m_lastServerSerial;
    }
    // Counts requests received, so a timeout is attributed to the request that is actually
    // open. Server packets share one serial (always 0), so it cannot identify them.
    inline unsigned int requestToken() const
    {
        return m_requestToken;
    }

    inline QList<int> getAvailableCards() const
    {
        return available_cards;
    }
    void clearHighlightSkillName();
    // public fields
    bool m_isDiscardActionRefusable;
    bool m_canDiscardEquip;
    bool m_noNullificationThisTime;
    QString m_noNullificationTrickName;
    int discard_num;
    int min_num;
    QString skill_name;
    QString highlight_skill_name; //for highlighting skill button when client is asked to use skill
    QString lord_name;

    QList<const Card *> discarded_list;
    QStringList players_to_choose;

public slots:
    void signup();
    void onPlayerChooseGeneral(const QString &_name);
    void onPlayerMakeChoice();
    void onPlayerChooseCard(int card_id = -2);
    void onPlayerChooseAG(int card_id);
    void onPlayerChoosePlayer(const Player *player);
    void onPlayerChooseOption(const QString &choice);
    void onPlayerChooseTriggerOrder(const QString &choice);
    void trust();
    void addRobot();
    void fillRobots();

    void onPlayerReplyGongxin(int card_id = -1);
    void changeSkin(const QString &name, int index);
    void preshow(const QString &skill_name, bool isPreshowed); //, bool head

protected:
    // operation countdown
    QSanProtocol::Countdown m_countdown;
    // sync objects
    QMutex m_mutexCountdown;
    Status status;
    int alive_count;
    int swap_pile;
    RoomState _m_roomState;

private:
    // Hidden generals and skills the room lets us see while watching one seat. They
    // are applied to that seat's ClientPlayer and taken back when the visit ends, so
    // the rest of the UI (avatar, name, kingdom, tooltips, skill bar) needs no
    // special case.
    void restorePerspectiveDisclosure();
    void applyPerspectiveDisclosure(const QString &targetName, const QString &headGeneral,
                                    const QString &deputyGeneral, const QStringList &headSkills,
                                    const QStringList &deputySkills);
    // Put a borrowed face back after the room turned the slot down again (a seal, or the
    // owner hiding himself): the seat still lets us look, so the face must not stay dark.
    void reapplyBorrowedHead(ClientPlayer *target);
    void reapplyBorrowedDeputy(ClientPlayer *target);
    // A face the client already knew, covered again by the room. A seat we are entitled
    // to look at (our own, the one we watch, or any seat during an omniscient replay)
    // keeps that face and gets the "still hidden" ribbon instead of turning dark.
    void recallHiddenGeneral(ClientPlayer *target, const QString &name, bool head);
    // The room turned the slot face up for real: the ribbon and any borrowed face note
    // are over, and the general we just received stays as it is.
    void clearBorrowedGeneral(ClientPlayer *target, bool head);
    // Every face we lent from a hidden slot goes back behind the placeholder when the
    // visit ends: the table must look the same no matter which seat we are watching.
    void restoreBorrowedFaces();

    ClientSocket *socket;
    bool m_isGameOver;
    QHash<QSanProtocol::CommandType, Callback> m_interactions;
    QHash<QSanProtocol::CommandType, Callback> m_callbacks;
    QList<const ClientPlayer *> players;
    QStringList ban_packages;
    Recorder *recorder;
    Replayer *replayer;
    QTimer *heartbeatTimer;
    // Expires once per request; see processServerRequest.
    QTimer *m_requestCountdown;
    QTextDocument *lines_doc, *prompt_doc;
    int pile_num;
    QString skill_to_invoke;
    QList<int> available_cards;

    unsigned int _m_lastServerSerial;
    unsigned int m_requestToken;
    bool m_isObjectNameRecorded;

    // Perspective switching
    QString m_perspectiveTargetName;
    int m_lastPerspectiveSyncSerial;
    bool m_perspectiveHandVisible; // whether the watched player's hand is shown to us
    QMap<QString, bool> m_savedPileOpenState; // true if the pile was already open before spectate sync

    // Disclosure of hidden generals/skills granted by the watched seat's "allow
    // watching my identity" switch. The old values are remembered so leaving puts
    // the "anjiang" placeholders back exactly as the seat had them.
    QString m_disclosedPlayer;
    QString m_disclosedHeadName;
    QString m_disclosedDeputyName;
    QString m_disclosedHeadOldName;
    QString m_disclosedDeputyOldName;
    // Borrowing the head general forces its faction onto the seat; the hidden seat's own
    // faction has to come back with the placeholder, or the table keeps leaking it.
    QString m_disclosedOldKingdom;
    bool m_disclosedHeadOldShown;
    bool m_disclosedDeputyOldShown;
    bool m_disclosedHeadGenuine;   // the room revealed this slot for real meanwhile
    bool m_disclosedDeputyGenuine;
    QStringList m_disclosedHeadSkills;
    QStringList m_disclosedDeputySkills;

    // Teammate sharing: a separate slot, because a teammate is not a view switch and
    // the dashboard must keep showing our own seat.
    QSet<QString> m_teamTargets;
    QMap<QString, QStringList> m_teamPools;
    QMap<QString, QString> m_teamPicks;

    // Omniscient replay patch, assembled from chunked packets
    QMap<int, QString> m_omniscientChunks;
    int m_omniscientChunkTotal;
    QString m_omniscientPayload;
    bool m_omniscientView;
    QHash<int, QList<int>> m_omniscientMoveIds;
    // Recordings made before patches carried unique keys hold every move under
    // id 0, so they are consumed in the order the server wrote them.
    QList<QPair<int, QList<int>>> m_omniscientSequence;
    bool m_omniscientSequential;
    int m_omniscientCursor;
    // Recording-side copy of who each seat really is, so an omniscient replay can show
    // generals the room never published while they were face down.
    QHash<QString, QStringList> m_omniscientGenerals;
    // Faces this client has actually seen, kept after the room covers them again so the
    // card art and the skill dock do not go blank on a seat we are entitled to know.
    QHash<QString, QStringList> m_knownGenerals;
    // Kingdom each seat had before a borrowed face changed it. "anjiang" carries the
    // unknown-faction colour, and putting the placeholder back must bring that colour
    // back too, or the table card leaks the faction we were allowed to peek at.
    QHash<QString, QString> m_borrowedKingdoms;
    void parseOmniscientData(const QString &payload);
    void applyOmniscientIds(int moveId, QList<CardsMoveStruct> &moves);

    // Spectate permissions
    bool m_spectateHandVisible;
    bool m_spectateRoleVisible;
    bool m_spectateAllowSpectate;
    bool m_spectateAllowSpeak;
    bool m_spectateMuted;
    QStringList m_spectateViewers;

    void updatePileNum();
    QString setPromptList(const QStringList &text);
    QString _processCardPattern(const QString &pattern);
    void commandFormatWarning(const QString &str, const QRegExp &rx, const char *command);

    bool _loseSingleCard(int card_id, CardsMoveStruct move);
    bool _getSingleCard(int card_id, CardsMoveStruct move);

private slots:
    void processServerPacket(const QString &cmd);
    void processServerPacket(const char *cmd);
    bool processServerRequest(const QSanProtocol::Packet &packet);
    void processShowGeneral(const QSanProtocol::Packet &packet);
    void notifyRoleChange(const QString &new_role);
    void onPlayerChooseSuit();
    void onPlayerChooseKingdom();
    void alertFocus();
    void onPlayerChooseOrder();
    void onPlayerChooseRole3v3();

signals:
    void version_checked(const QString &version_number, const QString &mod_name);
    void server_connected();
    void error_message(const QString &msg);
    void player_added(ClientPlayer *new_player);
    void player_removed(const QString &player_name);
    // choice signal
    //void generals_got(const QStringList &generals);
    void generals_got(const QStringList &generals, bool single_result, bool can_convert, bool pair, const QStringList &preselected);
    void kingdoms_got(const QStringList &kingdoms);
    void suits_got(const QStringList &suits);
    void options_got(const QString &skillName, const QStringList &options);
    void cards_got(const ClientPlayer *player, const QString &flags, const QString &reason, bool handcard_visible, Card::HandlingMethod method, QList<int> disabled_ids,
                   bool enableEmptyCard);
    void roles_got(const QString &scheme, const QStringList &roles);
    void directions_got();
    void orders_got(QSanProtocol::Game3v3ChooseOrderCommand reason);
    void triggers_got(const QVariantList &options, bool optional);

    void seats_arranged(const QList<const ClientPlayer *> &seats);
    void hp_changed(const QString &who, int delta, DamageStruct::Nature nature, bool losthp);
    void maxhp_changed(const QString &who, int delta);
    void status_changed(Client::Status oldStatus, Client::Status newStatus);
    // The countdown of the request the room is waiting an answer for reached zero.
    void requestCountdownExpired();
    void avatars_hiden();
    void pile_reset();
    void player_killed(const QString &who);
    void player_revived(const QString &who);
    void dashboard_death(const QString &who);
    void card_shown(const QString &player_name, int card_id);
    void log_received(const QStringList &log_str);
    void guanxing(const QList<int> &card_ids, bool single_side, QString skillName);
    void gongxin(const QList<int> &card_ids, bool enable_heart, QList<int> enabled_ids, QList<int> shownHandcard_ids);
    void focus_moved(const QStringList &focus, QSanProtocol::Countdown countdown);
    void emotion_set(const QString &target, const QString &emotion);
    void skill_invoked(const QString &who, const QString &skill_name);
    void skill_acquired(const ClientPlayer *player, const QString &skill_name, const bool &head);
    void animated(int name, const QStringList &args);
    void text_spoken(const QString &text);
    void line_spoken(const QString &line);
    void player_spoken(const QString &who, const QString &line);
    void skill_invalidity_changed(ClientPlayer *player);

    void card_used();

    void game_started();
    void game_over();
    void standoff();
    void event_received(const QVariant &);

    void move_cards_lost(int moveId, QList<CardsMoveStruct> moves);
    void move_cards_got(int moveId, QList<CardsMoveStruct> moves);

    void perspective_changed(const QString &targetName, const QList<int> &handCardIds, const QVariantMap &piles);
    // A watched seat may be allowed to show its hidden generals to us. The dashboard
    // has to rebuild the skill bar when that disclosure starts or stops.
    void perspective_disclosure_changed();

    void team_pool_got(const QString &mateName, const QStringList &candidates);
    void team_pick_got(const QString &mateName, const QString &generalName);
    void team_recommend_got(const QString &mateName, const QString &generalName);
    void spectate_settings_changed();
    void spectate_viewers_changed(const QStringList &viewers);
    void spectate_mute_changed(bool muted, const QString &sourceName);
    void spectate_mute_confirm(const QString &targetName);
    // reason: 0 = the target refuses to be watched, 1 = the target just revoked
    // the permission while we were already watching.
    void spectate_denied(int reason, const QString &targetName, int banSeconds);

    void skill_attached(const QString &skill_name, bool from_left);
    void skill_detached(const QString &skill_name, bool head = true);
    void do_filter();

    void nullification_asked(bool asked);
    void surrender_enabled(bool enabled);

    void ag_filled(const QList<int> &card_ids, const QList<int> &disabled_ids, const QList<int> &shownHandcard_ids);
    void ag_taken(ClientPlayer *taker, int card_id, bool move_cards);
    void ag_cleared();

    void generals_filled(const QStringList &general_names);
    void general_taken(const QString &who, const QString &name, const QString &rule);
    void general_asked();
    void arrange_started(const QString &to_arrange);
    void general_recovered(int index, const QString &name);
    void general_revealed(bool self, const QString &general);

    void role_state_changed(const QString &state_str);
    void generals_viewed(const QString &reason, const QStringList &names);

    void assign_asked();
    void start_in_xs();

    void head_preshowed();
    void deputy_preshowed(); //hegemony
};

extern QPointer<Client> ClientInstance;

#endif
