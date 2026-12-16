#include "client.h"
#include "SkinBank.h"
#include "choosegeneraldialog.h"
#include "engine.h"
#include "nativesocket.h"
#include "recorder.h"
#include "settings.h"
#include "standard.h"

#include <QApplication>
#include <QCheckBox>
#include <QCommandLinkButton>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QVBoxLayout>

using namespace std;
using namespace QSanProtocol;
using namespace JsonUtils;

QPointer<Client> ClientInstance = nullptr;

Client::Client(QObject *parent, const QString &filename)
    : QObject(parent)
    , m_isDiscardActionRefusable(true)
    , status(NotActive)
    , alive_count(1)
    , swap_pile(0)
    , heartbeatTimer(nullptr)
    , m_isObjectNameRecorded(false)
{
    ClientInstance = this;
    m_isGameOver = false;
    _m_lastServerSerial = 0;
    m_requestToken = 0;

    // One countdown per request, kept by the request itself. The room scene used to learn
    // about an expired countdown only from the dashboard widget, which meant any question
    // whose bar was drawn somewhere else (a seat's portrait) timed out without ever being
    // counted as idleness.
    m_requestCountdown = new QTimer(this);
    m_requestCountdown->setSingleShot(true);
    connect(m_requestCountdown, &QTimer::timeout, this, &Client::requestCountdownExpired);

    m_callbacks[S_COMMAND_CHECK_VERSION] = &Client::checkVersion;
    m_callbacks[S_COMMAND_SETUP] = &Client::setup;
    m_callbacks[S_COMMAND_NETWORK_DELAY_TEST] = &Client::networkDelayTest;
    m_callbacks[S_COMMAND_ADD_PLAYER] = &Client::addPlayer;
    m_callbacks[S_COMMAND_REMOVE_PLAYER] = &Client::removePlayer;
    m_callbacks[S_COMMAND_START_IN_X_SECONDS] = &Client::startInXs;
    m_callbacks[S_COMMAND_ARRANGE_SEATS] = &Client::arrangeSeats;
    m_callbacks[S_COMMAND_WARN] = &Client::warn;
    m_callbacks[S_COMMAND_SPEAK] = &Client::speak;
    m_callbacks[S_COMMAND_HEARTBEAT] = &Client::heartbeat;

    m_callbacks[S_COMMAND_GAME_START] = &Client::startGame;
    m_callbacks[S_COMMAND_GAME_OVER] = &Client::gameOver;

    m_callbacks[S_COMMAND_CHANGE_HP] = &Client::hpChange;
    m_callbacks[S_COMMAND_CHANGE_MAXHP] = &Client::maxhpChange;
    m_callbacks[S_COMMAND_KILL_PLAYER] = &Client::killPlayer;
    m_callbacks[S_COMMAND_REVIVE_PLAYER] = &Client::revivePlayer;
    m_callbacks[S_COMMAND_SHOW_CARD] = &Client::showCard;
    m_callbacks[S_COMMAND_UPDATE_CARD] = &Client::updateCard;
    m_callbacks[S_COMMAND_SET_MARK] = &Client::setMark;
    m_callbacks[S_COMMAND_LOG_SKILL] = &Client::log;
    m_callbacks[S_COMMAND_ATTACH_SKILL] = &Client::attachSkill;
    m_callbacks[S_COMMAND_MOVE_FOCUS] = &Client::moveFocus;
    m_callbacks[S_COMMAND_SET_EMOTION] = &Client::setEmotion;
    m_callbacks[S_COMMAND_INVOKE_SKILL] = &Client::skillInvoked;
    m_callbacks[S_COMMAND_SHOW_ALL_CARDS] = &Client::showAllCards;
    m_callbacks[S_COMMAND_SKILL_GONGXIN] = &Client::askForGongxin;
    m_callbacks[S_COMMAND_LOG_EVENT] = &Client::handleGameEvent;
    m_callbacks[S_COMMAND_ADD_HISTORY] = &Client::addHistory;
    m_callbacks[S_COMMAND_ANIMATE] = &Client::animate;
    m_callbacks[S_COMMAND_FIXED_DISTANCE] = &Client::setFixedDistance;
    m_callbacks[S_COMMAND_CARD_LIMITATION] = &Client::cardLimitation;
    m_callbacks[S_COMMAND_DISABLE_SHOW] = &Client::disableShow;
    m_callbacks[S_COMMAND_PERSPECTIVE_SYNC] = &Client::perspectiveSync;
    m_callbacks[S_COMMAND_TEAM_POOL] = &Client::teamPool;
    m_callbacks[S_COMMAND_TEAM_PICK] = &Client::teamPick;
    m_callbacks[S_COMMAND_TEAM_RECOMMEND_SYNC] = &Client::teamRecommend;
    m_callbacks[S_COMMAND_SPECTATE_SETTINGS_SYNC] = &Client::spectateSettingsSync;
    m_callbacks[S_COMMAND_SPECTATE_VIEWERS] = &Client::spectateViewers;
    m_callbacks[S_COMMAND_SPECTATE_MUTE] = &Client::spectateMute;
    m_callbacks[S_COMMAND_SPECTATE_DENIED] = &Client::spectateDenied;
    m_callbacks[S_COMMAND_OMNISCIENT_PATCH] = &Client::omniscientPatch;
    m_callbacks[S_COMMAND_NULLIFICATION_ASKED] = &Client::setNullification;
    m_callbacks[S_COMMAND_ENABLE_SURRENDER] = &Client::enableSurrender;
    m_callbacks[S_COMMAND_EXCHANGE_KNOWN_CARDS] = &Client::exchangeKnownCards;
    m_callbacks[S_COMMAND_SET_KNOWN_CARDS] = &Client::setKnownCards;
    m_callbacks[S_COMMAND_VIEW_GENERALS] = &Client::viewGenerals;
    m_callbacks[S_COMMAND_SET_DASHBOARD_SHADOW] = &Client::setDashboardShadow;

    m_callbacks[S_COMMAND_UPDATE_STATE_ITEM] = &Client::updateStateItem;
    m_callbacks[S_COMMAND_AVAILABLE_CARDS] = &Client::setAvailableCards;

    m_callbacks[S_COMMAND_GET_CARD] = &Client::getCards;
    m_callbacks[S_COMMAND_LOSE_CARD] = &Client::loseCards;
    m_callbacks[S_COMMAND_SET_PROPERTY] = &Client::updateProperty;
    m_callbacks[S_COMMAND_RESET_PILE] = &Client::resetPiles;
    m_callbacks[S_COMMAND_UPDATE_PILE] = &Client::setPileNumber;
    m_callbacks[S_COMMAND_SYNCHRONIZE_DISCARD_PILE] = &Client::synchronizeDiscardPile;
    m_callbacks[S_COMMAND_CARD_FLAG] = &Client::setCardFlag;
    m_callbacks[S_COMMAND_SET_SKILL_INVALIDITY] = &Client::setPlayerSkillInvalidity;
    m_callbacks[S_COMMAND_SET_SHOWN_HANDCARD] = &Client::setShownHandCards;
    m_callbacks[S_COMMAND_SET_BROKEN_EQUIP] = &Client::setBrokenEquips;
    m_callbacks[S_COMMAND_SET_HIDDEN_GENERAL] = &Client::setHiddenGenerals;
    m_callbacks[S_COMMAND_SET_SHOWN_HIDDEN_GENERAL] = &Client::setShownHiddenGeneral;

    // interactive methods
    m_interactions[S_COMMAND_CHOOSE_GENERAL] = &Client::askForGeneral;
    m_interactions[S_COMMAND_CHOOSE_PLAYER] = &Client::askForPlayerChosen;
    m_interactions[S_COMMAND_CHOOSE_ROLE] = &Client::askForAssign;
    m_interactions[S_COMMAND_CHOOSE_DIRECTION] = &Client::askForDirection;
    m_interactions[S_COMMAND_EXCHANGE_CARD] = &Client::askForExchange;
    m_interactions[S_COMMAND_ASK_PEACH] = &Client::askForSinglePeach;
    m_interactions[S_COMMAND_SKILL_GUANXING] = &Client::askForGuanxing;
    m_interactions[S_COMMAND_SKILL_GONGXIN] = &Client::askForGongxin;
    m_interactions[S_COMMAND_SKILL_YIJI] = &Client::askForYiji;
    m_interactions[S_COMMAND_PLAY_CARD] = &Client::activate;
    m_interactions[S_COMMAND_DISCARD_CARD] = &Client::askForDiscard;
    m_interactions[S_COMMAND_CHOOSE_SUIT] = &Client::askForSuit;
    m_interactions[S_COMMAND_CHOOSE_KINGDOM] = &Client::askForKingdom;
    m_interactions[S_COMMAND_RESPONSE_CARD] = &Client::askForCardOrUseCard;
    m_interactions[S_COMMAND_INVOKE_SKILL] = &Client::askForSkillInvoke;
    m_interactions[S_COMMAND_MULTIPLE_CHOICE] = &Client::askForChoice;
    m_interactions[S_COMMAND_NULLIFICATION] = &Client::askForNullification;
    m_interactions[S_COMMAND_SHOW_CARD] = &Client::askForCardShow;
    m_interactions[S_COMMAND_AMAZING_GRACE] = &Client::askForAG;
    m_interactions[S_COMMAND_PINDIAN] = &Client::askForPindian;
    m_interactions[S_COMMAND_CHOOSE_CARD] = &Client::askForCardChosen;
    m_interactions[S_COMMAND_CHOOSE_ORDER] = &Client::askForOrder;
    m_interactions[S_COMMAND_CHOOSE_ROLE_3V3] = &Client::askForRole3v3;
    m_interactions[S_COMMAND_SURRENDER] = &Client::askForSurrender;
    m_interactions[S_COMMAND_LUCK_CARD] = &Client::askForLuckCard;
    m_interactions[S_COMMAND_TRIGGER_ORDER] = &Client::askForTriggerOrder;

    m_callbacks[S_COMMAND_FILL_AMAZING_GRACE] = &Client::fillAG;
    m_callbacks[S_COMMAND_TAKE_AMAZING_GRACE] = &Client::takeAG;
    m_callbacks[S_COMMAND_CLEAR_AMAZING_GRACE] = &Client::clearAG;

    // 3v3 mode & 1v1 mode
    m_interactions[S_COMMAND_ASK_GENERAL] = &Client::askForGeneral3v3;
    m_interactions[S_COMMAND_ARRANGE_GENERAL] = &Client::startArrange;

    m_callbacks[S_COMMAND_FILL_GENERAL] = &Client::fillGenerals;
    m_callbacks[S_COMMAND_TAKE_GENERAL] = &Client::takeGeneral;
    m_callbacks[S_COMMAND_RECOVER_GENERAL] = &Client::recoverGeneral;
    m_callbacks[S_COMMAND_REVEAL_GENERAL] = &Client::revealGeneral;

    m_noNullificationThisTime = false;
    m_noNullificationTrickName = ".";
    m_lastPerspectiveSyncSerial = 0;
    m_omniscientChunkTotal = 0;
    m_omniscientSequential = false;
    m_omniscientCursor = 0;
    // Only a replay can be omniscient; the switch survives the reload that the
    // control bar triggers, which is why it lives in the config file.
    m_omniscientView = !filename.isEmpty() && Config.value("ReplayOmniscient", false).toBool();
    // A replay has no server to hand out the spectator's perspective, so the hands
    // of everyone but us stay covered until the omniscient switch is turned on.
    // Live games are told per viewer by the server.
    m_perspectiveHandVisible = filename.isEmpty() || m_omniscientView;
    m_disclosedHeadOldShown = false;
    m_disclosedDeputyOldShown = false;
    m_disclosedHeadGenuine = false;
    m_disclosedDeputyGenuine = false;
    m_spectateHandVisible = false;
    m_spectateRoleVisible = false;
    m_spectateAllowSpectate = true;
    m_spectateAllowSpeak = true;
    m_spectateMuted = false;

    Self = new ClientPlayer(this);
    Self->setScreenName(Config.UserName);
    Self->setProperty("avatar", Config.UserAvatar);
    connect(Self, SIGNAL(phase_changed()), this, SLOT(alertFocus()));
    connect(Self, SIGNAL(role_changed(QString)), this, SLOT(notifyRoleChange(QString)));

    players << Self;

    if (!filename.isEmpty()) {
        socket = nullptr;
        recorder = nullptr;

        replayer = new Replayer(this, filename);
        connect(replayer, SIGNAL(command_parsed(QString)), this, SLOT(processServerPacket(QString)));
    } else {
        socket = new NativeClientSocket;
        socket->setParent(this);

        recorder = new Recorder(this);

        connect(socket, SIGNAL(message_got(const char *)), recorder, SLOT(record(const char *)));
        connect(socket, SIGNAL(message_got(const char *)), this, SLOT(processServerPacket(const char *)));
        connect(socket, SIGNAL(error_message(QString)), this, SIGNAL(error_message(QString)));
        socket->connectToHost();

        replayer = nullptr;
    }

    lines_doc = new QTextDocument(this);

    prompt_doc = new QTextDocument(this);
    prompt_doc->setTextWidth(350);
#ifdef Q_OS_LINUX
    prompt_doc->setDefaultFont(QFont("DroidSansFallback"));
#else
    prompt_doc->setDefaultFont(QFont("SimHei"));
#endif
}

void Client::updateCard(const QVariant &val)
{
    if (JsonUtils::isNumber(val.type())) {
        // reset card
        int cardId = val.toInt();
        Card *card = _m_roomState.getCard(cardId);
        if (!card->isModified())
            return;
        _m_roomState.resetCard(cardId);
    } else {
        // update card
        JsonArray args = val.value<JsonArray>();
        Q_ASSERT(args.size() >= 5);
        int cardId = args[0].toInt();
        Card::Suit suit = (Card::Suit)args[1].toInt();
        int number = args[2].toInt();
        QString cardName = args[3].toString();
        QString skillName = args[4].toString();
        QString objectName = args[5].toString();
        QStringList flags;
        JsonUtils::tryParse(args[6], flags);

        Card *card = Sanguosha->cloneCard(cardName, suit, number, flags);
        card->setId(cardId);
        card->setSkillName(skillName);
        card->setObjectName(objectName);
        WrappedCard *wrapped = Sanguosha->getWrappedCard(cardId);
        Q_ASSERT(wrapped != nullptr);
        wrapped->copyEverythingFrom(card);
    }
}

void Client::setPlayerSkillInvalidity(const QVariant &arg)
{
    JsonArray a = arg.value<JsonArray>();
    if (a.length() == 3) {
        QString playerName = a.first().toString();
        ClientPlayer *player = getPlayer(playerName);
        if (player == nullptr)
            return;

        QString skill_name = a.value(1).toString();
        bool invalid = a.value(2).toBool();

        player->setSkillInvalidity(skill_name, invalid);
        emit skill_invalidity_changed(player);
    }
}

