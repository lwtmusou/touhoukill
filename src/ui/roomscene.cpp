#include "roomscene.h"
#include "SkinBank.h"
#include "audio.h"
#include "bubblechatbox.h"
#include "button.h"
#include "cardcontainer.h"
#include "carditem.h"
#include "cardoverview.h"
#include "choosegeneralbox.h"
#include "choosegeneraldialog.h"
#include "chooseoptionsbox.h"
#include "choosetriggerorderbox.h"
#include "distanceviewdialog.h"
#include "engine.h"
#include "generaloverview.h"
#include "hotkeys.h"
#include "indicatoritem.h"
#include "lightboxanimation.h"
#include "pixmapanimation.h"
#include "playercardbox.h"
#include "qsanbutton.h"
#include "record-analysis.h"
#include "recorder.h"
#include "settings.h"
#include "sgswindow.h"
#include "uiUtils.h"

#include <QApplication>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFormLayout>
#include <QGraphicsLinearLayout>
#include <QGraphicsSceneMouseEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QRadioButton>
#include <QSequentialAnimationGroup>
#include <QTimer>
#include <QTransform>
#include <QtMath>

#include <cmath>

using namespace QSanProtocol;

RoomScene *RoomSceneInstance;

void RoomScene::resetPiles()
{
    // @todo: fix this...
}

RoomScene::RoomScene(QMainWindow *main_window)
    : m_skillButtonSank(false)
    , game_started(false)
    , main_window(main_window)
{
    m_choiceDialog = nullptr;
    m_spectateHostPhoto = nullptr;
    m_timeoutStreak = 0;
    m_nullificationStreak = 0;
    m_lastTimeoutSerial = 0;
    RoomSceneInstance = this;
    _m_last_front_item = nullptr;
    _m_last_front_ZValue = 0;
    int player_count = Sanguosha->getPlayerCount(ServerInfo.GameMode);
    //player_count=player_count+2;
    _m_roomSkin = &(QSanSkinFactory::getInstance().getCurrentSkinScheme().getRoomSkin());
    _m_roomLayout = &(G_ROOM_SKIN.getRoomLayout());
    _m_photoLayout = &(G_ROOM_SKIN.getPhotoLayout());
    _m_commonLayout = &(G_ROOM_SKIN.getCommonLayout());

    // create photos
    for (int i = 0; i < player_count - 1; i++) {
        Photo *photo = new Photo;
        photos << photo;
        addItem(photo);
        photo->setZValue(-0.5);
    }

    // create table pile
    m_tablePile = new TablePile;
    addItem(m_tablePile);
    connect(ClientInstance, SIGNAL(card_used()), m_tablePile, SLOT(clear()));

    // create dashboard
    dashboard = new Dashboard(createDashboardButtons());
    dashboard->setObjectName("dashboard");
    dashboard->setZValue(0.8);
    addItem(dashboard);

    dashboard->setPlayer(Self);
    connect(Self, SIGNAL(general_changed()), dashboard, SLOT(updateAvatar()));
    connect(Self, SIGNAL(general2_changed()), dashboard, SLOT(updateSmallAvatar()));
    connect(dashboard, SIGNAL(card_selected(const Card *)), this, SLOT(enableTargets(const Card *)));
    connect(dashboard, SIGNAL(card_to_use()), this, SLOT(doOkButton()));
    // Connected once here on purpose. updateStatus used to reconnect this pair on every
    // status change, so after N changes the signal reached doTimeout N times and a single
    // finished countdown was counted as several.
    connect(dashboard, SIGNAL(progressBarTimedOut()), this, SLOT(doTimeout()), Qt::UniqueConnection);
    // The dashboard bar is only the visual side: a question can arrive with its countdown
    // drawn on a seat portrait instead, and that bar is not wired to anything. The client
    // expires the request itself, so an unanswered question is counted either way.
    connect(ClientInstance, &Client::requestCountdownExpired, this, &RoomScene::doTimeout, Qt::UniqueConnection);

    connect(Self, SIGNAL(pile_changed(QString)), dashboard, SLOT(updatePile(QString)));

    // add role ComboBox
    if (isHegemonyGameMode(ServerInfo.GameMode))
        connect(Self, &ClientPlayer::kingdom_changed, dashboard, &Dashboard::updateKingdom);
    else
        connect(Self, SIGNAL(role_changed(QString)), dashboard, SLOT(updateRole(QString)));

    m_replayControl = nullptr;
    if (ClientInstance->getReplayer() != nullptr) {
        dashboard->hideControlButtons();
        createReplayControlBar();
    }

    response_skill = new ResponseSkill;
    showorpindian_skill = new ShowOrPindianSkill;
    discard_skill = new DiscardSkill;
    yiji_skill = new YijiViewAsSkill;
    choose_skill = new ChoosePlayerSkill;

    miscellaneous_menu = new QMenu(main_window);

    change_general_menu = new QMenu(main_window);
    QAction *action = change_general_menu->addAction(tr("Change general ..."));
    FreeChooseDialog *general_changer = new FreeChooseDialog(main_window);
    connect(action, SIGNAL(triggered()), general_changer, SLOT(exec()));
    connect(general_changer, SIGNAL(general_chosen(QString)), this, SLOT(changeGeneral(QString)));
    to_change = nullptr;

    // do signal-slot connections
    connect(ClientInstance, SIGNAL(player_added(ClientPlayer *)), SLOT(addPlayer(ClientPlayer *)));
    connect(ClientInstance, SIGNAL(player_removed(QString)), SLOT(removePlayer(QString)));
    //connect(ClientInstance, SIGNAL(generals_got(QStringList)), this, SLOT(chooseGeneral(QStringList)));
    connect(ClientInstance, &Client::generals_got, this, &RoomScene::chooseGeneral);
    connect(ClientInstance, SIGNAL(generals_viewed(QString, QStringList)), this, SLOT(viewGenerals(QString, QStringList)));
    connect(ClientInstance, SIGNAL(suits_got(QStringList)), this, SLOT(chooseSuit(QStringList)));
    connect(ClientInstance, SIGNAL(options_got(QString, QStringList)), this, SLOT(chooseOption(QString, QStringList)));
    connect(ClientInstance, SIGNAL(cards_got(const ClientPlayer *, QString, QString, bool, Card::HandlingMethod, QList<int>, bool)), this,
            SLOT(chooseCard(const ClientPlayer *, QString, QString, bool, Card::HandlingMethod, QList<int>, bool)));
    connect(ClientInstance, SIGNAL(roles_got(QString, QStringList)), this, SLOT(chooseRole(QString, QStringList)));
    connect(ClientInstance, SIGNAL(directions_got()), this, SLOT(chooseDirection()));
    connect(ClientInstance, SIGNAL(orders_got(QSanProtocol::Game3v3ChooseOrderCommand)), this, SLOT(chooseOrder(QSanProtocol::Game3v3ChooseOrderCommand)));
    connect(ClientInstance, SIGNAL(kingdoms_got(QStringList)), this, SLOT(chooseKingdom(QStringList)));
    connect(ClientInstance, SIGNAL(seats_arranged(QList<const ClientPlayer *>)), SLOT(arrangeSeats(QList<const ClientPlayer *>)));
    connect(ClientInstance, SIGNAL(status_changed(Client::Status, Client::Status)), this, SLOT(updateStatus(Client::Status, Client::Status)));
    connect(ClientInstance, SIGNAL(avatars_hiden()), this, SLOT(hideAvatars()));
    connect(ClientInstance, SIGNAL(hp_changed(QString, int, DamageStruct::Nature, bool)), SLOT(changeHp(QString, int, DamageStruct::Nature, bool)));
    connect(ClientInstance, SIGNAL(maxhp_changed(QString, int)), SLOT(changeMaxHp(QString, int)));
    connect(ClientInstance, SIGNAL(pile_reset()), this, SLOT(resetPiles()));
    connect(ClientInstance, SIGNAL(player_killed(QString)), this, SLOT(killPlayer(QString)));
    connect(ClientInstance, SIGNAL(player_revived(QString)), this, SLOT(revivePlayer(QString)));
    connect(ClientInstance, &Client::perspective_changed, this, &RoomScene::onPerspectiveChanged);
    connect(ClientInstance, &Client::spectate_mute_confirm, this, &RoomScene::onSpectateMuteConfirm);
    connect(ClientInstance, &Client::spectate_mute_changed, this, &RoomScene::onSpectateMuteChanged);
    connect(ClientInstance, &Client::spectate_denied, this, &RoomScene::onSpectateDenied);
    connect(ClientInstance, SIGNAL(dashboard_death(QString)), this, SLOT(setDashboardShadow(QString)));
    connect(ClientInstance, SIGNAL(card_shown(QString, int)), this, SLOT(showCard(QString, int)));
    connect(ClientInstance, SIGNAL(gongxin(QList<int>, bool, QList<int>, QList<int>)), this, SLOT(doGongxin(QList<int>, bool, QList<int>, QList<int>)));
    connect(ClientInstance, SIGNAL(focus_moved(QStringList, QSanProtocol::Countdown)), this, SLOT(moveFocus(QStringList, QSanProtocol::Countdown)));
    connect(ClientInstance, SIGNAL(emotion_set(QString, QString)), this, SLOT(setEmotion(QString, QString)));
    connect(ClientInstance, SIGNAL(skill_invoked(QString, QString)), this, SLOT(showSkillInvocation(QString, QString)));
    connect(ClientInstance, &Client::skill_acquired, this, &RoomScene::acquireSkill);
    connect(ClientInstance, &Client::perspective_disclosure_changed, this, &RoomScene::refreshPerspectiveSkills);
    connect(ClientInstance, SIGNAL(animated(int, QStringList)), this, SLOT(doAnimation(int, QStringList)));
    connect(ClientInstance, SIGNAL(role_state_changed(QString)), this, SLOT(updateRoles(QString)));
    connect(ClientInstance, SIGNAL(event_received(const QVariant)), this, SLOT(handleGameEvent(const QVariant)));

    connect(ClientInstance, SIGNAL(game_started()), this, SLOT(onGameStart()));
    connect(ClientInstance, SIGNAL(game_over()), this, SLOT(onGameOver()));
    connect(ClientInstance, SIGNAL(standoff()), this, SLOT(onStandoff()));

    connect(ClientInstance, SIGNAL(move_cards_lost(int, QList<CardsMoveStruct>)), this, SLOT(loseCards(int, QList<CardsMoveStruct>)));
    connect(ClientInstance, SIGNAL(move_cards_got(int, QList<CardsMoveStruct>)), this, SLOT(getCards(int, QList<CardsMoveStruct>)));

    connect(ClientInstance, SIGNAL(nullification_asked(bool)), dashboard, SLOT(controlNullificationButton(bool)));

    connect(ClientInstance, SIGNAL(assign_asked()), this, SLOT(startAssign()));
    connect(ClientInstance, SIGNAL(start_in_xs()), this, SLOT(startInXs()));

    connect(ClientInstance, &Client::triggers_got, this, &RoomScene::chooseTriggerOrder);
    connect(ClientInstance, &Client::skill_invalidity_changed, this, &RoomScene::skillInvalidityChange);

    guanxing_box = new GuanxingBox;
    guanxing_box->hide();
    addItem(guanxing_box);
    guanxing_box->setZValue(20000.0);

    connect(ClientInstance, SIGNAL(guanxing(QList<int>, bool, QString)), guanxing_box, SLOT(doGuanxing(QList<int>, bool, QString)));
    guanxing_box->moveBy(-120, 0);

    m_chooseOptionsBox = new ChooseOptionsBox;
    m_chooseOptionsBox->hide();
    addItem(m_chooseOptionsBox);
    m_chooseOptionsBox->setZValue(30000.0);
    m_chooseOptionsBox->moveBy(-120, 0);

    time_label_widget = new TimeLabel;
    time_label_widget->setObjectName("time_label");
    addItem(time_label_widget);
    time_label_widget->setZValue(10000);

    m_chooseTriggerOrderBox = new ChooseTriggerOrderBox;
    m_chooseTriggerOrderBox->hide();
    addItem(m_chooseTriggerOrderBox);
    m_chooseTriggerOrderBox->setZValue(30000.0);
    m_chooseTriggerOrderBox->moveBy(-120, 0);

    m_playerCardBox = new PlayerCardBox;
    m_playerCardBox->hide();
    addItem(m_playerCardBox);
    m_playerCardBox->setZValue(30000.0);
    m_playerCardBox->moveBy(-120, 0);

    card_container = new CardContainer;
    card_container->hide();
    addItem(card_container);
    card_container->setZValue(9.0);

    pileContainer = new CardContainer;
    pileContainer->hide();
    addItem(pileContainer);
    pileContainer->setZValue(9.0);

    m_chooseGeneralBox = new ChooseGeneralBox;
    m_chooseGeneralBox->hide();
    addItem(m_chooseGeneralBox);
    m_chooseGeneralBox->setZValue(30000.0);
    m_chooseGeneralBox->moveBy(-120, 0);

    connect(card_container, SIGNAL(item_chosen(int)), ClientInstance, SLOT(onPlayerChooseAG(int)));
    connect(card_container, SIGNAL(item_gongxined(int)), ClientInstance, SLOT(onPlayerReplyGongxin(int)));

    connect(ClientInstance, SIGNAL(ag_filled(QList<int>, QList<int>, QList<int>)), this, SLOT(fillCards(QList<int>, QList<int>, QList<int>)));
    connect(ClientInstance, SIGNAL(ag_taken(ClientPlayer *, int, bool)), this, SLOT(takeAmazingGrace(ClientPlayer *, int, bool)));
    connect(ClientInstance, SIGNAL(ag_cleared()), card_container, SLOT(clear()));

    card_container->moveBy(-120, 0);

    connect(ClientInstance, SIGNAL(skill_attached(QString, bool)), this, SLOT(attachSkill(QString, bool)));
    connect(ClientInstance, &Client::skill_detached, this, &RoomScene::detachSkill);

    enemy_box = nullptr;
    self_box = nullptr;

    if (ServerInfo.GameMode == "06_3v3" || ServerInfo.GameMode == "02_1v1" || ServerInfo.GameMode == "06_XMode") {
        if (ServerInfo.GameMode != "06_XMode") {
            connect(ClientInstance, SIGNAL(generals_filled(QStringList)), this, SLOT(fillGenerals(QStringList)));
            connect(ClientInstance, SIGNAL(general_asked()), this, SLOT(startGeneralSelection()));
            connect(ClientInstance, SIGNAL(general_taken(QString, QString, QString)), this, SLOT(takeGeneral(QString, QString, QString)));
            connect(ClientInstance, SIGNAL(general_recovered(int, QString)), this, SLOT(recoverGeneral(int, QString)));
        }
        connect(ClientInstance, SIGNAL(arrange_started(QString)), this, SLOT(startArrange(QString)));

        arrange_button = nullptr;

        if (ServerInfo.GameMode == "02_1v1") {
            enemy_box = new KOFOrderBox(false, this);
            self_box = new KOFOrderBox(true, this);

            enemy_box->hide();
            self_box->hide();

            connect(ClientInstance, SIGNAL(general_revealed(bool, QString)), this, SLOT(revealGeneral(bool, QString)));
        }
    }

    // chat box
    chat_box = new QTextEdit;
    chat_box->setObjectName("chat_box");
    chat_box_widget = addWidget(chat_box);
    chat_box_widget->setZValue(-2.0);
    chat_box_widget->setObjectName("chat_box_widget");
    chat_box->setReadOnly(true);
    chat_box->setTextColor(Config.TextEditColor);
    connect(ClientInstance, SIGNAL(line_spoken(const QString)), this, SLOT(appendChatBox(QString)));
    connect(ClientInstance, SIGNAL(player_spoken(const QString &, const QString &)), this, SLOT(showBubbleChatBox(const QString &, const QString &)));

    // chat edit
    chat_edit = new QLineEdit;
    chat_edit->setObjectName("chat_edit");
    chat_edit->setMaxLength(500);
    chat_edit_widget = addWidget(chat_edit);
    chat_edit_widget->setObjectName("chat_edit_widget");
    chat_edit_widget->setZValue(-2.0);
    connect(chat_edit, SIGNAL(returnPressed()), this, SLOT(speak()));
    // Key events go to the line edit once it has focus, so the scene never sees them; typing
    // here still means somebody is at the keyboard, which must restart the idle streak.
    connect(chat_edit, &QLineEdit::textChanged, this, [this](const QString &) { resetTimeoutStreak(); });
    chat_edit->setPlaceholderText(tr("Please enter text to chat ... "));

    chat_widget = new ChatWidget();
    chat_widget->setZValue(-0.1);
    addItem(chat_widget);
    connect(chat_widget, SIGNAL(return_button_click()), this, SLOT(speak()));
    connect(chat_widget, SIGNAL(chat_widget_msg(QString)), this, SLOT(appendChatEdit(QString)));

    if (ServerInfo.DisableChat)
        chat_edit_widget->hide();

    // log box
    log_box = new ClientLogBox;
    log_box->setTextColor(Config.TextEditColor);
    log_box->setObjectName("log_box");

    log_box_widget = addWidget(log_box);
    log_box_widget->setObjectName("log_box_widget");
    log_box_widget->setZValue(-1.0);
    connect(ClientInstance, SIGNAL(log_received(QStringList)), log_box, SLOT(appendLog(QStringList)));

    prompt_box = new Window(tr("TouhouSatsu"), QSize(480, 200));
    prompt_box->setOpacity(0);
    prompt_box->setFlag(QGraphicsItem::ItemIsMovable);
    prompt_box->shift();
    prompt_box->setZValue(10);
    prompt_box->keepWhenDisappear();

    prompt_box_widget = new QGraphicsTextItem(prompt_box);
    prompt_box_widget->setParent(prompt_box);
    prompt_box_widget->setPos(40, 45);
    prompt_box_widget->setDefaultTextColor(Qt::white);

    QTextDocument *prompt_doc = ClientInstance->getPromptDoc();
    prompt_doc->setTextWidth(prompt_box->boundingRect().width() - 80);
    prompt_box_widget->setDocument(prompt_doc);

    QFont qf = Config.SmallFont;
    qf.setPixelSize(21);
    qf.setStyleStrategy(QFont::PreferAntialias);
    prompt_box_widget->setFont(qf);

    addItem(prompt_box);

    m_tableBg = new QGraphicsPixmapItem;
    m_tableBg->setZValue(-100000);
    addItem(m_tableBg);

    QHBoxLayout *skill_dock_layout = new QHBoxLayout;
    QMargins margins = skill_dock_layout->contentsMargins();
    margins.setTop(0);
    margins.setBottom(5);
    skill_dock_layout->setContentsMargins(margins);
    skill_dock_layout->addStretch();

    m_rolesBoxBackground.load("image/system/state.png");
    m_rolesBox = new QGraphicsPixmapItem;
    addItem(m_rolesBox);
    QString roles = Sanguosha->getRoles(ServerInfo.GameMode);
    m_pileCardNumInfoTextBox = addText("");
    m_pileCardNumInfoTextBox->setParentItem(m_rolesBox);
    m_pileCardNumInfoTextBox->setDocument(ClientInstance->getLinesDoc());
    m_pileCardNumInfoTextBox->setDefaultTextColor(Config.TextEditColor);
    updateRoles(roles);

    control_panel = addRect(0, 0, 500, 150, Qt::NoPen);
    control_panel->hide();

    add_robot = nullptr;
    fill_robots = nullptr;
    return_to_main_menu = nullptr;
    if (ServerInfo.EnableAI) {
        add_robot = new Button(tr("Add a robot"));
        add_robot->setParentItem(control_panel);
        add_robot->setTransform(QTransform::fromTranslate(-add_robot->boundingRect().width() / 2, -add_robot->boundingRect().height() / 2), true);
        add_robot->setPos(0, -add_robot->boundingRect().height() - 10);
        add_robot->hide();

        fill_robots = new Button(tr("Fill robots"));
        fill_robots->setParentItem(control_panel);
        fill_robots->setTransform(QTransform::fromTranslate(-fill_robots->boundingRect().width() / 2, -fill_robots->boundingRect().height() / 2), true);
        //add_robot->setPos(0, add_robot->boundingRect().height() + 10);
        fill_robots->setPos(0, 0);
        fill_robots->hide();

        connect(add_robot, SIGNAL(clicked()), ClientInstance, SLOT(addRobot()));
        connect(fill_robots, SIGNAL(clicked()), ClientInstance, SLOT(fillRobots()));
        connect(Self, SIGNAL(owner_changed(bool)), this, SLOT(showOwnerButtons(bool)));
    }

    return_to_main_menu = new Button(tr("Return to main menu"));
    return_to_main_menu->setParentItem(control_panel);
    return_to_main_menu->setTransform(QTransform::fromTranslate(-return_to_main_menu->boundingRect().width() / 2, -return_to_main_menu->boundingRect().height() / 2), true);
    return_to_main_menu->setPos(0, return_to_main_menu->boundingRect().height() + 10);
    return_to_main_menu->show();

    connect(return_to_main_menu, SIGNAL(clicked()), this, SIGNAL(return_to_start()));
    control_panel->show();
    animations = new EffectAnimation(this);

    pausing_item = new QGraphicsRectItem;
    pausing_text = new QGraphicsSimpleTextItem(tr("Paused ..."));
    addItem(pausing_item);
    addItem(pausing_text);

    pausing_item->setOpacity(0.36);
    pausing_item->setZValue(1002.0);

    QFont font = Config.BigFont;
    font.setPixelSize(100);
    pausing_text->setFont(font);
    pausing_text->setBrush(Qt::white);
    pausing_text->setZValue(1002.1);

    pausing_item->hide();
    pausing_text->hide();

    pindian_box = new Window(tr("pindian"), QSize(255, 200), "image/system/pindian.png");
    pindian_box->setOpacity(0);
    pindian_box->setFlag(QGraphicsItem::ItemIsMovable);
    pindian_box->shift();
    pindian_box->setZValue(10);
    pindian_box->keepWhenDisappear();
    addItem(pindian_box);

    pindian_from_card = nullptr;
    pindian_to_card = nullptr;
}

RoomScene::~RoomScene()
{
    if (RoomSceneInstance == this)
        RoomSceneInstance = nullptr;
}

void RoomScene::handleGameEvent(const QVariant &args)
{
    JsonArray arg = args.value<JsonArray>();
    if (arg.isEmpty())
        return;

    GameEventType eventType = (GameEventType)arg[0].toInt();
    switch (eventType) {
    case S_GAME_EVENT_PLAYER_DYING: {
        ClientPlayer *player = ClientInstance->getPlayer(arg[1].toString());
        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container == nullptr)
            break;
        container->setSaveMeIcon(true);
        Photo *photo = qobject_cast<Photo *>(container);
        if (photo != nullptr)
            photo->setFrame(Photo::S_FRAME_SOS);
        break;
    }
    case S_GAME_EVENT_PLAYER_QUITDYING: {
        ClientPlayer *player = ClientInstance->getPlayer(arg[1].toString());
        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container == nullptr)
            break;
        container->setSaveMeIcon(false);
        Photo *photo = qobject_cast<Photo *>(container);
        if (photo != nullptr)
            photo->setFrame(Photo::S_FRAME_NO_FRAME);
        break;
    }
    case S_GAME_EVENT_HUASHEN: {
        ClientPlayer *player = ClientInstance->getPlayer(arg[1].toString());
        QString huashenGeneral = arg[2].toString();
        QString huashenSkill = arg[3].toString();
        QString huashenGeneral2 = arg[4].toString();
        QString huashenSkill2 = arg[5].toString();

        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container == nullptr)
            break;
        if (huashenGeneral.isEmpty() && huashenGeneral2.isEmpty())
            container->stopHuaShen();
        else
            container->startHuaShen(huashenGeneral, huashenSkill, huashenGeneral2, huashenSkill2);

        break;
    }
    case S_GAME_EVENT_PLAY_EFFECT: {
        QString skillName = arg[1].toString();
        QString category;
        if (JsonUtils::isBool(arg[2])) {
            bool isMale = arg[2].toBool();
            category = isMale ? "male" : "female";
        } else if (JsonUtils::isString(arg[2]))
            category = arg[2].toString();
        int type = arg[3].toInt();
        Sanguosha->playAudioEffect(G_ROOM_SKIN.getPlayerAudioEffectPath(skillName, category, type));
        break;
    }
    case S_GAME_EVENT_JUDGE_RESULT: {
        int cardId = arg[1].toInt();
        bool takeEffect = arg[2].toBool();
        m_tablePile->showJudgeResult(cardId, takeEffect);
        break;
    }
    case S_GAME_EVENT_DETACH_SKILL: {
        QString player_name = arg[1].toString();
        QString skill_name = arg[2].toString();
        bool head = arg[3].toBool();

        ClientPlayer *player = ClientInstance->getPlayer(player_name);
        player->detachSkill(skill_name, head);
        if (player == Self)
            detachSkill(skill_name, head);

        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr)
            container->updateAvatarTooltip();
        break;
    }
    case S_GAME_EVENT_ACQUIRE_SKILL: {
        QString player_name = arg[1].toString();
        QString skill_name = arg[2].toString();
        bool head_skill = arg[3].toBool();
        ClientPlayer *player = ClientInstance->getPlayer(player_name);
        player->acquireSkill(skill_name, head_skill);
        acquireSkill(player, skill_name, head_skill);

        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr) {
            container->updateAvatarTooltip();
            if (skill_name == "banling")
                container->updateHp();
        }
        dashboard->expandSpecialCard(); //for chaoren
        break;
    }
    case S_GAME_EVENT_ADD_SKILL: {
        QString player_name = arg[1].toString();
        QString skill_name = arg[2].toString();
        bool head_skill = arg[3].toBool();

        ClientPlayer *player = ClientInstance->getPlayer(player_name);
        player->addSkill(skill_name, head_skill);

        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr) {
            container->updateAvatarTooltip();
            if (skill_name == "banling")
                container->updateHp();
        }
        // A watched seat may reveal a general while we look at it. Its skills arrive
        // one by one as ordinary add-skill events, so rebuild the borrowed dashboard's
        // dock here instead of waiting for the next perspective switch. Our own seat
        // takes the same path when a seal is lifted and the room hands the skills back.
        if ((player != nullptr) && (player == skillOwner())) {
            clearSkillButtons();
            updateSkillButtons();
        }
        dashboard->expandSpecialCard(); //for chaoren
        break;
    }
    case S_GAME_EVENT_LOSE_SKILL: {
        QString player_name = arg[1].toString();
        QString skill_name = arg[2].toString();
        bool head = arg[3].toBool();
        ClientPlayer *player = ClientInstance->getPlayer(player_name);
        player->loseSkill(skill_name, head);

        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr) {
            container->updateAvatarTooltip();
            if (skill_name == "banling")
                container->updateHp();
        }
        // Losing a general's skills reshapes the dock for the owner too: hiding a
        // general through a seal strips them, and the buttons must fall back to the
        // greyed-out "known face" set instead of disappearing or going dead.
        if ((player != nullptr) && (player == skillOwner())) {
            clearSkillButtons();
            updateSkillButtons();
        }
        dashboard->expandSpecialCard(); //for chaoren
        break;
    }
    case S_GAME_EVENT_PREPARE_SKILL:
    case S_GAME_EVENT_UPDATE_SKILL: {
        foreach (Photo *photo, photos)
            photo->updateAvatarTooltip();
        dashboard->updateAvatarTooltip();
        updateSkillButtons();
        dashboard->expandSpecialCard(); //for chaoren
        break;
    }
    case S_GAME_EVENT_UPDATE_PRESHOW: {
        //Q_ASSERT(arg[1].isObject());
        JsonObject preshow_map = arg[1].value<JsonObject>();
        QList<QString> skill_names = preshow_map.keys();
        foreach (const QString &skill, skill_names) {
            bool showed = preshow_map[skill].toBool();
            Self->setSkillPreshowed(skill, showed);
            dashboard->updateHiddenMark();
            dashboard->updateRightHiddenMark();
        }
        // The values just changed under the buttons: a covered seat gets its dock rebuilt
        // when the room lowers a flag, but the pre-declare frame also has to follow a
        // plain toggle, or the next click lands on a dead button.
        updateSkillButtons();
        break;
    }

    case S_GAME_EVENT_CHANGE_GENDER: {
        QString player_name = arg[1].toString();
        General::Gender gender = (General::Gender)arg[2].toInt();

        ClientPlayer *player = ClientInstance->getPlayer(player_name);
        player->setGender(gender);

        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr)
            container->updateAvatar(); // For Lu Boyan
        break;
    }
    case S_GAME_EVENT_CHANGE_HERO: {
        QString playerName = arg[1].toString();
        QString newHeroName = arg[2].toString();
        bool isSecondaryHero = arg[3].toBool();
        bool sendLog = arg[4].toBool();
        ClientPlayer *player = ClientInstance->getPlayer(playerName);
        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr)
            container->refresh();
        if ((Sanguosha->getGeneral(newHeroName) != nullptr) && sendLog) {
            QString type = "#Transfigure";
            QString arg2 = QString();
            if ((player->getGeneral2() != nullptr) && !isSecondaryHero) {
                type = "#TransfigureDual";
                arg2 = "GeneralA";
            } else if (isSecondaryHero) {
                type = "#TransfigureDual";
                arg2 = "GeneralB";
            }
            log_box->appendLog(type, player->objectName(), QStringList(), QString(), newHeroName, arg2);
        }

        //change bgm and background
        if (!isHegemonyGameMode(ServerInfo.GameMode) && player->isLord()) {
            ClientInstance->lord_name = newHeroName;
            setLordBGM(newHeroName);
            setLordBackdrop(newHeroName);
        }
        // Hegemony has no lord, so the owner's own seat is the one that drives the table art and
        // the theme; a start-of-game hegemony table plays the title theme until a slot is turned
        // face up, and that switch is the audible part of a reveal
        if ((player == Self) && isHegemonyGameMode(ServerInfo.GameMode)) {
            setLordBGM(newHeroName);
            if (!isSecondaryHero)
                setLordBackdrop(newHeroName);
        }

        if (player != Self)
            break;
        const General *oldHero = isSecondaryHero ? player->getGeneral2() : player->getGeneral();
        const General *newHero = Sanguosha->getGeneral(newHeroName);
        if (oldHero != nullptr) {
            foreach (const Skill *skill, oldHero->getVisibleSkills(true, !isSecondaryHero))
                detachSkill(skill->objectName(), !isSecondaryHero);
            if (oldHero->hasSkill("pingyi") && (container != nullptr))
                container->stopHuaShen();
        }

        if (newHero != nullptr) {
            foreach (const Skill *skill, newHero->getVisibleSkills(true, !isSecondaryHero)) {
                if (skill->isLordSkill() && !player->isLord())
                    continue;
                attachSkill(skill->objectName(), !isSecondaryHero);
            }
        }

        break;
    }
    case S_GAME_EVENT_PLAYER_REFORM: {
        ClientPlayer *player = ClientInstance->getPlayer(arg[1].toString());
        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr)
            container->updateReformState();
        break;
    }
    case S_GAME_EVENT_SKILL_INVOKED: {
        QString player_name = arg[1].toString();
        QString skill_name = arg[2].toString();
        const Skill *skill = Sanguosha->getSkill(skill_name);
        if ((skill != nullptr) && skill->isAttachedLordSkill())
            return;

        ClientPlayer *player = ClientInstance->getPlayer(player_name);
        if (player == nullptr)
            return;

        bool display = player->hasSkill(skill_name, true);
        if (!display) {
            // for wuyu
            static QStringList bllmwuyu;
            if (bllmwuyu.isEmpty())
                bllmwuyu << "bllmcaiyu"
                         << "bllmmingyu"
                         << "bllmseyu"
                         << "bllmshuiyu"
                         << "bllmshiyu";
            if (bllmwuyu.contains(skill_name) && player->hasSkill("bllmwuyu", true))
                display = true;
        }

        if (!display) {
            // for shenbao
            if (player->hasSkill("shenbao", true) && (player->hasWeapon(skill_name) || player->hasArmorEffect(skill_name) || player->hasTreasure(skill_name)))
                display = true;
        }

        if (display) {
            PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
            if (container != nullptr)
                container->showSkillName(skill_name, player == Self);
        }
        break;
    }
    case S_GAME_EVENT_PAUSE: {
        bool paused = arg[1].toBool();
        if (pausing_item->isVisible() != paused) {
            if (paused) {
                QBrush pausing_brush(QColor(qrand() % 256, qrand() % 256, qrand() % 256));
                pausing_item->setBrush(pausing_brush);
                bringToFront(pausing_item);
                bringToFront(pausing_text);
            }
            pausing_item->setVisible(paused);
            pausing_text->setVisible(paused);
        }
        break;
    }
    case S_GAME_EVENT_REVEAL_PINDIAN: {
        QString from_name = arg[1].toString();
        QString to_name = arg[3].toString();
        int from_id = arg[2].toInt();
        int to_id = arg[4].toInt();
        bool success = arg[5].toBool();
        pindian_success = success;
        QString reason = arg[6].toString();

        if (Config.value("EnablePindianBox", true).toBool())
            showPindianBox(from_name, from_id, to_name, to_id, reason);
        else
            setEmotion(from_name, success ? "success" : "no-success");
        break;
    }
    case S_GAME_EVENT_SKIN_CHANGED: {
        QString player_name = arg[1].toString();
        QString general_name = arg[2].toString();
        int skinIndex = arg[3].toInt();
        QString unique_general = general_name;
        if (unique_general.endsWith("_hegemony"))
            unique_general = unique_general.replace("_hegemony", "");

        int old_skin_index = Config.value(QString("HeroSkin/%1").arg(unique_general), 0).toInt();
        if (skinIndex == old_skin_index)
            break;
        bool head = arg[4].toBool();

        ClientPlayer *player = ClientInstance->getPlayer(player_name);

        //PlayerCardContainer *Changedcontainer = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);

        QList<PlayerCardContainer *> playerCardContainers;
        foreach (Photo *photo, photos) {
            playerCardContainers.append(photo);
        }
        playerCardContainers.append(dashboard);

        bool noSkin = false;
        foreach (PlayerCardContainer *playerCardContainer, playerCardContainers) {
            //const ClientPlayer *player = playerCardContainer->getPlayer();
            //const QString &heroSkinGeneralName = heroSkinContainer->getGeneralName();
            if (noSkin)
                break;
            if (general_name == playerCardContainer->getPlayer()->getGeneralName()
                || general_name == playerCardContainer->getPlayer()->getGeneral2Name()) { // check container which changed skin
                if ((player->getGeneralName() == general_name || player->getGeneral2Name() == general_name)
                    && Self != player) { // check this roomscene instance of the players who need notify
                    QString generalIconPath;
                    QRect clipRegion;
                    G_ROOM_SKIN.getHeroSkinContainerGeneralIconPathAndClipRegion(general_name, skinIndex, generalIconPath, clipRegion);
                    if (!QFile::exists(generalIconPath)) {
                        noSkin = true;
                        continue;
                    }

                    Config.beginGroup("HeroSkin");
                    (0 == skinIndex) ? Config.remove(unique_general) : Config.setValue(unique_general, skinIndex);
                    Config.endGroup();

                    foreach (HeroSkinContainer *heroSkinContainer, getHeroSkinContainers()) {
                        if (heroSkinContainer->getGeneralName() == general_name) {
                            heroSkinContainer->swapWithSkinItemUsed(skinIndex);
                        }
                    }
                    if (head)
                        playerCardContainer->getAvartarItem()->startChangeHeroSkinAnimation(general_name);
                    else
                        playerCardContainer->getSmallAvartarItem()->startChangeHeroSkinAnimation(general_name);
                }
            }
        }
        break;
    }
    case S_GAME_ROLE_STATUS_CHANGED: {
        QString player_name = arg[1].toString();
        bool shown = arg[2].toBool();

        ClientPlayer *player = ClientInstance->getPlayer(player_name);
        QList<PlayerCardContainer *> playerCardContainers;
        foreach (Photo *photo, photos) {
            playerCardContainers.append(photo);
        }
        playerCardContainers.append(dashboard);
        foreach (PlayerCardContainer *playerCardContainer, playerCardContainers) {
            //const ClientPlayer *player = playerCardContainer->getPlayer();
            //const QString &heroSkinGeneralName = heroSkinContainer->getGeneralName();

            if (player->getGeneralName() == playerCardContainer->getPlayer()->getGeneralName()) {
                //bool isRoleBoxInDashboard = false;

                //if (Self == player)
                playerCardContainer->setRoleShown(shown);
                break;
            }
        }
        break;
    }
    default:
        break;
    }
}

