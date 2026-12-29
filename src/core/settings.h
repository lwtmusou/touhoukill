#ifndef _SETTINGS_H
#define _SETTINGS_H

#include "protocol.h"

#include <QBrush>
#include <QFont>
#include <QPixmap>
#include <QRectF>
#include <QSettings>

class Settings : public QSettings
{
    Q_OBJECT

public:
    explicit Settings();
    void init();

    const QRectF Rect;

    static const QString &getQSSFileContent();
    QFont BigFont;
    QFont SmallFont;
    QFont TinyFont;

    QFont AppFont;
    QFont UIFont;
    QColor TextEditColor;
    QColor ToolTipBackgroundColor;

    // server side
    QString ServerName;
    int CountDownSeconds;
    int NullificationCountDown;
    bool EnableMinimizeDialog;
    QString GameMode;
    QStringList BanPackages;
    bool RandomSeat;
    bool AssignLatestGeneral;
    bool EnableCheat;
    bool FreeChoose;
    bool ForbidSIMC;
    bool DisableChat;
    bool FreeAssignSelf;
    bool Enable2ndGeneral;
    bool EnableSame;
    int MaxHpScheme;
    int Scheme0Subtraction;
    bool PreventAwakenBelow3;
    QString Address;
    bool EnableAI;
    int AIDelay;
    int OriginAIDelay;
    bool AlterAIDelayAD;
    int AIDelayAD;
    bool AIProhibitBlindAttack;
    bool SurrenderAtDeath;
    int LuckCardLimitation;
    ushort ServerPort;
    bool DisableLua;
    bool LimitRobot;

    QStringList ExtraHiddenGenerals;
    QStringList RemovedHiddenGenerals;

    QString HegemonyFirstShowReward;
    QString HegemonyCompanionReward;
    QString HegemonyHalfHpReward;
    QString HegemonyCareeristKillReward;

    int RoleRenegadeWinRebelNum;
    int RoleRenegadeWinLoyalistNum;

    // Identity mode rule set ("classic" or "reform") and the individual reform switches
    QString RoleRuleMode;
    bool RoleRuleRenegadeWin;
    bool RoleRuleLoyalistDraw;
    bool RoleRuleLoyalistRecover;
    bool RoleRuleRenegadeKill;
    bool RoleRuleLordEnhance;
    bool RoleRuleRearInitialDraw;
    int RoleRuleLoyalistDrawNum;
    int RoleRuleLoyalistRecoverNum;
    int RoleRuleRenegadeKillLoseHp;

    // Reform mode: initial hand cards for the last four seats (1 = last seat, 6/6/5/5 by default)
    int RoleInitialDrawLast1;
    int RoleInitialDrawLast2;
    int RoleInitialDrawLast3;
    int RoleInitialDrawLast4;

    // client side
    QString HostAddress;
    QString UserName;
    QString UserAvatar;
    QStringList HistoryIPs;
    ushort DetectorPort;
    int MaxCards;

    bool EnableHotKey;
    bool NeverNullifyMyTrick;
    bool EnableAutoTarget;
    bool EnableIntellectualSelection;
    bool EnableDoubleClick;
    bool EnableAutoUpdate;
    bool EnableAutoSaveRecord;
    bool NetworkOnly;

    // Hand the seat to the AI after this many unanswered requests in a row. Clicks and
    // key presses reset the count, so a thinking player never trips it.
    bool AutoTrust;
    int AutoTrustTimeoutCount;

    bool DefaultHeroSkin;

    int BubbleChatBoxDelaySeconds;
    int OperationTimeout;
    bool OperationNoLimit;
    bool EnableEffects;
    bool EnableLastWord;
    bool EnableBgMusic;
    bool UseLordBGM;
    float BGMVolume;
    float EffectVolume;

    QString BackgroundImage;
    QString TableBgImage;
    QString RecordSavePath;
    bool UseLordBackdrop;

    // consts
    static const int S_SURRENDER_REQUEST_MIN_INTERVAL;
    static const int S_PROGRESS_BAR_UPDATE_INTERVAL;
    static const int S_SERVER_TIMEOUT_GRACIOUS_PERIOD;
    static const int S_MOVE_CARD_ANIMATION_DURATION;
    static const int S_JUDGE_ANIMATION_DURATION;
    static const int S_JUDGE_LONG_DELAY;

    bool AutoUpdateNeedsRestart;
    bool AutoUpdateDataRececived;
};

Settings *configInstance();
#define Config (*(configInstance()))

#endif