void Client::setShownHandCards(const QVariant &card_var)
{
    JsonArray card_str = card_var.value<JsonArray>();
    if (card_str.size() != 2)
        return;
    if (!JsonUtils::isString(card_str[0]))
        return;

    QString who = card_str[0].toString();
    QList<int> card_ids;
    JsonUtils::tryParse(card_str[1], card_ids);

    ClientPlayer *player = getPlayer(who);
    player->setShownHandcards(card_ids);
    player->changePile("shown_card", true, card_ids);
}

void Client::setBrokenEquips(const QVariant &card_var)
{
    JsonArray card_str = card_var.value<JsonArray>();
    if (card_str.size() != 2)
        return;
    if (!JsonUtils::isString(card_str[0]))
        return;

    QString who = card_str[0].toString();
    QList<int> card_ids;
    JsonUtils::tryParse(card_str[1], card_ids);

    ClientPlayer *player = getPlayer(who);

    player->setBrokenEquips(card_ids);
}

void Client::setHiddenGenerals(const QVariant &arg)
{
    JsonArray str = arg.value<JsonArray>();
    if (str.size() != 2)
        return;

    QString who = str[0].toString();
    QStringList names;
    if (JsonUtils::isString(str[1])) {
        QString generalString = str[1].toString();
        names = generalString.split("|");
    } else {
        int n = str[1].toInt();
        while (n-- > 0)
            names << "sujiangf";
    }
    ClientPlayer *player = getPlayer(who);
    player->setHiddenGenerals(names);
    player->changePile("huashencard", false, QList<int>());
}

void Client::setShownHiddenGeneral(const QVariant &arg)
{
    JsonArray str = arg.value<JsonArray>();
    if (str.size() != 2)
        return;

    QString who = str[0].toString();
    QString general = str[1].toString();

    ClientPlayer *player = getPlayer(who);
    player->setShownHiddenGeneral(general);
}

void Client::signup()
{
    if (replayer != nullptr)
        replayer->start();
    else {
        JsonArray arg;
        arg << QUrl(Config.HostAddress).path();
        arg << QString(Config.UserName.toUtf8().toBase64());
        arg << Config.UserAvatar;
        // Carry this machine's own four spectate switches, so joining a room starts from what
        // the player chose here. Hand and role have no key on a fresh installation and fall back
        // to false, which is the only way a seat starts closed.
        arg << Config.value("SpectateHandVisible", false).toBool();
        arg << Config.value("SpectateRoleVisible", false).toBool();
        arg << Config.value("SpectateAllowSpectate", true).toBool();
        arg << Config.value("SpectateAllowSpeak", true).toBool();
        notifyServer(S_COMMAND_SIGNUP, arg);
    }
}

void Client::networkDelayTest(const QVariant & /*unused*/)
{
    notifyServer(S_COMMAND_NETWORK_DELAY_TEST);
}

bool Client::isLocalConnection() const
{
    if (socket == nullptr)
        return false;

    return QHostAddress(socket->peerAddress()).isLoopback();
}

void Client::replyToServer(CommandType command, const QVariant &arg)
{
    m_requestCountdown->stop();
    if (socket != nullptr) {
        Packet packet(S_SRC_CLIENT | S_TYPE_REPLY | S_DEST_ROOM, command);
        packet.localSerial = _m_lastServerSerial;
        packet.setMessageBody(arg);
        socket->send(packet.toJson());
    }
}

void Client::handleGameEvent(const QVariant &arg)
{
    emit event_received(arg);
}

void Client::notifyServer(CommandType command, const QVariant &arg)
{
    if (socket != nullptr) {
        Packet packet(S_SRC_CLIENT | S_TYPE_NOTIFICATION | S_DEST_ROOM, command);
        packet.setMessageBody(arg);
        socket->send(packet.toJson());
    }
}

void Client::requestServer(CommandType command, const QVariant &arg)
{
    if (socket != nullptr) {
        Packet packet(S_SRC_CLIENT | S_TYPE_REQUEST | S_DEST_ROOM, command);
        packet.setMessageBody(arg);
        socket->send(packet.toJson());
    }
}

void Client::checkVersion(const QVariant &server_version)
{
    QString version = server_version.toString();
    QString version_number;
    QString mod_name;
    if (version.contains(QChar(':'))) {
        QStringList texts = version.split(QChar(':'));
        version_number = texts.value(0);
        mod_name = texts.value(1);
    } else {
        version_number = version;
        mod_name = "official";
    }

    emit version_checked(version_number, mod_name);
}

void Client::setup(const QVariant &setup_json)
{
    if ((socket != nullptr) && !socket->isConnected())
        return;

    QString setup_str = setup_json.toString();

    if (ServerInfo.parse(setup_str)) {
        emit server_connected();

        heartbeatTimer = new QTimer(this);
        connect(heartbeatTimer, &QTimer::timeout, [this]() -> void {
            notifyServer(S_COMMAND_HEARTBEAT);
        });
        heartbeatTimer->setSingleShot(false);
        heartbeatTimer->setInterval(60000);
        heartbeatTimer->start();

        notifyServer(S_COMMAND_TOGGLE_READY);
    } else {
        QMessageBox::warning(nullptr, tr("Warning"), tr("Setup string can not be parsed: %1").arg(setup_str));
    }
}

void Client::disconnectFromHost()
{
    if (replayer != nullptr) {
        // The counterpart of signup(): a replay client is fed by its replayer
        // instead of a socket, so cutting it off means stopping the replayer.
        replayer->stop();
        replayer->wait();
    } else if (socket != nullptr) {
        socket->disconnectFromHost();
        socket = nullptr;
    }
}

void Client::processServerPacket(const QString &cmd)
{
    processServerPacket(cmd.toLatin1().data());
}

void Client::processServerPacket(const char *cmd)
{
    if (m_isGameOver)
        return;
    Packet packet;
    if (packet.parse(cmd)) {
        if (packet.getPacketType() == S_TYPE_NOTIFICATION) {
            Callback callback = m_callbacks[packet.getCommandType()];
            if (callback != nullptr) {
                (this->*callback)(packet.getMessageBody());
            }
        } else if (packet.getPacketType() == S_TYPE_REQUEST) {
            if (replayer == nullptr)
                processServerRequest(packet);
            else if (packet.getCommandType() == QSanProtocol::S_COMMAND_CHOOSE_GENERAL) {
                if (isHegemonyGameMode(ServerInfo.GameMode) && ServerInfo.Enable2ndGeneral) {
                    Callback callback = m_interactions[S_COMMAND_CHOOSE_GENERAL];
                    if (callback != nullptr)
                        (this->*callback)(packet.getMessageBody());
                } else
                    processShowGeneral(packet);
            }
        }
    }
}

bool Client::processServerRequest(const Packet &packet)
{
    setStatus(NotActive);
    _m_lastServerSerial = packet.globalSerial;
    ++m_requestToken;
    CommandType command = packet.getCommandType();
    const QVariant &msg = packet.getMessageBody();

    if (replayer == nullptr) {
        //process count max
        int rate = Sanguosha->operationTimeRate(command, msg);
        Countdown countdown;
        countdown.current = 0;
        countdown.type = Countdown::S_COUNTDOWN_USE_DEFAULT;
        countdown.max = ServerInfo.getCommandTimeout(command, S_CLIENT_INSTANCE, rate);
        setCountdown(countdown);
    }

    Callback callback = m_interactions[command];
    if (callback == nullptr) {
        m_requestCountdown->stop();
        return false;
    }

    // The request owns its own countdown so that the expiry is seen even when the bar the
    // user watches is not the dashboard's. doTimeout de-duplicates by request serial, so
    // the widget path and this path cannot both be counted.
    if (replayer == nullptr && m_countdown.max > 0)
        m_requestCountdown->start(int(qMin<qlonglong>(m_countdown.max, 0x7fffffff)));
    else
        m_requestCountdown->stop();

    (this->*callback)(msg);
    return true;
}

void Client::processShowGeneral(const Packet &packet)
{
    const QVariant &arg = packet.getMessageBody();
    QStringList names;
    if (!JsonUtils::tryParse(arg, names))
        return;

    emit generals_viewed("View Generals", names);
}

void Client::addPlayer(const QVariant &player_info)
{
    if (!player_info.canConvert<JsonArray>())
        return;

    JsonArray info = player_info.value<JsonArray>();
    if (info.size() < 3)
        return;

    QString name = info[0].toString();
    QString screen_name = QString::fromUtf8(QByteArray::fromBase64(info[1].toString().toLatin1()));
    QString avatar = info[2].toString();

    ClientPlayer *player = new ClientPlayer(this);
    player->setObjectName(name);
    player->setScreenName(screen_name);
    player->setProperty("avatar", avatar);

    players << player;
    alive_count++;
    emit player_added(player);
}

void Client::updateProperty(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (!JsonUtils::isStringArray(args, 0, 2))
        return;
    QString object_name = args[0].toString();
    // The room addresses our own seat as "MG_SELF". Everything below keys off the real
    // name (known faces, the seat we are watching), so resolve it once here.
    if (Self != nullptr && object_name == QSanProtocol::S_PLAYER_SELF_REFERENCE_ID)
        object_name = Self->objectName();
    ClientPlayer *player = getPlayer(object_name);
    if (player == nullptr)
        return;

    // A slot that really gets revealed while we are watching a seat stays revealed
    // after we leave; remember it so the borrowed face is not put back as "anjiang".
    // A slot turned face down again (a seal, or the owner hiding himself) stops being
    // genuine, and the borrowed face has to go back on it at once.
    const QString property = args[1].toString();
    const QString value = args[2].toString();
    const bool disclosed = !m_disclosedPlayer.isEmpty() && object_name == m_disclosedPlayer;
    // Seats whose hidden face is ours to know: our own, the one we spectate, and every
    // seat during an omniscient replay (the recording carries the real names).
    const bool watched = (Self != nullptr && object_name == Self->objectName())
        || (!m_perspectiveTargetName.isEmpty() && object_name == m_perspectiveTargetName);
    const bool omniscient = m_omniscientView && (replayer != nullptr);

    QString previous;
    if (property == "general")
        previous = player->getGeneralName();
    else if (property == "general2")
        previous = player->getGeneral2Name();

    if (disclosed) {
        if (property == "general_showed")
            m_disclosedHeadGenuine = args[2].toBool();
        else if (property == "general2_showed")
            m_disclosedDeputyGenuine = args[2].toBool();
        else if (property == "general")
            m_disclosedHeadGenuine = value != "anjiang";
        else if (property == "general2")
            m_disclosedDeputyGenuine = value != "anjiang";
    }

    player->setProperty(property.toLatin1().constData(), value);

    // Remember every face we are actually handed, so covering the card later cannot make
    // the art and its skills vanish (see updateSkillButtons and recallHiddenGeneral).
    if ((property == "general" || property == "general2") && !value.isEmpty() && value != "anjiang") {
        QStringList &known = m_knownGenerals[object_name];
        while (known.size() < 2)
            known << QString();
        known[property == "general" ? 0 : 1] = value;
    }

    if (property == "general" || property == "general2") {
        const bool head = (property == "general");
        if (value == "anjiang") {
            if (disclosed && !(head ? m_disclosedHeadName : m_disclosedDeputyName).isEmpty()) {
                if (head)
                    reapplyBorrowedHead(player);
                else
                    reapplyBorrowedDeputy(player);
            } else {
                QString known;
                if (omniscient)
                    known = m_omniscientGenerals.value(object_name).value(head ? 0 : 1);
                else if (watched)
                    known = previous;

                if (!known.isEmpty() && known != "anjiang")
                    recallHiddenGeneral(player, known, head);
            }
        } else if (isHegemonyGameMode(ServerInfo.GameMode) && (watched || omniscient)
                   && !(head ? player->hasShownGeneral() : player->hasShownGeneral2())) {
            // A name handed over while the card stays face down (a hero swap on a hidden
            // slot): the card may show that name to its owner, but it is still hidden
            // from the table, and the ribbon says so.
            player->setProperty(head ? "perspective_hidden_head" : "perspective_hidden_deputy", true);
            emit perspective_disclosure_changed();
        }
    } else if (property == "general_showed" && !args[2].toBool()) {
        // Nobody publishes the placeholder to its owner, so our own seat keeps the real
        // name while only the flag goes down. A seat we may look at keeps its face and
        // takes the ribbon; the skills that the room just stripped come back with it.
        if (watched || omniscient) {
            const QString name = player->getGeneralName();
            if (!name.isEmpty() && name != "anjiang")
                recallHiddenGeneral(player, name, true);
        }
    } else if (property == "general2_showed" && !args[2].toBool()) {
        if (watched || omniscient) {
            const QString name = player->getGeneral2Name();
            if (!name.isEmpty() && name != "anjiang")
                recallHiddenGeneral(player, name, false);
        }
    } else if (property == "general_showed" && args[2].toBool()) {
        clearBorrowedGeneral(player, true);
    } else if (property == "general2_showed" && args[2].toBool()) {
        clearBorrowedGeneral(player, false);
    }
}

void Client::removePlayer(const QVariant &player_name)
{
    QString name = player_name.toString();
    ClientPlayer *player = findChild<ClientPlayer *>(name);
    if (player != nullptr) {
        player->setParent(nullptr);
        alive_count--;
        emit player_removed(name);
        players.removeOne(player);
        connect(this, &Client::destroyed, player, &ClientPlayer::deleteLater);
    }
}

bool Client::_loseSingleCard(int card_id, CardsMoveStruct move)
{
    const Card *card = Sanguosha->getCard(card_id);
    if (move.from != nullptr)
        move.from->removeCard(card, move.from_place);
    else {
        if (move.from_place == Player::DiscardPile)
            discarded_list.removeOne(card);
        else if (move.from_place == Player::DrawPile && !Self->hasFlag("marshalling"))
            pile_num--;
    }
    return true;
}

bool Client::_getSingleCard(int card_id, CardsMoveStruct move)
{
    const Card *card = Sanguosha->getCard(card_id);
    if (move.to != nullptr)
        move.to->addCard(card, move.to_place);
    else {
        if (move.to_place == Player::DrawPile)
            pile_num++;
        else if (move.to_place == Player::DiscardPile)
            discarded_list.prepend(card);
    }
    return true;
}