QGraphicsItem *RoomScene::createDashboardButtons()
{
    QGraphicsItem *widget = new QGraphicsPixmapItem(G_ROOM_SKIN.getPixmap(QSanRoomSkin::S_SKIN_KEY_DASHBOARD_BUTTON_SET_BG).scaled(G_DASHBOARD_LAYOUT.m_buttonSetSize));

    ok_button = new QSanButton("platter", "confirm", widget);
    ok_button->setRect(G_DASHBOARD_LAYOUT.m_confirmButtonArea);
    cancel_button = new QSanButton("platter", "cancel", widget);
    cancel_button->setRect(G_DASHBOARD_LAYOUT.m_cancelButtonArea);
    discard_button = new QSanButton("platter", "discard", widget);
    discard_button->setRect(G_DASHBOARD_LAYOUT.m_discardButtonArea);
    connect(ok_button, SIGNAL(clicked()), this, SLOT(doOkButton()));
    connect(cancel_button, SIGNAL(clicked()), this, SLOT(doCancelButton()));
    connect(discard_button, SIGNAL(clicked()), this, SLOT(doDiscardButton()));

    trust_button = new QSanButton("platter", "trust", widget);
    trust_button->setStyle(QSanButton::S_STYLE_TOGGLE);
    trust_button->setRect(G_DASHBOARD_LAYOUT.m_trustButtonArea);
    connect(trust_button, SIGNAL(clicked()), this, SLOT(trust()));
    connect(Self, SIGNAL(state_changed()), this, SLOT(updateTrustButton()));

    // set them all disabled
    ok_button->setEnabled(false);
    cancel_button->setEnabled(false);
    discard_button->setEnabled(false);
    trust_button->setEnabled(false);
    return widget;
}

QRectF ReplayerControlBar::boundingRect() const
{
    return QRectF(0, 0, (S_BUTTON_WIDTH * 6) + (S_BUTTON_GAP * 5), S_BUTTON_HEIGHT);
}

void ReplayerControlBar::paint(QPainter * /*painter*/, const QStyleOptionGraphicsItem * /*option*/, QWidget * /*widget*/)
{
}

ReplayerControlBar::ReplayerControlBar(Dashboard *dashboard)
{
    QSanButton *play = nullptr;
    QSanButton *uniform = nullptr;
    QSanButton *slow_down = nullptr;
    QSanButton *speed_up = nullptr;
    QSanButton *omniscient = nullptr;

    uniform = new QSanButton("replay", "uniform", this);
    omniscient = new QSanButton("replay", "show-all", this);
    slow_down = new QSanButton("replay", "slow-down", this);
    play = new QSanButton("replay", "pause", this);
    speed_up = new QSanButton("replay", "speed-up", this);
    play->setStyle(QSanButton::S_STYLE_TOGGLE);
    uniform->setStyle(QSanButton::S_STYLE_TOGGLE);
    omniscient->setStyle(QSanButton::S_STYLE_TOGGLE);
    if (ClientInstance->omniscientView())
        omniscient->setState(QSanButton::S_STATE_DOWN);

    // Column 0 is reserved for the "back to menu" button added by RoomScene.
    int step = S_BUTTON_GAP + S_BUTTON_WIDTH;
    omniscient->setPos(step, 0);
    uniform->setPos(step * 2, 0);
    slow_down->setPos(step * 3, 0);
    play->setPos(step * 4, 0);
    speed_up->setPos(step * 5, 0);

    time_label = new QLabel;
    time_label->setAttribute(Qt::WA_NoSystemBackground);
    time_label->setText("-----------------------------------------------------");
    QPalette palette;
    palette.setColor(QPalette::WindowText, Config.TextEditColor);
    time_label->setPalette(palette);

    QGraphicsProxyWidget *widget = new QGraphicsProxyWidget(this);
    widget->setWidget(time_label);
    widget->setPos(step * 6, 0);

    Replayer *replayer = ClientInstance->getReplayer();
    connect(play, SIGNAL(clicked()), replayer, SLOT(toggle()));
    connect(uniform, SIGNAL(clicked()), replayer, SLOT(uniform()));
    connect(slow_down, SIGNAL(clicked()), replayer, SLOT(slowDown()));
    connect(speed_up, SIGNAL(clicked()), replayer, SLOT(speedUp()));
    connect(omniscient, SIGNAL(clicked()), this, SIGNAL(omniscient_toggled()));
    connect(replayer, SIGNAL(elapsed(int)), this, SLOT(setTime(int)));
    connect(replayer, SIGNAL(speed_changed(qreal)), this, SLOT(setSpeed(qreal)));

    speed = replayer->getSpeed();
    setParentItem(dashboard);
    setPos(S_BUTTON_GAP, -S_BUTTON_GAP - S_BUTTON_HEIGHT);

    duration_str = FormatTime(replayer->getDuration());
}

QString ReplayerControlBar::FormatTime(int secs)
{
    int minutes = secs / 60;
    int remainder = secs % 60;
    return QString("%1:%2").arg(minutes, 2, 10, QChar('0')).arg(remainder, 2, 10, QChar('0'));
}

void ReplayerControlBar::setSpeed(qreal speed)
{
    this->speed = speed;
}

void ReplayerControlBar::setTime(int secs)
{
    time_label->setText(QString("<b>x%1 </b> [%2/%3]").arg(speed).arg(FormatTime(secs)).arg(duration_str));
}

TimeLabel::TimeLabel()
{
    time_label = new QLabel("00:00:00");
    time_label->setAttribute(Qt::WA_NoSystemBackground);
    QPalette palette;
    palette.setColor(QPalette::WindowText, Qt::yellow);
    time_label->setPalette(palette);
    timer = new QTimer(this);

    connect(timer, SIGNAL(timeout()), this, SLOT(updateTimerLabel()));

    QGraphicsProxyWidget *widget = new QGraphicsProxyWidget(this);
    widget->setWidget(time_label);
    widget->setPos(0, 0);
}

QRectF TimeLabel::boundingRect() const
{
    return QRectF(0, 0, time_label->width(), time_label->height());
}

void TimeLabel::paint(QPainter * /*painter*/, const QStyleOptionGraphicsItem * /*option*/, QWidget * /*widget*/)
{
}

void TimeLabel::updateTimerLabel()
{
    QTime current = QTime::fromString(time_label->text(), "hh:mm:ss").addSecs(1);
    time_label->setText(current.toString("hh:mm:ss"));
    //add 1 sec each call, update time label
}

void TimeLabel::initializeLabel()
{
    time_label->setText("00:00:00");
    timer->stop();
}

void TimeLabel::startCounting()
{
    timer->start(1000);
}

void RoomScene::createReplayControlBar()
{
    m_replayControl = new ReplayerControlBar(dashboard);

    // The control panel's own button is gone once the recorded game starts, so the
    // bar carries one to leave a replay before it runs out. It takes the leftmost
    // slot of the bar, ahead of the playback buttons.
    QSanButton *leave_replay = new QSanButton("replay", "back", m_replayControl);
    leave_replay->setPos(0, 0);
    connect(leave_replay, SIGNAL(clicked()), this, SIGNAL(return_to_start()));

    // Flipping the omniscient switch reloads the record: only a fresh pass can
    // show the cards that were hidden while it was being recorded.
    connect(m_replayControl, SIGNAL(omniscient_toggled()), this, SLOT(toggleOmniscientView()));
}

void RoomScene::toggleOmniscientView()
{
    if (ClientInstance == nullptr || ClientInstance->getReplayer() == nullptr)
        return;

    ClientInstance->setOmniscientView(!ClientInstance->omniscientView());
    emit replay_omniscient_toggled();
}

void RoomScene::_getSceneSizes(QSize &minSize, QSize &maxSize)
{
    if (photos.size() >= 8) {
        minSize = _m_roomLayout->m_minimumSceneSize10Player;
        maxSize = _m_roomLayout->m_maximumSceneSize10Player;
    } else {
        minSize = _m_roomLayout->m_minimumSceneSize;
        maxSize = _m_roomLayout->m_maximumSceneSize;
    }
}

void RoomScene::adjustItems()
{
    QRectF displayRegion = sceneRect();

    // switch between default & compact skin depending on scene size
    QSanSkinFactory &factory = QSanSkinFactory::getInstance();
    QString skinName = factory.getCurrentSkinName();

    QSize minSize;
    QSize maxSize;
    _getSceneSizes(minSize, maxSize);
    if (skinName == factory.S_DEFAULT_SKIN_NAME) {
        if (displayRegion.width() < minSize.width() || displayRegion.height() < minSize.height()) {
            QThread *thread = QCoreApplication::instance()->thread();
            thread->blockSignals(true);
            factory.switchSkin(factory.S_COMPACT_SKIN_NAME);
            thread->blockSignals(false);
            foreach (Photo *photo, photos)
                photo->repaintAll();
            dashboard->repaintAll();
        }
    } else if (skinName == factory.S_COMPACT_SKIN_NAME) {
        if (displayRegion.width() > maxSize.width() && displayRegion.height() > maxSize.height()) {
            QThread *thread = QCoreApplication::instance()->thread();
            thread->blockSignals(true);
            factory.switchSkin(factory.S_DEFAULT_SKIN_NAME);
            thread->blockSignals(false);
            foreach (Photo *photo, photos)
                photo->repaintAll();
            dashboard->repaintAll();
        }
    }

    // update the sizes since we have reloaded the skin.
    _getSceneSizes(minSize, maxSize);

    if (displayRegion.left() != 0 || displayRegion.top() != 0 || displayRegion.bottom() < minSize.height() || displayRegion.right() < minSize.width()) {
        displayRegion.setLeft(0);
        displayRegion.setTop(0);
        double sy = minSize.height() / displayRegion.height();
        double sx = minSize.width() / displayRegion.width();
        double scale = qMax(sx, sy);
        displayRegion.setBottom(scale * displayRegion.height());
        displayRegion.setRight(scale * displayRegion.width());
        setSceneRect(displayRegion);
    }

    int padding = _m_roomLayout->m_scenePadding;
    displayRegion.moveLeft(displayRegion.x() + padding);
    displayRegion.moveTop(displayRegion.y() + padding);
    displayRegion.setWidth(displayRegion.width() - (padding * 2));
    displayRegion.setHeight(displayRegion.height() - (padding * 2));

    // set dashboard
    dashboard->setX(displayRegion.x());
    dashboard->setWidth(displayRegion.width());
    dashboard->setY(displayRegion.height() - dashboard->boundingRect().height());

    // set infoplane
    _m_infoPlane.setWidth(displayRegion.width() * _m_roomLayout->m_infoPlaneWidthPercentage);
    _m_infoPlane.moveRight(displayRegion.right());
    _m_infoPlane.setTop(displayRegion.top() + _m_roomLayout->m_roleBoxHeight);
    _m_infoPlane.setBottom(dashboard->y() - _m_roomLayout->m_chatTextBoxHeight - 35);
    m_rolesBoxBackground = m_rolesBoxBackground.scaled(_m_infoPlane.width(), _m_roomLayout->m_roleBoxHeight);
    m_rolesBox->setPixmap(m_rolesBoxBackground);
    m_rolesBox->setPos(_m_infoPlane.left(), displayRegion.top());
    m_rolesBox->setPos(_m_infoPlane.left(), displayRegion.top());

    log_box_widget->setPos(_m_infoPlane.topLeft());
    log_box->resize(_m_infoPlane.width(), _m_infoPlane.height() * _m_roomLayout->m_logBoxHeightPercentage);
    chat_box_widget->setPos(_m_infoPlane.left(), _m_infoPlane.bottom() - (_m_infoPlane.height() * _m_roomLayout->m_chatBoxHeightPercentage));
    chat_box->resize(_m_infoPlane.width(), _m_infoPlane.bottom() - chat_box_widget->y());
    chat_edit_widget->setPos(_m_infoPlane.left(), _m_infoPlane.bottom());
    chat_edit->resize(_m_infoPlane.width() - chat_widget->boundingRect().width(), _m_roomLayout->m_chatTextBoxHeight);
    chat_widget->setPos(_m_infoPlane.right() - chat_widget->boundingRect().width(),
                        chat_edit_widget->y() + ((_m_roomLayout->m_chatTextBoxHeight - chat_widget->boundingRect().height()) / 2));

    padding += _m_roomLayout->m_photoRoomPadding;
    if (self_box != nullptr)
        self_box->setPos(_m_infoPlane.left() - padding - self_box->boundingRect().width(),
                         sceneRect().height() - padding - self_box->boundingRect().height() - G_DASHBOARD_LAYOUT.m_normalHeight - G_DASHBOARD_LAYOUT.m_floatingAreaHeight);
    if (enemy_box != nullptr)
        enemy_box->setPos(padding * 2, padding * 2);

    padding -= _m_roomLayout->m_photoRoomPadding;
    m_tablew = displayRegion.width();
    m_tableh = displayRegion.height();

    if ((image_path == nullptr) || !QFile::exists(image_path)) {
        image_path = Config.TableBgImage;
    }
    changeTableBg(image_path);

    updateRolesBox();
    setChatBoxVisible(chat_box_widget->isVisible());
    QMapIterator<QString, BubbleChatBox *> iter(m_bubbleChatBoxs);
    while (iter.hasNext()) {
        iter.next();
        iter.value()->setArea(getBubbleChatBoxShowArea(iter.key()));
    }
}

void RoomScene::_dispersePhotos(QList<Photo *> &photos, QRectF fillRegion, Qt::Orientation orientation, Qt::Alignment align)
{
    double photoWidth = _m_photoLayout->m_normalWidth;
    double photoHeight = _m_photoLayout->m_normalHeight;
    int numPhotos = photos.size();
    if (numPhotos == 0)
        return;
    Qt::Alignment hAlign = align & Qt::AlignHorizontal_Mask;
    Qt::Alignment vAlign = align & Qt::AlignVertical_Mask;

    double startX = 0;
    double startY = 0;
    double stepX = NAN;
    double stepY = NAN;

    if (orientation == Qt::Horizontal) {
        double maxWidth = fillRegion.width();
        stepX = qMax(photoWidth + G_ROOM_LAYOUT.m_photoHDistance, maxWidth / numPhotos);
        stepY = 0;
    } else {
        stepX = 0;
        stepY = G_ROOM_LAYOUT.m_photoVDistance + photoHeight;
    }

    switch (vAlign) {
    case Qt::AlignTop:
        startY = fillRegion.top() + (photoHeight / 2);
        break;
    case Qt::AlignBottom:
        startY = fillRegion.bottom() - (photoHeight / 2) - (stepY * (numPhotos - 1));
        break;
    case Qt::AlignVCenter:
        startY = fillRegion.center().y() - (stepY * (numPhotos - 1) / 2.0);
        break;
    default:
        Q_ASSERT(false);
    }
    switch (hAlign) {
    case Qt::AlignLeft:
        startX = fillRegion.left() + (photoWidth / 2);
        break;
    case Qt::AlignRight:
        startX = fillRegion.right() - (photoWidth / 2) - (stepX * (numPhotos - 1));
        break;
    case Qt::AlignHCenter:
        startX = fillRegion.center().x() - (stepX * (numPhotos - 1) / 2.0);
        break;
    default:
        Q_ASSERT(false);
    }

    for (int i = 0; i < numPhotos; i++) {
        Photo *photo = photos[i];
        QPointF newPos = QPointF(startX + (stepX * i), startY + (stepY * i));
        photo->setPos(newPos);
    }
}

void RoomScene::updateTable()
{
    int pad = _m_roomLayout->m_scenePadding + _m_roomLayout->m_photoRoomPadding;
    int tablew = log_box_widget->x() - (pad * 2);
    int tableh = sceneRect().height() - (pad * 2) - dashboard->boundingRect().height();
    if ((ServerInfo.GameMode == "04_1v3" || ServerInfo.GameMode == "06_3v3" || ServerInfo.GameMode == "03_1v2" || ServerInfo.GameMode == "04_2v2") && game_started)
        tableh -= _m_roomLayout->m_photoVDistance;
    int photow = _m_photoLayout->m_normalWidth;
    int photoh = _m_photoLayout->m_normalHeight;

    // Layout:
    //    col1           col2
    // _______________________
    // |_2_|______1_______|_0_| row1
    // |   |              |   |
    // | 4 |    table     | 3 |
    // |___|______________|___|
    // |      dashboard       |
    // ------------------------
    // region 5 = 0 + 3, region 6 = 2 + 4, region 7 = 0 + 1 + 2

    static int regularSeatIndex[][9] = {
        {1}, // 02
        {5, 6}, // 03
        {5, 1, 6}, // 04
        {3, 1, 1, 4}, // 05
        {3, 1, 1, 1, 4}, // 06
        {5, 5, 1, 1, 6, 6}, // 07
        {5, 5, 1, 1, 1, 6, 6}, // 08
        {3, 3, 7, 7, 7, 7, 4, 4}, // 09
        {3, 3, 7, 7, 7, 7, 7, 4, 4}, // 10
    };
    static int hulaoSeatIndex[][3] = {
        {1, 1, 1}, // if self is shenlvbu
        {3, 3, 1},
        {3, 1, 4},
        {1, 4, 4},
    };
    static int kof3v3SeatIndex[][5] = {
        {3, 1, 1, 1, 4}, // lord
        {1, 1, 1, 4, 4}, // rebel (left), same with loyalist (left)
        {3, 3, 1, 1, 1}, // loyalist (right), same with rebel (right)
    };
    static int pvlSeatIndex[][2] = {
        {1, 1}, // lord
        {3, 1}, // p1
        {1, 4}, // p2
    };
    static int happy2v2SeatIndex[][3] = {
        {1, 1, 4},
        {3, 1, 1},
    };

    double hGap = _m_roomLayout->m_photoHDistance;
    double vGap = _m_roomLayout->m_photoVDistance;
    double col1 = photow + hGap;
    double col2 = tablew - col1;
    double row1 = photoh + vGap;
    double row2 = tableh;

    const int C_NUM_REGIONS = 8;
    QRectF seatRegions[] = {QRectF(col2, pad, col1, row1),        QRectF(col1, pad, col2 - col1, row1), QRectF(pad, pad, col1, row1), QRectF(col2, row1, col1, row2 - row1),
                            QRectF(pad, row1, col1, row2 - row1), QRectF(col2, pad, col1, row2),        QRectF(pad, pad, col1, row2), QRectF(pad, pad, col1 + col2, row1)};

    static Qt::Alignment aligns[] = {
        Qt::AlignRight | Qt::AlignTop,    Qt::AlignHCenter | Qt::AlignTop,   Qt::AlignLeft | Qt::AlignTop,     Qt::AlignRight | Qt::AlignVCenter,
        Qt::AlignLeft | Qt::AlignVCenter, Qt::AlignRight | Qt::AlignVCenter, Qt::AlignLeft | Qt::AlignVCenter, Qt::AlignHCenter | Qt::AlignTop,
    };

    static Qt::Alignment kofAligns[] = {
        Qt::AlignRight | Qt::AlignTop,   Qt::AlignHCenter | Qt::AlignTop,  Qt::AlignLeft | Qt::AlignTop,    Qt::AlignRight | Qt::AlignBottom,
        Qt::AlignLeft | Qt::AlignBottom, Qt::AlignRight | Qt::AlignBottom, Qt::AlignLeft | Qt::AlignBottom, Qt::AlignHCenter | Qt::AlignTop,
    };

    Qt::Orientation orients[] = {Qt::Horizontal, Qt::Horizontal, Qt::Horizontal, Qt::Vertical, Qt::Vertical, Qt::Vertical, Qt::Vertical, Qt::Horizontal};

    QRectF tableRect(col1, row1, col2 - col1, row2 - row1);

    QRect tableBottomBar(0, 0, log_box_widget->x() - col1, G_DASHBOARD_LAYOUT.m_floatingAreaHeight);
    tableBottomBar.moveBottomLeft(QPoint((int)tableRect.left(), 0));
    dashboard->setFloatingArea(tableBottomBar);

    m_tableCenterPos = tableRect.center();
    control_panel->setPos(m_tableCenterPos);
    m_tablePile->setPos(m_tableCenterPos);
    m_tablePile->setSize(qMax((int)tableRect.width() - (_m_roomLayout->m_discardPilePadding * 2), _m_roomLayout->m_discardPileMinWidth), _m_commonLayout->m_cardNormalHeight);

    m_tablePile->adjustCards();
    card_container->setPos(m_tableCenterPos);
    pileContainer->setPos(m_tableCenterPos);
    guanxing_box->setPos(m_tableCenterPos);
    m_chooseGeneralBox->setPos(m_tableCenterPos - QPointF(m_chooseGeneralBox->boundingRect().width() / 2, m_chooseGeneralBox->boundingRect().height() / 2));
    m_chooseOptionsBox->setPos(m_tableCenterPos - QPointF(m_chooseOptionsBox->boundingRect().width() / 2, m_chooseOptionsBox->boundingRect().height() / 2));
    m_chooseTriggerOrderBox->setPos(m_tableCenterPos - QPointF(m_chooseTriggerOrderBox->boundingRect().width() / 2, m_chooseTriggerOrderBox->boundingRect().height() / 2));
    m_playerCardBox->setPos(m_tableCenterPos - QPointF(m_playerCardBox->boundingRect().width() / 2, m_playerCardBox->boundingRect().height() / 2));
    prompt_box->setPos(m_tableCenterPos);
    pausing_text->setPos(m_tableCenterPos - pausing_text->boundingRect().center());
    pausing_item->setRect(sceneRect());
    pausing_item->setPos(0, 0);

    int *seatToRegion = nullptr;
    bool pkMode = false;
    if (ServerInfo.GameMode == "04_1v3" && game_started) {
        seatToRegion = hulaoSeatIndex[dashboardPlayer()->getSeat() - 1];
        pkMode = true;
    } else if (ServerInfo.GameMode == "06_3v3" && game_started) {
        seatToRegion = kof3v3SeatIndex[(dashboardPlayer()->getSeat() - 1) % 3];
        pkMode = true;
    } else if (ServerInfo.GameMode == "03_1v2" && game_started) {
        seatToRegion = pvlSeatIndex[dashboardPlayer()->getSeat() - 1];
        pkMode = true;
    } else if (ServerInfo.GameMode == "04_2v2" && game_started) {
        seatToRegion = happy2v2SeatIndex[(dashboardPlayer()->getSeat() - 1) % 2];
        pkMode = true;
    } else {
        seatToRegion = regularSeatIndex[photos.length() - 1];
    }
    QList<Photo *> photosInRegion[C_NUM_REGIONS];
    int n = photos.length();
    for (int i = 0; i < n; i++) {
        int regionIndex = seatToRegion[i];
        if (regionIndex == 4 || regionIndex == 6)
            photosInRegion[regionIndex].append(photos[i]);
        else
            photosInRegion[regionIndex].prepend(photos[i]);
    }
    for (int i = 0; i < C_NUM_REGIONS; i++) {
        if (photosInRegion[i].isEmpty())
            continue;
        Qt::Alignment align;
        if (pkMode)
            align = kofAligns[i];
        else
            align = aligns[i];
        Qt::Orientation orient = orients[i];

        int hDist = G_ROOM_LAYOUT.m_photoHDistance;
        QRect floatingArea(0, 0, hDist, G_PHOTO_LAYOUT.m_normalHeight);
        // if the photo is on the right edge of table
        if (i == 0 || i == 3 || i == 5)
            floatingArea.moveRight(0);
        else
            floatingArea.moveLeft(G_PHOTO_LAYOUT.m_normalWidth);

        foreach (Photo *photo, photosInRegion[i])
            photo->setFloatingArea(floatingArea);
        _dispersePhotos(photosInRegion[i], seatRegions[i], orient, align);
    }
}

void RoomScene::addPlayer(ClientPlayer *player)
{
    for (int i = 0; i < photos.length(); i++) {
        Photo *photo = photos[i];
        if (photo->getPlayer() == nullptr) {
            photo->setPlayer(player);
            name2photo[player->objectName()] = photo;

            if (!Self->hasFlag("marshalling"))
                Sanguosha->playSystemAudioEffect("add-player");

            return;
        }
    }
}