void Client::getCards(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    Q_ASSERT(args.size() >= 1);
    int moveId = args[0].toInt();
    QList<CardsMoveStruct> moves;
    for (int i = 1; i < args.length(); i++) {
        CardsMoveStruct move;
        if (!move.tryParse(args[i]))
            return;
        move.from = getPlayer(move.from_player_name);
        move.to = getPlayer(move.to_player_name);
        moves.append(move);
    }

    applyOmniscientIds(moveId, moves);

    for (int i = 0; i < moves.size(); i++) {
        CardsMoveStruct &move = moves[i];
        Player::Place dstPlace = move.to_place;

        if (dstPlace == Player::PlaceSpecial)
            ((ClientPlayer *)move.to)->changePile(move.to_pile_name, true, move.card_ids);
        else {
            foreach (int card_id, move.card_ids)
                _getSingleCard(card_id, move); // DDHEJ->DDHEJ, DDH/EJ->EJ
        }

        // Sync known_cards for whoever's hand we track: a spectate target or a
        // teammate whose hand is shared with us in the two team modes
        if (move.to != nullptr && dstPlace == Player::PlaceHand && isTrackedHandTarget(move.to->objectName())) {
            ClientPlayer *target = qobject_cast<ClientPlayer *>(move.to);
            if (target != nullptr) {
                foreach (int card_id, move.card_ids) {
                    if (card_id != Card::S_UNKNOWN_CARD_ID) {
                        const Card *card = Sanguosha->getCard(card_id);
                        if (card != nullptr)
                            target->addKnownHandCard(card);
                    }
                }
            }
        }
    }
    updatePileNum();
    emit move_cards_got(moveId, moves);
}

void Client::loseCards(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    Q_ASSERT(args.size() >= 1);
    int moveId = args[0].toInt();
    QList<CardsMoveStruct> moves;
    for (int i = 1; i < args.length(); i++) {
        CardsMoveStruct move;
        if (!move.tryParse(args[i]))
            return;
        move.from = getPlayer(move.from_player_name);
        move.to = getPlayer(move.to_player_name);
        moves.append(move);
    }

    applyOmniscientIds(moveId, moves);

    for (int i = 0; i < moves.size(); i++) {
        CardsMoveStruct &move = moves[i];
        Player::Place srcPlace = move.from_place;
        if (srcPlace == Player::PlaceSpecial)
            ((ClientPlayer *)move.from)->changePile(move.from_pile_name, false, move.card_ids);
        else {
            foreach (int card_id, move.card_ids)
                _loseSingleCard(card_id, move); // DDHEJ->DDHEJ, DDH/EJ->EJ
        }

        // Same tracking as getCards: the tracked hand loses these cards
        if (move.from != nullptr && srcPlace == Player::PlaceHand && isTrackedHandTarget(move.from->objectName())) {
            ClientPlayer *target = qobject_cast<ClientPlayer *>(move.from);
            if (target != nullptr) {
                foreach (int card_id, move.card_ids)
                    target->removeKnownHandCard(card_id);
            }
        }
    }
    updatePileNum();
    emit move_cards_lost(moveId, moves);
}

void Client::onPlayerChooseGeneral(const QString &item_name)
{
    setStatus(NotActive);
    if (!item_name.isEmpty()) {
        replyToServer(S_COMMAND_CHOOSE_GENERAL, item_name);
        Sanguosha->playSystemAudioEffect("choose-item");
    }
}

void Client::requestCheatRunScript(const QString &script)
{
    if (getStatus() != Playing)
        return;

    JsonArray cheatReq;
    cheatReq << (int)S_CHEAT_RUN_SCRIPT;
    cheatReq << script;
    JsonDocument doc(cheatReq);
    QString cheatStr = QString::fromUtf8(doc.toJson());
    CheatCard *card = new CheatCard;
    card->setUserString(cheatStr);
    onPlayerResponseCard(card);
}

void Client::requestCheatRevive(const QString &name)
{
    if (getStatus() != Playing)
        return;

    JsonArray cheatReq;
    cheatReq << (int)S_CHEAT_REVIVE_PLAYER;
    cheatReq << name;
    JsonDocument doc(cheatReq);
    QString cheatStr = QString::fromUtf8(doc.toJson());
    CheatCard *card = new CheatCard;
    card->setUserString(cheatStr);
    onPlayerResponseCard(card);
}

void Client::requestCheatDamage(const QString &source, const QString &target, DamageStruct::Nature nature, int points)
{
    if (getStatus() != Playing)
        return;

    JsonArray cheatReq;
    JsonArray cheatArg;
    cheatArg << source;
    cheatArg << target;
    cheatArg << (int)nature;
    cheatArg << points;

    cheatReq << (int)S_CHEAT_MAKE_DAMAGE;
    cheatReq << QVariant(cheatArg);
    JsonDocument doc(cheatReq);
    QString cheatStr = QString::fromUtf8(doc.toJson());
    CheatCard *card = new CheatCard;
    card->setUserString(cheatStr);
    onPlayerResponseCard(card);
}

void Client::requestCheatKill(const QString &killer, const QString &victim)
{
    if (getStatus() != Playing)
        return;

    JsonArray cheatReq;
    cheatReq << (int)S_CHEAT_KILL_PLAYER;
    cheatReq << QVariant(JsonArray() << killer << victim);
    JsonDocument doc(cheatReq);
    QString cheatStr = QString::fromUtf8(doc.toJson());
    CheatCard *card = new CheatCard;
    card->setUserString(cheatStr);
    onPlayerResponseCard(card);
}

void Client::requestCheatGetOneCard(int card_id)
{
    if (getStatus() != Playing)
        return;

    JsonArray cheatReq;
    cheatReq << (int)S_CHEAT_GET_ONE_CARD;
    cheatReq << card_id;
    JsonDocument doc(cheatReq);
    QString cheatStr = QString::fromUtf8(doc.toJson());
    CheatCard *card = new CheatCard;
    card->setUserString(cheatStr);
    onPlayerResponseCard(card);
}

void Client::requestCheatChangeGeneral(const QString &name, bool isSecondaryHero)
{
    if (getStatus() != Playing)
        return;

    JsonArray cheatReq;
    cheatReq << (int)S_CHEAT_CHANGE_GENERAL;
    cheatReq << name;
    cheatReq << isSecondaryHero;
    JsonDocument doc(cheatReq);
    QString cheatStr = QString::fromUtf8(doc.toJson());
    CheatCard *card = new CheatCard;
    card->setUserString(cheatStr);
    onPlayerResponseCard(card);
}

void Client::addRobot()
{
    notifyServer(S_COMMAND_ADD_ROBOT);
}

void Client::fillRobots()
{
    notifyServer(S_COMMAND_FILL_ROBOTS);
}

void Client::onPlayerResponseCard(const Card *card, const QList<const Player *> &targets)
{
    if (Self->hasFlag("Client_PreventPeach")) {
        Self->setFlags("-Client_PreventPeach");
        Self->removeCardLimitation("use", "Peach$0", "Global_PreventPeach");
    }
    if ((status & ClientStatusBasicMask) == Responding)
        _m_roomState.setCurrentCardUsePattern(QString());
    if (card == nullptr) {
        replyToServer(S_COMMAND_RESPONSE_CARD);
    } else {
        JsonArray targetNames;
        if (!card->targetFixed(Self)) {
            foreach (const Player *target, targets)
                targetNames << target->objectName();
        }

        replyToServer(S_COMMAND_RESPONSE_CARD, JsonArray() << card->toString() << QVariant::fromValue(targetNames));

        if (card->isVirtualCard() && (card->parent() == nullptr))
            delete card;
    }

    setStatus(NotActive);
}

void Client::startInXs(const QVariant &left_seconds)
{
    if (!m_isObjectNameRecorded) {
        m_isObjectNameRecorded = true;
        Config.setValue("LastSelfObjectName", Self->objectName());
    }

    int seconds = left_seconds.toInt();
    if (seconds > 0)
        lines_doc->setHtml(tr("<p align = \"center\">Game will start in <b>%1</b> seconds...</p>").arg(seconds));
    else
        lines_doc->setHtml(QString());

    emit start_in_xs();
    if (seconds == 0) {
        emit avatars_hiden();
    }
}

void Client::arrangeSeats(const QVariant &seats_arr)
{
    QStringList player_names;
    if (seats_arr.canConvert<JsonArray>()) {
        JsonArray seats = seats_arr.value<JsonArray>();
        foreach (const QVariant &seat, seats)
            player_names << seat.toString();
    }
    players.clear();

    for (int i = 0; i < player_names.length(); i++) {
        ClientPlayer *player = findChild<ClientPlayer *>(player_names.at(i));

        Q_ASSERT(player != nullptr);

        player->setSeat(i + 1);
        if (i > 0) {
            ClientPlayer *prev_player = findChild<ClientPlayer *>(player_names.at(i - 1));
            prev_player->setNext(player->objectName());

            if (i == player_names.length() - 1) {
                ClientPlayer *first_player = findChild<ClientPlayer *>(player_names.first());
                player->setNext(first_player->objectName());
            }
        }
        players << player;
    }

    QList<const ClientPlayer *> seats;
    int self_index = players.indexOf(Self);

    Q_ASSERT(self_index != -1);

    for (int i = self_index + 1; i < players.length(); i++)
        seats.append(players.at(i));
    for (int i = 0; i < self_index; i++)
        seats.append(players.at(i));

    Q_ASSERT(seats.length() == players.length() - 1);

    emit seats_arranged(seats);
}

void Client::notifyRoleChange(const QString &new_role)
{
    if (isNormalGameMode(ServerInfo.GameMode) && !new_role.isEmpty()) {
        QString prompt_str = tr("Your role is %1").arg(Sanguosha->translate(new_role));
        if (new_role != "lord")
            prompt_str += tr("\n wait for the lord player choosing general, please");
        lines_doc->setHtml(QString("<p align = \"center\">%1</p>").arg(prompt_str));
    }
}

void Client::activate(const QVariant &playerId)
{
    setStatus(playerId.toString() == Self->objectName() ? Playing : NotActive);
}

void Client::startGame(const QVariant &arg)
{
    Sanguosha->registerRoom(this);
    _m_roomState.reset();

    JsonArray arr = arg.value<JsonArray>();
    lord_name = arr[0].toString();

    alive_count = players.count();

    emit game_started();
}

void Client::hpChange(const QVariant &change_str)
{
    JsonArray change = change_str.value<JsonArray>();
    if (change.size() != 3)
        return;
    if (!JsonUtils::isString(change[0]) || !JsonUtils::isNumber(change[1]) || !JsonUtils::isNumber(change[2]))
        return;

    QString who = change[0].toString();
    int delta = change[1].toInt();

    int nature_index = change[2].toInt();
    DamageStruct::Nature nature = DamageStruct::Normal;
    if (nature_index > 0)
        nature = (DamageStruct::Nature)nature_index;

    emit hp_changed(who, delta, nature, nature_index == -1);
}

void Client::maxhpChange(const QVariant &change_str)
{
    JsonArray change = change_str.value<JsonArray>();
    if (change.size() != 2)
        return;
    if (!JsonUtils::isString(change[0]) || !JsonUtils::isNumber(change[1]))
        return;

    QString who = change[0].toString();
    int delta = change[1].toInt();
    emit maxhp_changed(who, delta);
}

void Client::setStatus(Status status)
{
    Status old_status = this->status;
    this->status = status;
    if (status == Client::Playing)
        _m_roomState.setCurrentCardUseReason(CardUseStruct::CARD_USE_REASON_PLAY);
    else if (status == Responding)
        _m_roomState.setCurrentCardUseReason(CardUseStruct::CARD_USE_REASON_RESPONSE);
    else if (status == RespondingUse)
        _m_roomState.setCurrentCardUseReason(CardUseStruct::CARD_USE_REASON_RESPONSE_USE);
    else
        _m_roomState.setCurrentCardUseReason(CardUseStruct::CARD_USE_REASON_UNKNOWN);
    emit status_changed(old_status, status);
}

Client::Status Client::getStatus() const
{
    return status;
}

void Client::cardLimitation(const QVariant &limit)
{
    JsonArray args = limit.value<JsonArray>();
    if (args.size() != 7)
        return;

    QString object_name = args[4].toString();
    ClientPlayer *player = getPlayer(object_name);
    if (player == nullptr)
        return;

    bool set = args[0].toBool();
    bool single_turn = args[3].toBool();
    if (args[1].isNull() && args[2].isNull()) {
        player->clearCardLimitation(single_turn);
    } else {
        if (!JsonUtils::isString(args[1]) || !JsonUtils::isString(args[2]) || !JsonUtils::isString(args[5]))
            return;
        QString limit_list = args[1].toString();
        QString pattern = args[2].toString();
        QString reason = args[5].toString();
        bool clearReason = args[6].toBool();
        if (set)
            player->setCardLimitation(limit_list, pattern, reason, single_turn);
        else
            player->removeCardLimitation(limit_list, pattern, reason, clearReason);
    }
}

void Client::disableShow(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() != 4)
        return;

    ClientPlayer *p = getPlayer(args[0].toString());
    if (p == nullptr)
        return;

    bool set = args[1].toBool();
    QString reason = args[3].toString();
    if (set) {
        QString flags = args[2].toString();
        p->setDisableShow(flags, reason);
    } else
        p->removeDisableShow(reason);
}

void Client::setNullification(const QVariant &str)
{
    if (!JsonUtils::isString(str))
        return;
    QString astr = str.toString();
    if (astr != ".") {
        if (m_noNullificationTrickName == ".") {
            m_noNullificationThisTime = false;
            m_noNullificationTrickName = astr;
            emit nullification_asked(true);
        }
    } else {
        m_noNullificationThisTime = false;
        m_noNullificationTrickName = ".";
        emit nullification_asked(false);
    }
}

void Client::enableSurrender(const QVariant &enabled)
{
    if (!JsonUtils::isBool(enabled))
        return;
    bool en = enabled.toBool();
    emit surrender_enabled(en);
}

void Client::exchangeKnownCards(const QVariant &players)
{
    JsonArray args = players.value<JsonArray>();
    if (args.size() != 2 || !JsonUtils::isString(args[0]) || !JsonUtils::isString(args[1]))
        return;
    ClientPlayer *a = getPlayer(args[0].toString());
    ClientPlayer *b = getPlayer(args[1].toString());
    QList<int> a_known;
    QList<int> b_known;
    foreach (const Card *card, a->getHandcards())
        a_known << card->getId();
    foreach (const Card *card, b->getHandcards())
        b_known << card->getId();
    a->setCards(b_known);
    b->setCards(a_known);
}

void Client::setKnownCards(const QVariant &set_str)
{
    JsonArray set = set_str.value<JsonArray>();
    if (set.size() != 2)
        return;
    QString name = set[0].toString();
    ClientPlayer *player = getPlayer(name);
    if (player == nullptr)
        return;
    QList<int> ids;
    JsonUtils::tryParse(set[1], ids);
    player->setCards(ids);
}