void RoomScene::removePlayer(const QString &player_name)
{
    Photo *photo = name2photo.value(player_name, nullptr);
    if (photo != nullptr) {
        photo->setPlayer(nullptr);
        name2photo.remove(player_name);
        Sanguosha->playSystemAudioEffect("remove-player");
    }
}

void RoomScene::arrangeSeats(const QList<const ClientPlayer *> &seats)
{
    // rearrange the photos
    Q_ASSERT(seats.length() == photos.length());

    // A freshly dealt table has no borrowed view to come back to.
    m_photosBeforeSpectate.clear();

    for (int i = 0; i < seats.length(); i++) {
        const Player *player = seats.at(i);
        for (int j = i; j < photos.length(); j++) {
            if (photos.at(j)->getPlayer() == player) {
                photos.swap(i, j);
                break;
            }
        }
    }
    game_started = true;
    QParallelAnimationGroup *group = new QParallelAnimationGroup(this);
    updateTable();

    group->start(QAbstractAnimation::DeleteWhenStopped);

    // set item to player mapping
    if (item2player.isEmpty()) {
        item2player.insert(dashboard, Self);
        connect(dashboard, SIGNAL(selected_changed()), this, SLOT(updateSelectedTargets()));
        foreach (Photo *photo, photos) {
            item2player.insert(photo, photo->getPlayer());
            connect(photo, SIGNAL(selected_changed()), this, SLOT(updateSelectedTargets()));
            connect(photo, SIGNAL(enable_changed()), this, SLOT(onEnabledChange()));
        }
    }

    QList<QString> names = name2photo.keys();
    foreach (const QString &who, names) {
        if (m_bubbleChatBoxs.contains(who)) {
            m_bubbleChatBoxs[who]->setArea(getBubbleChatBoxShowArea(who));
        }
    }

    bool all_robot = true;
    foreach (const ClientPlayer *p, ClientInstance->getPlayers()) {
        if (p != Self && p->getState() != "robot") {
            all_robot = false;
            break;
        }
    }
    if (all_robot)
        setChatBoxVisible(false);
}

// @todo: The following 3 functions are for drag & use feature. Currently they are very buggy and
// cause a lot of major problems. We should look into this later.
void RoomScene::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    // Any click means somebody is at the keyboard; only uninterrupted idling piles up.
    resetTimeoutStreak();
    QGraphicsScene::mousePressEvent(event);

    if (isHegemonyGameMode(ServerInfo.GameMode)) {
        bool changed = false;
        QPoint point(event->pos().x(), event->pos().y());
        foreach (Photo *photo, photos) {
            HegemonyRoleComboBox *box = photo->getHegemonyRoleComboBox();
            if (!box->boundingRect().contains(point) && box->isExpanding())
                changed = true;
        }
        HegemonyRoleComboBox *box = dashboard->getHegemonyRoleComboBox();
        if (!box->boundingRect().contains(point) && box->isExpanding())
            changed = true;
        if (changed)
            emit cancel_role_box_expanding();
    }
}

void RoomScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsScene::mouseReleaseEvent(event);
}

void RoomScene::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsScene::mouseMoveEvent(event);
}

void RoomScene::enableTargets(const Card *card)
{
    bool enabled = true;
    if (card != nullptr) {
        Client::Status status = ClientInstance->getStatus();
        if (status == Client::Playing && !card->isAvailable(Self))
            enabled = false;
        if (status == Client::Responding || status == Client::RespondingUse) {
            Card::HandlingMethod method = card->getHandlingMethod();
            if (status == Client::Responding && method == Card::MethodUse)
                method = Card::MethodResponse;
            if (Self->isCardLimited(card, method))
                enabled = false;
        }
        if (status == Client::RespondingForDiscard && Self->isCardLimited(card, Card::MethodDiscard))
            enabled = false;
    }
    if (!enabled) {
        ok_button->setEnabled(false);
        return;
    }

    selected_targets.clear();

    // unset avatar and all photo
    foreach (PlayerCardContainer *item, item2player.keys())
        item->setSelected(false);

    if (card == nullptr) {
        foreach (PlayerCardContainer *item, item2player.keys()) {
            QGraphicsItem *animationTarget = item->getMouseClickReceiver();
            animations->effectOut(animationTarget);
            item->setFlag(QGraphicsItem::ItemIsSelectable, false);
            item->setEnabled(true);
        }

        ok_button->setEnabled(false);
        return;
    }

    Client::Status status = ClientInstance->getStatus();

    if (card->targetFixed(Self)
        || ((status & Client::ClientStatusBasicMask) == Client::Responding
            && (status == Client::Responding || (card->getTypeId() != Card::TypeSkill && status != Client::RespondingUse)))
        || ClientInstance->getStatus() == Client::AskForShowOrPindian) {
        foreach (PlayerCardContainer *item, item2player.keys()) {
            QGraphicsItem *animationTarget = item->getMouseClickReceiver();
            animations->effectOut(animationTarget);
            item->setFlag(QGraphicsItem::ItemIsSelectable, false);
        }
        if (card->isKindOf("AOE") && status == Client::RespondingUse) //(card->isKindOf("SavageAssault") || card->isKindOf("ArcheryAttack"))
            ok_button->setEnabled(card->isAvailable(Self));
        else if (card->isKindOf("Peach") && status == Client::RespondingUse)
            ok_button->setEnabled(card->isAvailable(Self));
        else if (card->isKindOf("QirenCard") && status == Client::RespondingUse)
            ok_button->setEnabled(card->isAvailable(Self));
        else
            ok_button->setEnabled(true);
        return;
    }

    updateTargetsEnablity(card);

    if (selected_targets.isEmpty()) {
        if (card->isKindOf("Slash") && Self->hasFlag("slashTargetFixToOne")) {
            unselectAllTargets();
            foreach (Photo *photo, photos) {
                if ((photo->flags() & QGraphicsItem::ItemIsSelectable) != 0u)
                    if (!photo->isSelected()) {
                        photo->setSelected(true);
                        break;
                    }
            }
        } else if (Config.EnableAutoTarget) {
            if (!card->targetsFeasible(selected_targets, Self)) {
                unselectAllTargets();
                int count = 0;
                foreach (Photo *photo, photos)
                    if ((photo->flags() & QGraphicsItem::ItemIsSelectable) != 0u)
                        count++;
                if ((dashboard->flags() & QGraphicsItem::ItemIsSelectable) != 0u)
                    count++;
                if (count == 1)
                    selectNextTarget(false);
            }
        }
    }

    ok_button->setEnabled(card->targetsFeasible(selected_targets, Self));
}

void RoomScene::updateTargetsEnablity(const Card *card)
{
    QMapIterator<PlayerCardContainer *, const ClientPlayer *> itor(item2player);
    while (itor.hasNext()) {
        itor.next();

        PlayerCardContainer *item = itor.key();
        const ClientPlayer *player = itor.value();
        int maxVotes = 0;

        if (card != nullptr) {
            card->targetFilter(selected_targets, player, Self, maxVotes);
            item->setMaxVotes(maxVotes);
        }

        if (item->isSelected())
            continue;

        //=====================================
        /*bool isCollateral = false;
        if (card) {
            if (card->isKindOf("Collateral"))
                isCollateral = true;
            else if (card->isKindOf("SkillCard") && !card->isKindOf("NosGuhuoCard")) { //this is a very dirty hack!!!
                const SkillCard *qice_card = qobject_cast<const SkillCard *>(card);
                isCollateral = (qice_card->getUserString() == "collateral");
            }
        }*/
        //bool weimuFailure = isCollateral && selected_targets.length() == 1; //Collateral-Victim is weimu owner?
        //=====================================

        //bool enabled = (card == NULL) || ((weimuFailure || !Sanguosha->isProhibited(Self, player, card, selected_targets)) && maxVotes > 0);
        bool enabled = (card == nullptr) || ((Sanguosha->isProhibited(Self, player, card, selected_targets) == nullptr) && maxVotes > 0);

        QGraphicsItem *animationTarget = item->getMouseClickReceiver();
        if (enabled)
            animations->effectOut(animationTarget);
        else if ((animationTarget->graphicsEffect() == nullptr) || !animationTarget->graphicsEffect()->inherits("SentbackEffect"))
            animations->sendBack(animationTarget);

        if (card != nullptr)
            item->setFlag(QGraphicsItem::ItemIsSelectable, enabled);
    }
}

void RoomScene::updateSelectedTargets()
{
    PlayerCardContainer *item = qobject_cast<PlayerCardContainer *>(sender());
    if (item == nullptr)
        return;

    const Card *card = dashboard->getSelected();
    if (card != nullptr) {
        const ClientPlayer *player = item2player.value(item, nullptr);
        if (item->isSelected())
            selected_targets.append(player);
        else {
            selected_targets.removeAll(player);
            foreach (const Player *cp, selected_targets) {
                QList<const Player *> tempPlayers = QList<const Player *>(selected_targets);
                tempPlayers.removeAll(cp);
                if (!card->targetFilter(tempPlayers, cp, Self) || (Sanguosha->isProhibited(Self, cp, card, selected_targets) != nullptr)) {
                    selected_targets.clear();
                    unselectAllTargets();
                    return;
                }
            }
        }
        ok_button->setEnabled(card->targetsFeasible(selected_targets, Self));
    } else {
        selected_targets.clear();
    }

    updateTargetsEnablity(card);
}

void RoomScene::keyReleaseEvent(QKeyEvent *event)
{
    if (chat_edit->hasFocus())
        return;

    // Text typed into the chat box restarts the streak through textChanged instead; any key
    // that still reaches the scene means the same thing, so it restarts here too.
    resetTimeoutStreak();

    const Hotkeys::Action action = Hotkeys::actionForKey(event->key(), event->modifiers());

    // Switching the spectate target has to work while the input is locked.
    // It also has to work while dead but not watching anyone yet, so the very
    // first bracket press can enter free spectate.
    const bool canCycleSpectate = ClientInstance->isPerspectiveActive()
                                  || (Self != nullptr && !Self->isAlive() && !ClientInstance->isGameOver()
                                      && !Self->hasSkill("huanhun"));
    if (canCycleSpectate) {
        if (action == Hotkeys::SpectatePrev || action == Hotkeys::SpectateNext) {
            cycleSpectate(action == Hotkeys::SpectateNext ? 1 : -1);
            return;
        }
    }

    if (!Config.EnableHotKey)
        return;

    if (m_perspectiveInputLocked)
        return;

    const bool control_is_down = ((event->modifiers() & Qt::ControlModifier) != 0u);

    switch (action) {
    case Hotkeys::PaneOk:
        if (ok_button->isEnabled())
            doOkButton();
        break;
    case Hotkeys::PaneCancel:
        if (ClientInstance->getStatus() == Client::Playing) {
            dashboard->unselectAll();
            enableTargets(nullptr);
        } else
            dashboard->unselectAll();
        break;
    case Hotkeys::PaneDiscard:
        if (cancel_button->isEnabled())
            doCancelButton();
        else if (discard_button->isEnabled())
            doDiscardButton();
        break;
    case Hotkeys::CardPrev:
        dashboard->selectCard(".", false);
        break;
    case Hotkeys::CardNext:
        dashboard->selectCard(".", true);
        break;
    case Hotkeys::CardPrevFast:
        dashboard->selectCard(".", false, true);
        break;
    case Hotkeys::CardNextFast:
        dashboard->selectCard(".", true, true);
        break;
    case Hotkeys::ShowDistance: {
        if (Self == nullptr)
            return;
        foreach (Photo *photo, photos) {
            if ((photo->getPlayer() != nullptr) && photo->getPlayer()->isAlive())
                photo->showDistance();
        }
        break;
    }
    case Hotkeys::SelectSlash:
        dashboard->selectCard("slash");
        break;
    case Hotkeys::SelectJink:
        dashboard->selectCard("jink");
        break;
    case Hotkeys::SelectPeach:
        dashboard->selectCard("peach");
        break;
    case Hotkeys::SelectAnaleptic:
        dashboard->selectCard("analeptic");
        break;
    case Hotkeys::SelectEquip:
        dashboard->selectCard("equip");
        break;
    case Hotkeys::SelectWeapon:
        dashboard->selectCard("weapon");
        break;
    case Hotkeys::SelectArmor:
        dashboard->selectCard("armor");
        break;
    case Hotkeys::SelectHorse:
        dashboard->selectCard("defensive_horse+offensive_horse");
        break;
    case Hotkeys::SelectTrick:
        dashboard->selectCard("trick");
        break;
    case Hotkeys::SelectAoe:
        dashboard->selectCard("aoe");
        break;
    case Hotkeys::SelectNullification:
        dashboard->selectCard("nullification");
        break;
    case Hotkeys::SelectSnatch:
        dashboard->selectCard("snatch");
        break;
    case Hotkeys::SelectDismantlement:
        dashboard->selectCard("dismantlement");
        break;
    case Hotkeys::SelectDuel:
        dashboard->selectCard("duel");
        break;
    case Hotkeys::SelectLightning:
        dashboard->selectCard("lightning");
        break;
    case Hotkeys::SelectIndulgence:
        dashboard->selectCard("indulgence");
        break;
    case Hotkeys::SelectSupplyShortage:
        dashboard->selectCard("supply_shortage");
        break;
    case Hotkeys::ChooseSkill:
        chooseSkillButton();
        break;
    case Hotkeys::SortCards:
        dashboard->beginSorting();
        break;
    case Hotkeys::ReverseSelection:
        dashboard->reverseSelection();
        break;
    case Hotkeys::AdjustItems:
        adjustItems();
        break;
    case Hotkeys::PauseGame: {
        if ((Self == nullptr) || !Self->isOwner()
            || ClientInstance->getPlayers().length() < Sanguosha->getPlayerCount(ServerInfo.GameMode))
            break;
        foreach (const ClientPlayer *p, ClientInstance->getPlayers()) {
            if (p != Self && p->isAlive() && p->getState() != "robot")
                break;
        }
        bool paused = pausing_text->isVisible();
        ClientInstance->notifyServer(S_COMMAND_PAUSE, !paused);
        break;
    }
    case Hotkeys::AddRobot:
        if ((add_robot != nullptr) && add_robot->isVisible())
            ClientInstance->addRobot();
        break;
    case Hotkeys::FillRobots:
        if ((fill_robots != nullptr) && fill_robots->isVisible())
            ClientInstance->fillRobots();
        break;
    case Hotkeys::ToggleChat:
        setChatBoxVisible(!chat_box_widget->isVisible());
        break;
    case Hotkeys::Target0:
    case Hotkeys::Target1:
    case Hotkeys::Target2:
    case Hotkeys::Target3:
    case Hotkeys::Target4:
    case Hotkeys::Target5:
    case Hotkeys::Target6:
    case Hotkeys::Target7:
    case Hotkeys::Target8:
    case Hotkeys::Target9:
        selectTarget(int(action) - int(Hotkeys::Target0), control_is_down);
        break;
    case Hotkeys::Equip1:
    case Hotkeys::Equip2:
    case Hotkeys::Equip3:
    case Hotkeys::Equip4:
        dashboard->selectEquip(int(action) - int(Hotkeys::Equip1) + 1);
        break;
    default:
        break;
    }
}


void RoomScene::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    QGraphicsScene::contextMenuEvent(event);
    QTransform transform;
    QGraphicsItem *item = itemAt(event->scenePos(), transform);

    // Right-clicking a teammate's portrait opens his hand directly: with a shared hand
    // there is exactly one useful thing to show there, and a one-item menu is just noise.
    if (ServerInfo.TeamHandShare && item != nullptr) {
        const ClientPlayer *clicked = nullptr;
        for (QGraphicsItem *node = item; node != nullptr; node = node->parentItem()) {
            QGraphicsObject *obj = node->toGraphicsObject();
            if (obj == nullptr)
                continue;
            PlayerCardContainer *container = qobject_cast<PlayerCardContainer *>(obj);
            if (container != nullptr && item2player.contains(container)) {
                clicked = item2player.value(container);
                break;
            }
        }

        if (clicked != nullptr && clicked != Self && ClientInstance->isTeamTarget(clicked->objectName())
            && !clicked->getHandcards().isEmpty()) {
            event->accept();
            showTeamHandPile(clicked->objectName());
            return;
        }
    }

    if (item->zValue() < -99999) { // @todo_P: tableBg?
        QMenu *menu = miscellaneous_menu;
        menu->clear();
        menu->setTitle(tr("Miscellaneous"));

        QMenu *private_pile = menu->addMenu(tr("Private Piles"));

        bool enabled = false;
        foreach (PlayerCardContainer *container, item2player.keys()) {
            const ClientPlayer *player = item2player.value(container, nullptr);
            if (player == nullptr)
                continue;
            QStringList piles = player->getPileNames();
            if (!piles.isEmpty()) {
                foreach (QString pile_name, piles) {
                    bool add = false;
                    foreach (int id, player->getPile(pile_name)) {
                        if (id != Card::S_UNKNOWN_CARD_ID) {
                            add = true;
                            break;
                        }
                    }
                    if (add) {
                        enabled = true;
                        QAction *action = private_pile->addAction(QString("%1 %2").arg(ClientInstance->getPlayerName(player->objectName())).arg(Sanguosha->translate(pile_name)));
                        action->setData(QString("%1.%2").arg(player->objectName()).arg(pile_name));
                        connect(action, SIGNAL(triggered()), this, SLOT(showPlayerCards()));
                    }
                }
            }
        }
        private_pile->setEnabled(enabled);
        menu->addSeparator();

        // Teammate hand sharing (03_1v2 / 04_2v2): his cards arrive as known cards, so
        // the ordinary "view hand cards" dialog is all the UI this needs. The entry only
        // exists while the room actually forwards his hand.
        if (ServerInfo.TeamHandShare) {
            bool added = false;
            foreach (const QString &mate_name, ClientInstance->teamTargets()) {
                ClientPlayer *mate = ClientInstance->getPlayer(mate_name);
                if (mate == nullptr || mate->getHandcards().isEmpty())
                    continue;

                QAction *action = menu->addAction(
                    QString("%1 %2").arg(ClientInstance->getPlayerName(mate_name)).arg(tr("Hand cards")));
                action->setData(mate_name);
                connect(action, SIGNAL(triggered()), this, SLOT(showTeamHandCards()));
                added = true;
            }
            if (added)
                menu->addSeparator();
        }

        if (ServerInfo.EnableCheat) {
            QMenu *known_cards = menu->addMenu(tr("Known cards"));

            foreach (PlayerCardContainer *container, item2player.keys()) {
                const ClientPlayer *player = item2player.value(container, nullptr);
                if (player == nullptr || player == Self)
                    continue;
                QList<const Card *> known = player->getHandcards();
                if (known.isEmpty()) {
                    known_cards->addAction(ClientInstance->getPlayerName(player->objectName()))->setEnabled(false);
                } else {
                    QMenu *submenu = known_cards->addMenu(ClientInstance->getPlayerName(player->objectName()));
                    QAction *action = submenu->addAction(tr("View in new dialog"));
                    action->setData(player->objectName());
                    connect(action, SIGNAL(triggered()), this, SLOT(showPlayerCards()));

                    submenu->addSeparator();
                    foreach (const Card *card, known) {
                        const Card *engine_card = Sanguosha->getEngineCard(card->getId());
                        submenu->addAction(G_ROOM_SKIN.getCardSuitPixmap(engine_card->getSuit()), engine_card->getFullName());
                    }
                }
            }
            menu->addSeparator();
        }

        QAction *distance = menu->addAction(tr("View distance"));
        connect(distance, SIGNAL(triggered()), this, SLOT(viewDistance()));
        QAction *discard = menu->addAction(tr("View Discard pile"));
        connect(discard, SIGNAL(triggered()), this, SLOT(toggleDiscards()));

        menu->popup(event->screenPos());
    } else if (ServerInfo.FreeChoose && (arrange_button != nullptr)) {
        QGraphicsObject *obj = item->toGraphicsObject();
        if ((obj != nullptr) && (Sanguosha->getGeneral(obj->objectName()) != nullptr)) {
            to_change = qobject_cast<CardItem *>(obj);
            change_general_menu->popup(event->screenPos());
        }
    }
}

void RoomScene::chooseGeneral(const QStringList &generals, const bool single_result, const bool can_convert, const bool pair,
                              const QStringList &preselected)
{
    //Audio::stopBGM();
    QApplication::alert(main_window);
    if (!main_window->isActiveWindow())
        Sanguosha->playSystemAudioEffect("prelude");

    if (pair && !generals.isEmpty()) {
        // Outside hegemony the pair is not bound by kingdoms, so the box must not freeze foreign ones
        m_chooseGeneralBox->chooseGeneral(generals, false, single_result, QString(), nullptr, can_convert,
                                          !isHegemonyGameMode(ServerInfo.GameMode), preselected);
    } else {
        QDialog *dialog = nullptr;
        if (generals.isEmpty())
            dialog = new FreeChooseDialog(main_window);
        else {
            dialog = new ChooseGeneralDialog(generals, main_window);
        }

        delete m_choiceDialog;
        m_choiceDialog = dialog;
    }
}