void Client::viewGenerals(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() != 2 || !JsonUtils::isString(args[0]))
        return;
    QString reason = args[0].toString();
    QStringList names;
    if (!JsonUtils::tryParse(args[1], names))
        return;
    emit generals_viewed(reason, names);
}

Replayer *Client::getReplayer() const
{
    return replayer;
}

QString Client::getPlayerName(const QString &str)
{
    QRegExp rx("sgs\\d+");
    QString general_name;
    if (rx.exactMatch(str)) {
        ClientPlayer *player = getPlayer(str);
        general_name = player->getGeneralName();
        general_name = Sanguosha->translate(general_name);
        if (player->getGeneral2() != nullptr)
            general_name.append("/" + Sanguosha->translate(player->getGeneral2Name()));
        //if (ServerInfo.EnableSame || player->getGeneralName() == "anjiang")
        //    general_name = QString("%1[%2]").arg(general_name).arg(player->getSeat());

        if (isHegemonyGameMode(ServerInfo.GameMode)) {
            if (ServerInfo.Enable2ndGeneral) {
                if (player->getGeneralName() == "anjiang" && player->getGeneral2() != nullptr && player->getGeneral2Name() == "anjiang") {
                    general_name = Sanguosha->translate(QString("SEAT(%1)").arg(QString::number(player->getInitialSeat())));
                }
            } else if (player->getGeneralName() == "anjiang") {
                general_name = Sanguosha->translate(QString("SEAT(%1)").arg(QString::number(player->getInitialSeat())));
            }
        }

        return general_name;
    } else
        return Sanguosha->translate(str);
}

QString Client::getSkillNameToInvoke() const
{
    return skill_to_invoke;
}

void Client::onPlayerInvokeSkill(bool invoke)
{
    if (skill_name == "surrender") {
        replyToServer(S_COMMAND_SURRENDER, invoke);
        skill_name.clear();
    } else
        replyToServer(S_COMMAND_INVOKE_SKILL, invoke);
    setStatus(NotActive);
}

QString Client::setPromptList(const QStringList &texts)
{
    QString prompt = Sanguosha->translate(texts.at(0));
    if (texts.length() >= 2)
        prompt.replace("%src", getPlayerName(texts.at(1)));

    if (texts.length() >= 3)
        prompt.replace("%dest", getPlayerName(texts.at(2)));

    if (texts.length() >= 5) {
        QString arg2 = Sanguosha->translate(texts.at(4));
        prompt.replace("%arg2", arg2);
    }

    if (texts.length() >= 4) {
        QString arg = Sanguosha->translate(texts.at(3));
        prompt.replace("%arg", arg);
    }

    prompt_doc->setHtml(prompt);
    return prompt;
}

void Client::commandFormatWarning(const QString &str, const QRegExp &rx, const char *command)
{
    QString text = tr("The argument (%1) of command %2 does not conform the format %3").arg(str).arg(command).arg(rx.pattern());
    QMessageBox::warning(nullptr, tr("Command format warning"), text);
}

QString Client::_processCardPattern(const QString &pattern)
{
    const QChar c = pattern.at(pattern.length() - 1);
    if (c == '!' || c.isNumber())
        return pattern.left(pattern.length() - 1);

    return pattern;
}

void Client::askForCardOrUseCard(const QVariant &cardUsage)
{
    JsonArray usage = cardUsage.value<JsonArray>();
    if (usage.size() < 2 || !JsonUtils::isString(usage[0]) || !JsonUtils::isString(usage[1]))
        return;
    QString card_pattern = usage[0].toString();
    _m_roomState.setCurrentCardUsePattern(card_pattern);
    QString textsString = usage[1].toString();
    QStringList texts = textsString.split(":");
    int index = usage[3].toInt();
    highlight_skill_name = usage.value(4).toString();

    if (texts.isEmpty())
        return;
    else
        setPromptList(texts);

    m_isDiscardActionRefusable = !card_pattern.endsWith("!");

    QString temp_pattern = _processCardPattern(card_pattern);
    QRegExp rx("^@@?(\\w+)(-card)?$");
    if (rx.exactMatch(temp_pattern)) {
        QString skill_name = rx.capturedTexts().at(1);
        const Skill *skill = Sanguosha->getSkill(skill_name);
        if (skill != nullptr) {
            QString text = prompt_doc->toHtml();
            if (index != 0)
                text.append(tr("<br/> <b>Notice</b>: %1<br/>").arg(skill->getNotice(index)));
            prompt_doc->setHtml(text);
        }
    }

    Status status = Responding;
    if (usage.size() >= 3 && JsonUtils::isNumber(usage[2])) {
        Card::HandlingMethod method = (Card::HandlingMethod)(usage[2].toInt());
        switch (method) {
        case Card::MethodDiscard:
            status = RespondingForDiscard;
            break;
        case Card::MethodUse:
            status = RespondingUse;
            break;
        case Card::MethodResponse:
            status = Responding;
            break;
        default:
            status = RespondingNonTrigger;
            break;
        }
    }
    setStatus(status);
}

void Client::askForSkillInvoke(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (!JsonUtils::isStringArray(args, 0, 1))
        return;

    QString skill_name = args[0].toString();
    QString data = args[1].toString();

    skill_to_invoke = skill_name;
    highlight_skill_name = skill_name;

    QString text;
    if (data.isEmpty()) {
        text = tr("Do you want to invoke skill [%1] ?").arg(Sanguosha->translate(skill_name));
        prompt_doc->setHtml(text);
    } else if (data.startsWith("playerdata:")) {
        QString name = getPlayerName(data.split(":").last());
        text = tr("Do you want to invoke skill [%1] to %2 ?").arg(Sanguosha->translate(skill_name)).arg(name);
        prompt_doc->setHtml(text);
    } else if (skill_name.startsWith("cv_")) {
        setPromptList(QStringList() << "@sp_convert" << QString() << QString() << data);
    } else {
        QStringList texts = data.split(":");
        text = QString("%1:%2").arg(skill_name).arg(texts.first());
        texts.replace(0, text);
        setPromptList(texts);
    }

    setStatus(AskForSkillInvoke);
}

void Client::onPlayerMakeChoice()
{
    QString option = sender()->objectName();
    replyToServer(S_COMMAND_MULTIPLE_CHOICE, option);
    setStatus(NotActive);
}

void Client::askForSurrender(const QVariant &initiator)
{
    if (!JsonUtils::isString(initiator))
        return;

    QString text = tr("%1 initiated a vote for disadvataged side to claim "
                      "capitulation. Click \"OK\" to surrender or \"Cancel\" to resist.")
                       .arg(Sanguosha->translate(initiator.toString()));
    text.append(tr("<br/> <b>Notice</b>: if all people on your side decides to surrender. "
                   "You'll lose this game."));
    skill_name = "surrender";

    prompt_doc->setHtml(text);
    setStatus(AskForSkillInvoke);
}

void Client::askForLuckCard(const QVariant & /*unused*/)
{
    skill_to_invoke = "luck_card";
    prompt_doc->setHtml(tr("Do you want to use the luck card?"));
    setStatus(AskForSkillInvoke);
}

void Client::askForNullification(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() != 3 || !JsonUtils::isString(args[0]) || !(args[1].isNull() || JsonUtils::isString(args[1])) || !JsonUtils::isString(args[2]))
        return;

    QString trick_name = args[0].toString();
    const QVariant &source_name = args[1];
    ClientPlayer *target_player = getPlayer(args[2].toString());

    if ((target_player == nullptr) || (target_player->getGeneral() == nullptr))
        return;

    ClientPlayer *source = nullptr;
    if (!source_name.isNull())
        source = getPlayer(source_name.toString());

    const Card *trick_card = Sanguosha->findChild<const Card *>(trick_name);
    if (Config.NeverNullifyMyTrick && source == Self) {
        if (trick_card->isKindOf("SingleTargetTrick") || trick_card->isKindOf("IronChain")) {
            onPlayerResponseCard(nullptr);
            return;
        }
    }
    if (m_noNullificationThisTime && m_noNullificationTrickName == trick_name) {
        if (trick_card->isKindOf("AOE") || trick_card->isKindOf("GlobalEffect")) {
            onPlayerResponseCard(nullptr);
            return;
        }
    }

    if (source == nullptr) {
        prompt_doc->setHtml(
            tr("Do you want to use nullification to trick card %1 from %2?").arg(Sanguosha->translate(trick_card->objectName())).arg(getPlayerName(target_player->objectName())));
    } else {
        prompt_doc->setHtml(tr("%1 used trick card %2 to %3 <br>Do you want to use nullification?")
                                .arg(getPlayerName(source->objectName()))
                                .arg(Sanguosha->translate(trick_name))
                                .arg(getPlayerName(target_player->objectName())));
    }

    _m_roomState.setCurrentCardUsePattern("nullification");
    m_isDiscardActionRefusable = true;

    setStatus(RespondingUse);
}

void Client::onPlayerChooseCard(int card_id)
{
    QVariant reply = QVariant();
    if (card_id != -2)
        reply = card_id;
    replyToServer(S_COMMAND_CHOOSE_CARD, reply);
    setStatus(NotActive);
}

void Client::onPlayerChoosePlayer(const Player *player)
{
    if (player == nullptr && !m_isDiscardActionRefusable)
        player = findChild<const Player *>(players_to_choose.first());

    replyToServer(S_COMMAND_CHOOSE_PLAYER, (player == nullptr) ? QVariant() : player->objectName());
    setStatus(NotActive);
}

void Client::onPlayerChooseOption(const QString &choice)
{
    replyToServer(S_COMMAND_MULTIPLE_CHOICE, choice);
    setStatus(NotActive);
}

void Client::onPlayerChooseTriggerOrder(const QString &choice)
{
    replyToServer(S_COMMAND_TRIGGER_ORDER, choice);
    setStatus(NotActive);
}

void Client::trust()
{
    m_requestCountdown->stop();
    notifyServer(S_COMMAND_TRUST);

    if (Self->getState() == "trust")
        Sanguosha->playSystemAudioEffect("untrust");
    else
        Sanguosha->playSystemAudioEffect("trust");

    setStatus(NotActive);
}

void Client::preshow(const QString &skill_name, const bool isPreshowed) //, bool head
{
    JsonArray arg;
    arg << skill_name;
    arg << isPreshowed;
    //arg << head;
    requestServer(S_COMMAND_PRESHOW, arg);
    //notifyServer(S_COMMAND_SKIN_CHANGE, skinInfo);
    Self->setSkillPreshowed(skill_name, isPreshowed);

    //emit head_preshowed();
    //if (head)
    emit head_preshowed();
    //else
    emit deputy_preshowed();
}

void Client::requestSurrender()
{
    if (getStatus() != Playing)
        return;

    onPlayerResponseCard(new SurrenderCard);
}

void Client::requestPerspectiveSwitch(const QString &targetName, bool acceptMute)
{
    JsonArray arg;
    arg << targetName << acceptMute;
    notifyServer(S_COMMAND_PERSPECTIVE_REQUEST, QVariant(arg));
}

void Client::switchPerspectiveLocally(const QString &targetName)
{
    if (m_perspectiveTargetName == targetName)
        return;

    m_perspectiveTargetName = targetName;
    // Same signal the server-driven sync emits, so RoomScene rebuilds when needed.
    emit perspective_changed(targetName, QList<int>(), QVariantMap());
}

void Client::updateSpectateSettings(bool handVisible, bool roleVisible, bool allowSpectate, bool allowSpeak)
{
    // All four are remembered, so the next game starts from the choice this player made in the
    // last one. An untouched installation has no keys at all, which is why hand and role read
    // back as false there: closed until the owner opens them.
    Config.setValue("SpectateHandVisible", handVisible);
    Config.setValue("SpectateRoleVisible", roleVisible);
    Config.setValue("SpectateAllowSpectate", allowSpectate);
    Config.setValue("SpectateAllowSpeak", allowSpeak);

    JsonArray arg;
    arg << handVisible << roleVisible << allowSpectate << allowSpeak;
    notifyServer(S_COMMAND_SPECTATE_SETTINGS, QVariant(arg));
}

void Client::kickSpectator(const QString &viewerName)
{
    notifyServer(S_COMMAND_SPECTATE_KICK, viewerName);
}

void Client::omniscientPatch(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 3)
        return;

    const int seq = args.at(0).toInt();
    const int total = args.at(1).toInt();
    const QString chunk = args.at(2).toString();
    if (total <= 0 || seq < 0 || seq >= total)
        return;

    if (m_omniscientChunkTotal != total) {
        m_omniscientChunks.clear();
        m_omniscientChunkTotal = total;
    }

    m_omniscientChunks[seq] = chunk;
    if (m_omniscientChunks.size() < total)
        return;

    QString payload;
    for (int i = 0; i < total; i++)
        payload += m_omniscientChunks.value(i);
    m_omniscientPayload = payload;
    parseOmniscientData(payload);
}

void Client::setOmniscientView(bool on)
{
    m_omniscientView = on;
    Config.setValue("ReplayOmniscient", on);
}

void Client::parseOmniscientData(const QString &payload)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(payload.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return;

    m_omniscientMoveIds.clear();
    m_omniscientSequence.clear();
    m_omniscientGenerals.clear();
    m_omniscientCursor = 0;
    // Patches written before v2 have no usable key: every move was filed under
    // id 0, so only the order of the list can tell them apart.
    m_omniscientSequential = doc.object().value(QStringLiteral("v")).toInt(1) < 2;

    // Who each seat really was. Older recordings carry no such key, and their hidden
    // generals simply stay hidden.
    const QJsonArray generals = doc.object().value(QStringLiteral("generals")).toArray();
    for (int i = 0; i < generals.size(); i++) {
        const QJsonArray entry = generals.at(i).toArray();
        if (entry.size() != 2)
            continue;
        QStringList names;
        const QJsonArray raw = entry.at(1).toArray();
        for (int j = 0; j < raw.size(); j++)
            names << raw.at(j).toString();
        m_omniscientGenerals.insert(entry.at(0).toString(), names);
    }

    const QJsonArray moves = doc.object().value(QStringLiteral("moves")).toArray();
    for (int i = 0; i < moves.size(); i++) {
        const QJsonArray pair = moves.at(i).toArray();
        if (pair.size() != 2)
            continue;

        QList<int> ids;
        const QJsonArray raw = pair.at(1).toArray();
        for (int j = 0; j < raw.size(); j++)
            ids << raw.at(j).toInt();
        m_omniscientSequence.append(qMakePair(pair.at(0).toInt(), ids));
        if (!m_omniscientSequential)
            m_omniscientMoveIds.insert(pair.at(0).toInt(), ids);
    }
}

void Client::applyOmniscientIds(int moveId, QList<CardsMoveStruct> &moves)
{
    if (!m_omniscientView)
        return;

    QList<int> ids;
    if (m_omniscientSequential) {
        while (m_omniscientCursor < m_omniscientSequence.size()
               && m_omniscientSequence.at(m_omniscientCursor).first != moveId)
            m_omniscientCursor++;
        if (m_omniscientCursor >= m_omniscientSequence.size())
            return;
        ids = m_omniscientSequence.at(m_omniscientCursor).second;
        m_omniscientCursor++;
    } else {
        if (!m_omniscientMoveIds.contains(moveId))
            return;
        ids = m_omniscientMoveIds.value(moveId);
    }

    int cursor = 0;
    for (int i = 0; i < moves.size(); i++) {
        QList<int> &card_ids = moves[i].card_ids;
        for (int j = 0; j < card_ids.size(); j++) {
            if (card_ids.at(j) == Card::S_UNKNOWN_CARD_ID && cursor < ids.size())
                card_ids[j] = ids.at(cursor);
            cursor++;
        }
    }
}

void Client::spectateSettingsSync(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 4)
        return;

    m_spectateHandVisible = args.at(0).toBool();
    m_spectateRoleVisible = args.at(1).toBool();
    m_spectateAllowSpectate = args.at(2).toBool();
    m_spectateAllowSpeak = args.at(3).toBool();
    if (args.size() > 4)
        m_spectateMuted = args.at(4).toBool();

    emit spectate_settings_changed();
}

void Client::spectateViewers(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();

    QStringList viewers;
    foreach (const QVariant &viewer, args)
        viewers << viewer.toString();

    m_spectateViewers = viewers;
    emit spectate_viewers_changed(viewers);
}

void Client::spectateMute(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 2)
        return;

    const int action = args.at(0).toInt();
    const QString source = args.at(1).toString();

    // 2 means the server wants the viewer to confirm before the ban is applied.
    if (action == 2) {
        emit spectate_mute_confirm(source);
        return;
    }

    emit spectate_mute_changed(action == 0, source);
}

void Client::spectateDenied(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 2)
        return;

    // The third field only comes with a kick ban (reason 3) and carries the seconds left
    const int ban_seconds = (args.size() > 2) ? args.at(2).toInt() : 0;
    emit spectate_denied(args.at(0).toInt(), args.at(1).toString(), ban_seconds);
}

bool Client::isTrackedHandTarget(const QString &name) const
{
    return !name.isEmpty() && (name == m_perspectiveTargetName || m_teamTargets.contains(name));
}

void Client::recommendGeneral(const QString &mateName, const QString &generalName)
{
    if (mateName.isEmpty() || generalName.isEmpty())
        return;

    JsonArray arg;
    arg << mateName;
    arg << generalName;
    notifyServer(S_COMMAND_TEAM_RECOMMEND, QVariant(arg));
}

void Client::teamPool(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 2 || !JsonUtils::isString(args[0]))
        return;

    QString mateName = args[0].toString();
    QStringList candidates;
    if (!JsonUtils::tryParse(args[1], candidates))
        return;

    m_teamPools[mateName] = candidates;
    // A fresh pool means a fresh round: last round's pick must not mark this one.
    m_teamPicks.remove(mateName);
    emit team_pool_got(mateName, candidates);
}

void Client::teamPick(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 2 || !JsonUtils::isString(args[0]))
        return;

    m_teamPicks[args[0].toString()] = args[1].toString();
    emit team_pick_got(args[0].toString(), args[1].toString());
}

void Client::teamRecommend(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 2 || !JsonUtils::isString(args[0]) || !JsonUtils::isString(args[1]))
        return;

    emit team_recommend_got(args[0].toString(), args[1].toString());
}

// Rebuilds the engine-side copy of every modified card the server listed, so a
// remote hand is drawn with the faces the owner actually sees.
void Client::applyModifiedCardInfo(const JsonArray &modifiedCards)
{
    foreach (const QVariant &mc, modifiedCards) {
        JsonArray cardInfo = mc.value<JsonArray>();
        if (cardInfo.size() < 7)
            continue;

        int cardId = cardInfo[0].toInt();
        Card::Suit suit = static_cast<Card::Suit>(cardInfo[1].toInt());
        int number = cardInfo[2].toInt();
        QString cardName = cardInfo[3].toString();
        QString skillName = cardInfo[4].toString();
        QString objectName = cardInfo[5].toString();
        QStringList flags;
        JsonUtils::tryParse(cardInfo[6], flags);

        Card *cloned = Sanguosha->cloneCard(cardName, suit, number, flags);
        if (cloned == nullptr)
            continue;
        cloned->setId(cardId);
        cloned->setSkillName(skillName);
        cloned->setObjectName(objectName);
        WrappedCard *wrapped = Sanguosha->getWrappedCard(cardId);
        // copyEverythingFrom takes ownership of cloned, do not delete
        if (wrapped != nullptr)
            wrapped->copyEverythingFrom(cloned);
    }
}

QString Client::knownGeneral(const QString &playerName, bool head) const
{
    const QString name = m_knownGenerals.value(playerName).value(head ? 0 : 1);
    if (!name.isEmpty())
        return name;
    // A recording with the omniscient switch on knows the seats the room kept hidden.
    if (m_omniscientView && (replayer != nullptr))
        return m_omniscientGenerals.value(playerName).value(head ? 0 : 1);
    return QString();
}

void Client::restoreBorrowedFaces()
{
    // An omniscient replay shows every seat for the whole session: there is no visit
    // to end, and putting the faces back would make the replay unwatchable. Outside
    // hegemony there is no placeholder to put back either.
    if (replayer != nullptr || !isHegemonyGameMode(ServerInfo.GameMode))
        return;

    bool changed = false;
    QStringList names;
    foreach (const ClientPlayer *seated, players)
        names << seated->objectName();

    foreach (const QString &name, names) {
        ClientPlayer *player = getPlayer(name);
        if (player == nullptr || player == Self)
            continue;

        if (player->property("perspective_hidden_head").toBool()) {
            // The faction first: the placeholder colour is not a hegemony kingdom, so
            // setKingdom() stays silent and only the repaint below picks it up. Then the
            // placeholder (that one does repaint), then the flag.
            if (m_borrowedKingdoms.contains(player->objectName()))
                player->setProperty("kingdom", m_borrowedKingdoms.value(player->objectName()));
            player->setProperty("general", "anjiang");
            player->setProperty("perspective_hidden_head", false);
            player->setProperty("general_showed", false);
            changed = true;
        }
        if (player->property("perspective_hidden_deputy").toBool()) {
            player->setProperty("general2", "anjiang");
            player->setProperty("perspective_hidden_deputy", false);
            player->setProperty("general2_showed", false);
            changed = true;
        }
        if (!player->property("perspective_hidden_head").toBool() && !player->property("perspective_hidden_deputy").toBool())
            m_borrowedKingdoms.remove(player->objectName());
    }

    if (changed)
        emit perspective_disclosure_changed();
}

void Client::restorePerspectiveDisclosure()
{
    // Faces lent from a hidden slot are not tied to the formal disclosure bookkeeping
    // (a seat that was genuinely revealed while we watched has none). Put them back
    // first, or the last watched seat's art stays on the table for the rest of the game.
    restoreBorrowedFaces();

    if (m_disclosedPlayer.isEmpty())
        return;

    ClientPlayer *target = getPlayer(m_disclosedPlayer);
    const bool hadHead = !m_disclosedHeadName.isEmpty();
    const bool hadDeputy = !m_disclosedDeputyName.isEmpty();

    if (target != nullptr) {
        // The head general's faction was forced onto the seat while the face was borrowed,
        // and the "anjiang" placeholder will not put the old one back on its own. Restore
        // it before the face, so the repaint that follows already reads the right colour.
        if (hadHead && !m_disclosedHeadGenuine && !m_disclosedOldKingdom.isEmpty()
            && target->getKingdom() != m_disclosedOldKingdom)
            target->setKingdom(m_disclosedOldKingdom);

        // A slot the room revealed for real meanwhile belongs to the ordinary state
        // now; only the borrowed faces go back behind the "anjiang" placeholder.
        if (hadHead && !m_disclosedHeadGenuine) {
            const QString oldName = m_disclosedHeadOldName.isEmpty() ? QString("anjiang") : m_disclosedHeadOldName;
            target->setProperty("general", oldName);
            target->setProperty("general_showed", m_disclosedHeadOldShown);
            foreach (const QString &skill, m_disclosedHeadSkills)
                target->loseSkill(skill, true);
        }
        if (hadDeputy && !m_disclosedDeputyGenuine) {
            const QString oldName = m_disclosedDeputyOldName.isEmpty() ? QString("anjiang") : m_disclosedDeputyOldName;
            target->setProperty("general2", oldName);
            target->setProperty("general2_showed", m_disclosedDeputyOldShown);
            foreach (const QString &skill, m_disclosedDeputySkills)
                target->loseSkill(skill, false);
        }
        // The peek is over either way: the card is either genuinely shown now or back
        // behind the placeholder, and neither case keeps the "hidden" ribbon.
        target->setProperty("perspective_hidden_head", false);
        target->setProperty("perspective_hidden_deputy", false);
    }

    m_disclosedPlayer.clear();
    m_disclosedHeadName.clear();
    m_disclosedDeputyName.clear();
    m_disclosedHeadOldName.clear();
    m_disclosedDeputyOldName.clear();
    m_disclosedOldKingdom.clear();
    m_disclosedHeadSkills.clear();
    m_disclosedDeputySkills.clear();
    m_disclosedHeadOldShown = false;
    m_disclosedDeputyOldShown = false;
    m_disclosedHeadGenuine = false;
    m_disclosedDeputyGenuine = false;

    if (hadHead || hadDeputy)
        emit perspective_disclosure_changed();
}

void Client::applyPerspectiveDisclosure(const QString &targetName, const QString &headGeneral,
                                        const QString &deputyGeneral, const QStringList &headSkills,
                                        const QStringList &deputySkills)
{
    // The same disclosure rides on every hand snapshot; repeating it would re-emit
    // general/kingdom changes on each draw and rebuild the skill bar for nothing. The
    // faces must still be on the seat though: a seal can have put the slot back down
    // between two snapshots, and then the very same disclosure has to be applied again.
    ClientPlayer *current = targetName.isEmpty() ? nullptr : getPlayer(targetName);
    const bool intact = current != nullptr
        && (m_disclosedHeadName.isEmpty() || current->getGeneralName() == m_disclosedHeadName)
        && (m_disclosedDeputyName.isEmpty() || current->getGeneral2Name() == m_disclosedDeputyName);
    if (targetName == m_disclosedPlayer && headGeneral == m_disclosedHeadName
        && deputyGeneral == m_disclosedDeputyName && intact)
        return;

    restorePerspectiveDisclosure();

    if (targetName.isEmpty())
        return;

    ClientPlayer *target = getPlayer(targetName);
    if (target == nullptr)
        return;

    m_disclosedPlayer = targetName;
    m_disclosedOldKingdom = target->getKingdom();
    bool changed = false;

    if (!headGeneral.isEmpty() && headGeneral != target->getGeneralName()) {
        m_disclosedHeadOldName = target->getGeneralName();
        m_disclosedHeadOldShown = target->hasShownGeneral();
        m_disclosedHeadName = headGeneral;
        target->setProperty("general", headGeneral);
        {
            QStringList &known = m_knownGenerals[targetName];
            while (known.size() < 2)
                known << QString();
            known[0] = headGeneral;
        }
        // The dashboard hides unrevealed generals behind a shadow; a disclosed one is
        // meant to be looked at, so lift it for the duration of the visit. The "still
        // hidden" ribbon stays on, because the table sees this slot face down; the flag
        // goes first so the repaint triggered by the reveal already sees it.
        // A disclosed slot is still face down for the table. Raising "showed" here would
        // make the card read as a genuine reveal (the shade lifts, the ribbon loses its
        // meaning, and the slot looks like it was never covered); the peek flag alone is
        // what says "we may read this face".
        target->setProperty("perspective_hidden_head", true);
        target->setProperty("general_showed", false);
        foreach (const QString &skill, headSkills) {
            if (!target->ownSkill(skill)) {
                target->addSkill(skill, true);
                m_disclosedHeadSkills << skill;
            }
        }
        changed = true;
    }

    if (!deputyGeneral.isEmpty() && deputyGeneral != target->getGeneral2Name()) {
        m_disclosedDeputyOldName = target->getGeneral2Name();
        m_disclosedDeputyOldShown = target->hasShownGeneral2();
        m_disclosedDeputyName = deputyGeneral;
        target->setProperty("general2", deputyGeneral);
        {
            QStringList &known = m_knownGenerals[targetName];
            while (known.size() < 2)
                known << QString();
            known[1] = deputyGeneral;
        }
        target->setProperty("perspective_hidden_deputy", true);
        target->setProperty("general2_showed", false);
        foreach (const QString &skill, deputySkills) {
            if (!target->ownSkill(skill)) {
                target->addSkill(skill, false);
                m_disclosedDeputySkills << skill;
            }
        }
        changed = true;
    }

    if (!changed) {
        m_disclosedPlayer.clear();
        m_disclosedOldKingdom.clear();
        return;
    }

    emit perspective_disclosure_changed();
}

void Client::reapplyBorrowedHead(ClientPlayer *target)
{
    // The room just turned this slot face down again (a seal, or the owner hiding
    // himself). The seat still lets us look at it, so the borrowed face goes right
    // back on; the "still hidden" ribbon keeps it apart from a real reveal.
    m_disclosedHeadGenuine = false;
    target->setProperty("general", m_disclosedHeadName);
    target->setProperty("perspective_hidden_head", true);
    target->setProperty("general_showed", false);
    foreach (const QString &skill, m_disclosedHeadSkills) {
        if (!target->ownSkill(skill))
            target->addSkill(skill, true);
    }
    emit perspective_disclosure_changed();
}

void Client::reapplyBorrowedDeputy(ClientPlayer *target)
{
    m_disclosedDeputyGenuine = false;
    target->setProperty("general2", m_disclosedDeputyName);
    target->setProperty("perspective_hidden_deputy", true);
    target->setProperty("general2_showed", false);
    foreach (const QString &skill, m_disclosedDeputySkills) {
        if (!target->ownSkill(skill))
            target->addSkill(skill, false);
    }
    emit perspective_disclosure_changed();
}