void RoomScene::chooseSuit(const QStringList &suits)
{
    QDialog *dialog = new QDialog;
    QVBoxLayout *layout = new QVBoxLayout;

    foreach (QString suit, suits) {
        CommandLinkDoubleClickButton *button = new CommandLinkDoubleClickButton;
        button->setIcon(QIcon(QString("image/system/suit/%1.png").arg(suit)));
        button->setText(Sanguosha->translate(suit));
        button->setObjectName(suit);

        layout->addWidget(button);

        connect(button, SIGNAL(double_clicked()), ClientInstance, SLOT(onPlayerChooseSuit()));
        connect(button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
    }

    connect(dialog, SIGNAL(rejected()), ClientInstance, SLOT(onPlayerChooseSuit()));

    dialog->setObjectName(".");
    dialog->setWindowTitle(tr("Please choose a suit"));
    dialog->setLayout(layout);
    delete m_choiceDialog;
    m_choiceDialog = dialog;
}

namespace {
int preferredColumnCount(int x)
{
    int x2 = sqrt(x);
    return sqrt(x + x2);
}
} // namespace

void RoomScene::chooseKingdom(const QStringList &kingdoms)
{
    QDialog *dialog = new QDialog;
    // QVBoxLayout *layout = new QVBoxLayout;
    QGridLayout *layout = new QGridLayout;
    int columnCount = preferredColumnCount(kingdoms.length());
    int currentColumn = 0;
    int currentRow = 0;

    foreach (QString kingdom, kingdoms) {
        CommandLinkDoubleClickButton *button = new CommandLinkDoubleClickButton;
        QPixmap kingdom_pixmap(QString("image/kingdom/icon/%1.png").arg(kingdom));
        QIcon kingdom_icon(kingdom_pixmap);

        button->setIcon(kingdom_icon);
        button->setIconSize(kingdom_pixmap.size());
        button->setText(Sanguosha->translate(kingdom));
        button->setObjectName(kingdom);

        layout->addWidget(button, currentRow, currentColumn++);
        if (currentColumn >= columnCount) {
            currentColumn = 0;
            currentRow += 1;
        }

        connect(button, SIGNAL(double_clicked()), ClientInstance, SLOT(onPlayerChooseKingdom()));
        connect(button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
    }

    connect(dialog, SIGNAL(rejected()), ClientInstance, SLOT(onPlayerChooseKingdom()));

    dialog->setObjectName(".");
    dialog->setWindowTitle(tr("Please choose a kingdom"));
    dialog->setLayout(layout);
    delete m_choiceDialog;
    m_choiceDialog = dialog;
}

void RoomScene::chooseOption(const QString &skillName, const QStringList &options)
{
    QApplication::alert(main_window);
    if (!main_window->isActiveWindow())
        Sanguosha->playSystemAudioEffect("pop-up");

    m_chooseOptionsBox->setSkillName(skillName);
    m_chooseOptionsBox->chooseOption(options);
}

void RoomScene::chooseCard(const ClientPlayer *player, const QString &flags, const QString &reason, bool handcard_visible, Card::HandlingMethod method,
                           const QList<int> &disabled_ids, bool enableEmptyCard)
{
    QApplication::alert(main_window);
    if (!main_window->isActiveWindow())
        Sanguosha->playSystemAudioEffect("pop-up");

    m_playerCardBox->chooseCard(Sanguosha->translate(reason), player, flags, handcard_visible, method, disabled_ids, enableEmptyCard);
}

void RoomScene::chooseOrder(QSanProtocol::Game3v3ChooseOrderCommand reason)
{
    QDialog *dialog = new QDialog;
    if (reason == S_REASON_CHOOSE_ORDER_SELECT)
        dialog->setWindowTitle(tr("The order who first choose general"));
    else if (reason == S_REASON_CHOOSE_ORDER_TURN)
        dialog->setWindowTitle(tr("The order who first in turn"));

    QLabel *prompt = new QLabel(tr("Please select the order"));
    OptionButton *warm_button = new OptionButton("image/system/3v3/warm.png", tr("Warm"));
    warm_button->setObjectName("warm");
    OptionButton *cool_button = new OptionButton("image/system/3v3/cool.png", tr("Cool"));
    cool_button->setObjectName("cool");

    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addWidget(warm_button);
    hlayout->addWidget(cool_button);

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(prompt);
    layout->addLayout(hlayout);
    dialog->setLayout(layout);

    connect(warm_button, SIGNAL(double_clicked()), ClientInstance, SLOT(onPlayerChooseOrder()));
    connect(cool_button, SIGNAL(double_clicked()), ClientInstance, SLOT(onPlayerChooseOrder()));
    connect(warm_button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
    connect(cool_button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
    connect(dialog, SIGNAL(rejected()), ClientInstance, SLOT(onPlayerChooseOrder()));
    delete m_choiceDialog;
    m_choiceDialog = dialog;
}

void RoomScene::chooseRole(const QString &scheme, const QStringList &roles)
{
    QDialog *dialog = new QDialog;
    dialog->setWindowTitle(tr("Select role in 3v3 mode"));

    QLabel *prompt = new QLabel(tr("Please select a role"));
    QVBoxLayout *layout = new QVBoxLayout;

    layout->addWidget(prompt);

    static QMap<QString, QString> jargon;
    if (jargon.isEmpty()) {
        jargon["lord"] = tr("Warm leader");
        jargon["loyalist"] = tr("Warm guard");
        jargon["renegade"] = tr("Cool leader");
        jargon["rebel"] = tr("Cool guard");

        jargon["leader1"] = tr("Leader of Team 1");
        jargon["guard1"] = tr("Guard of Team 1");
        jargon["leader2"] = tr("Leader of Team 2");
        jargon["guard2"] = tr("Guard of Team 2");
    }

    foreach (QString role, roles) {
        CommandLinkDoubleClickButton *button = new CommandLinkDoubleClickButton(jargon[role]);
        if (scheme == "AllRoles")
            button->setIcon(QIcon(QString("image/system/roles/%1.png").arg(role)));
        layout->addWidget(button);
        button->setObjectName(role);
        connect(button, SIGNAL(double_clicked()), ClientInstance, SLOT(onPlayerChooseRole3v3()));
        connect(button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
    }

    CommandLinkDoubleClickButton *abstain_button = new CommandLinkDoubleClickButton(tr("Abstain"));
    connect(abstain_button, SIGNAL(double_clicked()), dialog, SLOT(reject()));
    layout->addWidget(abstain_button);

    dialog->setObjectName("abstain");
    connect(dialog, SIGNAL(rejected()), ClientInstance, SLOT(onPlayerChooseRole3v3()));

    dialog->setLayout(layout);
    delete m_choiceDialog;
    m_choiceDialog = dialog;
}

void RoomScene::chooseDirection()
{
    QDialog *dialog = new QDialog;
    dialog->setWindowTitle(tr("Please select the direction"));

    QLabel *prompt = new QLabel(dialog->windowTitle());

    OptionButton *cw_button = new OptionButton("image/system/3v3/cw.png", tr("CW"));
    cw_button->setObjectName("cw");

    OptionButton *ccw_button = new OptionButton("image/system/3v3/ccw.png", tr("CCW"));
    ccw_button->setObjectName("ccw");

    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addWidget(cw_button);
    hlayout->addWidget(ccw_button);

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(prompt);
    layout->addLayout(hlayout);
    dialog->setLayout(layout);

    dialog->setObjectName("ccw");
    connect(ccw_button, SIGNAL(double_clicked()), ClientInstance, SLOT(onPlayerMakeChoice()));
    connect(ccw_button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
    connect(cw_button, SIGNAL(double_clicked()), ClientInstance, SLOT(onPlayerMakeChoice()));
    connect(cw_button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
    connect(dialog, SIGNAL(rejected()), ClientInstance, SLOT(onPlayerMakeChoice()));
    delete m_choiceDialog;
    m_choiceDialog = dialog;
}

void RoomScene::chooseTriggerOrder(const QVariantList &options, bool optional)
{
    QApplication::alert(main_window);
    if (!main_window->isActiveWindow())
        Sanguosha->playSystemAudioEffect("pop-up");

    m_chooseTriggerOrderBox->chooseOption(options, optional);
}

void RoomScene::toggleDiscards()
{
    CardOverview *overview = new CardOverview;
    overview->setWindowTitle(tr("Discarded pile"));
    QList<const Card *> cards;
    foreach (const Card *card, ClientInstance->discarded_list)
        cards << Sanguosha->getEngineCard(card->getId());
    overview->loadFromList(cards);
    overview->show();
}

GenericCardContainer *RoomScene::_getGenericCardContainer(Player::Place place, Player *player)
{
    if (place == Player::DiscardPile || place == Player::PlaceJudge || place == Player::DrawPile || place == Player::PlaceTable)
        return m_tablePile;
    // @todo: AG must be a pile with name rather than simply using the name special...
    else if (player == nullptr && place == Player::PlaceSpecial)
        return pileContainer;
    //return card_container;
    else if (player == dashboardPlayer())
        return dashboard;
    else if (player != nullptr)
        return name2photo.value(player->objectName(), nullptr);
    else
        Q_ASSERT(false);
    return nullptr;
}

bool RoomScene::_shouldIgnoreDisplayMove(CardsMoveStruct &movement)
{
    Player::Place from = movement.from_place;
    Player::Place to = movement.to_place;
    QString from_pile = movement.from_pile_name;
    QString to_pile = movement.to_pile_name;
    if ((from == Player::PlaceSpecial && !from_pile.isEmpty() && from_pile.startsWith('#')) || (to == Player::PlaceSpecial && !to_pile.isEmpty() && to_pile.startsWith('#')))
        return true;
    else {
        static QList<Player::Place> ignore_place;
        if (ignore_place.isEmpty())
            ignore_place << Player::DiscardPile << Player::PlaceTable << Player::PlaceJudge;
        return movement.reason.m_skillName != "manjuan" && ignore_place.contains(from) && ignore_place.contains(to);
    }
}

bool RoomScene::_processCardsMove(CardsMoveStruct &move, bool isLost)
{
    _MoveCardsClassifier cls(move);
    // delayed trick processed;
    if (move.from_place == Player::PlaceDelayedTrick && move.to_place == Player::PlaceTable) {
        if (isLost)
            m_move_cache[cls] = move;
        return true;
    }
    CardsMoveStruct tmpMove = m_move_cache.value(cls, CardsMoveStruct());
    if (tmpMove.from_place != Player::PlaceUnknown) {
        move.from = tmpMove.from;
        move.from_place = tmpMove.from_place;
        move.from_pile_name = tmpMove.from_pile_name;
    }
    if (!isLost)
        m_move_cache.remove(cls);
    return false;
}

void RoomScene::getCards(int moveId, QList<CardsMoveStruct> card_moves)
{
    int count = 0;
    QList<QList<CardItem *> > &stash = _m_cardsMoveStash[moveId];
    for (int i = 0; i < card_moves.size(); i++) {
        CardsMoveStruct &movement = card_moves[i];
        bool skipMove = _processCardsMove(movement, false);
        if (skipMove)
            continue;
        if (_shouldIgnoreDisplayMove(movement))
            continue;
        card_container->m_currentPlayer = (ClientPlayer *)movement.to;
        GenericCardContainer *to_container = _getGenericCardContainer(movement.to_place, movement.to);
        if (count >= stash.size()) {
            qWarning("RoomScene::getCards: stash underflow (moveId=%d, count=%d, stash=%d)", moveId, count, stash.size());
            continue;
        }
        QList<CardItem *> cards = stash[count];
        count++;
        if (to_container == nullptr) {
            foreach (CardItem *card, cards)
                card->deleteLater();
            continue;
        }
        for (int j = 0; j < cards.size(); j++) {
            CardItem *card = cards[j];
            card->setFlag(QGraphicsItem::ItemIsMovable, false);
            CardMoveReason reason = movement.reason;
            if (!reason.m_skillName.isEmpty() && (movement.from != nullptr) && movement.to_place != Player::PlaceHand && movement.to_place != Player::PlaceSpecial
                && movement.to_place != Player::PlaceEquip && movement.to_place != Player::PlaceDelayedTrick) {
                ClientPlayer *target = ClientInstance->getPlayer(movement.from->objectName());
                if (!reason.m_playerId.isEmpty() && reason.m_playerId != movement.from->objectName())
                    target = ClientInstance->getPlayer(reason.m_playerId);

                if ((target != nullptr) && target->hasShownSkill(reason.m_skillName))
                    card->showAvatar(target->getGeneral()); //, reason.m_skillName
            }

            int card_id = card->getId();
            if (!card_moves[i].card_ids.contains(card_id)) {
                card->setVisible(false);
                card->deleteLater();
                cards.removeAt(j);
                j--;
            } else
                card->setEnabled(true);
            card->setFootnote(_translateMovement(movement));
            card->hideFootnote();
        }
        bringToFront(to_container);
        to_container->addCardItems(cards, movement);
        keepGetCardLog(movement);
    }
    for (int i = count; i < stash.size(); i++) {
        foreach (CardItem *card, stash[i])
            card->deleteLater();
    }
    _m_cardsMoveStash.remove(moveId);
}

void RoomScene::loseCards(int moveId, QList<CardsMoveStruct> card_moves)
{
    for (int i = 0; i < card_moves.size(); i++) {
        CardsMoveStruct &movement = card_moves[i];
        bool skipMove = _processCardsMove(movement, true);
        if (skipMove)
            continue;
        if (_shouldIgnoreDisplayMove(movement))
            continue;
        card_container->m_currentPlayer = (ClientPlayer *)movement.to;
        GenericCardContainer *from_container = _getGenericCardContainer(movement.from_place, movement.from);
        if (from_container == nullptr) {
            _m_cardsMoveStash[moveId].append(QList<CardItem *>());
            continue;
        }
        QList<CardItem *> cards = from_container->removeCardItems(movement.card_ids, movement.from_place);
        foreach (CardItem *card, cards)
            card->setEnabled(false);

        _m_cardsMoveStash[moveId].append(cards);
        keepLoseCardLog(movement);
    }
}

QString RoomScene::_translateMovement(const CardsMoveStruct &move)
{
    CardMoveReason reason = move.reason;
    if (reason.m_reason == CardMoveReason::S_REASON_UNKNOWN)
        return QString();

    Photo *srcPhoto = name2photo.value(reason.m_playerId, nullptr);
    Photo *dstPhoto = name2photo.value(reason.m_targetId, nullptr);
    QString playerName;
    QString targetName;
    const ClientPlayer *dp = dashboardPlayer();

    if (srcPhoto != nullptr)
        playerName = Sanguosha->translate(srcPhoto->getPlayer()->getFootnoteName());
    else if (reason.m_playerId == dp->objectName())
        playerName = QString("%1(%2)").arg(Sanguosha->translate(dp->getFootnoteName())).arg(Sanguosha->translate("yourself"));

    if (dstPhoto != nullptr)
        targetName = Sanguosha->translate("use upon").append(Sanguosha->translate(dstPhoto->getPlayer()->getFootnoteName()));
    else if (reason.m_targetId == dp->objectName())
        targetName = QString("%1%2(%3)").arg(Sanguosha->translate("use upon")).arg(Sanguosha->translate(dp->getFootnoteName())).arg(Sanguosha->translate("yourself"));

    QString result(playerName + targetName);
    result.append(Sanguosha->translate(reason.m_eventName));
    result.append(Sanguosha->translate(reason.m_skillName));
    if ((reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_USE && reason.m_skillName.isEmpty()) {
        result.append(Sanguosha->translate("use"));
    } else if ((reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_RESPONSE) {
        if (reason.m_reason == CardMoveReason::S_REASON_RETRIAL)
            result.append(Sanguosha->translate("retrial"));
        else if (reason.m_skillName.isEmpty())
            result.append(Sanguosha->translate("response"));
    } else if ((reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_DISCARD) {
        if (reason.m_reason == CardMoveReason::S_REASON_RULEDISCARD)
            result.append(Sanguosha->translate("discard"));
        else if (reason.m_reason == CardMoveReason::S_REASON_THROW)
            result.append(Sanguosha->translate("throw"));
        else if (reason.m_reason == CardMoveReason::S_REASON_CHANGE_EQUIP)
            result.append(Sanguosha->translate("change equip"));
        else if (reason.m_reason == CardMoveReason::S_REASON_DISMANTLE)
            result.append(Sanguosha->translate("throw"));
    } else if (reason.m_reason == CardMoveReason::S_REASON_RECAST) {
        result.append(Sanguosha->translate("recast"));
    } else if (reason.m_reason == CardMoveReason::S_REASON_PINDIAN) {
        result.append(Sanguosha->translate("pindian"));
    } else if ((reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_SHOW) {
        if (reason.m_reason == CardMoveReason::S_REASON_JUDGE)
            result.append(Sanguosha->translate("judge"));
        else if (reason.m_reason == CardMoveReason::S_REASON_TURNOVER) //ignore turnover from bottom...
            result.append(Sanguosha->translate("turnover"));
        else if (reason.m_reason == CardMoveReason::S_REASON_DEMONSTRATE)
            result.append(Sanguosha->translate("show"));
        else if (reason.m_reason == CardMoveReason::S_REASON_PREVIEW)
            result.append(Sanguosha->translate("preview"));
    } else if ((reason.m_reason & CardMoveReason::S_MASK_BASIC_REASON) == CardMoveReason::S_REASON_PUT) {
        if (reason.m_reason == CardMoveReason::S_REASON_PUT) {
            result.append(Sanguosha->translate("put"));
            if (move.to_place == Player::DiscardPile)
                result.append(Sanguosha->translate("discardPile"));
            else if (move.to_place == Player::DrawPile)
                result.append(Sanguosha->translate("drawPileTop"));
        } else if (reason.m_reason == CardMoveReason::S_REASON_NATURAL_ENTER) {
            result.append(Sanguosha->translate("enter"));
            if (move.to_place == Player::DiscardPile)
                result.append(Sanguosha->translate("discardPile"));
            else if (move.to_place == Player::DrawPile)
                result.append(Sanguosha->translate("drawPileTop"));
        } else if (reason.m_reason == CardMoveReason::S_REASON_JUDGEDONE) {
            result.append(Sanguosha->translate("judgedone"));
        } else if (reason.m_reason == CardMoveReason::S_REASON_REMOVE_FROM_PILE) {
            result.append(Sanguosha->translate("backinto"));
        }
    }
    return result;
}

void RoomScene::keepLoseCardLog(const CardsMoveStruct &move)
{
    if ((move.from != nullptr) && move.to_place == Player::DrawPile) {
        if (move.reason.m_reason == CardMoveReason::S_REASON_PUT && move.reason.m_skillName == "luck_card")
            return;
        QString from_general = move.from->objectName();
        QList<int> open_ids = move.card_ids;
        open_ids.removeAll(Card::S_UNKNOWN_CARD_ID);
        int hidden_num = move.card_ids.length() - open_ids.length();
        if (hidden_num == move.card_ids.length())
            log_box->appendLog("#PutCard", from_general, QStringList(), QString(), QString::number(hidden_num));
        else if (hidden_num == 0)
            log_box->appendLog("$PutCard", from_general, QStringList(), IntList2StringList(open_ids).join("+"));
        else
            log_box->appendLog("$PutNCards", from_general, QStringList(), IntList2StringList(open_ids).join("+"), QString::number(hidden_num));

        //old version
        /*bool hidden = false;
        foreach (int id, move.card_ids) {
            if (id == Card::S_UNKNOWN_CARD_ID) {
                hidden = true;
                break;
            }
        }

        QString type = hidden ? "#PutCard" : "$PutCard";
        QString from_general = move.from->objectName();
        if (hidden)
            log_box->appendLog(type, from_general, QStringList(), QString(), QString::number(move.card_ids.length()));
        else
            log_box->appendLog(type, from_general, QStringList(), IntList2StringList(move.card_ids).join("+"));*/
    }
}

void RoomScene::keepGetCardLog(const CardsMoveStruct &move)
{
    if (move.card_ids.isEmpty())
        return;

    // private pile
    if (move.to_place == Player::PlaceSpecial && !move.to_pile_name.isNull() && !move.to_pile_name.startsWith('#')) {
        QList<int> open_ids = move.card_ids;
        open_ids.removeAll(Card::S_UNKNOWN_CARD_ID);
        int hidden_num = move.card_ids.length() - open_ids.length();
        // A record made by a spectator keeps the ids of the hand it was watching.
        // Without the omniscient switch the pile stays anonymous, like the hand.
        bool replay_hides = ClientInstance->getReplayer() != nullptr && !ClientInstance->omniscientView()
            && move.to != Self;
        if (replay_hides)
            hidden_num = move.card_ids.length();
        if (hidden_num == move.card_ids.length())
            log_box->appendLog("#RemoveFromGame", QString(), QStringList(), QString(), move.to_pile_name, QString::number(hidden_num));
        else if (hidden_num == 0)
            log_box->appendLog("$AddToPile", QString(), QStringList(), IntList2StringList(open_ids).join("+"), move.to_pile_name);
        else
            log_box->appendLog("$RemoveNCardsFromGame", QString(), QStringList(), IntList2StringList(open_ids).join("+"), move.to_pile_name, QString::number(hidden_num));

        //old version
        /*bool hidden = (move.card_ids.contains(Card::S_UNKNOWN_CARD_ID));
        if (hidden)
            log_box->appendLog("#RemoveFromGame", QString(), QStringList(), QString(), move.to_pile_name, QString::number(move.card_ids.length()));
        else
            log_box->appendLog("$AddToPile", QString(), QStringList(), IntList2StringList(move.card_ids).join("+"), move.to_pile_name);*/
    }
    if (move.from_place == Player::PlaceSpecial && (move.to != nullptr) && move.reason.m_reason == CardMoveReason::S_REASON_EXCHANGE_FROM_PILE) {
        bool hidden = (move.card_ids.contains(Card::S_UNKNOWN_CARD_ID));
        if (!hidden)
            log_box->appendLog("$GotCardFromPile", move.to->objectName(), QStringList(), IntList2StringList(move.card_ids).join("+"), move.from_pile_name);
        else
            log_box->appendLog("#GotNCardFromPile", move.to->objectName(), QStringList(), QString(), move.from_pile_name, QString::number(move.card_ids.length()));
    }
    //DrawNCards
    if (move.from_place == Player::DrawPile && move.to_place == Player::PlaceHand) {
        QString to_general = move.to->objectName();
        bool hidden = (move.card_ids.contains(Card::S_UNKNOWN_CARD_ID));
        // Same reasoning as above: the recorder may have been allowed to watch this
        // hand, so the draw is logged by its number of cards unless the omniscient
        // switch is on.
        if (ClientInstance->getReplayer() != nullptr && !ClientInstance->omniscientView() && move.to != Self)
            hidden = true;
        if (!hidden)
            log_box->appendLog("$DrawCards", to_general, QStringList(), IntList2StringList(move.card_ids).join("+"), QString::number(move.card_ids.length()));
        else
            log_box->appendLog("#DrawNCards", to_general, QStringList(), QString(), QString::number(move.card_ids.length()));
    }
    if ((move.from_place == Player::PlaceTable || move.from_place == Player::PlaceJudge) && move.to_place == Player::PlaceHand
        && move.reason.m_reason != CardMoveReason::S_REASON_PREVIEW) {
        QString to_general = move.to->objectName();
        QList<int> ids = move.card_ids;
        ids.removeAll(Card::S_UNKNOWN_CARD_ID);
        if (!ids.isEmpty()) {
            QString card_str = IntList2StringList(ids).join("+");
            log_box->appendLog("$GotCardBack", to_general, QStringList(), card_str);
        }
    }
    if (move.from_place == Player::DiscardPile && move.to_place == Player::PlaceHand) {
        QString to_general = move.to->objectName();
        QString card_str = IntList2StringList(move.card_ids).join("+");
        log_box->appendLog("$RecycleCard", to_general, QStringList(), card_str);
    }
    if ((move.from != nullptr) && move.from_place != Player::PlaceHand && move.from_place != Player::PlaceJudge && move.to_place != Player::PlaceDelayedTrick
        && move.to_place != Player::PlaceJudge && (move.to != nullptr) && move.from != move.to) {
        QString from_general = move.from->objectName();
        QStringList tos;
        tos << move.to->objectName();
        QList<int> open_ids = move.card_ids;
        open_ids.removeAll(Card::S_UNKNOWN_CARD_ID);
        int hidden_num = move.card_ids.length() - open_ids.length();
        if (hidden_num == move.card_ids.length())
            log_box->appendLog("#MoveNCards", from_general, tos, QString(), QString::number(hidden_num));
        else if (hidden_num == 0)
            log_box->appendLog("$MoveCard", from_general, tos, IntList2StringList(open_ids).join("+"));
        else
            log_box->appendLog("$MoveNCards", from_general, tos, IntList2StringList(open_ids).join("+"), QString::number(hidden_num));
        //old version
        /*if (!ids.isEmpty()) {
            QString card_str = IntList2StringList(ids).join("+");
            log_box->appendLog("$MoveCard", from_general, tos, card_str);
        }
        if (hide > 0)
            log_box->appendLog("#MoveNCards", from_general, tos, QString(), QString::number(hide));*/
    }
    if (move.from_place == Player::PlaceHand && move.to_place == Player::PlaceHand) {
        QString from_general = move.from->objectName();
        QStringList tos;
        tos << move.to->objectName();
        QList<int> open_ids = move.card_ids;
        open_ids.removeAll(Card::S_UNKNOWN_CARD_ID);
        int hidden_num = move.card_ids.length() - open_ids.length();

        if (hidden_num == move.card_ids.length())
            log_box->appendLog("#MoveNCards", from_general, tos, QString(), QString::number(hidden_num));
        else if (hidden_num == 0)
            log_box->appendLog("$MoveCard", from_general, tos, IntList2StringList(open_ids).join("+"));
        else
            log_box->appendLog("$MoveNCards", from_general, tos, IntList2StringList(open_ids).join("+"), QString::number(hidden_num));
        //old version
        /*bool hidden = (move.card_ids.contains(Card::S_UNKNOWN_CARD_ID));
        if (hidden)
            log_box->appendLog("#MoveNCards", from_general, tos, QString(), QString::number(move.card_ids.length()));
        else
            log_box->appendLog("$MoveCard", from_general, tos, IntList2StringList(move.card_ids).join("+"));*/
    }
    if ((move.from != nullptr) && (move.to != nullptr)) {
        // both src and dest are player
        QString type;
        if (move.to_place == Player::PlaceDelayedTrick) {
            if (move.from_place == Player::PlaceDelayedTrick && move.from != move.to)
                type = "$LightningMove";
            else
                type = "$PasteCard";
        }
        if (!type.isNull() && !move.card_ids.isEmpty()) {
            QString from_general = move.from->objectName();
            QStringList tos;
            tos << move.to->objectName();
            log_box->appendLog(type, from_general, tos, QString::number(move.card_ids.first()));
        }
    }
    if ((move.from != nullptr) && (move.to != nullptr) && move.from_place == Player::PlaceEquip && move.to_place == Player::PlaceEquip) {
        QString type = "$Install";
        QString to_general = move.to->objectName();
        foreach (int card_id, move.card_ids)
            log_box->appendLog(type, to_general, QStringList(), QString::number(card_id));
    }
    if (move.reason.m_reason == CardMoveReason::S_REASON_TURNOVER) {
        QString type = (move.reason.m_skillName == "xunbao") ? "$TurnOverBottom" : "$TurnOver";
        log_box->appendLog(type, move.reason.m_playerId, QStringList(), IntList2StringList(move.card_ids).join("+"));
    }
}

void RoomScene::addSkillButton(const Skill *skill, bool head)
{
    // check duplication
    QSanSkillButton *btn = dashboard->addSkillButton(skill->objectName(), head);

    if (btn == nullptr)
        return;

    if (btn->getViewAsSkill() != nullptr && (m_replayControl == nullptr)) {
        connect(btn, SIGNAL(skill_activated()), dashboard, SLOT(skillButtonActivated()));
        connect(btn, SIGNAL(skill_activated()), this, SLOT(onSkillActivated()));
        connect(btn, SIGNAL(skill_deactivated()), dashboard, SLOT(skillButtonDeactivated()));
        connect(btn, SIGNAL(skill_deactivated()), this, SLOT(onSkillDeactivated()));
        if (btn->getViewAsSkill()->objectName() == "fsu0413fei2zhai" || btn->getViewAsSkill()->objectName() == "danran")
            connect(btn, SIGNAL(skill_activated()), dashboard, SLOT(selectAll()));
    }

    QDialog *dialog = skill->getDialog();
    if ((dialog != nullptr) && (m_replayControl == nullptr)) {
        dialog->setParent(main_window, Qt::Dialog);
        connect(btn, SIGNAL(skill_activated()), dialog, SLOT(popup()));
        connect(btn, SIGNAL(skill_deactivated()), dialog, SLOT(reject()));
        disconnect(btn, SIGNAL(skill_activated()), this, SLOT(onSkillActivated()));
        // The dialog outlives the buttons: a dock rebuild (skill gain/loss, perspective change)
        // adds a new button and would connect the same signal again, so a single click
        // would run onSkillActivated twice and the second run would hit useSelectedCard()
        // after the first one already switched the client to NotActive.
        connect(dialog, SIGNAL(onButtonClick()), this, SLOT(onSkillActivated()), Qt::UniqueConnection);
        if (dialog->objectName() == "qiji")
            connect(dialog, SIGNAL(onButtonClick()), dashboard, SLOT(selectAll()), Qt::UniqueConnection);
        else if (dialog->objectName() == "anyun")
            connect(dialog, SIGNAL(onButtonClick()), this, SLOT(anyunSelectSkill()), Qt::UniqueConnection);
    }

    m_skillButtons.append(btn);
}

void RoomScene::acquireSkill(const ClientPlayer *player, const QString &skill_name, const bool &head)
{
    QString type = "#AcquireSkill";
    QString from_general = player->objectName();
    const QString &arg = skill_name;
    log_box->appendLog(type, from_general, QStringList(), QString(), arg);

    if (player == Self)
        addSkillButton(Sanguosha->getSkill(skill_name), head);
}

ClientPlayer *RoomScene::skillOwner()
{
    if (m_perspectiveSource == PerspectiveSourceSpectate && !m_perspectiveTargetName.isEmpty()) {
        ClientPlayer *target = ClientInstance->getPlayer(m_perspectiveTargetName);
        if (target != nullptr)
            return target;
    }

    return Self;
}

// Whether a view-as skill can be used for the request the room is currently asking.
// Shared by updateStatus() and by the dock rebuild, which used to leave freshly created
// buttons disabled until the next status change.
bool RoomScene::viewAsSkillAvailable(const ViewAsSkill *skill, Client::Status status) const
{
    if (skill == nullptr)
        return false;

    const QString pattern = Sanguosha->currentRoomState()->getCurrentCardUsePattern();
    static const QRegExp rx("@@?([_A-Za-z]+)(\\d+)?!?");
    CardUseStruct::CardUseReason reason = CardUseStruct::CARD_USE_REASON_UNKNOWN;
    if ((status & Client::ClientStatusBasicMask) == Client::Responding) {
        if (status == Client::RespondingUse)
            reason = CardUseStruct::CARD_USE_REASON_RESPONSE_USE;
        else if (status == Client::Responding || rx.exactMatch(pattern))
            reason = CardUseStruct::CARD_USE_REASON_RESPONSE;
    } else if (status == Client::Playing)
        reason = CardUseStruct::CARD_USE_REASON_PLAY;

    return skill->isAvailable(Self, reason, pattern) && !pattern.endsWith("!");
}

void RoomScene::refreshPerspectiveSkills()
{
    // The disclosure changed under our feet (the watched seat let us see its hidden
    // generals, or took that back). Rebuild the dock so the buttons match the cards.
    // Our own seat changes the same way when a seal covers a general we already saw.
    // The shadow over the dashboard follows the same flag, so repaint it first.
    dashboard->refresh();
    clearSkillButtons();
    updateSkillButtons();
}

void RoomScene::clearSkillButtons()
{
    QList<QSanSkillButton *> buttons = m_skillButtons;
    m_skillButtons.clear();

    foreach (QSanSkillButton *btn, buttons) {
        const Skill *skill = btn->getSkill();
        if (skill != nullptr) {
            const bool head = dashboard->getSkillDock()->getSkillButtonByName(skill->objectName()) == btn;
            dashboard->removeSkillButton(skill->objectName(), head);
        }
        btn->deleteLater();
    }
}

// A skill the room handed to a seat instead of writing it on a general: 神宝's 装备 menu,
// a transformation's skills, anything acquired at runtime. They never take part in the
// pre-declaration dance and ownSkill() does not know them, so the dock rules below have
// to treat them apart from the general's own skills.
static bool is_attached_skill(const Player *owner, const QString &skill_name)
{
    if (owner == nullptr)
        return false;
    if (skill_name == "shenbao_attach")
        return true;
    return !owner->ownSkill(skill_name) && owner->getAcquiredSkills().contains(skill_name);
}

void RoomScene::updateSkillButtons()
{
    ClientPlayer *owner = skillOwner();

    // A slot the room covered again after we had already seen it: the general is gone
    // from the model (its skills were stripped), but we still know whose card it is, so
    // the dock keeps showing those skills as a reminder. They are disabled below.
    const bool headHidden = owner->property("perspective_hidden_head").toBool();
    const bool deputyHidden = owner->property("perspective_hidden_deputy").toBool();

    // Attached skills are part of the card too: 神宝's 装备 button lives in
    // acquired_skills only, and rebuilding the dock from the generals alone used to drop
    // it for good, leaving the passive 神宝 icon and no way to reach the equipment menu.
    QList<const Skill *> headSkills = owner->getHeadSkillList(true, true);
    QList<const Skill *> deputySkills = owner->getDeputySkillList(true, true);

    // The attach notification is sent once per game. If it arrived before this dock
    // existed (or was lost with a rebuild), put the menu back for as long as the card
    // carries 神宝 itself.
    const Skill *shenbaoAttach = Sanguosha->getSkill("shenbao_attach");
    if ((shenbaoAttach != nullptr) && (owner->ownSkill("shenbao") || owner->hasSkill("shenbao", true))
        && !headSkills.contains(shenbaoAttach))
        headSkills << shenbaoAttach;
    const QString knownHeadName = headHidden ? ClientInstance->knownGeneral(owner->objectName(), true) : QString();
    const QString knownDeputyName = deputyHidden ? ClientInstance->knownGeneral(owner->objectName(), false) : QString();
    const General *knownHead = knownHeadName.isEmpty() ? nullptr : Sanguosha->getGeneral(knownHeadName);
    const General *knownDeputy = knownDeputyName.isEmpty() ? nullptr : Sanguosha->getGeneral(knownDeputyName);
    // Only stand in when the room really took the skills away; an ordinary list (with
    // acquired skills and the like) is left exactly as it is.
    if (knownHead != nullptr && headSkills.isEmpty())
        headSkills = knownHead->getVisibleSkillList(true, true);
    if (knownDeputy != nullptr && deputySkills.isEmpty())
        deputySkills = knownDeputy->getVisibleSkillList(true, false);

    //check duanchang?
    foreach (const Skill *skill, headSkills) { //Self->getVisibleSkillList()
        if (skill->isLordSkill()
            && (owner->getRole() != "lord" || ServerInfo.GameMode == "03_1v2" || ServerInfo.GameMode == "06_3v3" || ServerInfo.GameMode == "06_XMode"
                || ServerInfo.GameMode == "02_1v1" || Config.value("WithoutLordskill", false).toBool()))
            continue;

        addSkillButton(skill, true);
    }
    foreach (const Skill *skill, deputySkills) {
        if (skill->isLordSkill()
            && (owner->getRole() != "lord" || ServerInfo.GameMode == "03_1v2" || ServerInfo.GameMode == "06_3v3" || ServerInfo.GameMode == "06_XMode"
                || ServerInfo.GameMode == "02_1v1" || Config.value("WithoutLordskill", false).toBool()))
            continue;

        addSkillButton(skill, false);
    }

    if (isHegemonyGameMode(ServerInfo.GameMode)) {
        foreach (QSanSkillButton *button, m_skillButtons) {
            const Skill *skill = button->getSkill();
            if (skill == nullptr)
                continue;
            // An attached skill is not a general's skill: there is nothing to declare,
            // and hasShownSkill() always reports it as shown (it lives in acquired).
            // Its availability is answered by the view-as skill itself, further down.
            if (is_attached_skill(owner, skill->objectName()))
                continue;
            // hasShownSkill() answers per slot (head or deputy) and also covers skills
            // acquired from elsewhere, which never need a pre-declaration.
            const bool skillShown = owner->hasShownSkill(skill);
            button->setEnabled(skill->canPreshow() && !skillShown);
            // A watched seat's dock is for reading only: giving it a pre-declare frame
            // would make somebody else's skills look like ours to switch. A replay has no
            // room listening, so it never offers a declaration of its own either.
            if (owner == Self && skill->canPreshow() && owner->ownSkill(skill) && !skillShown
                && (ClientInstance->getReplayer() == nullptr)) {
                if (owner->hasPreshowedSkill(skill->objectName()))
                    button->setState(QSanButton::S_STATE_DISABLED);
                else
                    button->setState(QSanButton::S_STATE_CANPRESHOW);
            }
        }
    } else {
        // disable all skill buttons
        foreach (QSanSkillButton *button, m_skillButtons)
            button->setEnabled(false);
    }

    // A skill shown only because we remember the face is not ours to press: the room
    // has already taken it off this seat.
    foreach (QSanSkillButton *button, m_skillButtons) {
        const Skill *skill = button->getSkill();
        if ((skill != nullptr) && !is_attached_skill(owner, skill->objectName())
            && !owner->ownSkill(skill->objectName()))
            button->setEnabled(false);
    }

    // Spectated skills are for reading only.
    if (owner != Self) {
        foreach (QSanSkillButton *button, m_skillButtons) {
            button->setEnabled(false);
            button->setState(QSanButton::S_STATE_DISABLED);
        }
    } else if (!m_perspectiveInputLocked && (Sanguosha->currentRoomObject() != nullptr)) {
        // The dock was just rebuilt, and a fresh button starts disabled: ask the request
        // in flight whether an attached skill may be used right now, exactly like
        // updateStatus() does for every other view-as button. The room object is only
        // handed to the client once the game really starts, and asking before that reads
        // a pointer that does not exist yet; the status change that follows enables the
        // button anyway.
        const Client::Status status = ClientInstance->getStatus();
        foreach (QSanSkillButton *button, m_skillButtons) {
            const Skill *skill = button->getSkill();
            if ((skill == nullptr) || !is_attached_skill(owner, skill->objectName()))
                continue;
            button->setEnabled(viewAsSkillAvailable(button->getViewAsSkill(), status));
        }
    }
}

void RoomScene::useSelectedCard()
{
    switch (ClientInstance->getStatus() & Client::ClientStatusBasicMask) {
    case Client::Playing: {
        const Card *card = dashboard->getSelected();
        if (card != nullptr)
            useCard(card);
        break;
    }
    case Client::Responding: {
        const Card *card = dashboard->getSelected();
        if (card != nullptr) {
            if (ClientInstance->getStatus() == Client::Responding) {
                Q_ASSERT(selected_targets.isEmpty());
                selected_targets.clear();
            }
            ClientInstance->onPlayerResponseCard(card, selected_targets);
            prompt_box->disappear();
        }

        dashboard->unselectAll();
        break;
    }
    case Client::AskForShowOrPindian: {
        const Card *card = dashboard->getSelected();
        if (card != nullptr) {
            ClientInstance->onPlayerResponseCard(card);
            prompt_box->disappear();
        }
        dashboard->unselectAll();
        break;
    }
    case Client::Discarding:
    case Client::Exchanging: {
        const Card *card = dashboard->pendingCard();
        if (card != nullptr) {
            ClientInstance->onPlayerDiscardCards(card);
            dashboard->stopPending();
            prompt_box->disappear();
        }
        dashboard->unselectAll();
        break;
    }
    case Client::NotActive: {
        QMessageBox::warning(main_window, tr("Warning"), tr("The OK button should be disabled when client is not active!"));
        return;
    }
    case Client::AskForAG: {
        ClientInstance->onPlayerChooseAG(-1);
        return;
    }
    case Client::ExecDialog: {
        QMessageBox::warning(main_window, tr("Warning"), tr("The OK button should be disabled when client is in executing dialog"));
        return;
    }
    case Client::AskForSkillInvoke: {
        prompt_box->disappear();
        QString skill_name = ClientInstance->getSkillNameToInvoke();
        dashboard->highlightEquip(skill_name, false);
        ClientInstance->onPlayerInvokeSkill(true);
        break;
    }
    case Client::AskForPlayerChoose: {
        ClientInstance->onPlayerChoosePlayer(selected_targets.first());
        prompt_box->disappear();
        break;
    }
    case Client::AskForYiji: {
        const Card *card = dashboard->pendingCard();
        if (card != nullptr) {
            ClientInstance->onPlayerReplyYiji(card, selected_targets.first());
            dashboard->stopPending();
            prompt_box->disappear();
        }
        break;
    }
    case Client::AskForGuanxing: {
        guanxing_box->reply();
        break;
    }
    default:
        break;
    }

    const ViewAsSkill *skill = dashboard->currentSkill();
    if (skill != nullptr)
        dashboard->stopPending();
    else {
        dashboard->retractPileCards("wooden_ox");
        dashboard->retractPileCards("chaoren");
        foreach (const QString &pile, Self->getPileNames()) {
            if (pile.startsWith("&"))
                dashboard->retractPileCards(pile);
        }
    }
}

void RoomScene::onEnabledChange()
{
    QGraphicsItem *photo = qobject_cast<QGraphicsItem *>(sender());
    if (photo == nullptr)
        return;
    if (photo->isEnabled())
        animations->effectOut(photo);
    else
        animations->sendBack(photo);
}

void RoomScene::useCard(const Card *card)
{
    if (card->targetFixed(Self) || card->targetsFeasible(selected_targets, Self))
        ClientInstance->onPlayerResponseCard(card, selected_targets);
    enableTargets(nullptr);
}

void RoomScene::callViewAsSkill()
{
    const Card *card = dashboard->pendingCard();
    if (card == nullptr)
        return;

    if (card->isAvailable(Self)) {
        // use card
        dashboard->stopPending();
        useCard(card);
    }
}

void RoomScene::cancelViewAsSkill()
{
    dashboard->stopPending();
    Client::Status status = ClientInstance->getStatus();
    updateStatus(status, status);
}

void RoomScene::selectTarget(int order, bool multiple)
{
    if (!multiple)
        unselectAllTargets();

    QGraphicsItem *to_select = nullptr;
    if (order == 0)
        to_select = dashboard;
    else if (order > 0 && order <= photos.length())
        to_select = photos.at(order - 1);

    if (to_select == nullptr)
        return;
    if (!(to_select->isSelected() || ((to_select->flags() & QGraphicsItem::ItemIsSelectable) != 0u)))
        return;

    to_select->setSelected(!to_select->isSelected());
}

void RoomScene::selectNextTarget(bool multiple)
{
    if (!multiple)
        unselectAllTargets();

    QList<QGraphicsItem *> targets;
    foreach (Photo *photo, photos) {
        if ((photo->flags() & QGraphicsItem::ItemIsSelectable) != 0u)
            targets << photo;
    }

    if ((dashboard->flags() & QGraphicsItem::ItemIsSelectable) != 0u)
        targets << dashboard;

    for (int i = 0; i < targets.length(); i++) {
        if (targets.at(i)->isSelected()) {
            for (int j = i + 1; j < targets.length(); j++) {
                if (!targets.at(j)->isSelected()) {
                    targets.at(j)->setSelected(true);
                    return;
                }
            }
        }
    }

    foreach (QGraphicsItem *target, targets) {
        if (!target->isSelected()) {
            target->setSelected(true);
            break;
        }
    }
}

void RoomScene::unselectAllTargets(const QGraphicsItem *except)
{
    if (dashboard != except)
        dashboard->setSelected(false);

    foreach (Photo *photo, photos) {
        if (photo != except && photo->isSelected())
            photo->setSelected(false);
    }
}

void RoomScene::doTimeout()
{
    // The dashboard bar and the client's per-request countdown both end at the same moment
    // for the same request; the request serial makes sure it is counted and answered once.
    const unsigned int serial = ClientInstance->requestToken();
    if (serial == m_lastTimeoutSerial)
        return;
    m_lastTimeoutSerial = serial;

    // A long silence hands the seat to the AI and stops there. The trust command releases
    // the server's wait on the request that just expired, so the room resolves that one the
    // way it resolves any unanswered request, and every request after it goes to the AI.
    // Answering here as well would push a second reply into a seat already handed over.
    if (noteTimeout()) {
        // Same order as the trust button: close the open question first so its prompt box
        // leaves the screen, then hand the seat to the AI.
        if (Self->getState() != "trust")
            doCancelButton();
        ClientInstance->trust();
        return;
    }

    switch (ClientInstance->getStatus() & Client::ClientStatusBasicMask) {
    case Client::Playing: {
        discard_button->click();
        break;
    }
    case Client::Responding:
    case Client::Discarding:
    case Client::Exchanging:
    case Client::ExecDialog:
    case Client::AskForShowOrPindian: {
        doCancelButton();
        break;
    }
    case Client::AskForPlayerChoose: {
        ClientInstance->onPlayerChoosePlayer(nullptr);
        dashboard->stopPending();
        prompt_box->disappear();
        break;
    }
    case Client::AskForAG: {
        int card_id = card_container->getFirstEnabled();
        if (card_id != -1)
            ClientInstance->onPlayerChooseAG(card_id);
        break;
    }
    case Client::AskForSkillInvoke: {
        // The surrender poll counts silence as consent, so letting its timer run out
        // presses OK. Any other skill question keeps the cautious default of "no".
        if (ClientInstance->getSkillNameToInvoke() == "surrender")
            ok_button->click();
        else
            cancel_button->click();
        break;
    }
    case Client::AskForYiji: {
        if (cancel_button->isEnabled())
            cancel_button->click();
        else {
            prompt_box->disappear();
            doCancelButton();
        }
        break;
    }
    case Client::AskForGuanxing: {
        ok_button->click();
        break;
    }
    case Client::AskForGongxin: {
        cancel_button->click();
        break;
    }
    case Client::AskForGeneralTaken: {
        break;
    }
    case Client::AskForArrangement: {
        arrange_items << down_generals.mid(0, 3 - arrange_items.length());
        finishArrange();
    }
    default:
        break;
    }
}

// A single nullification question is asked to every seat at once, including seats that had
// no reason to look at the board, and answering it wrongly costs a whole trick: four finished
// countdowns in a row before it reads as idling rather than as someone taking their time.
static const int NullificationTrustTimeouts = 4;

bool RoomScene::noteTimeout()
{
    // Replays drive themselves; a missing click there is not idleness, and an already
    // trusted seat has been handled by the AI on the server, so no new request arrives.
    if (!Config.AutoTrust || ClientInstance->getReplayer() != nullptr)
        return false;

    const bool nullification = isNullificationPrompt();
    int &streak = nullification ? m_nullificationStreak : m_timeoutStreak;

    // A single-player game has nobody waiting on the far end, so its bar is lower than an
    // online room's. Only the alternating prompt types feed separate streaks, so two finished
    // countdowns in a row is already a seat nobody is sitting at.
    int limit = 2;
    if (!isSinglePlayerGame())
        limit = nullification ? NullificationTrustTimeouts : qMax(1, Config.AutoTrustTimeoutCount);

    if (++streak < limit)
        return false;

    streak = 0;
    log_box->append(tr("Automatically on trust after %1 consecutive timeouts.").arg(limit));
    return true;
}

void RoomScene::resetTimeoutStreak()
{
    m_timeoutStreak = 0;
    m_nullificationStreak = 0;
}

bool RoomScene::isSinglePlayerGame() const
{
    // The server has to run on this machine first; a room hosted elsewhere is a real game
    // even when we are the only human left in it.
    if (!ClientInstance->isLocalConnection())
        return false;

    foreach (const ClientPlayer *player, ClientInstance->getPlayers()) {
        if (player != Self && player->getState() != "robot")
            return false;
    }

    return true;
}

bool RoomScene::isNullificationPrompt() const
{
    if ((ClientInstance->getStatus() & Client::ClientStatusBasicMask) != Client::RespondingUse)
        return false;

    // Both the nullification question and a skill that asks for a nullification card set
    // this pattern, so matching on it covers every way the question can arrive.
    return ClientInstance->getRoomState()->getCurrentCardUsePattern().contains("nullification");
}

void RoomScene::showPromptBox()
{
    bringToFront(prompt_box);
    prompt_box->appear();
}

void RoomScene::updateStatus(Client::Status oldStatus, Client::Status newStatus)
{
    // Do not respond to server action requests while perspective input is locked
    if (m_perspectiveInputLocked)
        return;

    foreach (QSanSkillButton *button, m_skillButtons) {
        Q_ASSERT(button != nullptr);
        const ViewAsSkill *vsSkill = button->getViewAsSkill();
        if (vsSkill != nullptr) {
            button->setEnabled(viewAsSkillAvailable(vsSkill, newStatus));
        } else {
            const Skill *skill = button->getSkill();
            if (skill->isWake()) {
                button->setEnabled(Self->getMark(skill->objectName()) > 0);
            } else
                button->setEnabled(false);
        }
    }

    QString highlight_skill_name = ClientInstance->highlight_skill_name;
    if (isHighlightStatus(newStatus) && highlight_skill_name != nullptr)
        highlightSkillButton(highlight_skill_name, true);
    else if (!isHighlightStatus(newStatus) && highlight_skill_name != nullptr) {
        highlightSkillButton(highlight_skill_name, false);
        ClientInstance->clearHighlightSkillName();
    }

    if (oldStatus == Client::AskForChoice) //regardless of newStatus
        m_chooseOptionsBox->clear();

    switch (newStatus & Client::ClientStatusBasicMask) {
    case Client::NotActive: {
        if (oldStatus == Client::ExecDialog) {
            if (m_choiceDialog != nullptr && m_choiceDialog->isVisible()) {
                m_choiceDialog->hide();
            }
        } else if (oldStatus == Client::AskForGuanxing || oldStatus == Client::AskForGongxin) {
            guanxing_box->clear();
        } else if (oldStatus == Client::AskForTriggerOrder) {
            m_chooseTriggerOrderBox->clear();
        } else if (oldStatus == Client::AskForCardChosen) {
            m_playerCardBox->clear();
        } else if (oldStatus == Client::AskForGeneralTaken) {
            if (m_chooseGeneralBox != nullptr)
                m_chooseGeneralBox->clear();
        }

        prompt_box->disappear();
        ClientInstance->getPromptDoc()->clear();

        dashboard->disableAllCards();
        selected_targets.clear();

        ok_button->setEnabled(false);
        cancel_button->setEnabled(false);
        discard_button->setEnabled(false);

        if (dashboard->currentSkill() != nullptr)
            dashboard->stopPending();

        dashboard->hideProgressBar();

        break;
    }
    case Client::Responding: {
        showPromptBox();

        ok_button->setEnabled(false);
        cancel_button->setEnabled(ClientInstance->m_isDiscardActionRefusable);
        discard_button->setEnabled(false);

        QString pattern = Sanguosha->currentRoomState()->getCurrentCardUsePattern();
        QRegExp rx("@@?(\\w+)(-card)?(\\d+)?!?");
        if (rx.exactMatch(pattern)) {
            QString skill_name = rx.capturedTexts().at(1);
            const ViewAsSkill *skill = Sanguosha->getViewAsSkill(skill_name);
            if (skill != nullptr) {
                CardUseStruct::CardUseReason reason = CardUseStruct::CARD_USE_REASON_RESPONSE;
                if (newStatus == Client::RespondingUse)
                    reason = CardUseStruct::CARD_USE_REASON_RESPONSE_USE;
                QString tempUseFlag = "RoomScene_" + skill_name + "TempUse";
                if (!Self->hasFlag(tempUseFlag))
                    Self->setFlags(tempUseFlag);
                bool available = skill->isAvailable(Self, reason, pattern);
                Self->setFlags("-" + tempUseFlag);
                if (!available) {
                    ClientInstance->onPlayerResponseCard(nullptr);
                    return;
                }
                if (Self->hasSkill(skill_name, true)) {
                    foreach (QSanSkillButton *button, m_skillButtons) {
                        Q_ASSERT(button != nullptr);
                        const ViewAsSkill *vsSkill = button->getViewAsSkill();
                        if (vsSkill != nullptr && vsSkill->objectName() == skill_name && vsSkill->isAvailable(Self, reason, pattern)) {
                            button->click();
                            break;
                        }
                    }
                }
                dashboard->startPending(skill);
                if (skill->inherits("OneCardViewAsSkill") && Config.EnableIntellectualSelection)
                    dashboard->selectOnlyCard();
                else if (skill->objectName() == "LingshouOtherVS")
                    dashboard->selectLingshou();
                else if (skill->objectName() == "weiyi")
                    dashboard->selectWeiyi();
            }
        } else {
            if (pattern.endsWith("!"))
                pattern = pattern.mid(0, pattern.length() - 1);
            response_skill->setPattern(pattern);
            if (newStatus == Client::RespondingForDiscard)
                response_skill->setRequest(Card::MethodDiscard);
            else if (newStatus == Client::RespondingNonTrigger)
                response_skill->setRequest(Card::MethodNone);
            else if (newStatus == Client::RespondingUse)
                response_skill->setRequest(Card::MethodUse);
            else
                response_skill->setRequest(Card::MethodResponse);
            dashboard->startPending(response_skill);
            if (Config.EnableIntellectualSelection)
                dashboard->selectOnlyCard();
        }
        break;
    }
    case Client::AskForShowOrPindian: {
        showPromptBox();

        ok_button->setEnabled(false);
        cancel_button->setEnabled(false);
        discard_button->setEnabled(false);

        QString pattern = Sanguosha->currentRoomState()->getCurrentCardUsePattern();
        showorpindian_skill->setPattern(pattern);
        dashboard->startPending(showorpindian_skill);

        break;
    }
    case Client::Playing: {
        dashboard->enableCards();
        bringToFront(dashboard);
        ok_button->setEnabled(false);
        cancel_button->setEnabled(false);
        discard_button->setEnabled(true);
        break;
    }
    case Client::Discarding:
    case Client::Exchanging: {
        showPromptBox();

        ok_button->setEnabled(false);
        cancel_button->setEnabled(ClientInstance->m_isDiscardActionRefusable);
        discard_button->setEnabled(false);

        discard_skill->setNum(ClientInstance->discard_num);
        discard_skill->setMinNum(ClientInstance->min_num);
        discard_skill->setIncludeEquip(ClientInstance->m_canDiscardEquip);
        discard_skill->setIsDiscard(newStatus != Client::Exchanging);
        dashboard->startPending(discard_skill);
        break;
    }
    case Client::ExecDialog: {
        if (m_choiceDialog != nullptr) {
            m_choiceDialog->setParent(main_window, Qt::Dialog);
            m_choiceDialog->show();
            ok_button->setEnabled(false);
            cancel_button->setEnabled(true);
            discard_button->setEnabled(false);
        }
        break;
    }
    case Client::AskForSkillInvoke: {
        QString skill_name = ClientInstance->getSkillNameToInvoke();
        dashboard->highlightEquip(skill_name, true);
        foreach (QSanSkillButton *button, m_skillButtons) {
            if (button->getSkill()->objectName() == skill_name) {
                if (button->getStyle() == QSanSkillButton::S_STYLE_TOGGLE && button->isEnabled()) {
                    if (button->isDown()) {
                        ClientInstance->onPlayerInvokeSkill(true);
                        return;
                    }
                }
            }
        }

        showPromptBox();
        ok_button->setEnabled(true);
        cancel_button->setEnabled(true);
        discard_button->setEnabled(false);
        break;
    }
    case Client::AskForPlayerChoose: {
        showPromptBox();
        ok_button->setEnabled(false);
        cancel_button->setEnabled(ClientInstance->m_isDiscardActionRefusable);
        discard_button->setEnabled(false);

        choose_skill->setPlayerNames(ClientInstance->players_to_choose);
        dashboard->startPending(choose_skill);

        break;
    }
    case Client::AskForAG: {
        dashboard->disableAllCards();

        ok_button->setEnabled(ClientInstance->m_isDiscardActionRefusable);
        cancel_button->setEnabled(false);
        discard_button->setEnabled(false);

        card_container->startChoose();

        break;
    }
    case Client::AskForYiji: {
        ok_button->setEnabled(false);
        cancel_button->setEnabled(ClientInstance->m_isDiscardActionRefusable);
        discard_button->setEnabled(false);

        QStringList yiji_info = Sanguosha->currentRoomState()->getCurrentCardUsePattern().split("=");
        yiji_skill->setCards(yiji_info.at(1));
        yiji_skill->setMaxNum(yiji_info.first().toInt());
        yiji_skill->setPlayerNames(yiji_info.last().split("+"));
        dashboard->startPending(yiji_skill);

        showPromptBox();

        break;
    }
    case Client::AskForGuanxing: {
        ok_button->setEnabled(true);
        cancel_button->setEnabled(false);
        discard_button->setEnabled(false);

        break;
    }
    case Client::AskForGongxin: {
        ok_button->setEnabled(false);
        cancel_button->setEnabled(ClientInstance->m_isDiscardActionRefusable);
        discard_button->setEnabled(false);

        break;
    }
    case Client::AskForGeneralTaken:
    case Client::AskForChoice:
    case Client::AskForTriggerOrder:
    case Client::AskForCardChosen:
    case Client::AskForArrangement: {
        ok_button->setEnabled(false);
        cancel_button->setEnabled(false);
        discard_button->setEnabled(false);

        break;
    }
    }
    if (newStatus != oldStatus && newStatus != Client::Playing && newStatus != Client::NotActive)
        QApplication::alert(QApplication::focusWidget());

    if (ServerInfo.OperationTimeout == 0)
        return;

    // do timeout
    if (newStatus != Client::NotActive && newStatus != oldStatus) {
        QApplication::alert(main_window);
        dashboard->showProgressBar(ClientInstance->getCountdown());
    }
}

void RoomScene::onSkillDeactivated()
{
    const ViewAsSkill *current = dashboard->currentSkill();
    if (current != nullptr)
        cancel_button->click();
}

void RoomScene::onSkillActivated()
{
    QSanSkillButton *button = qobject_cast<QSanSkillButton *>(sender());
    const ViewAsSkill *skill = nullptr;

    if (button != nullptr)
        skill = button->getViewAsSkill();

    else {
        QDialog *dialog = qobject_cast<QDialog *>(sender());
        if (dialog != nullptr)
            skill = Sanguosha->getViewAsSkill(dialog->objectName());
    }

    if ((skill != nullptr) && !skill->inherits("FilterSkill")) {
        dashboard->startPending(skill);
        //ok_button->setEnabled(false);
        cancel_button->setEnabled(true);

        const Card *card = dashboard->pendingCard();
        if ((card != nullptr) && card->targetFixed(Self) && card->isAvailable(Self) && !Self->hasFlag("Global_InstanceUse_Failed")) {
            bool instance_use = skill->inherits("ZeroCardViewAsSkill");
            if (!instance_use) {
                QList<const Card *> cards;
                cards << Self->getHandcards() << Self->getEquips();

                foreach (const QString &name, dashboard->getPileExpanded()) {
                    QList<int> pile = Self->getPile(name);
                    foreach (int id, pile)
                        cards << Sanguosha->getCard(id);
                }

                foreach (const Card *c, cards) {
                    if (skill->viewFilter(QList<const Card *>(), c))
                        return;
                }
                instance_use = true;
            }
            if (instance_use)
                useSelectedCard();
        } else if (skill->inherits("OneCardViewAsSkill") && (skill->getDialog() == nullptr) && Config.EnableIntellectualSelection)
            dashboard->selectOnlyCard(ClientInstance->getStatus() == Client::Playing);
    }
}

void RoomScene::updateTrustButton()
{
    if (ClientInstance->getReplayer() == nullptr) {
        bool trusting = Self->getState() == "trust";
        trust_button->update();
        dashboard->setTrust(trusting);
    }
}

void RoomScene::doOkButton()
{
    if (!ok_button->isEnabled())
        return;

    //for highlighting skill button
    QString skill_name = ClientInstance->highlight_skill_name;
    if (skill_name != nullptr && isHighlightStatus(ClientInstance->getStatus())) {
        highlightSkillButton(skill_name, false);
        ClientInstance->clearHighlightSkillName();
    }

    if (card_container->retained())
        card_container->clear();
    useSelectedCard();
}

void RoomScene::doCancelButton()
{
    //for highlignting skill button
    QString h_skill_name = ClientInstance->highlight_skill_name;
    if (h_skill_name != nullptr && isHighlightStatus(ClientInstance->getStatus())) {
        highlightSkillButton(h_skill_name, false);
        ClientInstance->clearHighlightSkillName();
    }

    if (card_container->retained())
        card_container->clear();
    switch (ClientInstance->getStatus() & Client::ClientStatusBasicMask) {
    case Client::Playing: {
        dashboard->skillButtonDeactivated();
        const ViewAsSkill *skill = dashboard->currentSkill();
        dashboard->unselectAll();
        if (skill != nullptr)
            cancelViewAsSkill();
        else
            dashboard->stopPending();
        dashboard->enableCards();
        break;
    }
    case Client::Responding: {
        dashboard->skillButtonDeactivated();
        QString pattern = Sanguosha->currentRoomState()->getCurrentCardUsePattern();
        if (pattern.isEmpty())
            return;

        dashboard->unselectAll();

        if (!pattern.startsWith("@")) {
            const ViewAsSkill *skill = dashboard->currentSkill();
            if (skill != nullptr && !skill->inherits("ResponseSkill")) {
                cancelViewAsSkill();
                break;
            }
        }

        ClientInstance->onPlayerResponseCard(nullptr);
        prompt_box->disappear();
        dashboard->stopPending();
        break;
    }
    case Client::AskForShowOrPindian: {
        dashboard->unselectAll();
        ClientInstance->onPlayerResponseCard(nullptr);
        prompt_box->disappear();
        dashboard->stopPending();
        break;
    }
    case Client::Discarding:
    case Client::Exchanging: {
        dashboard->unselectAll();
        dashboard->stopPending();
        ClientInstance->onPlayerDiscardCards(nullptr);
        prompt_box->disappear();
        break;
    }
    case Client::ExecDialog: {
        m_choiceDialog->reject();
        break;
    }
    case Client::AskForSkillInvoke: {
        QString skill_name = ClientInstance->getSkillNameToInvoke();
        dashboard->highlightEquip(skill_name, false);
        ClientInstance->onPlayerInvokeSkill(false);
        prompt_box->disappear();

        break;
    }
    case Client::AskForYiji: {
        dashboard->stopPending();
        ClientInstance->onPlayerReplyYiji(nullptr, nullptr);
        prompt_box->disappear();
        break;
    }
    case Client::AskForPlayerChoose: {
        dashboard->stopPending();
        ClientInstance->onPlayerChoosePlayer(nullptr);
        prompt_box->disappear();
        break;
    }
    case Client::AskForGongxin: {
        ClientInstance->onPlayerReplyGongxin();
        card_container->clear();
        break;
    }
    default:
        break;
    }
}

void RoomScene::doDiscardButton()
{
    dashboard->stopPending();
    dashboard->unselectAll();

    if (card_container->retained())
        card_container->clear();
    if (ClientInstance->getStatus() == Client::Playing)
        ClientInstance->onPlayerResponseCard(nullptr);
}

void RoomScene::hideAvatars()
{
    if (control_panel != nullptr)
        control_panel->hide();
}

void RoomScene::startInXs()
{
    if (add_robot != nullptr)
        add_robot->hide();
    if (fill_robots != nullptr)
        fill_robots->hide();
    if (return_to_main_menu != nullptr)
        return_to_main_menu->hide();
    time_label_widget->startCounting();
}

void RoomScene::changeTableBg()
{
    QRectF displayRegion = sceneRect();
    QPixmap tableBg = QPixmap(Config.TableBgImage).scaled(displayRegion.width(), displayRegion.height() + 5, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    m_tableh -= _m_roomLayout->m_photoDashboardPadding;
    m_tableBg->setPos(0, 0);
    m_tableBg->setPixmap(tableBg);
    updateTable();
    //}
    //
}

void RoomScene::changeTableBg(const QString &tableBgImage_path)
{
    QRectF displayRegion = sceneRect();

    QPixmap tableBg = QPixmap(tableBgImage_path).scaled(displayRegion.width(), displayRegion.height(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    m_tableh -= _m_roomLayout->m_photoDashboardPadding;
    m_tableBg->setPos(0, 0);
    m_tableBg->setPixmap(tableBg);
    updateTable();
}

void RoomScene::changeHp(const QString &who, int delta, DamageStruct::Nature nature, bool losthp)
{
    // update
    Photo *photo = name2photo.value(who, nullptr);
    if (photo != nullptr)
        photo->updateHp();
    else
        dashboard->update();

    if (delta < 0) {
        if (losthp) {
            Sanguosha->playSystemAudioEffect("hplost");
            QString from_general = ClientInstance->getPlayer(who)->objectName();
            log_box->appendLog("#GetHp", from_general, QStringList(), QString(), QString::number(ClientInstance->getPlayer(who)->getHp()),
                               QString::number(ClientInstance->getPlayer(who)->getMaxHp()));
            return;
        }

        QString damage_effect;
        QString from_general = ClientInstance->getPlayer(who)->objectName();
        log_box->appendLog("#GetHp", from_general, QStringList(), QString(), QString::number(ClientInstance->getPlayer(who)->getHp()),
                           QString::number(ClientInstance->getPlayer(who)->getMaxHp()));
        switch (delta) {
        case -1:
            damage_effect = "injure1";
            break;
        case -2:
            damage_effect = "injure2";
            break;
        case -3:
        default:
            damage_effect = "injure3";
            break;
        }

        Sanguosha->playSystemAudioEffect(damage_effect);

        if (photo != nullptr) {
            setEmotion(who, "damage");
            photo->tremble();
        }

        if (nature == DamageStruct::Fire)
            doAnimation(S_ANIMATE_FIRE, QStringList() << who);
        else if (nature == DamageStruct::Thunder)
            doAnimation(S_ANIMATE_LIGHTNING, QStringList() << who);
    } else {
        QString type = "#Recover";
        QString from_general = ClientInstance->getPlayer(who)->objectName();
        QString n = QString::number(delta);

        log_box->appendLog(type, from_general, QStringList(), QString(), n);
        log_box->appendLog("#GetHp", from_general, QStringList(), QString(), QString::number(ClientInstance->getPlayer(who)->getHp()),
                           QString::number(ClientInstance->getPlayer(who)->getMaxHp()));
    }
}

void RoomScene::changeMaxHp(const QString & /*unused*/, int delta)
{
    if (delta < 0)
        Sanguosha->playSystemAudioEffect("maxhplost");
}

void RoomScene::onStandoff()
{
    log_box->append(QString(tr("<font color='%1'>---------- Game Finish ----------</font>").arg(Config.TextEditColor.name())));

    freeze();
    Sanguosha->playSystemAudioEffect("standoff");

    QDialog *dialog = new QDialog(main_window);
    dialog->resize(500, 600);
    dialog->setWindowTitle(tr("Standoff"));

    QVBoxLayout *layout = new QVBoxLayout;

    QTableWidget *table = new QTableWidget;
    fillTable(table, ClientInstance->getPlayers());

    layout->addWidget(table);
    dialog->setLayout(layout);

    addRestartButton(dialog);

    dialog->exec();
}

void RoomScene::onGameOver()
{
    log_box->append(QString(tr("<font color='%1'>---------- Game Finish ----------</font>").arg(Config.TextEditColor.name())));

    m_roomMutex.lock();
    freeze();
    time_label_widget->initializeLabel();
    bool victory = Self->property("win").toBool();
#ifdef AUDIO_SUPPORT
    QString win_effect;
    if (victory)
        win_effect = "win";
    else
        win_effect = "lose";

    Sanguosha->playSystemAudioEffect(win_effect);
#endif
    QDialog *dialog = new QDialog(main_window);
    dialog->resize(800, 600);
    dialog->setWindowTitle(victory ? tr("Victory") : tr("Failure"));

    QGroupBox *winner_box = new QGroupBox(tr("Winner(s)"));
    QGroupBox *loser_box = new QGroupBox(tr("Loser(s)"));

    QTableWidget *winner_table = new QTableWidget;
    QTableWidget *loser_table = new QTableWidget;

    QVBoxLayout *winner_layout = new QVBoxLayout;
    winner_layout->addWidget(winner_table);
    winner_box->setLayout(winner_layout);

    QVBoxLayout *loser_layout = new QVBoxLayout;
    loser_layout->addWidget(loser_table);
    loser_box->setLayout(loser_layout);

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(winner_box);
    layout->addWidget(loser_box);
    dialog->setLayout(layout);

    QList<const ClientPlayer *> winner_list;
    QList<const ClientPlayer *> loser_list;
    foreach (const ClientPlayer *player, ClientInstance->getPlayers()) {
        bool win = player->property("win").toBool();
        if (win)
            winner_list << player;
        else
            loser_list << player;
    }

    fillTable(winner_table, winner_list);
    fillTable(loser_table, loser_list);

    if ((ClientInstance->getReplayer() == nullptr) && Config.value("EnableAutoSaveRecord", false).toBool())
        saveReplayRecord(true, Config.value("NetworkOnly", false).toBool());

    addRestartButton(dialog);
    m_roomMutex.unlock();
    dialog->exec();
}

void RoomScene::addRestartButton(QDialog *dialog)
{
    dialog->resize(main_window->width() / 2, dialog->height());

    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addStretch();

    if (ClientInstance->findChild<Replayer *>() == nullptr && QUrl(Config.HostAddress).path().isEmpty()) {
        QPushButton *restart_button = new QPushButton(tr("Restart Game"));
        connect(restart_button, SIGNAL(clicked()), dialog, SLOT(accept()));
        connect(restart_button, SIGNAL(clicked()), this, SIGNAL(restart()));
        hlayout->addWidget(restart_button);
        QPushButton *save_button = new QPushButton(tr("Save record"));
        connect(save_button, SIGNAL(clicked()), this, SLOT(saveReplayRecord()));
        hlayout->addWidget(save_button);
    }
    QPushButton *return_button = new QPushButton(tr("Return to main menu"));
    connect(return_button, SIGNAL(clicked()), dialog, SLOT(accept()));
    connect(return_button, SIGNAL(clicked()), this, SIGNAL(return_to_start()));
    hlayout->addWidget(return_button);

    QVBoxLayout *layout = qobject_cast<QVBoxLayout *>(dialog->layout());
    if (layout != nullptr)
        layout->addLayout(hlayout);
}

void RoomScene::saveReplayRecord()
{
    saveReplayRecord(false);
    /*
        QString location = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
        QString filename = QFileDialog::getSaveFileName(main_window,
            tr("Save replay record"),
            location,
            tr("Pure text replay file (*.txt);; Image replay file (*.png)"));

        if (!filename.isEmpty()) ClientInstance->save(filename);*/
}

void RoomScene::saveReplayRecord(const bool auto_save, const bool network_only)
{
    if (auto_save) {
        int human = 0;
        // int players = ClientInstance->getPlayers().length();
        foreach (const ClientPlayer *player, ClientInstance->getPlayers()) {
            if (player == Self) {
                human++;
                continue;
            }
            if (player->getState() != "robot")
                human++;
        }
        bool is_network = (human >= 2);
        if (network_only && !is_network)
            return;
        QString location = Config.value("RecordSavePath", "records/").toString();
        if (!location.startsWith(":")) {
            location.replace("\\", "/");
            if (!location.endsWith("/"))
                location.append("/");
            if (!QDir(location).exists())
                QDir().mkdir(location);
            QString general_name = Sanguosha->translate(Self->getGeneralName());
            if (ServerInfo.Enable2ndGeneral)
                general_name.append("_" + Sanguosha->translate(Self->getGeneral2Name()));
            location.append(QString("%1 %2(%3)-").arg(Sanguosha->getVersionName()).arg(general_name).arg(Sanguosha->translate(Self->getRole())));
            //.arg(QString::number(human)).arg(QString::number(players)));
            location.append(QDateTime::currentDateTime().toString("yyyyMMddhhmmss"));
            location.append(".txt");
            ClientInstance->save(location);
        }
        return;
    }

    QString location = Config.value("LastReplayDir").toString();
    if (location.isEmpty())
        location = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);

    QString filename = QFileDialog::getSaveFileName(main_window, tr("Save replay record"), location, tr("Pure text replay file (*.txt);; Image replay file (*.png)"));
    //tr("QSanguosha Replay File(*.qsgs)"));

    if (!filename.isEmpty()) {
        ClientInstance->save(filename);

        QFileInfo file_info(filename);
        QString last_dir = file_info.absoluteDir().path();
        Config.setValue("LastReplayDir", last_dir);
    }
}

ScriptExecutor::ScriptExecutor(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Script execution"));
    QVBoxLayout *vlayout = new QVBoxLayout;
    vlayout->addWidget(new QLabel(tr("Please input the script that should be executed at server side:\n P = you, R = your room")));

    QTextEdit *box = new QTextEdit;
    box->setObjectName("scriptBox");
    vlayout->addWidget(box);

    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addStretch();

    QPushButton *ok_button = new QPushButton(tr("OK"));
    hlayout->addWidget(ok_button);

    vlayout->addLayout(hlayout);

    connect(ok_button, SIGNAL(clicked()), this, SLOT(accept()));
    connect(this, SIGNAL(accepted()), this, SLOT(doScript()));

    setLayout(vlayout);
}

void ScriptExecutor::doScript()
{
    QTextEdit *box = findChild<QTextEdit *>("scriptBox");
    if (box == nullptr)
        return;

    QString script = box->toPlainText();
    QByteArray data = script.toLatin1();
    data = qCompress(data);
    script = data.toBase64();

    ClientInstance->requestCheatRunScript(script);
}

DeathNoteDialog::DeathNoteDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Death note"));

    killer = new QComboBox;
    RoomScene::FillPlayerNames(killer, true);

    victim = new QComboBox;
    RoomScene::FillPlayerNames(victim, false);

    QPushButton *ok_button = new QPushButton(tr("OK"));
    connect(ok_button, SIGNAL(clicked()), this, SLOT(accept()));

    QFormLayout *layout = new QFormLayout;
    layout->addRow(tr("Killer"), killer);
    layout->addRow(tr("Victim"), victim);

    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addStretch();
    hlayout->addWidget(ok_button);
    layout->addRow(hlayout);

    setLayout(layout);
}

void DeathNoteDialog::accept()
{
    QDialog::accept();
    ClientInstance->requestCheatKill(killer->itemData(killer->currentIndex()).toString(), victim->itemData(victim->currentIndex()).toString());
}

DamageMakerDialog::DamageMakerDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Damage maker"));

    damage_source = new QComboBox;
    RoomScene::FillPlayerNames(damage_source, true);

    damage_target = new QComboBox;
    RoomScene::FillPlayerNames(damage_target, false);

    damage_nature = new QComboBox;
    damage_nature->addItem(tr("Normal"), S_CHEAT_NORMAL_DAMAGE);
    damage_nature->addItem(tr("Thunder"), S_CHEAT_THUNDER_DAMAGE);
    damage_nature->addItem(tr("Fire"), S_CHEAT_FIRE_DAMAGE);
    damage_nature->addItem(tr("Recover HP"), S_CHEAT_HP_RECOVER);
    damage_nature->addItem(tr("Lose HP"), S_CHEAT_HP_LOSE);
    damage_nature->addItem(tr("Lose Max HP"), S_CHEAT_MAX_HP_LOSE);
    damage_nature->addItem(tr("Reset Max HP"), S_CHEAT_MAX_HP_RESET);

    damage_point = new QSpinBox;
    damage_point->setRange(1, INT_MAX);
    damage_point->setValue(1);

    QPushButton *ok_button = new QPushButton(tr("OK"));
    connect(ok_button, SIGNAL(clicked()), this, SLOT(accept()));
    QHBoxLayout *hlayout = new QHBoxLayout;
    hlayout->addStretch();
    hlayout->addWidget(ok_button);

    QFormLayout *layout = new QFormLayout;

    layout->addRow(tr("Damage source"), damage_source);
    layout->addRow(tr("Damage target"), damage_target);
    layout->addRow(tr("Damage nature"), damage_nature);
    layout->addRow(tr("Damage point"), damage_point);
    layout->addRow(hlayout);

    setLayout(layout);

    connect(damage_nature, SIGNAL(currentIndexChanged(int)), this, SLOT(disableSource()));
}

void DamageMakerDialog::disableSource()
{
    QString nature = damage_nature->itemData(damage_nature->currentIndex()).toString();
    damage_source->setEnabled(nature != "L");
}

void RoomScene::FillPlayerNames(QComboBox *ComboBox, bool add_none)
{
    if (add_none)
        ComboBox->addItem(tr("None"), ".");
    ComboBox->setIconSize(G_COMMON_LAYOUT.m_tinyAvatarSize);
    foreach (const ClientPlayer *player, ClientInstance->getPlayers()) {
        QString general_name = Sanguosha->translate(player->getGeneralName());
        if (player->getGeneral() == nullptr)
            continue;
        QPixmap pixmap = G_ROOM_SKIN.getGeneralPixmap(player->getGeneralName(), QSanRoomSkin::S_GENERAL_ICON_SIZE_TINY, false);
        ComboBox->addItem(QIcon(pixmap), QString("%1 [%2]").arg(general_name).arg(player->screenName()), player->objectName());
    }
}

void DamageMakerDialog::accept()
{
    QDialog::accept();

    ClientInstance->requestCheatDamage(damage_source->itemData(damage_source->currentIndex()).toString(), damage_target->itemData(damage_target->currentIndex()).toString(),
                                       (DamageStruct::Nature)damage_nature->itemData(damage_nature->currentIndex()).toInt(), damage_point->value());
}

void RoomScene::makeDamage()
{
    if (ClientInstance->getStatus() != Client::Playing) {
        QMessageBox::warning(main_window, tr("Warning"), tr("This function is only allowed at your play phase!"));
        return;
    }

    DamageMakerDialog *damage_maker = new DamageMakerDialog(main_window);
    damage_maker->exec();
}

void RoomScene::makeKilling()
{
    if (ClientInstance->getStatus() != Client::Playing) {
        QMessageBox::warning(main_window, tr("Warning"), tr("This function is only allowed at your play phase!"));
        return;
    }

    DeathNoteDialog *dialog = new DeathNoteDialog(main_window);
    dialog->exec();
}

void RoomScene::makeReviving()
{
    if (ClientInstance->getStatus() != Client::Playing) {
        QMessageBox::warning(main_window, tr("Warning"), tr("This function is only allowed at your play phase!"));
        return;
    }

    QStringList items;
    QList<const ClientPlayer *> victims;
    foreach (const ClientPlayer *player, ClientInstance->getPlayers()) {
        if (player->isDead()) {
            QString general_name = Sanguosha->translate(player->getGeneralName());
            items << QString("%1 [%2]").arg(player->screenName()).arg(general_name);
            victims << player;
        }
    }

    if (items.isEmpty()) {
        QMessageBox::warning(main_window, tr("Warning"), tr("No victims now!"));
        return;
    }

    bool ok = false;
    QString item = QInputDialog::getItem(main_window, tr("Reviving wand"), tr("Please select a player to revive"), items, 0, false, &ok);
    if (ok) {
        int index = items.indexOf(item);
        ClientInstance->requestCheatRevive(victims.at(index)->objectName());
    }
}

void RoomScene::doScript()
{
    if (ClientInstance->getStatus() != Client::Playing) {
        QMessageBox::warning(main_window, tr("Warning"), tr("This function is only allowed at your play phase!"));
        return;
    }

    ScriptExecutor *dialog = new ScriptExecutor(main_window);
    dialog->exec();
}

void RoomScene::viewGenerals(const QString &reason, const QStringList &names)
{
    QDialog *dialog = new ChooseGeneralDialog(names, main_window, true, Sanguosha->translate(reason));
    connect(dialog, SIGNAL(rejected()), dialog, SLOT(deleteLater()));
    dialog->setParent(main_window, Qt::Dialog);
    dialog->show();
    //not used yet
    //m_chooseGeneralBox->chooseGeneral(names, true, false,
    //    Sanguosha->translate(reason));
}

void RoomScene::fillTable(QTableWidget *table, const QList<const ClientPlayer *> &players)
{
    table->setColumnCount(10);
    table->setRowCount(players.length());
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    RecAnalysis *record = new RecAnalysis(ClientInstance->getReplayPath());
    QMap<QString, PlayerRecordStruct *> record_map = record->getRecordMap();

    static QStringList labels;
    if (labels.isEmpty()) {
        labels << tr("General") << tr("Name") << tr("Alive");
        labels << tr("Role");

        labels << tr("TurnCount");
        labels << tr("Recover") << tr("Damage") << tr("Damaged") << tr("Kill");
        labels << tr("Handcards");
    }
    table->setHorizontalHeaderLabels(labels);
    table->setSelectionBehavior(QTableWidget::SelectRows);

    for (int i = 0; i < players.length(); i++) {
        const ClientPlayer *player = players[i];

        QTableWidgetItem *item = new QTableWidgetItem;
        item->setText(ClientInstance->getPlayerName(player->objectName()));
        table->setItem(i, 0, item);

        item = new QTableWidgetItem;
        item->setText(player->screenName());
        table->setItem(i, 1, item);

        item = new QTableWidgetItem;
        if (player->isAlive())
            item->setText(tr("Alive"));
        else
            item->setText(tr("Dead"));
        table->setItem(i, 2, item);

        item = new QTableWidgetItem;

        QIcon icon(QString("image/system/roles/%1.png").arg(player->getRole()));
        item->setIcon(icon);
        QString role = player->getRole();
        if (ServerInfo.GameMode.startsWith("06_")) {
            if (role == "lord" || role == "renegade")
                role = "leader";
            else
                role = "guard";
        } else if (ServerInfo.GameMode == "04_1v3") {
            int seat = player->getSeat();
            switch (seat) {
            case 1:
                role = "lvbu";
                break;
            case 2:
                role = "vanguard";
                break;
            case 3:
                role = "mainstay";
                break;
            case 4:
                role = "general";
                break;
            }
        } else if (ServerInfo.GameMode == "02_1v1") {
            if (role == "lord")
                role = "defensive";
            else
                role = "offensive";
        }
        item->setText(Sanguosha->translate(role));

        if (!player->isAlive())
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
        table->setItem(i, 3, item);

        item = new QTableWidgetItem;
        item->setText(QString::number(player->getMark("Global_TurnCount")));
        table->setItem(i, 4, item);

        PlayerRecordStruct *rec = record_map.value(player->objectName());
        item = new QTableWidgetItem;
        item->setText(QString::number(rec->m_recover));
        table->setItem(i, 5, item);

        item = new QTableWidgetItem;
        item->setText(QString::number(rec->m_damage));
        table->setItem(i, 6, item);

        item = new QTableWidgetItem;
        item->setText(QString::number(rec->m_damaged));
        table->setItem(i, 7, item);

        item = new QTableWidgetItem;
        item->setText(QString::number(rec->m_kill));
        table->setItem(i, 8, item);

        item = new QTableWidgetItem;
        QString handcards = QString::fromUtf8(QByteArray::fromBase64(player->property("last_handcards").toString().toLatin1()));
        handcards.replace("<img src='image/system/log/spade.png' height = 12/>", tr("Spade"));
        handcards.replace("<img src='image/system/log/heart.png' height = 12/>", tr("Heart"));
        handcards.replace("<img src='image/system/log/club.png' height = 12/>", tr("Club"));
        handcards.replace("<img src='image/system/log/diamond.png' height = 12/>", tr("Diamond"));
        item->setText(handcards);
        table->setItem(i, 9, item);
    }

    for (int i = 2; i <= 10; i++)
        table->resizeColumnToContents(i);
}

void RoomScene::killPlayer(const QString &who)
{
    const General *general = nullptr;
    m_roomMutex.lock();

    // A watched seat stays watched after death: his generals are face up by now, and
    // the panel is exactly what a spectator wants to read. Paint the death on the
    // dashboard instead of dropping back to our own seat.
    const bool watchingVictim = (m_perspectiveSource == PerspectiveSourceSpectate && who == m_perspectiveTargetName);

    ClientPlayer *player = ClientInstance->getPlayer(who);
    if (player != nullptr) {
        PlayerCardContainer *container = (PlayerCardContainer *)_getGenericCardContainer(Player::PlaceHand, player);
        if (container != nullptr)
            container->stopHuaShen();
    }

    // While we borrow somebody else's dashboard our own card sits in his seat, so
    // our death belongs there: the borrowed panel still shows a living player and
    // has no death icon to reveal.
    if (watchingVictim) {
        dashboard->killPlayer();
        // Dashboard::killPlayer does not shade the panel (only the base class does), so a
        // watched seat used to stay bright after death while every other card went grey.
        dashboard->setDeathColor();
        dashboard->update();
        general = dashboardPlayer() != nullptr ? dashboardPlayer()->getGeneral() : nullptr;
    } else if (who == Self->objectName() && dashboardPlayer() == Self) {
        dashboard->killPlayer();
        dashboard->update();
        general = Self->getGeneral();
        item2player.remove(dashboard);
        if (ServerInfo.GameMode == "02_1v1" && general != nullptr)
            self_box->killPlayer(general->objectName());
    } else {
        Photo *photo = name2photo.value(who, nullptr);
        if (photo != nullptr && photo->getPlayer() != nullptr) {
            photo->killPlayer();
            photo->setFrame(Photo::S_FRAME_NO_FRAME);
            photo->update();
            item2player.remove(photo);
            general = photo->getPlayer()->getGeneral();
            if (ServerInfo.GameMode == "02_1v1" && general != nullptr)
                enemy_box->killPlayer(general->objectName());
        }
    }

    if (Config.EnableEffects && Config.EnableLastWord && !Self->hasFlag("marshalling") && general != nullptr)
        general->lastWord();
    m_roomMutex.unlock();
}

void RoomScene::revivePlayer(const QString &who)
{
    // Exit perspective view when local player is revived (only for spectate mode)
    if (m_perspectiveSource == PerspectiveSourceSpectate && who == Self->objectName())
        exitPerspectiveView();

    if (who == Self->objectName()) {
        dashboard->revivePlayer();
        item2player.insert(dashboard, Self);
        updateSkillButtons();
    } else {
        Photo *photo = name2photo.value(who, nullptr);
        if (photo != nullptr && photo->getPlayer() != nullptr) {
            photo->revivePlayer();
            item2player.insert(photo, photo->getPlayer());
        }
    }
}

void RoomScene::setDashboardShadow(const QString &who)
{
    // The panel we are looking at carries that player's death shade, borrowed or not:
    // while watching a dead seat the card has to read as dead instead of alive.
    if (dashboardPlayer() == nullptr || dashboardPlayer()->objectName() != who)
        return;
    dashboard->setDeathColor();
}

void RoomScene::takeAmazingGrace(ClientPlayer *taker, int card_id, bool move_cards)
{
    QList<int> card_ids;
    card_ids.append(card_id);
    m_tablePile->clear();

    card_container->m_currentPlayer = taker;
    CardItem *copy = card_container->removeCardItems(card_ids, Player::PlaceHand).first();
    if (copy == nullptr)
        return;

    QList<CardItem *> items;
    items << copy;

    if (taker != nullptr) {
        GenericCardContainer *container = _getGenericCardContainer(Player::PlaceHand, taker);
        bringToFront(container);
        if (move_cards) {
            QString type = "$TakeAG";
            QString from_general = taker->objectName();
            QString card_str = QString::number(card_id);
            log_box->appendLog(type, from_general, QStringList(), card_str);
            CardsMoveStruct move;
            move.card_ids.append(card_id);
            move.from_place = Player::PlaceWuGu;
            move.to_place = Player::PlaceHand;
            move.to = taker;
            container->addCardItems(items, move);
        } else {
            delete copy;
        }
    } else
        delete copy;
}

void RoomScene::showCard(const QString &player_name, int card_id)
{
    QList<int> card_ids;
    card_ids << card_id;
    const ClientPlayer *player = ClientInstance->getPlayer(player_name);

    GenericCardContainer *container = _getGenericCardContainer(Player::PlaceHand, (Player *)player);
    QList<CardItem *> card_items = container->cloneCardItems(card_ids);
    CardMoveReason reason(CardMoveReason::S_REASON_DEMONSTRATE, player->objectName());
    bringToFront(m_tablePile);
    CardsMoveStruct move;
    move.from_place = Player::PlaceHand;
    move.to_place = Player::PlaceTable;
    move.reason = reason;

    QString playerName = Sanguosha->translate(player->getFootnoteName());
    card_items[0]->setFootnote(tr("shown handcard %1").arg(playerName));
    m_tablePile->addCardItems(card_items, move);

    QString card_str = QString::number(card_id);
    log_box->appendLog("$ShowCard", player->objectName(), QStringList(), card_str);
}

void RoomScene::chooseSkillButton()
{
    QList<QSanSkillButton *> enabled_buttons;
    foreach (QSanSkillButton *btn, m_skillButtons) {
        if (btn->isEnabled())
            enabled_buttons << btn;
    }

    if (enabled_buttons.isEmpty())
        return;

    QDialog *dialog = new QDialog(main_window);
    dialog->setWindowTitle(tr("Select skill"));

    QVBoxLayout *layout = new QVBoxLayout;

    foreach (QSanSkillButton *btn, enabled_buttons) {
        Q_ASSERT(btn->getSkill());
        CommandLinkDoubleClickButton *button = new CommandLinkDoubleClickButton(Sanguosha->translate(btn->getSkill()->objectName()));
        connect(button, SIGNAL(double_clicked()), btn, SLOT(click()));
        connect(button, SIGNAL(double_clicked()), dialog, SLOT(accept()));
        layout->addWidget(button);
    }

    dialog->setLayout(layout);
    dialog->exec();
}

void RoomScene::attachSkill(const QString &skill_name, bool from_left)
{
    const Skill *skill = Sanguosha->getSkill(skill_name);
    if (skill != nullptr)
        addSkillButton(skill, from_left);
}

void RoomScene::detachSkill(const QString &skill_name, bool head)
{
    // for all the skills has a ViewAsSkill Effect { Client::setMark(const Json::Value &) }
    // this is a DIRTY HACK!!! for we should prevent the ViewAsSkill button been removed temporily by duanchang
    if (Self != nullptr && Self->getMark("ViewAsSkill_" + skill_name + "Effect") > 0) {
        Self->addMark("ViewAsSkill_" + skill_name + "Lost", 1);
    } else {
        QSanSkillButton *btn = dashboard->removeSkillButton(skill_name, head);
        if (btn == nullptr)
            return; //be care LordSkill
        m_skillButtons.removeAll(btn);
        btn->deleteLater();
    }
}

void RoomScene::viewDistance()
{
    DistanceViewDialog *dialog = new DistanceViewDialog(main_window);
    dialog->show();
}

void RoomScene::speak()
{
    bool broadcast = true;
    QString text = chat_edit->text();
    if (text == ".StartBgMusic") {
        broadcast = false;
        Config.EnableBgMusic = true;
        Config.setValue("EnableBgMusic", true);
#ifdef AUDIO_SUPPORT
        Audio::stopBGM();
        QString bgmusic_path = Config.value("BackgroundMusic", "audio/title/main.ogg").toString();
        Audio::playBGM(bgmusic_path);
        Audio::setBGMVolume(Config.BGMVolume);
#endif
    } else if (text.startsWith(".StartBgMusic=")) {
        broadcast = false;
        Config.EnableBgMusic = true;
        Config.setValue("EnableBgMusic", true);
        QString path = text.mid(14);
        if (path.startsWith("|")) {
            path = path.mid(1);
            Config.setValue("BackgroundMusic", path);
        }
#ifdef AUDIO_SUPPORT
        Audio::stopBGM();
        Audio::playBGM(path);
        Audio::setBGMVolume(Config.BGMVolume);
#endif
    } else if (text == ".StopBgMusic") {
        broadcast = false;
        Config.EnableBgMusic = false;
        Config.setValue("EnableBgMusic", false);
#ifdef AUDIO_SUPPORT
        Audio::stopBGM();
#endif
    }
    if (broadcast) {
        if (game_started && ServerInfo.DisableChat)
            chat_box->append(tr("This room does not allow chatting!"));
        else
            ClientInstance->speakToServer(text);
    } else {
        QString title;
        if (Self != nullptr) {
            title = Self->getGeneralName();
            title = Sanguosha->translate(title);
            title.append(QString("(%1)").arg(Self->screenName()));
            title = QString("<b>%1</b>").arg(title);
        }
        QString line = tr("<font color='%1'>[%2] said: %3 </font>").arg(Config.TextEditColor.name()).arg(title).arg(text);
        appendChatBox(QString("<p style=\"margin:3px 2px;\">%1</p>").arg(line));
    }
    chat_edit->clear();
}

void RoomScene::fillCards(const QList<int> &card_ids, const QList<int> &disabled_ids, const QList<int> &shownHandcard_ids)
{
    bringToFront(card_container);
    card_container->fillCards(card_ids, disabled_ids, shownHandcard_ids);
    card_container->show();
}

void RoomScene::doGongxin(const QList<int> &card_ids, bool enable_heart, const QList<int> &enabled_ids, const QList<int> &shownHandcard_ids)
{
    fillCards(card_ids, QList<int>(), shownHandcard_ids);
    if (enable_heart)
        card_container->startGongxin(enabled_ids);
    else
        card_container->addCloseButton();
}

void RoomScene::showOwnerButtons(bool owner)
{
    if ((add_robot != nullptr) && (fill_robots != nullptr) && !game_started && ServerInfo.EnableAI) {
        add_robot->setVisible(owner);
        fill_robots->setVisible(owner);
    }
}

void RoomScene::showPlayerCards()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (action == nullptr)
        return;

    QStringList names = action->data().toString().split(".");
    const QString &player_name = names.first();
    if (names.length() > 1) {
        const ClientPlayer *player = ClientInstance->getPlayer(player_name);
        if (player == nullptr)
            return;

        const QString &pile_name = names.last();
        QList<const Card *> cards;
        foreach (int id, player->getPile(pile_name)) {
            const Card *card = Sanguosha->getEngineCard(id);
            if (card != nullptr)
                cards << card;
        }

        CardOverview *overview = new CardOverview;
        overview->setWindowTitle(QString("%1 %2").arg(ClientInstance->getPlayerName(player_name)).arg(Sanguosha->translate(pile_name)));
        overview->loadFromList(cards);
        overview->show();
    } else {
        showKnownHandCards(player_name);
    }
}

// Shared by the miscellaneous menu and by right-clicking a teammate's portrait.
void RoomScene::showKnownHandCards(const QString &player_name)
{
    const ClientPlayer *player = ClientInstance->getPlayer(player_name);
    if (player == nullptr)
        return;

    QList<const Card *> cards;
    foreach (const Card *card, player->getHandcards()) {
        const Card *engine_card = Sanguosha->getEngineCard(card->getId());
        if (engine_card != nullptr)
            cards << engine_card;
    }

    CardOverview *overview = new CardOverview;
    overview->setWindowTitle(QString("%1 %2").arg(ClientInstance->getPlayerName(player_name)).arg(tr("Known cards")));
    overview->loadFromList(cards);
    overview->show();
}

// A shared hand is worth reading card by card, so it is laid out on the table the way a
// viewed pile is, and the container's own close button dismisses it.
void RoomScene::showTeamHandPile(const QString &player_name)
{
    const ClientPlayer *player = ClientInstance->getPlayer(player_name);
    if (player == nullptr)
        return;

    QList<int> card_ids;
    foreach (const Card *card, player->getHandcards()) {
        const Card *engine_card = Sanguosha->getEngineCard(card->getId());
        if (engine_card != nullptr)
            card_ids << engine_card->getId();
    }

    if (card_ids.isEmpty()) {
        hidePile();
        return;
    }

    pileContainer->clear();
    bringToFront(pileContainer);
    pileContainer->setObjectName("team_hand");
    pileContainer->fillCards(card_ids);
    pileContainer->setPos(m_tableCenterPos - QPointF(pileContainer->boundingRect().width() / 2, pileContainer->boundingRect().height() / 2));
    pileContainer->show();
    pileContainer->addCloseButton();
}

void RoomScene::showTeamHandCards()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (action != nullptr)
        showTeamHandPile(action->data().toString());
}

void RoomScene::showPile(const QList<int> &card_ids, const QString &name, const ClientPlayer *target)
{
    pileContainer->clear();
    bringToFront(pileContainer);
    pileContainer->setObjectName(name);
    if (name == "huashencard" && target->ownSkill("anyun")) { //target->hasSkill("anyun", true)
        QStringList huashens = target->getHiddenGenerals();
        QList<CardItem *> generals;
        foreach (QString arg, huashens) {
            CardItem *item = new CardItem(arg);
            addItem(item);
            item->setParentItem(pileContainer);
            generals.append(item);
        }
        pileContainer->fillGeneralCards(generals);
    } else {
        if (name == "zhenli") {
            QList<Card *> zhenlis;
            foreach (int id, card_ids) {
                zhenlis << Sanguosha->getCard(id);
            }
            std::sort(zhenlis.begin(), zhenlis.end(), Card::CompareByNumber);
            QList<int> zhenids;
            foreach (Card *c, zhenlis)
                zhenids << c->getId();
            pileContainer->fillCards(zhenids);
        } else
            pileContainer->fillCards(card_ids);
    }
    pileContainer->setPos(m_tableCenterPos - QPointF(pileContainer->boundingRect().width() / 2, pileContainer->boundingRect().height() / 2));
    pileContainer->show();
}

QString RoomScene::getCurrentShownPileName()
{
    if (pileContainer->isVisible())
        return pileContainer->objectName();
    else
        return nullptr;
}

void RoomScene::hidePile()
{
    pileContainer->clear();
}

KOFOrderBox::KOFOrderBox(bool self, QGraphicsScene *scene)
{
    QString basename = self ? "self" : "enemy";
    QString path = QString("image/system/1v1/%1.png").arg(basename);
    setPixmap(QPixmap(path));
    scene->addItem(this);

    for (int i = 0; i < 3; i++) {
        avatars[i] = new QSanSelectableItem;
        avatars[i]->load("image/system/1v1/unknown.png", QSize(122, 50));
        avatars[i]->setParentItem(this);
        avatars[i]->setPos(5, 23 + (62 * i));
        avatars[i]->setObjectName("unknown");
    }

    revealed = 0;
}

void KOFOrderBox::revealGeneral(const QString &name)
{
    if (revealed < 3) {
        avatars[revealed]->setPixmap(G_ROOM_SKIN.getGeneralPixmap(name, QSanRoomSkin::S_GENERAL_ICON_SIZE_KOF, false));
        avatars[revealed]->setObjectName(name);
        const General *general = Sanguosha->getGeneral(name);
        if (general != nullptr)
            avatars[revealed]->setToolTip(general->getSkillDescription(true));
        revealed++;
    }
}

void KOFOrderBox::killPlayer(const QString &general_name)
{
    for (int i = 0; i < revealed; i++) {
        QSanSelectableItem *avatar = avatars[i];
        if (avatar->isEnabled() && avatar->objectName() == general_name) {
            QPixmap pixmap("image/system/death/unknown.png");
            QGraphicsPixmapItem *death = new QGraphicsPixmapItem(pixmap, avatar);
            death->setScale(0.5);
            death->moveBy(15, 0);
            avatar->makeGray();
            avatar->setEnabled(false);

            return;
        }
    }
}

void RoomScene::onGameStart()
{
#ifdef AUDIO_SUPPORT
    Audio::stopBGM();
#endif
    if (ClientInstance->getReplayer() != nullptr && (m_chooseGeneralBox != nullptr))
        m_chooseGeneralBox->clear();

    main_window->activateWindow();
    if (Config.GameMode.contains("_mini_")) {
        QString id = Config.GameMode;
        id.replace("_mini_", "");
        _m_currentStage = id.toInt();
    } else if (ServerInfo.GameMode == "06_3v3" || ServerInfo.GameMode == "06_XMode" || ServerInfo.GameMode == "02_1v1") {
        chat_widget->show();
        log_box->show();

        if ((self_box != nullptr) && (enemy_box != nullptr)) {
            self_box->show();
            enemy_box->show();
        }
    }

    if (control_panel != nullptr)
        control_panel->hide();

    if (!Self->hasFlag("marshalling"))
        log_box->append(QString(tr("<font color='%1'>---------- Game Start ----------</font>").arg(Config.TextEditColor.name())));

    trust_button->setEnabled(true);

#ifdef AUDIO_SUPPORT
    setLordBGM();
#endif

    setLordBackdrop();
    game_started = true;

    if (isHegemonyGameMode(ServerInfo.GameMode)) {
        dashboard->refresh();
        dashboard->showSeat();
        foreach (Photo *photo, photos)
            photo->showSeat();
    }
}

void RoomScene::freeze()
{
    if (m_isPerspectiveSwitched)
        exitPerspectiveView();

    dashboard->setEnabled(false);
    dashboard->stopHuaShen();
    foreach (Photo *photo, photos) {
        photo->hideProgressBar();
        photo->stopHuaShen();
        photo->setEnabled(false);
    }
    item2player.clear();
    chat_edit->setEnabled(false);
#ifdef AUDIO_SUPPORT
    Audio::stopBGM();
#endif
    dashboard->hideProgressBar();
    main_window->setStatusBar(nullptr);
}

void RoomScene::_cancelAllFocus()
{
    foreach (Photo *photo, photos) {
        photo->hideProgressBar();
        if (photo->getPlayer()->getPhase() == Player::NotActive)
            photo->setFrame(Photo::S_FRAME_NO_FRAME);
    }
}

void RoomScene::moveFocus(const QStringList &players, Countdown countdown)
{
    _cancelAllFocus();
    foreach (QString player, players) {
        Photo *photo = name2photo.value(player, nullptr);
        if (photo == nullptr) {
            Q_ASSERT(player == Self->objectName() || player == dashboardPlayer()->objectName());
            continue;
        }

        if (ServerInfo.OperationTimeout > 0)
            photo->showProgressBar(countdown);
        else if (photo->getPlayer()->getPhase() == Player::NotActive)
            photo->setFrame(Photo::S_FRAME_RESPONDING);
    }
}

void RoomScene::setEmotion(const QString &who, const QString &emotion)
{
    bool permanent = false;
    if (emotion == "question" || emotion == "no-question")
        permanent = true;
    setEmotion(who, emotion, permanent);
}

void RoomScene::setEmotion(const QString &who, const QString &emotion, bool permanent)
{
    if (emotion.startsWith("weapon/") || emotion.startsWith("armor/") || emotion.startsWith("treasure/")) {
        if (Config.value("NoEquipAnim", false).toBool())
            return;
        QString name = emotion.split("/").last();
        Sanguosha->playAudioEffect(G_ROOM_SKIN.getPlayerAudioEffectPath(name, QString("equip"), -1));
    }
    Photo *photo = name2photo.value(who, nullptr);
    if (photo != nullptr) {
        photo->setEmotion(emotion, permanent);
    } else {
        PixmapAnimation *pma = PixmapAnimation::GetPixmapAnimation(dashboard, emotion);
        if (pma != nullptr) {
            pma->moveBy(0, -dashboard->boundingRect().height() / 1.5);
            pma->setZValue(20002.0);
        }
    }
}

void RoomScene::showSkillInvocation(const QString &who, const QString &skill_name)
{
    const ClientPlayer *player = ClientInstance->findChild<const ClientPlayer *>(who);
    //for hegemony gamemode: invoke hidden skill before showskill
    QStringList skills = Sanguosha->getSkillNames();
    if (skill_name == "GameRule_AskForGeneralShowHead" || skill_name == "GameRule_AskForGeneralShowDeputy")
        return;
    if (!isHegemonyGameMode(ServerInfo.GameMode) && !player->hasSkill(skill_name) && !player->hasEquipSkill(skill_name))
        return;
    else if (isHegemonyGameMode(ServerInfo.GameMode) && !skills.contains(skill_name) && !player->hasEquipSkill(skill_name))
        return;

    QString type = "#InvokeSkill";
    QString from_general = player->objectName();
    const QString &arg = skill_name;
    log_box->appendLog(type, from_general, QStringList(), QString(), arg);
}

void RoomScene::removeLightBox()
{
    LightboxAnimation *lightbox = qobject_cast<LightboxAnimation *>(sender());
    if (lightbox != nullptr) {
        removeItem(lightbox);
        lightbox->deleteLater();
        return;
    }

    PixmapAnimation *pma = qobject_cast<PixmapAnimation *>(sender());
    if (pma != nullptr) {
        // anim= case: pma is child of a QGraphicsRectItem lightbox.
        // pma already has its own deleteLater from GetPixmapAnimation.
        QGraphicsItem *parent = pma->parentItem();
        if (parent != nullptr) {
            pma->setParentItem(nullptr);
            removeItem(parent);
            delete parent;
        }
        return;
    }

    // image= / text= cases: sender is QPropertyAnimation, target is child of lightbox
    QPropertyAnimation *animation = qobject_cast<QPropertyAnimation *>(sender());
    if (animation == nullptr)
        return;
    QGraphicsObject *target = qobject_cast<QGraphicsObject *>(animation->targetObject());
    if (target == nullptr || target->parentItem() == nullptr)
        return;

    QGraphicsItem *parent = target->parentItem();
    target->setParentItem(nullptr);
    removeItem(parent);
    delete parent;
    // image= targets already have deleteLater; text= targets don't - deleteLater is safe for both
    target->deleteLater();
}

QGraphicsObject *RoomScene::getAnimationObject(const QString &name) const
{
    if (name == dashboardPlayer()->objectName())
        return dashboard;
    else
        return name2photo.value(name);
}

void RoomScene::clearPerspectiveSensitiveAnimations()
{
    foreach (QGraphicsItem *item, items()) {
        // Skip items already removed from scene by a prior removeItem(parent)
        if (item->scene() != this)
            continue;

        bool shouldClear = item->data(S_DATA_PERSPECTIVE_ANIMATION).toBool();
        if (!shouldClear)
            shouldClear = dynamic_cast<IndicatorItem *>(item) != nullptr;

        if (!shouldClear)
            continue;

        removeItem(item);
        QGraphicsObject *object = item->toGraphicsObject();
        if (object != nullptr)
            object->deleteLater();
        else
            delete item;
    }
}

void RoomScene::doMovingAnimation(const QString &name, const QStringList &args)
{
    QSanSelectableItem *item = new QSanSelectableItem(QString("image/system/animation/%1.png").arg(name));
    item->setData(S_DATA_PERSPECTIVE_ANIMATION, true);
    item->setZValue(10086.0);
    addItem(item);

    QGraphicsObject *fromItem = getAnimationObject(args.at(0));
    QGraphicsObject *toItem = getAnimationObject(args.at(1));

    if (fromItem == nullptr || toItem == nullptr) {
        delete item;
        return;
    }

    QPointF from = fromItem->scenePos();
    QPointF to = toItem->scenePos();
    if (fromItem == dashboard)
        from.setX(fromItem->boundingRect().width() / 2);
    if (toItem == dashboard)
        to.setX(toItem->boundingRect().width() / 2);

    QSequentialAnimationGroup *group = new QSequentialAnimationGroup;

    QPropertyAnimation *move = new QPropertyAnimation(item, "pos");
    move->setStartValue(from);
    move->setEndValue(to);
    move->setDuration(1000);

    QPropertyAnimation *disappear = new QPropertyAnimation(item, "opacity");
    disappear->setEndValue(0.0);
    disappear->setDuration(1000);

    group->addAnimation(move);
    group->addAnimation(disappear);

    group->start(QAbstractAnimation::DeleteWhenStopped);
    connect(group, SIGNAL(finished()), item, SLOT(deleteLater()));
}

void RoomScene::doAppearingAnimation(const QString &name, const QStringList &args)
{
    QSanSelectableItem *item = new QSanSelectableItem(QString("image/system/animation/%1.png").arg(name));
    item->setData(S_DATA_PERSPECTIVE_ANIMATION, true);
    addItem(item);

    QPointF from = getAnimationObject(args.at(0))->scenePos();
    item->setPos(from);

    QPropertyAnimation *disappear = new QPropertyAnimation(item, "opacity");
    disappear->setEndValue(0.0);
    disappear->setDuration(1000);

    disappear->start(QAbstractAnimation::DeleteWhenStopped);
    connect(disappear, SIGNAL(finished()), item, SLOT(deleteLater()));
}

void RoomScene::doLightboxAnimation(const QString & /*unused*/, const QStringList &args)
{
    QString word = args.first();
    bool reset_size = word.startsWith("_mini_");
    word = Sanguosha->translate(word);

    QRect rect = main_window->rect();

    if (word.startsWith("image=")) {
        QGraphicsRectItem *lightbox = addRect(rect);

        lightbox->setBrush(QColor(32, 32, 32, 204));
        lightbox->setZValue(20001.0);

        QSanSelectableItem *line = new QSanSelectableItem(word.mid(6));
        addItem(line);

        QRectF line_rect = line->boundingRect();
        line->setParentItem(lightbox);
        line->setPos(m_tableCenterPos - line_rect.center());

        QPropertyAnimation *appear = new QPropertyAnimation(line, "opacity");
        appear->setStartValue(0.0);
        appear->setKeyValueAt(0.7, 1.0);
        appear->setEndValue(0.0);

        int duration = args.value(1, "2000").toInt();
        appear->setDuration(duration);

        appear->start(QAbstractAnimation::DeleteWhenStopped);

        connect(appear, SIGNAL(finished()), line, SLOT(deleteLater()));
        connect(appear, SIGNAL(finished()), this, SLOT(removeLightBox()));
    } else if (word.startsWith("anim=")) {
        QGraphicsRectItem *lightbox = addRect(rect);

        lightbox->setBrush(QColor(32, 32, 32, 204));
        lightbox->setZValue(20001.0);

        PixmapAnimation *pma = PixmapAnimation::GetPixmapAnimation(lightbox, word.mid(5));
        if (pma != nullptr) {
            pma->setZValue(20002.0);
            pma->moveBy(-sceneRect().width() * _m_roomLayout->m_infoPlaneWidthPercentage / 2, 0);
            connect(pma, SIGNAL(finished()), this, SLOT(removeLightBox()));
        }
    } else if (word.startsWith("skill=")) {
        QStringList l = word.mid(6).split(":");
        LightboxAnimation *animation = new LightboxAnimation(l.first(), l.last(), rect);
        animation->setZValue(20001.0);
        addItem(animation);
        connect(animation, &LightboxAnimation::finished, this, &RoomScene::removeLightBox);
    } else {
        QGraphicsRectItem *lightbox = addRect(rect);

        lightbox->setBrush(QColor(32, 32, 32, 204));
        lightbox->setZValue(20001.0);

        QFont font = Config.BigFont;
        if (reset_size)
            font.setPixelSize(100);
        QGraphicsTextItem *line = addText(word, font);
        line->setDefaultTextColor(Qt::white);

        QRectF line_rect = line->boundingRect();
        line->setParentItem(lightbox);
        line->setPos(m_tableCenterPos - line_rect.center());

        QPropertyAnimation *appear = new QPropertyAnimation(line, "opacity");
        appear->setStartValue(0.0);
        appear->setKeyValueAt(0.7, 1.0);
        appear->setEndValue(0.0);

        int duration = args.value(1, "2000").toInt();
        appear->setDuration(duration);

        appear->start(QAbstractAnimation::DeleteWhenStopped);

        connect(appear, SIGNAL(finished()), this, SLOT(removeLightBox()));
    }
}

void RoomScene::doHuashen(const QString & /*unused*/, const QStringList &args)
{
    Q_ASSERT(args.length() >= 2);

    QStringList hargs = args;
    QString name = hargs.first();
    hargs.removeOne(name);
    hargs = hargs.first().split(":");
    ClientPlayer *player = ClientInstance->getPlayer(name);
    bool owner = (hargs.first() != "unknown");

    QVariantList huashen_list;
    if (owner)
        huashen_list = Self->tag["Huashens"].toList();
    QList<CardItem *> generals;

    foreach (QString arg, hargs) {
        if (owner)
            huashen_list << arg;
        CardItem *item = new CardItem(arg);
        item->setPos(m_tableCenterPos);
        addItem(item);
        generals.append(item);
    }
    CardsMoveStruct move;
    move.to = player;
    move.from_place = Player::DrawPile;
    move.to_place = Player::PlaceSpecial;
    move.to_pile_name = "huashen";

    GenericCardContainer *container = _getGenericCardContainer(Player::PlaceHand, player);
    container->addCardItems(generals, move);

    if (owner)
        Self->tag["Huashens"] = huashen_list;
}

void RoomScene::showIndicator(const QString &from, const QString &to)
{
    if (Config.value("NoIndicator", false).toBool())
        return;

    QGraphicsObject *obj1 = getAnimationObject(from);
    QGraphicsObject *obj2 = getAnimationObject(to);

    if (obj1 == nullptr || obj2 == nullptr || obj1 == obj2)
        return;

    QPointF start = obj1->sceneBoundingRect().center();
    QPointF finish = obj2->sceneBoundingRect().center();

    IndicatorItem *indicator = new IndicatorItem(start, finish, ClientInstance->getPlayer(from));

    qreal x = qMin(start.x(), finish.x());
    qreal y = qMin(start.y(), finish.y());
    indicator->setPos(x, y);
    indicator->setZValue(30000.0);

    addItem(indicator);
    indicator->doAnimation();
}

void RoomScene::doIndicate(const QString & /*unused*/, const QStringList &args)
{
    showIndicator(args.first(), args.last());
}

void RoomScene::doBattleArray(const QString & /*unused*/, const QStringList &args)
{
    QStringList names = args.last().split("+");
    if (names.contains(dashboardPlayer()->objectName()))
        dashboard->playBattleArrayAnimations();
    foreach (Photo *p, photos) {
        const ClientPlayer *target = p->getPlayer();
        if (names.contains(target->objectName()))
            p->playBattleArrayAnimations();
    }
}

void RoomScene::doAnimation(int name, const QStringList &args)
{
    static QMap<AnimateType, AnimationFunc> map;
    if (map.isEmpty()) {
        map[S_ANIMATE_NULLIFICATION] = &RoomScene::doMovingAnimation;

        map[S_ANIMATE_FIRE] = &RoomScene::doAppearingAnimation;
        map[S_ANIMATE_LIGHTNING] = &RoomScene::doAppearingAnimation;

        map[S_ANIMATE_LIGHTBOX] = &RoomScene::doLightboxAnimation;
        map[S_ANIMATE_HUASHEN] = &RoomScene::doHuashen;
        map[S_ANIMATE_INDICATE] = &RoomScene::doIndicate;
        map[S_ANIMATE_BATTLEARRAY] = &RoomScene::doBattleArray;
    }

    static QMap<AnimateType, QString> anim_name;
    if (anim_name.isEmpty()) {
        anim_name[S_ANIMATE_NULLIFICATION] = "nullification";

        anim_name[S_ANIMATE_FIRE] = "fire";
        anim_name[S_ANIMATE_LIGHTNING] = "lightning";

        anim_name[S_ANIMATE_LIGHTBOX] = "lightbox";
        anim_name[S_ANIMATE_HUASHEN] = "huashen";
        anim_name[S_ANIMATE_INDICATE] = "indicate";
        anim_name[S_ANIMATE_BATTLEARRAY] = "battlearray";
    }

    AnimationFunc func = map.value((AnimateType)name, nullptr);
    if (func != nullptr)
        (this->*func)(anim_name.value((AnimateType)name, QString()), args);
}

void RoomScene::showServerInformation()
{
    QDialog *dialog = new QDialog(main_window);
    dialog->setWindowTitle(tr("Server information"));

    QHBoxLayout *layout = new QHBoxLayout;
    ServerInfoWidget *widget = new ServerInfoWidget;
    widget->fill(ServerInfo, Config.HostAddress);
    layout->addWidget(widget);
    dialog->setLayout(layout);

    dialog->show();
}

void RoomScene::surrender()
{
    if (ClientInstance->getStatus() != Client::Playing) {
        QMessageBox::warning(main_window, tr("Warning"), tr("You can only initiate a surrender poll at your play phase!"));
        return;
    }

    QMessageBox::StandardButton button = QMessageBox::question(main_window, tr("Surrender"), tr("Are you sure to surrender ?"));
    if (button == QMessageBox::Ok || button == QMessageBox::Yes)
        ClientInstance->requestSurrender();
}

void RoomScene::fillGenerals1v1(const QStringList &names)
{
    int len = names.length() / 2;
    QString path = QString("image/system/1v1/select%1.png").arg(len == 5 ? QString() : "2");
    selector_box = new QSanSelectableItem(path, true);
    selector_box->setPos(m_tableCenterPos);
    selector_box->setFlag(QGraphicsItem::ItemIsMovable);
    addItem(selector_box);
    selector_box->setZValue(10000);

    const static int start_x = 42 + (G_COMMON_LAYOUT.m_cardNormalWidth / 2);
    const static int width = 86;
    const static int start_y = 59 + (G_COMMON_LAYOUT.m_cardNormalHeight / 2);
    const static int height = 121;

    foreach (QString name, names) {
        CardItem *item = new CardItem(name);
        item->setObjectName(name);
        general_items << item;
    }

    qShuffle(general_items);

    int n = names.length();
    double scaleRatio = 116.0 / G_COMMON_LAYOUT.m_cardNormalHeight;
    for (int i = 0; i < n; i++) {
        int row = 0;
        int column = 0;
        if (i < len) {
            row = 1;
            column = i;
        } else {
            row = 2;
            column = i - len;
        }

        CardItem *general_item = general_items.at(i);
        general_item->scaleSmoothly(scaleRatio);
        general_item->setParentItem(selector_box);
        general_item->setPos(start_x + (width * column), start_y + (height * row));
        general_item->setHomePos(general_item->pos());
        general_item->setAcceptedMouseButtons(Qt::LeftButton);
    }
}

void RoomScene::fillGenerals3v3(const QStringList &names)
{
    QString temperature;
    if (Self->getRole().startsWith("l"))
        temperature = "warm";
    else
        temperature = "cool";

    QString path = QString("image/system/3v3/select-%1.png").arg(temperature);
    selector_box = new QSanSelectableItem(path, true);
    selector_box->setFlag(QGraphicsItem::ItemIsMovable);
    addItem(selector_box);
    selector_box->setZValue(10000);
    selector_box->setPos(m_tableCenterPos);

    const static int start_x = 109;
    const static int width = 86;
    const static int row_y[4] = {150, 271, 394, 516};

    int n = names.length();
    double scaleRatio = 116.0 / G_COMMON_LAYOUT.m_cardNormalHeight;
    for (int i = 0; i < n; i++) {
        int row = 0;
        int column = 0;
        if (i < 8) {
            row = 1;
            column = i;
        } else {
            row = 2;
            column = i - 8;
        }

        CardItem *general_item = new CardItem(names.at(i));
        general_item->scaleSmoothly(scaleRatio);
        general_item->setParentItem(selector_box);
        general_item->setPos(start_x + (width * column), row_y[row]);
        general_item->setHomePos(general_item->pos());
        general_item->setObjectName(names.at(i));
        general_item->setAcceptedMouseButtons(Qt::LeftButton);

        general_items << general_item;
    }
}

void RoomScene::fillGenerals(const QStringList &names)
{
    if (ServerInfo.GameMode == "06_3v3")
        fillGenerals3v3(names);
    else if (ServerInfo.GameMode == "02_1v1")
        fillGenerals1v1(names);
}

void RoomScene::bringToFront(QGraphicsItem *front_item)
{
    m_zValueMutex.lock();
    if (_m_last_front_item != nullptr)
        _m_last_front_item->setZValue(_m_last_front_ZValue);
    _m_last_front_item = front_item;
    _m_last_front_ZValue = front_item->zValue();
    if ((pindian_box != nullptr) && front_item != pindian_box && pindian_box->isVisible()) {
        m_zValueMutex.unlock();
        bringToFront(pindian_box);
        m_zValueMutex.lock();
        front_item->setZValue(9999);
    } else {
        front_item->setZValue(10000);
    }
    m_zValueMutex.unlock();
}

void RoomScene::takeGeneral(const QString &who, const QString &name, const QString &rule)
{
    bool self_taken = false;
    if (who == "warm")
        self_taken = Self->getRole().startsWith("l");
    else
        self_taken = Self->getRole().startsWith("r");
    QList<CardItem *> *to_add = self_taken ? &down_generals : &up_generals;

    CardItem *general_item = nullptr;
    foreach (CardItem *item, general_items) {
        if (item->objectName() == name) {
            general_item = item;
            break;
        }
    }

    Q_ASSERT(general_item);

    general_item->disconnect(this);
    general_items.removeOne(general_item);
    to_add->append(general_item);

    int x = 0;
    int y = 0;
    if (ServerInfo.GameMode == "06_3v3") {
        x = 63 + ((to_add->length() - 1) * (148 - 62));
        y = self_taken ? 452 : 85;
    } else {
        x = 43 + ((to_add->length() - 1) * 86);
        y = self_taken ? 60 + (120 * 3) : 60;
    }
    x = x + (G_COMMON_LAYOUT.m_cardNormalWidth / 2);
    y = y + (G_COMMON_LAYOUT.m_cardNormalHeight / 2);
    general_item->setHomePos(QPointF(x, y));
    general_item->goBack(true);

    if (((ServerInfo.GameMode == "06_3v3" && Self->getRole() != "lord" && Self->getRole() != "renegade") || (ServerInfo.GameMode == "02_1v1" && rule == "OL"))
        && general_items.isEmpty()) {
        if (selector_box != nullptr) {
            selector_box->hide();
            delete selector_box;
            selector_box = nullptr;
        }
    }
}

void RoomScene::recoverGeneral(int index, const QString &name)
{
    QString obj_name = QString("x%1").arg(index);
    foreach (CardItem *item, general_items) {
        if (item->objectName() == obj_name) {
            item->changeGeneral(name);
            break;
        }
    }
}

void RoomScene::startGeneralSelection()
{
    foreach (CardItem *item, general_items) {
        item->setFlag(QGraphicsItem::ItemIsFocusable);
        connect(item, SIGNAL(double_clicked()), this, SLOT(selectGeneral()));
    }
}

void RoomScene::selectGeneral()
{
    CardItem *item = qobject_cast<CardItem *>(sender());
    if (item != nullptr) {
        ClientInstance->replyToServer(S_COMMAND_ASK_GENERAL, item->objectName());
        foreach (CardItem *item, general_items) {
            item->setFlag(QGraphicsItem::ItemIsFocusable, false);
            item->disconnect(this);
        }
        ClientInstance->setStatus(Client::NotActive);
    }
}

void RoomScene::changeGeneral(const QString &general)
{
    if ((to_change != nullptr) && (arrange_button != nullptr))
        to_change->changeGeneral(general);
}

void RoomScene::revealGeneral(bool self, const QString &general)
{
    if (self)
        self_box->revealGeneral(general);
    else
        enemy_box->revealGeneral(general);
}

void RoomScene::trust()
{
    if (Self->getState() != "trust")
        doCancelButton();
    ClientInstance->trust();
}

void RoomScene::skillInvalidityChange(ClientPlayer *player)
{
    if (player != Self)
        return;

    dashboard->updateSkillButton();
}

void RoomScene::startArrange(const QString &to_arrange)
{
    arrange_items.clear();
    QString mode;
    QList<QPointF> positions;
    if (ServerInfo.GameMode == "06_3v3") {
        mode = "3v3";
        positions << QPointF(279, 356) << QPointF(407, 356) << QPointF(535, 356);
    } else if (ServerInfo.GameMode == "02_1v1") {
        mode = "1v1";
        if (down_generals.length() == 5)
            positions << QPointF(130, 335) << QPointF(260, 335) << QPointF(390, 335);
        else
            positions << QPointF(173, 335) << QPointF(303, 335) << QPointF(433, 335);
    }

    if (ServerInfo.GameMode == "06_XMode") {
        QStringList arrangeList = to_arrange.split("+");
        if (arrangeList.length() == 5)
            positions << QPointF(130, 335) << QPointF(260, 335) << QPointF(390, 335);
        else
            positions << QPointF(173, 335) << QPointF(303, 335) << QPointF(433, 335);
        QString path = QString("image/system/XMode/arrange%1.png").arg((arrangeList.length() == 5) ? 1 : 2);
        selector_box = new QSanSelectableItem(path, true);
        selector_box->setFlag(QGraphicsItem::ItemIsMovable);
        selector_box->setPos(m_tableCenterPos);
        addItem(selector_box);
        selector_box->setZValue(10000);
    } else {
        QString suffix = (mode == "1v1" && down_generals.length() == 6) ? "2" : QString();
        QString path = QString("image/system/%1/arrange%2.png").arg(mode).arg(suffix);
        selector_box->load(path);
        selector_box->setPos(m_tableCenterPos);
    }

    if (ServerInfo.GameMode == "06_XMode") {
        Q_ASSERT(!to_arrange.isNull());
        down_generals.clear();
        foreach (QString name, to_arrange.split("+")) {
            CardItem *item = new CardItem(name);
            item->setObjectName(name);
            item->scaleSmoothly(116.0 / G_COMMON_LAYOUT.m_cardNormalHeight);
            item->setParentItem(selector_box);
            int x = 43 + (down_generals.length() * 86);
            int y = 60 + (120 * 3);
            x = x + (G_COMMON_LAYOUT.m_cardNormalWidth / 2);
            y = y + (G_COMMON_LAYOUT.m_cardNormalHeight / 2);
            item->setPos(x, y);
            item->setHomePos(QPointF(x, y));
            down_generals << item;
        }
    }
    foreach (CardItem *item, down_generals) {
        item->setFlag(QGraphicsItem::ItemIsFocusable);
        item->setAutoBack(false);
        connect(item, SIGNAL(released()), this, SLOT(toggleArrange()));
    }

    QRect rect(0, 0, 80, 120);

    foreach (QPointF pos, positions) {
        QGraphicsRectItem *rect_item = new QGraphicsRectItem(rect, selector_box);
        rect_item->setPos(pos);
        rect_item->setPen(Qt::NoPen);
        arrange_rects << rect_item;
    }

    arrange_button = new Button(tr("Complete"), 0.8);
    arrange_button->setParentItem(selector_box);
    arrange_button->setPos(600, 330);
    connect(arrange_button, SIGNAL(clicked()), this, SLOT(finishArrange()));
}

void RoomScene::toggleArrange()
{
    CardItem *item = qobject_cast<CardItem *>(sender());
    if (item == nullptr)
        return;

    QGraphicsItem *arrange_rect = nullptr;
    int index = -1;
    for (int i = 0; i < 3; i++) {
        QGraphicsItem *rect = arrange_rects.at(i);
        if (item->collidesWithItem(rect)) {
            arrange_rect = rect;
            index = i;
        }
    }

    if (arrange_rect == nullptr) {
        if (arrange_items.contains(item)) {
            arrange_items.removeOne(item);
            down_generals << item;
        }
    } else {
        arrange_items.removeOne(item);
        down_generals.removeOne(item);
        arrange_items.insert(index, item);
    }

    int n = qMin(arrange_items.length(), 3);
    for (int i = 0; i < n; i++) {
        QPointF pos = arrange_rects.at(i)->pos();
        CardItem *item = arrange_items.at(i);
        item->setHomePos(pos);
        item->goBack(true);
    }

    while (arrange_items.length() > 3) {
        CardItem *last = arrange_items.takeLast();
        down_generals << last;
    }

    for (int i = 0; i < down_generals.length(); i++) {
        QPointF pos;
        if (ServerInfo.GameMode == "06_3v3")
            pos = QPointF(65 + (G_COMMON_LAYOUT.m_cardNormalWidth / 2) + (i * 86), 452 + (G_COMMON_LAYOUT.m_cardNormalHeight / 2));
        else
            pos = QPointF(43 + (G_COMMON_LAYOUT.m_cardNormalWidth / 2) + (i * 86), 60 + (G_COMMON_LAYOUT.m_cardNormalHeight / 2) + (3 * 120));
        CardItem *item = down_generals.at(i);
        item->setHomePos(pos);
        item->goBack(true);
    }
}

void RoomScene::finishArrange()
{
    if (arrange_items.length() != 3)
        return;

    arrange_button->deleteLater();
    arrange_button = nullptr;

    QStringList names;
    foreach (CardItem *item, arrange_items)
        names << item->objectName();

    if (selector_box != nullptr) {
        selector_box->deleteLater();
        selector_box = nullptr;
    }
    arrange_rects.clear();

    ClientInstance->replyToServer(S_COMMAND_ARRANGE_GENERAL, JsonUtils::toJsonArray(names));
    ClientInstance->setStatus(Client::NotActive);
}

void RoomScene::showPindianBox(const QString &from_name, int from_id, const QString &to_name, int to_id, const QString &reason)
{
    pindian_box->setOpacity(0.0);
    pindian_box->setPos(m_tableCenterPos);
    if (!reason.isEmpty())
        pindian_box->setTitle(Sanguosha->translate(reason));
    else
        pindian_box->setTitle(tr("pindian"));

    if (pindian_from_card != nullptr) {
        delete pindian_from_card;
        pindian_from_card = nullptr;
    }
    if (pindian_to_card != nullptr) {
        delete pindian_to_card;
        pindian_to_card = nullptr;
    }

    pindian_from_card = new CardItem(Sanguosha->getCard(from_id));
    pindian_from_card->setParentItem(pindian_box);
    pindian_from_card->setPos(QPointF(28 + (pindian_from_card->boundingRect().width() / 2), 44 + (pindian_from_card->boundingRect().height() / 2)));
    pindian_from_card->setFlag(QGraphicsItem::ItemIsMovable, false);
    pindian_from_card->setHomePos(pindian_from_card->pos());
    pindian_from_card->setFootnote(ClientInstance->getPlayerName(from_name));

    pindian_to_card = new CardItem(Sanguosha->getCard(to_id));
    pindian_to_card->setParentItem(pindian_box);
    pindian_to_card->setPos(QPointF(126 + (pindian_to_card->boundingRect().width() / 2), 44 + (pindian_to_card->boundingRect().height() / 2)));
    pindian_to_card->setFlag(QGraphicsItem::ItemIsMovable, false);
    pindian_to_card->setHomePos(pindian_to_card->pos());
    pindian_to_card->setFootnote(ClientInstance->getPlayerName(to_name));

    bringToFront(pindian_box);
    pindian_box->appear();
    QTimer::singleShot(500, this, SLOT(doPindianAnimation()));
}

void RoomScene::doPindianAnimation()
{
    if (!pindian_box->isVisible() || (pindian_from_card == nullptr) || (pindian_to_card == nullptr))
        return;

    QString emotion = pindian_success ? "success" : "no-success";
    PixmapAnimation *pma = PixmapAnimation::GetPixmapAnimation(pindian_from_card, emotion);
    if (pma != nullptr)
        connect(pma, SIGNAL(finished()), pindian_box, SLOT(disappear()));
    else
        pindian_box->disappear();
}

static inline void AddRoleIcon(QMap<QChar, QPixmap> &map, char c, const QString &role)
{
    QPixmap pixmap(QString("image/system/roles/small-%1.png").arg(role));

    QChar qc(c);
    map[qc.toUpper()] = pixmap;

    QSanUiUtils::makeGray(pixmap);
    map[qc.toLower()] = pixmap;
}

void RoomScene::updateRoles(const QString &roles)
{
    foreach (QGraphicsItem *item, role_items)
        removeItem(item);

    role_items.clear();

    static QMap<QChar, QPixmap> map;
    if (map.isEmpty()) {
        AddRoleIcon(map, 'Z', "lord");
        AddRoleIcon(map, 'C', "loyalist");
        AddRoleIcon(map, 'F', "rebel");
        AddRoleIcon(map, 'N', "renegade");
    }

    foreach (QChar c, roles) {
        if (map.contains(c)) {
            QGraphicsPixmapItem *item = addPixmap(map.value(c));
            role_items << item;
        }
    }
    updateRolesBox();
}

void RoomScene::updateRolesBox()
{
    double centerX = m_rolesBox->boundingRect().width() / 2;
    int n = role_items.length();
    for (int i = 0; i < n; i++) {
        QGraphicsPixmapItem *item = role_items[i];
        item->setParentItem(m_rolesBox);
        item->setPos((21 * (i - n / 2)) + centerX, 6);
    }
    m_pileCardNumInfoTextBox->setTextWidth(m_rolesBox->boundingRect().width());
    m_pileCardNumInfoTextBox->setPos(0, 35);
}

void RoomScene::appendChatEdit(const QString &txt)
{
    chat_edit->setText(chat_edit->text() + " " + txt);
    chat_edit->setFocus();
}

void RoomScene::appendChatBox(QString txt)
{
    QString prefix = "<img src='image/system/chatface/";
    QString suffix = ".png'></img>";
    txt = txt.replace("<#", prefix).replace("#>", suffix);
    chat_box->append(txt);
}

void RoomScene::setChatBoxVisible(bool show)
{
    if (!show) {
        chat_box_widget->hide();
        chat_edit->hide();
        chat_widget->hide();
        log_box->resize(_m_infoPlane.width(),
                        (_m_infoPlane.height() * (_m_roomLayout->m_logBoxHeightPercentage + _m_roomLayout->m_chatBoxHeightPercentage)) + _m_roomLayout->m_chatTextBoxHeight);
    } else {
        chat_box_widget->show();
        chat_edit->show();
        chat_widget->show();
        log_box->resize(_m_infoPlane.width(), _m_infoPlane.height() * _m_roomLayout->m_logBoxHeightPercentage);
    }
}

HeroSkinContainer *RoomScene::findHeroSkinContainer(const QString &generalName) const
{
    foreach (HeroSkinContainer *heroSkinContainer, m_heroSkinContainers) {
        if (heroSkinContainer->getGeneralName() == generalName) {
            return heroSkinContainer;
        }
    }

    return nullptr;
}

void RoomScene::addHeroSkinContainer(ClientPlayer *player, HeroSkinContainer *heroSkinContainer)
{
    m_heroSkinContainers.insert(heroSkinContainer);

    QList<PlayerCardContainer *> playerCardContainers;
    foreach (Photo *photo, photos) {
        if (photo->getPlayer() == player) {
            continue;
        }
        playerCardContainers.append(photo);
    }
    if (dashboard->getPlayer() != player) {
        playerCardContainers.append(dashboard);
    }

    foreach (PlayerCardContainer *playerCardContainer, playerCardContainers) {
        const ClientPlayer *player = playerCardContainer->getPlayer();
        const QString &heroSkinGeneralName = heroSkinContainer->getGeneralName();

        if (heroSkinGeneralName == player->getGeneralName()) {
            connect(heroSkinContainer, SIGNAL(local_skin_changed(const QString &)), playerCardContainer->getAvartarItem(), SLOT(startChangeHeroSkinAnimation(const QString &)));

            connect(heroSkinContainer, SIGNAL(skin_changed(const QString &, int)), this, SLOT(doSkinChange(const QString &, int)));
        }

        if (heroSkinGeneralName == player->getGeneral2Name()) {
            connect(heroSkinContainer, SIGNAL(local_skin_changed(const QString &)), playerCardContainer->getSmallAvartarItem(),
                    SLOT(startChangeHeroSkinAnimation(const QString &)));
            connect(heroSkinContainer, SIGNAL(skin_changed(const QString &, int)), this, SLOT(doSkinChange(const QString &, int)));
        }
    }
}
QSet<HeroSkinContainer *> RoomScene::getHeroSkinContainers()
{
    return m_heroSkinContainers;
}

void RoomScene::doSkinChange(const QString &generalName, int skinIndex)
{
    ClientInstance->changeSkin(generalName, skinIndex);
}

void RoomScene::showBubbleChatBox(const QString &who, const QString &line)
{
    if (Config.BubbleChatBoxDelaySeconds > 0) {
        if (!m_bubbleChatBoxs.contains(who)) {
            BubbleChatBox *bubbleChatBox = new BubbleChatBox(getBubbleChatBoxShowArea(who));
            addItem(bubbleChatBox);
            bubbleChatBox->setZValue(INT_MAX);
            m_bubbleChatBoxs.insert(who, bubbleChatBox);
        }

        m_bubbleChatBoxs[who]->setText(line);
    }
}

const QSize BUBBLE_CHAT_BOX_SHOW_AREA_SIZE(138, 64);
QRect RoomScene::getBubbleChatBoxShowArea(const QString &who) const
{
    Photo *photo = name2photo.value(who, nullptr);
    if (photo != nullptr) {
        QRectF rect = photo->sceneBoundingRect();
        return QRect(QPoint(rect.left() + 18, rect.top() + 26), BUBBLE_CHAT_BOX_SHOW_AREA_SIZE);
    } else {
        QRectF rect = dashboard->getAvatarAreaSceneBoundingRect();
        return QRect(QPoint(rect.left() + 8, rect.top() + 52), BUBBLE_CHAT_BOX_SHOW_AREA_SIZE);
    }
}

void RoomScene::highlightSkillButton(const QString &skill_name, bool highlight)
{
    if (isHegemonyGameMode(ServerInfo.GameMode))
        return;
    if (skill_name == nullptr || skill_name == "")
        return;
    foreach (QSanSkillButton *button, m_skillButtons) {
        QString button_name = button->getSkill()->objectName();
        if (button_name == skill_name || skill_name.startsWith(button_name)) {
            if (!button->getSkill()->isWake()) {
                if (!button->isDown()) {
                    if (highlight)
                        button->setState(QSanButton::S_STATE_HOVER, true);
                    else
                        button->setState(QSanButton::S_STATE_UP, true);
                }
            }
        }
    }
}

bool RoomScene::isHighlightStatus(Client::Status status)
{
    switch (status & Client::ClientStatusBasicMask) {
    case Client::AskForSkillInvoke: {
        return true;
    }
    case Client::AskForPlayerChoose: {
        return true;
    }
    case Client::Exchanging: {
        return true;
    }
    case Client::AskForAG: {
        return true;
    }
    case Client::AskForYiji: {
        return true;
    }
    case Client::AskForGuanxing: {
        return true;
    }
    case Client::AskForGongxin: {
        return true;
    }
    case Client::ExecDialog: {
        return true;
    }
    case Client::AskForChoice: {
        return true;
    }
    case Client::RespondingUse: {
        return true;
    }
    case Client::Responding: {
        return true;
    }
    case Client::Discarding: {
        return true;
    }
        //case Client::RespondingForDiscard: {
        //        return true;
        // }

    default:
        break;
    }
    return false;
}

void RoomScene::setLordBGM(const QString &lord)
{
#ifdef AUDIO_SUPPORT
    if (!Config.EnableBgMusic)
        return;
    Audio::stopBGM();
    bool changeBGM = Config.value("UseLordBGM", true).toBool();
    //initialize default path
    bgm_path = Config.value("BackgroundMusic", "audio/title/main.ogg").toString();
    QString lord_name = (lord == nullptr) ? ClientInstance->lord_name : lord;
    if (lord_name == nullptr)
        lord_name = Self->getGeneralName();
    lord_name = lord_name.split("_").at(0);
    if (changeBGM) { //change BGMpath to lordName
        bgm_path = "audio/bgm/" + lord_name + "_1.ogg";
        if ((bgm_path == nullptr) || !QFile::exists(bgm_path)) {
            foreach (QString cv_pair, Sanguosha->LordBGMConvertList) {
                bool shouldBreak = false;
                QStringList pairs = cv_pair.split("->");
                QStringList cv_from = pairs.at(0).split("|");
                foreach (QString from, cv_from) {
                    if (from == lord_name) {
                        lord_name = pairs.at(1).split("_").at(0);
                        bgm_path = "audio/bgm/" + lord_name + "_1.ogg";
                        shouldBreak = true;
                        break;
                    }
                }
                if (shouldBreak)
                    break;
            }
        }
    }

    if (!QFile::exists(bgm_path))
        Audio::playBGM("audio/title/main.ogg", true, true);
    else
        Audio::playBGM(lord_name, true, false, true);
    Audio::setBGMVolume(Config.BGMVolume);
#else
    Q_UNUSED(lord);
#endif
}

void RoomScene::setLordBackdrop(const QString &lord)
{
    bool changeBackdrop = Config.value("UseLordBackdrop", true).toBool();
    //initialize default path
    image_path = Config.TableBgImage;
    QString lord_name = (lord == nullptr) ? ClientInstance->lord_name : lord;
    if (lord_name == nullptr)
        lord_name = Self->getGeneralName();
    if (lord_name.endsWith("_hegemony"))
        lord_name = lord_name.replace("_hegemony", "");
    //if (changeBackdrop)
    //    image_path = "backdrop/" + lord_name + ".jpg";
    if (changeBackdrop) {
        image_path = "backdrop/" + lord_name + ".jpg";
        if ((image_path == nullptr) || !QFile::exists(image_path)) {
            foreach (QString cv_pair, Sanguosha->LordBackdropConvertList) {
                bool shouldBreak = false;
                QStringList pairs = cv_pair.split("->");
                QStringList cv_from = pairs.at(0).split("|");
                foreach (QString from, cv_from) {
                    if (from == lord_name) {
                        image_path = "backdrop/" + pairs.at(1) + ".jpg";
                        shouldBreak = true;
                        break;
                    }
                }
                if (shouldBreak)
                    break;
            }
        }
    }
    if ((image_path != nullptr) && QFile::exists(image_path))
        changeTableBg(image_path);
}

CommandLinkDoubleClickButton::CommandLinkDoubleClickButton(QWidget *parent)
    : QCommandLinkButton(parent)
{
}

CommandLinkDoubleClickButton::CommandLinkDoubleClickButton(const QString &text, QWidget *parent)
    : QCommandLinkButton(text, parent)
{
}

CommandLinkDoubleClickButton::CommandLinkDoubleClickButton(const QString &text, const QString &description, QWidget *parent)
    : QCommandLinkButton(text, description, parent)
{
}

CommandLinkDoubleClickButton::~CommandLinkDoubleClickButton() = default;

void CommandLinkDoubleClickButton::mouseDoubleClickEvent(QMouseEvent *event)
{
    emit double_clicked(QPrivateSignal());
    QCommandLinkButton::mouseDoubleClickEvent(event);
}

void RoomScene::anyunSelectSkill()
{
    static QStringList selectAllList {"qiji"};
    QString skillName = Self->tag["anyun"].toString();
    if (selectAllList.contains(skillName))
        dashboard->selectAll();
}

//for client test log
void RoomScene::addlog(const QStringList &log)
{
    log_box->appendLog(log);
}

void RoomScene::onSpectateMuteConfirm(const QString &targetName)
{
    ClientPlayer *target = ClientInstance->getPlayer(targetName);
    const QString name = target != nullptr ? target->screenName() : targetName;

    const QMessageBox::StandardButton answer = QMessageBox::question(
        mainWindow(), tr("Spectate"),
        tr("%1 does not allow viewers to speak. If you keep watching, you will not be able to speak "
           "until that player dies, the game ends, or the ban is lifted. Continue?")
            .arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (answer == QMessageBox::Yes) {
        ClientInstance->requestPerspectiveSwitch(targetName, true);
    } else {
        QMessageBox::information(mainWindow(), tr("Spectate"),
                                 tr("Spectating cancelled. You are not watching %1.").arg(name));
    }
}

void RoomScene::onSpectateMuteChanged(bool muted, const QString &sourceName)
{
    ClientPlayer *source = ClientInstance->getPlayer(sourceName);
    const QString name = source != nullptr ? source->screenName() : sourceName;

    const QString text = muted ? tr("You are muted because %1 does not allow viewers to speak.").arg(name)
                               : tr("%1 lifted the mute on viewers.").arg(name);

    addlog(QStringList() << QString("<font color=#FFD700>%1</font>").arg(text));
}

void RoomScene::onSpectateDenied(int reason, const QString &targetName, int banSeconds)
{
    ClientPlayer *target = ClientInstance->getPlayer(targetName);
    const QString name = target != nullptr ? target->screenName() : targetName;

    QString text;
    if (reason == 0)
        text = tr("%1 does not allow being spectated.").arg(name);
    else if (reason == 3) {
        // Rounded up: telling a player "0 minutes" while still locked out reads as a bug
        const int minutes = (banSeconds + 59) / 60;
        text = tr("%1 asked you to stop watching, so you cannot watch again for %2 more minute(s).").arg(name).arg(minutes);
    } else
        text = tr("%1 no longer allows you to watch, so you are back to your own view.").arg(name);

    QMessageBox::information(mainWindow(), tr("Spectate"), text);
}

void RoomScene::onPerspectiveChanged(const QString &targetName, const QList<int> &handCardIds, const QVariantMap &piles)
{
    Q_UNUSED(handCardIds);
    Q_UNUSED(piles);

    // Same target: incremental refresh to avoid exit+enter flicker
    if (m_isPerspectiveSwitched && targetName == m_perspectiveTargetName && !targetName.isEmpty()) {
        QString targetHuashenGen = dashboard->huashenGeneralName();
        QString targetHuashenSkill = dashboard->huashenSkillName();
        QString targetHuashenGen2 = dashboard->huashenGeneral2Name();
        QString targetHuashenSkill2 = dashboard->huashenSkill2Name();

        dashboard->syncContainerFromPlayer();

        if (!targetHuashenGen.isEmpty() || !targetHuashenGen2.isEmpty())
            dashboard->startHuaShen(targetHuashenGen, targetHuashenSkill, targetHuashenGen2, targetHuashenSkill2);

        return;
    }

    if (m_isPerspectiveSwitched)
        exitPerspectiveView();

    if (targetName.isEmpty())
        return;

    enterPerspectiveView(targetName, PerspectiveSourceSpectate, true);
}

void RoomScene::rotatePhotosForTarget(Photo *targetPhoto)
{
    // The pk modes pick their seat table from the dashboard player's own seat number, so
    // they already turn with the new view; turning the list on top of that would turn twice.
    if (ServerInfo.GameMode == "04_1v3" || ServerInfo.GameMode == "06_3v3"
        || ServerInfo.GameMode == "03_1v2" || ServerInfo.GameMode == "04_2v2")
        return;

    // photos always runs clockwise from the seat after the one on the dashboard, and
    // updateTable() derives every region from that order alone: index 0 is the card on the
    // bottom-right, the last index is the one on the bottom-left. Turning the list is
    // therefore the whole seat rotation, and no photo has to be recognised by its seat.
    const int n = photos.length();
    if (targetPhoto == nullptr || n < 2)
        return;

    const int targetIndex = photos.indexOf(targetPhoto);
    if (targetIndex < 0)
        return;

    QList<Photo *> ordered;
    for (int i = 1; i <= n; i++)
        ordered << photos.at((targetIndex + i) % n);

    // The watched player leaves the ring for the dashboard, so his own card is the spare
    // one: it carries our face now, and our seat is the step right before his in the ring.
    // Rotation parked it at the tail, which reads as his upper neighbour; move it home.
    const int selfSlot = (n - targetIndex - 1) % n;
    ordered.removeOne(targetPhoto);
    ordered.insert(selfSlot, targetPhoto);

    photos = ordered;
}

void RoomScene::enterPerspectiveView(const QString &targetName, PerspectiveSource source, bool lockInput)
{
    ClientPlayer *target = ClientInstance->getPlayer(targetName);
    // Dead seats can be watched too: their generals are face up already, and reading
    // them afterwards is the whole point of switching there.
    if (target == nullptr)
        return;

    Photo *hostPhoto = name2photo.value(targetName, nullptr);
    if (hostPhoto == nullptr)
        return;

    clearPerspectiveSensitiveAnimations();

    m_perspectiveTargetName = targetName;
    m_isPerspectiveSwitched = true;
    m_perspectiveSource = source;

    // Watching someone is a change of viewpoint, not just a change of face: turn the whole
    // table so the target sits at the bottom. The order is kept, so leaving can undo it.
    if (source == PerspectiveSourceSpectate) {
        if (m_photosBeforeSpectate.isEmpty())
            m_photosBeforeSpectate = photos;
        rotatePhotosForTarget(hostPhoto);
    }

    // Re-binding the dashboard wipes its hua-shen look, so remember ours before
    // it starts showing somebody else.
    m_selfHuashenGen = dashboard->huashenGeneralName();
    m_selfHuashenSkill = dashboard->huashenSkillName();
    m_selfHuashenGen2 = dashboard->huashenGeneral2Name();
    m_selfHuashenSkill2 = dashboard->huashenSkill2Name();

    QString targetHuashenGen = hostPhoto->huashenGeneralName();
    QString targetHuashenSkill = hostPhoto->huashenSkillName();
    QString targetHuashenGen2 = hostPhoto->huashenGeneral2Name();
    QString targetHuashenSkill2 = hostPhoto->huashenSkill2Name();

    // The watched player moves onto the big panel, and our own (dead) character takes the
    // seat that is now free. No face is drawn twice: without the swap the target showed up
    // both on the table and on the dashboard, with only the dashboard copy keeping its hand
    // count in sync.
    name2photo.remove(targetName);
    m_spectateHostPhoto = hostPhoto;
    hostPhoto->setPlayer(Self);
    hostPhoto->syncCardAreasFromPlayer();
    if (Self->isAlive())
        hostPhoto->revivePlayer();
    else
        hostPhoto->killPlayer();
    name2photo[Self->objectName()] = hostPhoto;

    dashboard->setPlayer(target);
    dashboard->refreshSpectateButtons();
    dashboard->syncContainerFromPlayer();

    // Hegemony paints the absolute seat number on every card, and the two swapped
    // cards still carry the other one's badge. Repaint them, or the big panel would
    // keep announcing our seat while showing the watched player.
    if (isHegemonyGameMode(ServerInfo.GameMode)) {
        dashboard->showSeat();
        hostPhoto->showSeat();
    }

    // setPlayer() repaints the primary general only. With two generals on screen the
    // deputy would otherwise keep the face of whoever owned this card before the swap.
    if (ServerInfo.Enable2ndGeneral) {
        dashboard->updateSmallAvatar();
        hostPhoto->updateSmallAvatar();
    }

    refreshItem2PlayerMap();
    updateTable();
    clearSkillButtons();
    updateSkillButtons();
    applyPerspectiveInputLock(lockInput);
    // A dead seat keeps its death look. Reviving the panel here handed a spectator the
    // bright face of somebody already out of the game: his card in the ring was grey
    // while the big copy was not.
    if (target->isAlive()) {
        dashboard->revivePlayer();
        dashboard->syncRemovedVisualState();
    } else {
        dashboard->killPlayer();
        dashboard->syncRemovedVisualState();
        dashboard->setDeathColor();
    }

    // The seat now shows us, so it needs our hua-shen look as well.
    hostPhoto->stopHuaShen();
    if (!m_selfHuashenGen.isEmpty() || !m_selfHuashenGen2.isEmpty())
        hostPhoto->startHuaShen(m_selfHuashenGen, m_selfHuashenSkill, m_selfHuashenGen2, m_selfHuashenSkill2);

    // syncContainerFromPlayer already called stopHuaShen
    if (!targetHuashenGen.isEmpty() || !targetHuashenGen2.isEmpty())
        dashboard->startHuaShen(targetHuashenGen, targetHuashenSkill, targetHuashenGen2, targetHuashenSkill2);

    // Sync role indicator to perspective target
    if (isHegemonyGameMode(ServerInfo.GameMode))
        dashboard->getHegemonyRoleComboBox()->fix(target->getRole() == "careerist" ? "careerist" : target->getRole());
    else
        dashboard->getRoleComboBox()->fix(target->getRole());
}

void RoomScene::exitPerspectiveView()
{
    if (!m_isPerspectiveSwitched || m_perspectiveTargetName.isEmpty())
        return;

    // Drop the flag before touching the scene: setPlayer() and the rebuild that
    // follows can reach killPlayer(), which would otherwise re-enter this
    // function while half of it has already run.
    const QString targetName = m_perspectiveTargetName;
    const PerspectiveSource source = m_perspectiveSource;
    m_perspectiveTargetName.clear();
    m_isPerspectiveSwitched = false;
    m_perspectiveSource = PerspectiveSourceNone;

    clearPerspectiveSensitiveAnimations();

    // The seat we took over already holds us; swap it back to its owner. The remembered
    // card comes first, because a half-finished enter is exactly when the name map lies.
    Photo *hostPhoto = m_spectateHostPhoto;
    if (hostPhoto == nullptr || hostPhoto->getPlayer() != Self) {
        hostPhoto = nullptr;
        foreach (Photo *photo, photos) {
            if (photo->getPlayer() == Self) {
                hostPhoto = photo;
                break;
            }
        }
    }
    if (hostPhoto == nullptr)
        hostPhoto = name2photo.value(Self->objectName(), nullptr);
    m_spectateHostPhoto = nullptr;
    ClientPlayer *target = ClientInstance->getPlayer(targetName);

    // Hand the target's look back to his own photo before the dashboard lets go.
    QString targetHuashenGen = dashboard->huashenGeneralName();
    QString targetHuashenSkill = dashboard->huashenSkillName();
    QString targetHuashenGen2 = dashboard->huashenGeneral2Name();
    QString targetHuashenSkill2 = dashboard->huashenSkill2Name();

    name2photo.remove(Self->objectName());
    if (target != nullptr && hostPhoto != nullptr) {
        hostPhoto->setPlayer(target);
        hostPhoto->syncCardAreasFromPlayer();
        if (target->isAlive()) {
            hostPhoto->revivePlayer();
            hostPhoto->syncRemovedVisualState();
            // Restore the role indicator to the target's actual role
            if (isHegemonyGameMode(ServerInfo.GameMode))
                hostPhoto->getHegemonyRoleComboBox()->fix(target->getRole() == "careerist" ? "careerist" : target->getRole());
            else
                hostPhoto->getRoleComboBox()->fix(target->getRole());
        } else {
            hostPhoto->killPlayer();
            hostPhoto->syncRemovedVisualState();
        }
        name2photo[targetName] = hostPhoto;
    } else if (hostPhoto != nullptr) {
        // The player we were watching left the room meanwhile; no face to give back.
        hostPhoto->setPlayer(nullptr);
    }

    // Every photo carries its real owner again, so the saved order is usable as it is.
    // The saved copy is only trusted while it still describes this table: a new round
    // rebuilds the seats, and restoring an order from the previous one would hand
    // updateTable() a photo list that no longer matches the room.
    if (source == PerspectiveSourceSpectate && !m_photosBeforeSpectate.isEmpty()) {
        bool sameTable = (m_photosBeforeSpectate.length() == photos.length());
        foreach (Photo *photo, m_photosBeforeSpectate) {
            if (!sameTable || !photos.contains(photo)) {
                sameTable = false;
                break;
            }
        }
        if (sameTable)
            photos = m_photosBeforeSpectate;
        m_photosBeforeSpectate.clear();
    }

    dashboard->setPlayer(Self);
    dashboard->refreshSpectateButtons();
    dashboard->syncContainerFromPlayer();
    // Whatever happened in the swap above, the big panel is ours again by now. Binding
    // it a second time costs one repaint and rules out a panel that came back empty.
    if (dashboard->getPlayer() != Self)
        dashboard->setPlayer(Self);

    if (isHegemonyGameMode(ServerInfo.GameMode)) {
        dashboard->showSeat();
        if (hostPhoto != nullptr && hostPhoto->getPlayer() != nullptr)
            hostPhoto->showSeat();
    }

    if (ServerInfo.Enable2ndGeneral) {
        dashboard->updateSmallAvatar();
        if (hostPhoto != nullptr && hostPhoto->getPlayer() != nullptr)
            hostPhoto->updateSmallAvatar();
    }

    if (hostPhoto != nullptr) {
        hostPhoto->stopHuaShen();
        if (!targetHuashenGen.isEmpty() || !targetHuashenGen2.isEmpty())
            hostPhoto->startHuaShen(targetHuashenGen, targetHuashenSkill, targetHuashenGen2, targetHuashenSkill2);
    }
    // syncContainerFromPlayer already called stopHuaShen
    if (!m_selfHuashenGen.isEmpty() || !m_selfHuashenGen2.isEmpty())
        dashboard->startHuaShen(m_selfHuashenGen, m_selfHuashenSkill, m_selfHuashenGen2, m_selfHuashenSkill2);
    m_selfHuashenGen.clear();
    m_selfHuashenSkill.clear();
    m_selfHuashenGen2.clear();
    m_selfHuashenSkill2.clear();

    refreshItem2PlayerMap();
    updateTable();
    // A borrowed panel comes back with whatever the seat we left had put on it. Repaint
    // the whole thing instead of trusting the deltas, so our own card is never left as
    // an empty frame after the swap.
    dashboard->repaintAll();
    foreach (Photo *photo, photos) {
        if (photo->getPlayer() != nullptr)
            photo->repaintAll();
    }
    clearSkillButtons();
    updateSkillButtons();
    applyPerspectiveInputLock(false);
    if (Self->isAlive()) {
        // A replay can switch views while our own character is still alive.
        dashboard->revivePlayer();
        dashboard->syncRemovedVisualState();
    } else {
        dashboard->killPlayer();
        dashboard->syncRemovedVisualState();
        dashboard->setDeathColor();
    }
}

const ClientPlayer *RoomScene::dashboardPlayer() const
{
    if (dashboard != nullptr && dashboard->getPlayer() != nullptr)
        return dashboard->getPlayer();
    return Self;
}

void RoomScene::refreshItem2PlayerMap()
{
    item2player.clear();
    item2player.insert(dashboard, dashboardPlayer());
    foreach (Photo *photo, photos) {
        const ClientPlayer *p = photo->getPlayer();
        if (p != nullptr)
            item2player.insert(photo, p);
    }
}

void RoomScene::switchPerspective(const QString &targetName)
{
    // A replay has no server to answer a perspective request, so apply it here.
    // Defer it: rebinding the dashboard and rebuilding the table while the mouse
    // event that asked for it is still being delivered crashed when the main
    // view was still alive.
    if (ClientInstance->getReplayer() != nullptr) {
        QTimer::singleShot(0, this, [this, targetName]() {
            if (ClientInstance != nullptr && ClientInstance->getReplayer() != nullptr)
                ClientInstance->switchPerspectiveLocally(targetName);
        });
        return;
    }

    ClientInstance->requestPerspectiveSwitch(targetName);
}

void RoomScene::cycleSpectate(int step)
{
    const QList<const ClientPlayer *> players = ClientInstance->getPlayers();
    const QString current = m_isPerspectiveSwitched ? m_perspectiveTargetName : QString();
    const int count = players.size();
    if (count == 0)
        return;

    int start = 0;
    if (current.isEmpty()) {
        // Not watching anyone yet: start from my own seat so the first press
        // lands on the neighbour rather than the first player of the table.
        for (int i = 0; i < count; i++) {
            if (players.at(i) == Self) {
                start = i;
                break;
            }
        }
    } else {
        for (int i = 0; i < count; i++) {
            if (players.at(i)->objectName() == current) {
                start = i;
                break;
            }
        }
    }

    for (int offset = 1; offset <= count; offset++) {
        int index = (start + step * offset) % count;
        if (index < 0)
            index += count;

        const ClientPlayer *candidate = players.at(index);
        if (candidate == Self || candidate->objectName() == current)
            continue;

        switchPerspective(candidate->objectName());
        return;
    }
}

void RoomScene::applyPerspectiveInputLock(bool locked)
{
    m_perspectiveInputLocked = locked;
    if (locked) {
        foreach (QSanSkillButton *btn, m_skillButtons)
            // QSanSkillButton blocks setEnabled(false) for skills that do not
            // allow it; the base call still paints the disabled state.
            btn->QSanButton::setEnabled(false);
        ok_button->setEnabled(false);
        cancel_button->setEnabled(false);
        discard_button->setEnabled(false);
    }
    // Cards and equip-skill buttons have to be greyed out one by one: disabling
    // the container alone blocks clicks but keeps the bright artwork. Children
    // keep their own flags, so unlocking lets updateStatus restore them.
    dashboard->setPerspectiveDisabled(locked);
}