void Client::recallHiddenGeneral(ClientPlayer *target, const QString &name, bool head)
{
    const General *general = Sanguosha->getGeneral(name);
    if (general == nullptr)
        return;

    // The face was known a moment ago and the room only covered it again. Hiding a card
    // does not unlearn what the table has already seen, so a seat we may look at keeps
    // the face and takes the ribbon instead. The ribbon goes first, so the repaint it
    // triggers already knows the slot is still face down.
    // Skills are not re-attached here: the room strips them in packets that may still be
    // in flight, and the skill dock reads the known face instead (see updateSkillButtons).
    // Remember the colour the placeholder had before the real face repaints the strip.
    const char *flag = head ? "perspective_hidden_head" : "perspective_hidden_deputy";
    if (target != Self && !target->property(flag).toBool() && !m_borrowedKingdoms.contains(target->objectName()))
        m_borrowedKingdoms.insert(target->objectName(), target->getKingdom());

    target->setProperty(head ? "general" : "general2", name);
    target->setProperty(flag, true);
    // The slot is still face down for the table. Raising "showed" here would tell every
    // reader that the general is genuinely revealed, and it is the very flag that lets
    // its owner pre-declare the skills; a covered slot must keep that right. The ribbon
    // flag above is the only "we may see this face" signal the display layer reads.
    target->setProperty(head ? "general_showed" : "general2_showed", false);
    emit perspective_disclosure_changed();
}

void Client::clearBorrowedGeneral(ClientPlayer *target, bool head)
{
    bool changed = false;

    if (target->property(head ? "perspective_hidden_head" : "perspective_hidden_deputy").toBool()) {
        target->setProperty(head ? "perspective_hidden_head" : "perspective_hidden_deputy", false);
        changed = true;
    }

    // A slot that went up for real owns its own colour now; there is no placeholder
    // colour left to give back.
    if (!target->property("perspective_hidden_head").toBool() && !target->property("perspective_hidden_deputy").toBool())
        m_borrowedKingdoms.remove(target->objectName());

    // A real reveal also ends the room's disclosure for that slot: nothing has to be
    // rolled back any more, and leaving the seat must not put this face down again.
    if (!m_disclosedPlayer.isEmpty() && target->objectName() == m_disclosedPlayer) {
        if (head && !m_disclosedHeadName.isEmpty()) {
            m_disclosedHeadName.clear();
            m_disclosedHeadOldName.clear();
            m_disclosedHeadOldShown = false;
            m_disclosedHeadGenuine = false;
            m_disclosedHeadSkills.clear();
            changed = true;
        } else if (!head && !m_disclosedDeputyName.isEmpty()) {
            m_disclosedDeputyName.clear();
            m_disclosedDeputyOldName.clear();
            m_disclosedDeputyOldShown = false;
            m_disclosedDeputyGenuine = false;
            m_disclosedDeputySkills.clear();
            changed = true;
        }

        if (m_disclosedHeadName.isEmpty() && m_disclosedDeputyName.isEmpty()) {
            m_disclosedPlayer.clear();
            m_disclosedOldKingdom.clear();
        }
    }

    if (changed)
        emit perspective_disclosure_changed();
}

void Client::perspectiveSync(const QVariant &arg)
{
    // A recording made by a spectator keeps the server's sync packets, and a
    // replay has no server to arbitrate the view: replaying them would yank the
    // local double-click choice back and forth. Replays switch locally only.
    if (replayer != nullptr)
        return;

    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 5)
        return;

    int syncSerial = args[0].toInt();
    if (syncSerial <= m_lastPerspectiveSyncSerial)
        return;
    m_lastPerspectiveSyncSerial = syncSerial;

    QString targetName = args[1].toString();

    // A teammate's hand travels through this same packet with its own source marker.
    // It only fills that seat's known cards: our own hand and dashboard stay ours.
    const int source = (args.size() > 6) ? args[6].toInt() : QSanProtocol::PerspectiveSourceNone;
    if (source == QSanProtocol::PerspectiveSourceTeam) {
        // An empty name is the room telling us the round changed: forget every partner.
        if (targetName.isEmpty()) {
            foreach (const QString &old, m_teamTargets) {
                ClientPlayer *player = getPlayer(old);
                if (player != nullptr)
                    player->setCards(QList<int>());
            }
            m_teamTargets.clear();
            return;
        }

        ClientPlayer *mate = getPlayer(targetName);
        if (mate == nullptr)
            return;

        // Each partner arrives as his own snapshot, so insert rather than replace.
        m_teamTargets.insert(targetName);
        applyModifiedCardInfo(args[4].value<JsonArray>());
        QList<int> mateHand;
        JsonUtils::tryParse(args[2], mateHand);
        mate->setCards(mateHand);
        return;
    }
    // The server tells us whether the watched hand is open to us; the dashboard
    // needs it to decide between real faces and face-down placeholders.
    m_perspectiveHandVisible = (args.size() > 5) ? args[5].toBool() : true;

    // Restore old perspective target's known hand cards and private piles.
    // Only reset piles that were not visible (including -1) before spectating; keep already-open piles unchanged.
    if (!m_perspectiveTargetName.isEmpty()) {
        ClientPlayer *oldTarget = getPlayer(m_perspectiveTargetName);
        if (oldTarget != nullptr) {
            oldTarget->setCards(QList<int>());
            foreach (const QString &pileName, oldTarget->getPileNames()) {
                if (m_savedPileOpenState.value(pileName, false))
                    continue; // Pile was already open before spectating, keep unchanged
                int count = oldTarget->getPile(pileName).size();
                QList<int> unknownIds;
                for (int i = 0; i < count; ++i)
                    unknownIds << Card::S_UNKNOWN_CARD_ID;
                oldTarget->setPile(pileName, unknownIds);
            }
        }
        m_savedPileOpenState.clear();
    }

    if (targetName.isEmpty()) {
        // Put the hidden generals back before the scene hands the seat to its owner.
        restorePerspectiveDisclosure();
        m_perspectiveTargetName.clear();
        emit perspective_changed(QString(), QList<int>(), QVariantMap());
        return;
    }

    m_perspectiveTargetName = targetName;
    ClientPlayer *target = getPlayer(targetName);
    if (target == nullptr)
        return;

    // Fields 7..10 carry the hidden generals and skills the seat lets us see.
    // Older snapshots (and teammate shares) simply do not disclose anything.
    QStringList headSkills, deputySkills;
    if (args.size() > 10) {
        JsonUtils::tryParse(args[9], headSkills);
        JsonUtils::tryParse(args[10], deputySkills);
    }
    applyPerspectiveDisclosure(targetName,
                               args.size() > 7 ? args[7].toString() : QString(),
                               args.size() > 8 ? args[8].toString() : QString(),
                               headSkills, deputySkills);

    // Apply modified card info first, reusing updateCard()'s clone + WrappedCard logic
    applyModifiedCardInfo(args[4].value<JsonArray>());

    QList<int> handCardIds;
    JsonUtils::tryParse(args[2], handCardIds);
    target->setCards(handCardIds);

    // Record pile visibility before sync (open if no -1 ids present)
    m_savedPileOpenState.clear();
    foreach (const QString &pileName, target->getPileNames()) {
        QList<int> ids = target->getPile(pileName);
        bool isOpen = !ids.isEmpty() && !ids.contains(Card::S_UNKNOWN_CARD_ID);
        m_savedPileOpenState[pileName] = isOpen;
    }

    QVariantMap pilesMap;
    QStringList syncedPileNames;
    JsonObject pilesObj = args[3].value<JsonObject>();
    for (auto it = pilesObj.constBegin(); it != pilesObj.constEnd(); ++it) {
        QList<int> pileIds;
        JsonUtils::tryParse(it.value(), pileIds);
        target->setPile(it.key(), pileIds);
        syncedPileNames << it.key();
        pilesMap[it.key()] = QVariant::fromValue(pileIds);
    }

    // Clear local piles not present in the sync snapshot
    foreach (const QString &pileName, target->getPileNames()) {
        if (!syncedPileNames.contains(pileName))
            target->setPile(pileName, QList<int>());
    }

    emit perspective_changed(targetName, handCardIds, pilesMap);
}

void Client::speakToServer(const QString &text)
{
    if (text.isEmpty())
        return;

    QByteArray data = text.toUtf8().toBase64();
    notifyServer(S_COMMAND_SPEAK, QString(data));
}

void Client::addHistory(const QVariant &history)
{
    JsonArray args = history.value<JsonArray>();
    if (args.size() != 2 || !JsonUtils::isString(args[0]) || !JsonUtils::isNumber(args[1]))
        return;

    QString add_str = args[0].toString();
    int times = args[1].toInt();
    if (add_str == "pushPile") {
        emit card_used();
        return;
    } else if (add_str == ".") {
        Self->clearHistory();
        return;
    }

    Self->addHistory(add_str, times);
}

int Client::alivePlayerCount() const
{
    return alive_count;
}

ClientPlayer *Client::getPlayer(const QString &name)
{
    if (name == Self->objectName() || name == QSanProtocol::S_PLAYER_SELF_REFERENCE_ID)
        return Self;
    else
        return findChild<ClientPlayer *>(name);
}

bool Client::save(const QString &filename) const
{
    if (recorder != nullptr)
        return recorder->save(filename);
    else
        return false;
}

QList<QByteArray> Client::getRecords() const
{
    if (recorder != nullptr)
        return recorder->getRecords();
    else
        return {};
}

QString Client::getReplayPath() const
{
    if (replayer != nullptr)
        return replayer->getPath();
    else
        return {};
}

void Client::setLines(const QString &filename)
{
    QRegExp rx(".+/(\\w+\\d?).ogg");
    if (rx.exactMatch(filename)) {
        QString skill_name = rx.capturedTexts().at(1);

        QChar last_char = skill_name[skill_name.length() - 1];
        if (last_char.isDigit())
            skill_name.chop(1);
    }
}

QTextDocument *Client::getLinesDoc() const
{
    return lines_doc;
}

QTextDocument *Client::getPromptDoc() const
{
    return prompt_doc;
}

void Client::resetPiles(const QVariant & /*unused*/)
{
    discarded_list.clear();
    swap_pile++;
    updatePileNum();
    emit pile_reset();
}

void Client::setPileNumber(const QVariant &pile_str)
{
    if (!pile_str.canConvert<int>())
        return;
    pile_num = pile_str.toInt();
    updatePileNum();
}

void Client::synchronizeDiscardPile(const QVariant &discard_pile)
{
    if (!discard_pile.canConvert<JsonArray>())
        return;

    if (JsonUtils::isNumberArray(discard_pile, 0, discard_pile.value<JsonArray>().length() - 1))
        return;

    QList<int> discard;
    if (JsonUtils::tryParse(discard_pile, discard)) {
        foreach (int id, discard) {
            const Card *card = Sanguosha->getCard(id);
            discarded_list.append(card);
        }
        updatePileNum();
    }
}

void Client::setCardFlag(const QVariant &pattern_str)
{
    JsonArray pattern = pattern_str.value<JsonArray>();
    if (pattern.size() != 2 || !JsonUtils::isNumber(pattern[0]) || !JsonUtils::isString(pattern[1]))
        return;

    int id = pattern[0].toInt();
    QString flag = pattern[1].toString();

    Card *card = Sanguosha->getCard(id);
    if (card != nullptr)
        card->setFlags(flag);
}

void Client::updatePileNum()
{
    QString pile_str = tr("Draw pile: <b>%1</b>, discard pile: <b>%2</b>, swap times: <b>%3</b>").arg(pile_num).arg(discarded_list.length()).arg(swap_pile);
    lines_doc->setHtml(QString("<font color='%1'><p align = \"center\">" + pile_str + "</p></font>").arg(Config.TextEditColor.name()));
}

void Client::askForDiscard(const QVariant &reqvar)
{
    JsonArray req = reqvar.value<JsonArray>();
    if (req.size() != 6 || !JsonUtils::isNumber(req[0]) || !JsonUtils::isNumber(req[1]) || !JsonUtils::isBool(req[2]) || !JsonUtils::isBool(req[3]) || !JsonUtils::isString(req[4])
        || !JsonUtils::isString(req[5]))
        return;

    discard_num = req[0].toInt();
    min_num = req[1].toInt();
    m_isDiscardActionRefusable = req[2].toBool();
    m_canDiscardEquip = req[3].toBool();
    QString prompt = req[4].toString();
    highlight_skill_name = req[5].toString();
    if (prompt.isEmpty()) {
        if (m_canDiscardEquip)
            prompt = tr("Please discard %1 card(s), include equip").arg(discard_num);
        else
            prompt = tr("Please discard %1 card(s), only hand cards is allowed").arg(discard_num);
        if (min_num < discard_num) {
            prompt.append("<br/>");
            prompt.append(tr("%1 %2 cards(s) are required at least").arg(min_num).arg(m_canDiscardEquip ? "" : tr("hand")));
        }
        prompt_doc->setHtml(prompt);
    } else {
        QStringList texts = prompt.split(":");
        if (texts.length() < 4) {
            while (texts.length() < 3)
                texts.append(QString());
            texts.append(QString::number(discard_num));
        }
        setPromptList(texts);
    }

    setStatus(Discarding);
}

void Client::askForExchange(const QVariant &exchange)
{
    JsonArray args = exchange.value<JsonArray>();
    if (args.size() != 6 || !JsonUtils::isNumber(args[0]) || !JsonUtils::isNumber(args[1]) || !JsonUtils::isBool(args[2]) || !JsonUtils::isString(args[3])
        || !JsonUtils::isBool(args[4]) || !JsonUtils::isString(args[5]))
        return;

    discard_num = args[0].toInt();
    min_num = args[1].toInt();
    m_canDiscardEquip = args[2].toBool();
    QString prompt = args[3].toString();
    m_isDiscardActionRefusable = args[4].toBool();

    highlight_skill_name = args[5].toString();

    if (prompt.isEmpty()) {
        if (discard_num == min_num)
            prompt = tr("Please give %1 cards to exchange").arg(discard_num);
        else
            prompt = tr("Please give at most %1 cards to exchange.<br />You can give %2 cards at least").arg(discard_num).arg(min_num);
        prompt_doc->setHtml(prompt);
    } else {
        QStringList texts = prompt.split(":");
        if (texts.length() < 4) {
            while (texts.length() < 3)
                texts.append(QString());
            texts.append(QString::number(discard_num));
        }
        setPromptList(texts);
    }
    setStatus(Exchanging);
}

void Client::gameOver(const QVariant &arg)
{
    disconnectFromHost();
    m_isGameOver = true;
    setStatus(Client::NotActive);

    JsonArray args = arg.value<JsonArray>();
    if (args.size() < 2)
        return;

    QString winner = args[0].toString();
    QStringList roles;
    foreach (const QVariant &role, args[1].value<JsonArray>())
        roles << role.toString();

    Q_ASSERT(roles.length() == players.length());

    for (int i = 0; i < roles.length(); i++) {
        QString name = players.at(i)->objectName();
        getPlayer(name)->setRole(roles.at(i));
    }

    if (winner == ".") {
        emit standoff();
        // The room stays registered until the scenes have handled the notice:
        // freezing a spectate view rebuilds card faces, and a card lookup with no
        // room on this thread dereferences a null client (crash at game over).
        Sanguosha->unregisterRoom();
        return;
    }

    QSet<QString> winners = winner.split("+").toSet();
    foreach (const ClientPlayer *player, players) {
        QString role = player->getRole();
        bool win = winners.contains(player->objectName()) || winners.contains(role);

        ClientPlayer *p = const_cast<ClientPlayer *>(player);
        p->setProperty("win", win);
    }

    emit game_over();
    Sanguosha->unregisterRoom();
}

void Client::killPlayer(const QVariant &player_name)
{
    if (!JsonUtils::isString(player_name))
        return;
    QString name = player_name.toString();

    alive_count--;
    ClientPlayer *player = getPlayer(name);
    if (player == Self) {
        if (isHegemonyGameMode(ServerInfo.GameMode)) {
            foreach (const Skill *skill, Self->getHeadSkillList(true, true))
                emit skill_detached(skill->objectName(), true);
            foreach (const Skill *skill, Self->getDeputySkillList(true, true))
                emit skill_detached(skill->objectName(), false);
        } else {
            foreach (const Skill *skill, Self->getVisibleSkills())
                emit skill_detached(skill->objectName());
        }
    }
    player->detachAllSkills();

    if (!Self->hasFlag("marshalling")) {
        QString general_name = player->getGeneralName();
        QString last_word = Sanguosha->translate(QString("~%1").arg(general_name));
        if (last_word.startsWith("~")) {
            QStringList origin_generals = general_name.split("_");
            if (origin_generals.length() > 1)
                last_word = Sanguosha->translate(("~") + origin_generals.at(1));
        }

        if (last_word.startsWith("~") && general_name.endsWith("f")) {
            QString origin_general = general_name;
            origin_general.chop(1);
            if (Sanguosha->getGeneral(origin_general) != nullptr)
                last_word = Sanguosha->translate(("~") + origin_general);
        }
        updatePileNum();
    }

    emit player_killed(name);
}

void Client::setDashboardShadow(const QVariant &player_arg)
{
    if (!JsonUtils::isString(player_arg))
        return;
    QString name = player_arg.toString();

    emit dashboard_death(name);
}

void Client::revivePlayer(const QVariant &player_arg)
{
    if (!JsonUtils::isString(player_arg))
        return;

    QString player_name = player_arg.toString();

    alive_count++;
    updatePileNum();
    emit player_revived(player_name);
}

void Client::warn(const QVariant &reason_var)
{
    QString reason = reason_var.toString();
    QString msg;
    if (reason == "GAME_OVER")
        msg = tr("Game is over now");
    else if (reason == "INVALID_FORMAT")
        msg = tr("Invalid signup string");
    else if (reason == "INVALID_OPERATION")
        msg = tr("Invalid operation");
    else if (reason == "OPERATION_NOT_IMPLEMENTED")
        msg = tr("Operation not implemented");
    else if (reason == "USERNAME_INCORRECT")
        msg = tr("Username is incorrect");
    else
        msg = tr("Unknown warning: %1").arg(reason);

    disconnectFromHost();
    QMessageBox::warning(nullptr, tr("Warning"), msg);
}

void Client::askForGeneral(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    QStringList generals;
    QStringList preselected;
    bool single_result = false;
    bool can_convert = false;
    bool pair = false;

    // A pair request is a three-part array whose first part is the candidate list; a plain
    // request is just the candidate list itself. A fourth part, when present, names the
    // slots the scene already fixed (custom test mode).
    if (args.length() >= 3 && JsonUtils::tryParse(args[0], generals)) {
        single_result = args[1].toBool();
        can_convert = args[2].toBool();
        if (args.length() >= 4)
            JsonUtils::tryParse(args[3], preselected);
        pair = ServerInfo.Enable2ndGeneral && !Self->hasFlag("Pingyi_Choose");
    } else if (!JsonUtils::tryParse(arg, generals)) {
        return;
    }

    emit generals_got(generals, single_result, can_convert, pair, preselected);
    setStatus(pair ? AskForGeneralTaken : ExecDialog);
}

void Client::askForSuit(const QVariant &arg)
{
    JsonArray arr = arg.value<JsonArray>();
    if (arr.length() != 2)
        return;
    highlight_skill_name = arr.first().toString();
    QStringList suits;
    suits << "spade"
          << "club"
          << "heart"
          << "diamond";
    emit suits_got(suits);
    setStatus(ExecDialog);
}

void Client::askForKingdom(const QVariant & /*unused*/)
{
    QStringList kingdoms = Sanguosha->getKingdoms();

    if (kingdoms.contains("zhu"))
        kingdoms.removeOne("zhu");
    if (kingdoms.contains("touhougod"))
        kingdoms.removeOne("touhougod");

    emit kingdoms_got(kingdoms);
    setStatus(ExecDialog);
}

void Client::askForChoice(const QVariant &ask_str)
{
    JsonArray ask = ask_str.value<JsonArray>();
    if (!JsonUtils::isStringArray(ask, 0, 1))
        return;
    QString skill_name = ask[0].toString();
    highlight_skill_name = skill_name;
    QStringList options = ask[1].toString().split("+");
    emit options_got(skill_name, options);
    setStatus(AskForChoice);
    //setStatus(ExecDialog);
}

void Client::askForCardChosen(const QVariant &ask_str)
{
    JsonArray ask = ask_str.value<JsonArray>();
    if (ask.size() != 7 || !JsonUtils::isStringArray(ask, 0, 2) || !JsonUtils::isBool(ask[3]) || !JsonUtils::isNumber(ask[4]))
        return;
    QString player_name = ask[0].toString();
    QString flags = ask[1].toString();
    QString reason = ask[2].toString();
    highlight_skill_name = reason;
    bool handcard_visible = ask[3].toBool();
    Card::HandlingMethod method = (Card::HandlingMethod)ask[4].toInt();
    ClientPlayer *player = getPlayer(player_name);
    if (player == nullptr)
        return;
    QList<int> disabled_ids;
    JsonUtils::tryParse(ask[5], disabled_ids);
    bool enableEmptyCard = ask[6].toBool();
    emit cards_got(player, flags, reason, handcard_visible, method, disabled_ids, enableEmptyCard);
    //setStatus(ExecDialog);
    setStatus(AskForCardChosen);
}

void Client::askForOrder(const QVariant &arg)
{
    if (!JsonUtils::isNumber(arg))
        return;
    Game3v3ChooseOrderCommand reason = (Game3v3ChooseOrderCommand)arg.toInt();
    emit orders_got(reason);
    setStatus(ExecDialog);
}

void Client::askForRole3v3(const QVariant &arg)
{
    JsonArray ask = arg.value<JsonArray>();
    if (ask.length() != 2 || !JsonUtils::isString(ask[0]) || !JsonUtils::isStringArray(ask[1], 0, ask[1].value<JsonArray>().length() - 1))
        return;

    QStringList roles;
    if (!JsonUtils::tryParse(ask[1], roles))
        return;
    QString scheme = ask[0].toString();
    emit roles_got(scheme, roles);
    setStatus(ExecDialog);
}

void Client::askForDirection(const QVariant & /*unused*/)
{
    emit directions_got();
    setStatus(ExecDialog);
}

void Client::askForTriggerOrder(const QVariant &ask_str)
{
    JsonArray ask = ask_str.value<JsonArray>();
    if (ask.size() != 2 || !ask[0].canConvert<JsonArray>() || !JsonUtils::isBool(ask[1]))
        return;
    QVariantList l = ask[0].toList();
    bool optional = ask[1].toBool();

    emit triggers_got(l, optional);
    setStatus(AskForTriggerOrder);
}

void Client::setMark(const QVariant &mark_var)
{
    JsonArray mark_str = mark_var.value<JsonArray>();
    if (mark_str.size() != 3)
        return;
    if (!JsonUtils::isString(mark_str[0]) || !JsonUtils::isString(mark_str[1]) || !JsonUtils::isNumber(mark_str[2]))
        return;

    QString who = mark_str[0].toString();
    QString mark = mark_str[1].toString();
    int value = mark_str[2].toInt();

    ClientPlayer *player = getPlayer(who);
    player->setMark(mark, value);

    // for all the skills has a ViewAsSkill Effect { RoomScene::detachSkill(const QString &) }
    // this is a DIRTY HACK!!! for we should prevent the ViewAsSkill button been removed temporily by duanchang
    if (mark.startsWith("ViewAsSkill_") && mark.endsWith("Effect") && player == Self && value == 0) {
        QString skill_name = mark.mid(12);
        skill_name.chop(6);

        QString lost_mark = "ViewAsSkill_" + skill_name + "Lost";

        if (!Self->hasSkill(skill_name, true) && Self->getMark(lost_mark) > 0) {
            Self->setMark(lost_mark, 0);
            emit skill_detached(skill_name);
        }
    }
}

void Client::onPlayerChooseSuit()
{
    replyToServer(S_COMMAND_CHOOSE_SUIT, sender()->objectName());
    setStatus(NotActive);
}

void Client::onPlayerChooseKingdom()
{
    replyToServer(S_COMMAND_CHOOSE_KINGDOM, sender()->objectName());
    setStatus(NotActive);
}

void Client::onPlayerDiscardCards(const Card *cards)
{
    if (cards != nullptr) {
        JsonArray arr;
        foreach (int card_id, cards->getSubcards())
            arr << card_id;
        if (cards->isVirtualCard() && (cards->parent() == nullptr))
            delete cards;
        replyToServer(S_COMMAND_DISCARD_CARD, arr);
    } else {
        replyToServer(S_COMMAND_DISCARD_CARD);
    }

    setStatus(NotActive);
}

void Client::fillAG(const QVariant &cards_str)
{
    JsonArray cards = cards_str.value<JsonArray>();
    if (cards.size() != 3)
        return;
    QList<int> card_ids;
    QList<int> disabled_ids;
    QList<int> shownHandcard_ids;
    JsonUtils::tryParse(cards[0], card_ids);
    JsonUtils::tryParse(cards[1], disabled_ids);
    JsonUtils::tryParse(cards[2], shownHandcard_ids);
    emit ag_filled(card_ids, disabled_ids, shownHandcard_ids);
}

void Client::takeAG(const QVariant &take_var)
{
    JsonArray take = take_var.value<JsonArray>();
    if (take.size() != 3)
        return;
    if (!JsonUtils::isNumber(take[1]) || !JsonUtils::isBool(take[2]))
        return;

    int card_id = take[1].toInt();
    bool move_cards = take[2].toBool();
    const Card *card = Sanguosha->getCard(card_id);

    if (take[0].isNull()) {
        if (move_cards) {
            discarded_list.prepend(card);
            updatePileNum();
        }
        emit ag_taken(nullptr, card_id, move_cards);
    } else {
        ClientPlayer *taker = getPlayer(take[0].toString());
        if (move_cards)
            taker->addCard(card, Player::PlaceHand);
        emit ag_taken(taker, card_id, move_cards);
    }
}

void Client::clearAG(const QVariant & /*unused*/)
{
    emit ag_cleared();
}

void Client::askForSinglePeach(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() != 2 || !JsonUtils::isString(args[0]) || !JsonUtils::isNumber(args[1]))
        return;

    ClientPlayer *dying = getPlayer(args[0].toString());
    int peaches = args[1].toInt();

    // @todo: anti-cheating of askForSinglePeach is not done yet!!!
    QStringList pattern;
    pattern << "peach";
    if (dying == Self) {
        prompt_doc->setHtml(tr("You are dying, please provide %1 peach(es)(or analeptic) to save yourself").arg(peaches));
        pattern << "analeptic";

    } else {
        QString dying_general = getPlayerName(dying->objectName());
        prompt_doc->setHtml(tr("%1 is dying, please provide %2 peach(es) to save him").arg(dying_general).arg(peaches));
    }

    Peach *temp_peach = new Peach(Card::NoSuit, 0);
    temp_peach->deleteLater();
    if (Self->getMark("Global_PreventPeach") > 0 || Self->isProhibited(dying, temp_peach)) {
        bool has_skill = false;
        foreach (const Skill *skill, Self->getVisibleSkillList(true)) {
            const ViewAsSkill *view_as_skill = ViewAsSkill::parseViewAsSkill(skill);
            if ((view_as_skill != nullptr) && view_as_skill->isAvailable(Self, CardUseStruct::CARD_USE_REASON_RESPONSE_USE, pattern.join("+"))) {
                has_skill = true;
                break;
            }
        }
        if (!has_skill) {
            pattern.removeOne("peach");
            if (pattern.isEmpty()) {
                onPlayerResponseCard(nullptr);
                return;
            }
        } else {
            Self->setFlags("Client_PreventPeach");
            Self->setCardLimitation("use", "Peach", "Global_PreventPeach");
        }
    }

    _m_roomState.setCurrentCardUsePattern(pattern.join("+"));
    m_isDiscardActionRefusable = true;
    setStatus(RespondingUse);
}

void Client::askForCardShow(const QVariant &requester)
{
    if (!JsonUtils::isString(requester))
        return;
    QString name = Sanguosha->translate(requester.toString());
    prompt_doc->setHtml(tr("%1 request you to show one hand card").arg(name));

    _m_roomState.setCurrentCardUsePattern(".");
    setStatus(AskForShowOrPindian);
}

void Client::askForAG(const QVariant &arg)
{
    JsonArray arr = arg.value<JsonArray>();
    if (arr.length() != 2 || !JsonUtils::isBool(arr.first()) || !JsonUtils::isString(arr.value(1)))
        return;

    m_isDiscardActionRefusable = arr.first().toBool();
    highlight_skill_name = arr.value(1).toString();

    //if (!arg.isBool()) return;
    //m_isDiscardActionRefusable = arg.asBool();
    setStatus(AskForAG);
}

void Client::onPlayerChooseAG(int card_id)
{
    replyToServer(S_COMMAND_AMAZING_GRACE, card_id);
    setStatus(NotActive);
}

QList<const ClientPlayer *> Client::getPlayers() const
{
    return players;
}

void Client::alertFocus()
{
    if (Self->getPhase() == Player::Play)
        QApplication::alert(QApplication::focusWidget());
}

void Client::showCard(const QVariant &show_str)
{
    JsonArray show = show_str.value<JsonArray>();
    if (show.size() != 2 || !JsonUtils::isString(show[0]) || !JsonUtils::isNumber(show[1]))
        return;

    QString player_name = show[0].toString();
    int card_id = show[1].toInt();

    ClientPlayer *player = getPlayer(player_name);
    if (player != Self)
        player->addKnownHandCard(Sanguosha->getCard(card_id));

    emit card_shown(player_name, card_id);
}

void Client::attachSkill(const QVariant &skill)
{
    if (!JsonUtils::isString(skill))
        return;

    QString skill_name = skill.toString();
    Self->acquireSkill(skill_name);
    emit skill_attached(skill_name, true);
}

void Client::askForAssign(const QVariant & /*unused*/)
{
    emit assign_asked();
}

void Client::onPlayerAssignRole(const QList<QString> &names, const QList<QString> &roles)
{
    Q_ASSERT(names.size() == roles.size());

    JsonArray reply;
    reply << JsonUtils::toJsonArray(names) << JsonUtils::toJsonArray(roles);

    replyToServer(S_COMMAND_CHOOSE_ROLE, reply);
}

void Client::askForGuanxing(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.isEmpty())
        return;

    JsonArray deck = args[0].value<JsonArray>();
    bool single_side = args[1].toBool();
    highlight_skill_name = args[2].toString();
    QList<int> card_ids;
    JsonUtils::tryParse(deck, card_ids);

    emit guanxing(card_ids, single_side, highlight_skill_name);
    setStatus(AskForGuanxing);
}

void Client::showAllCards(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (args.size() != 3 || !JsonUtils::isString(args[0]) || !JsonUtils::isBool(args[1]))
        return;

    ClientPlayer *who = getPlayer(args[0].toString());
    QList<int> card_ids;
    if (!JsonUtils::tryParse(args[2], card_ids))
        return;

    if (who != nullptr)
        who->setCards(card_ids);

    emit gongxin(card_ids, false, QList<int>(), who->getShownHandcards());
}

void Client::askForGongxin(const QVariant &args)
{
    JsonArray arg = args.value<JsonArray>();
    if (arg.size() != 6 || !JsonUtils::isString(arg[0]) || !JsonUtils::isBool(arg[1]))
        return;

    ClientPlayer *who = getPlayer(arg[0].toString());
    bool enable_heart = arg[1].toBool();
    QList<int> card_ids;
    if (!JsonUtils::tryParse(arg[2], card_ids))
        return;
    QList<int> enabled_ids;
    if (!JsonUtils::tryParse(arg[3], enabled_ids))
        return;
    highlight_skill_name = arg[4].toString();
    m_isDiscardActionRefusable = arg[5].toBool();

    who->setCards(card_ids);

    emit gongxin(card_ids, enable_heart, enabled_ids, who->getShownHandcards());
    setStatus(AskForGongxin);
}

void Client::onPlayerReplyGongxin(int card_id)
{
    QVariant reply;
    if (card_id != -1)
        reply = card_id;
    replyToServer(S_COMMAND_SKILL_GONGXIN, reply);
    setStatus(NotActive);
}

void Client::askForPindian(const QVariant &ask_str)
{
    JsonArray ask = ask_str.value<JsonArray>();
    if (!JsonUtils::isStringArray(ask, 0, 1))
        return;
    QString from = ask[0].toString();
    if (from == Self->objectName())
        prompt_doc->setHtml(tr("Please play a card for pindian"));
    else {
        QString requester = getPlayerName(from);
        prompt_doc->setHtml(tr("%1 ask for you to play a card to pindian").arg(requester));
    }
    _m_roomState.setCurrentCardUsePattern(".");
    setStatus(AskForShowOrPindian);
}

void Client::askForYiji(const QVariant &ask_str)
{
    JsonArray ask = ask_str.value<JsonArray>();
    if (ask.size() != 6)
        return;
    JsonArray card_list = ask[0].value<JsonArray>();
    int count = ask[2].toInt();
    m_isDiscardActionRefusable = ask[1].toBool();
    QString prompt = ask[4].toString();
    highlight_skill_name = ask[5].toString();

    if (!prompt.isEmpty()) {
        QStringList texts = prompt.split(":");
        if (texts.length() < 4) {
            while (texts.length() < 3)
                texts.append(QString());
            texts.append(QString::number(count));
        }
        setPromptList(texts);
    } else {
        prompt_doc->setHtml(tr("Please distribute %1 cards %2 as you wish").arg(count).arg(m_isDiscardActionRefusable ? QString() : tr("to another player")));
    }

    //@todo: use cards directly rather than the QString
    QStringList card_str;
    foreach (const QVariant &card, card_list)
        card_str << QString::number(card.toInt());

    JsonArray players = ask[3].value<JsonArray>();
    QStringList names;
    JsonUtils::tryParse(players, names);

    _m_roomState.setCurrentCardUsePattern(QString("%1=%2=%3").arg(count).arg(card_str.join("+")).arg(names.join("+")));
    setStatus(AskForYiji);
}

void Client::askForPlayerChosen(const QVariant &players)
{
    JsonArray args = players.value<JsonArray>();
    if (args.size() != 4)
        return;
    if (!JsonUtils::isString(args[1]) || !args[0].canConvert<JsonArray>() || !JsonUtils::isBool(args[3]))
        return;
    JsonArray choices = args[0].value<JsonArray>();
    if (choices.size() == 0)
        return;

    skill_name = args[1].toString();
    highlight_skill_name = args[1].toString();
    players_to_choose.clear();
    for (int i = 0; i < choices.size(); i++)
        players_to_choose.push_back(choices[i].toString());
    m_isDiscardActionRefusable = args[3].toBool();

    QString text;
    QString description = Sanguosha->translate(ClientInstance->skill_name);
    QString prompt = args[2].toString();
    if (!prompt.isEmpty()) {
        QStringList texts = prompt.split(":");
        text = setPromptList(texts);
        if (prompt.startsWith("@") && !description.isEmpty() && description != skill_name)
            text.append(tr("<br/> <b>Source</b>: %1<br/>").arg(description));
    } else {
        text = tr("Please choose a player");
        if (!description.isEmpty() && description != skill_name)
            text.append(tr("<br/> <b>Source</b>: %1<br/>").arg(description));
    }
    prompt_doc->setHtml(text);

    setStatus(AskForPlayerChoose);
}

void Client::onPlayerReplyYiji(const Card *card, const Player *to)
{
    if (card == nullptr)
        replyToServer(S_COMMAND_SKILL_YIJI);
    else {
        JsonArray req;
        req << JsonUtils::toJsonArray(card->getSubcards());
        req << to->objectName();
        replyToServer(S_COMMAND_SKILL_YIJI, req);
    }

    setStatus(NotActive);
}

void Client::onPlayerReplyGuanxing(const QList<int> &up_cards, const QList<int> &down_cards)
{
    JsonArray decks;
    decks << JsonUtils::toJsonArray(up_cards);
    decks << JsonUtils::toJsonArray(down_cards);

    replyToServer(S_COMMAND_SKILL_GUANXING, decks);

    setStatus(NotActive);
}

void Client::log(const QVariant &log_str)
{
    QStringList log;

    if (!JsonUtils::tryParse(log_str, log) || log.size() != 6)
        emit log_received(QStringList() << QString());
    else {
        if (log.first().contains("#HegemonyReveal"))
            Sanguosha->playSystemAudioEffect("choose-item");
        else if (log.first() == "#UseLuckCard") {
            ClientPlayer *from = getPlayer(log.at(1));
            if ((from != nullptr) && from != Self)
                from->setHandcardNum(0);
        }
        emit log_received(log);
    }
}

void Client::speak(const QVariant &speak)
{
    if (!speak.canConvert<JsonArray>()) {
        qDebug() << speak;
        return;
    }

    JsonArray args = speak.value<JsonArray>();
    QString who = args[0].toString();
    QString text = QString::fromUtf8(QByteArray::fromBase64(args[1].toString().toLatin1()));
    emit text_spoken(text);

    if (who == ".") {
        QString line = tr("<font color='red'>System: %1</font>").arg(text);
        emit line_spoken(QString("<p style=\"margin:3px 2px;\">%1</p>").arg(line));
        return;
    }

    emit player_spoken(who, QString("<p style=\"margin:3px 2px;\">%1</p>").arg(text));

    const ClientPlayer *from = getPlayer(who);

    QString title;
    if (from != nullptr) {
        title = from->getGeneralName();
        title = Sanguosha->translate(title);
        title.append(QString("(%1)").arg(from->screenName()));
    }

    title = QString("<b>%1</b>").arg(title);

    QString line = tr("<font color='%1'>[%2] said: %3 </font>").arg(Config.TextEditColor.name()).arg(title).arg(text);

    emit line_spoken(QString("<p style=\"margin:3px 2px;\">%1</p>").arg(line));
}

void Client::heartbeat(const QVariant & /*unused*/)
{
}

void Client::moveFocus(const QVariant &focus)
{
    Countdown countdown;

    JsonArray args = focus.value<JsonArray>();
    Q_ASSERT(!args.isEmpty());

    QStringList players;
    JsonArray json_players = args[0].value<JsonArray>();
    if (!json_players.isEmpty()) {
        JsonUtils::tryParse(json_players, players);
    } else {
        foreach (const ClientPlayer *player, this->players) {
            if (player->isAlive()) {
                players << player->objectName();
            }
        }
    }

    if (args.size() == 1) { //default countdown
        countdown.type = Countdown::S_COUNTDOWN_USE_SPECIFIED;
        countdown.current = 0;
        countdown.max = ServerInfo.getCommandTimeout(S_COMMAND_UNKNOWN, S_CLIENT_INSTANCE);
    } else // focus[1] is the moveFocus reason, which is unused for now.
        countdown.tryParse(args[2]);
    emit focus_moved(players, countdown);
}

void Client::setEmotion(const QVariant &set_str)
{
    JsonArray set = set_str.value<JsonArray>();
    if (set.size() != 2)
        return;
    if (!JsonUtils::isStringArray(set, 0, 1))
        return;

    QString target_name = set[0].toString();
    QString emotion = set[1].toString();

    emit emotion_set(target_name, emotion);
}

void Client::skillInvoked(const QVariant &arg)
{
    JsonArray args = arg.value<JsonArray>();
    if (!JsonUtils::isStringArray(args, 0, 1))
        return;
    emit skill_invoked(args[1].toString(), args[0].toString());
}

void Client::animate(const QVariant &animate_str)
{
    JsonArray animate = animate_str.value<JsonArray>();
    if (animate.size() != 3 || !JsonUtils::isNumber(animate[0]) || !JsonUtils::isString(animate[1]) || !JsonUtils::isString(animate[2]))
        return;

    QStringList args;
    args << animate[1].toString() << animate[2].toString();
    int name = animate[0].toInt();
    emit animated(name, args);
}

void Client::setFixedDistance(const QVariant &set_str)
{
    JsonArray set = set_str.value<JsonArray>();
    if (set.size() != 3 || !JsonUtils::isString(set[0]) || !JsonUtils::isString(set[1]) || !JsonUtils::isNumber(set[2]))
        return;

    ClientPlayer *from = getPlayer(set[0].toString());
    ClientPlayer *to = getPlayer(set[1].toString());
    int distance = set[2].toInt();

    if ((from != nullptr) && (to != nullptr))
        from->setFixedDistance(to, distance);
}

void Client::fillGenerals(const QVariant &generals)
{
    if (!generals.canConvert<JsonArray>())
        return;

    QStringList filled;
    JsonUtils::tryParse(generals, filled);
    emit generals_filled(filled);
}

void Client::askForGeneral3v3(const QVariant & /*unused*/)
{
    emit general_asked();
    setStatus(AskForGeneralTaken);
}

void Client::takeGeneral(const QVariant &take)
{
    JsonArray take_array = take.value<JsonArray>();
    if (!JsonUtils::isStringArray(take_array, 0, 2))
        return;
    QString who = take_array[0].toString();
    QString name = take_array[1].toString();
    QString rule = take_array[2].toString();

    emit general_taken(who, name, rule);
}

void Client::startArrange(const QVariant &to_arrange)
{
    if (to_arrange.isNull()) {
        emit arrange_started(QString());
    } else {
        if (!to_arrange.canConvert<JsonArray>())
            return;
        QStringList arrangelist;
        JsonUtils::tryParse(to_arrange, arrangelist);
        emit arrange_started(arrangelist.join("+"));
    }
    setStatus(AskForArrangement);
}

void Client::onPlayerChooseRole3v3()
{
    replyToServer(S_COMMAND_CHOOSE_ROLE_3V3, sender()->objectName());
    setStatus(NotActive);
}

void Client::recoverGeneral(const QVariant &recover)
{
    JsonArray args = recover.value<JsonArray>();
    if (args.size() != 2 || !JsonUtils::isNumber(args[0]) || !JsonUtils::isString(args[1]))
        return;
    int index = args[0].toInt();
    QString name = args[1].toString();

    emit general_recovered(index, name);
}

void Client::revealGeneral(const QVariant &reveal)
{
    JsonArray args = reveal.value<JsonArray>();
    if (args.size() != 2 || !JsonUtils::isString(args[0]) || !JsonUtils::isString(args[1]))
        return;
    bool self = (args[0].toString() == Self->objectName());
    QString general = args[1].toString();

    emit general_revealed(self, general);
}

void Client::onPlayerChooseOrder()
{
    OptionButton *button = qobject_cast<OptionButton *>(sender());
    QString order;
    if (button != nullptr) {
        order = button->objectName();
    } else {
        if (qrand() % 2 == 0)
            order = "warm";
        else
            order = "cool";
    }
    int req = 0;
    if (order == "warm")
        req = (int)S_CAMP_WARM;
    else
        req = (int)S_CAMP_COOL;
    replyToServer(S_COMMAND_CHOOSE_ORDER, req);
    setStatus(NotActive);
}

void Client::updateStateItem(const QVariant &state)
{
    if (!JsonUtils::isString(state))
        return;
    emit role_state_changed(state.toString());
}

void Client::setAvailableCards(const QVariant &pile)
{
    QList<int> drawPile;
    if (JsonUtils::tryParse(pile, drawPile))
        available_cards = drawPile;
}

void Client::clearHighlightSkillName()
{
    //if (!highlight_skill_name) return;
    highlight_skill_name = "";
}

void Client::changeSkin(const QString &name, int index)
{
    JsonArray skinInfo;
    skinInfo << name << index;

    //notifyToServer(S_COMMAND_SKIN_CHANGE, skinInfo);
    notifyServer(S_COMMAND_SKIN_CHANGE, skinInfo);
}
