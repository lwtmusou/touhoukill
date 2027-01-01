%{

#include "ai.h"

%}

class AI: public QObject {
public:
    enum Relation { Friend, Enemy, Neutrality };
    static Relation GetRelation3v3(const ServerPlayer *a, const ServerPlayer *b);
    static Relation GetRelation(const ServerPlayer *a, const ServerPlayer *b);
    Relation relationTo(const ServerPlayer *other) const;
    bool isFriend(const ServerPlayer *other) const;
    bool isEnemy(const ServerPlayer *other) const;

    QList<ServerPlayer *> getEnemies() const;
    QList<ServerPlayer *> getFriends() const;

    virtual void activate(CardUseStruct &card_use) = 0;
    virtual Card::Suit askForSuit(const char *reason) = 0;
    virtual QString askForGeneral(const QStringList &generals) = 0;
    virtual QString askForKingdom() = 0;
    virtual bool askForSkillInvoke(const char *skill_name, const QVariant &data) = 0;
    virtual QString askForChoice(const char *skill_name, const char *choices, const QVariant &data) = 0;
    virtual QList<int> askForDiscard(const char *reason, int discard_num, int min_num, bool optional, bool include_equip) = 0;
    virtual const Card *askForNullification(const Card *trick, ServerPlayer *from, ServerPlayer *to, bool positive) = 0;
    virtual int askForCardChosen(ServerPlayer *who, const char *flags, const char *reason, Card::HandlingMethod method) = 0;
    virtual const Card *askForCard(const char *pattern, const char *prompt, const QVariant &data) = 0;
    virtual QString askForUseCard(const char *pattern, const char *prompt, Card::HandlingMethod method) = 0;
    virtual int askForAG(const QList<int> &card_ids, bool refusable, const char *reason) = 0;
    virtual const Card *askForCardShow(ServerPlayer *requester, const char *reason) = 0;
    virtual const Card *askForPindian(ServerPlayer *requester, const char *reason) = 0;
    virtual ServerPlayer *askForPlayerChosen(const QList<ServerPlayer *> &targets, const char *reason,bool optional) = 0;
    virtual const Card *askForSinglePeach(ServerPlayer *dying) = 0;
    virtual ServerPlayer *askForYiji(const QList<int> &cards, const char *reason, int &card_id) = 0;
    virtual void askForGuanxing(const QList<int> &cards, QList<int> &up, QList<int> &bottom, int guanxing_type) = 0;
    virtual void filterEvent(TriggerEvent triggerEvent, const QVariant &data);
};

class TrustAI: public AI {
public:
    TrustAI(ServerPlayer *player);

    virtual void activate(CardUseStruct &card_use);
    virtual Card::Suit askForSuit(const char *);
    virtual QString askForGeneral(const QStringList &generals);
    virtual QString askForKingdom();
    virtual bool askForSkillInvoke(const char *skill_name, const QVariant &data);
    virtual QString askForChoice(const char *skill_name, const char *choices, const QVariant &data);
    virtual QList<int> askForDiscard(const char *reason, int discard_num, int min_num, bool optional, bool include_equip);
    virtual const Card *askForNullification(const Card *trick, ServerPlayer *from, ServerPlayer *to, bool positive);
    virtual int askForCardChosen(ServerPlayer *who, const char *flags, const char *reason, Card::HandlingMethod method);
    virtual const Card *askForCard(const char *pattern, const char *prompt, const QVariant &data);
    virtual QString askForUseCard(const char *pattern, const char *prompt, Card::HandlingMethod method);
    virtual int askForAG(const QList<int> &card_ids, bool refusable, const char *reason);
    virtual const Card *askForCardShow(ServerPlayer *requester, const char *reason);
    virtual const Card *askForPindian(ServerPlayer *requester, const char *reason);
    virtual ServerPlayer *askForPlayerChosen(const QList<ServerPlayer *> &targets, const char *reason,bool optional);
    virtual const Card *askForSinglePeach(ServerPlayer *dying);
    virtual ServerPlayer *askForYiji(const QList<int> &cards, const char *reason, int &card_id);
    virtual void askForGuanxing(const QList<int> &cards, QList<int> &up, QList<int> &bottom, int guanxing_type);

    virtual bool useCard(const Card *card);
};

class LuaAI: public TrustAI {
public:
    LuaAI(ServerPlayer *player);

    virtual const Card *askForCardShow(ServerPlayer *requester, const char *reason);
    virtual bool askForSkillInvoke(const char *skill_name, const QVariant &data);
    virtual void activate(CardUseStruct &card_use);
    virtual QString askForUseCard(const char *pattern, const char *prompt, Card::HandlingMethod method);
    virtual QList<int> askForDiscard(const char *reason, int discard_num, int min_num, bool optional, bool include_equip);
    virtual const Card *askForNullification(const Card *trick, ServerPlayer *from, ServerPlayer *to, bool positive);
    virtual QString askForChoice(const char *skill_name, const char *choices, const QVariant &data);
    virtual int askForCardChosen(ServerPlayer *who, const char *flags, const char *reason, Card::HandlingMethod method);
    virtual const Card *askForCard(const char *pattern, const char *prompt, const QVariant &data);
    virtual ServerPlayer *askForPlayerChosen(const QList<ServerPlayer *> &targets, const char *reason,bool optional);
    virtual int askForAG(const QList<int> &card_ids, bool refusable, const char *reason);
    virtual const Card *askForSinglePeach(ServerPlayer *dying);
    virtual const Card *askForPindian(ServerPlayer *requester, const char *reason);
    virtual Card::Suit askForSuit(const char *reason);
    virtual QString askForGeneral(const QStringList &generals);
    virtual QString askForKingdom();

    virtual ServerPlayer *askForYiji(const QList<int> &cards, const char *reason, int &card_id);
    virtual void askForGuanxing(const QList<int> &cards, QList<int> &up, QList<int> &bottom, int guanxing_type);

    virtual void filterEvent(TriggerEvent triggerEvent, const QVariant &data);

    LuaFunction callback;
};

// for some AI use
//class Shit:public BasicCard{
//public:
//    Shit(Card::Suit suit, int number);

//    static bool HasShit(const Card *card);
// };

%{

AI *Room::cloneAI(ServerPlayer *player)
{
    if (L == nullptr)
        return new TrustAI(player);

    if (!Config.EnableAI)
        return new TrustAI(player);

    lua_getglobal(L, "CloneAI");

    SWIG_NewPointerObj(L, player, SWIGTYPE_p_ServerPlayer, 0);

    int error = lua_pcall(L, 1, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        output(error_msg);
    } else {
        void *ai_ptr;
        int result = SWIG_ConvertPtr(L, -1, &ai_ptr, SWIGTYPE_p_AI, 0);
        lua_pop(L, 1);
        if (SWIG_IsOK(result)) {
            AI *ai = static_cast<AI *>(ai_ptr);
            return ai;
        }
    }

    return new TrustAI(player);
}

const Card *LuaAI::askForCardShow(ServerPlayer *requester, const QString &reason)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    SWIG_NewPointerObj(L, requester, SWIGTYPE_p_ServerPlayer, 0);
    lua_pushstring(L, reason.toLatin1());

    int error = lua_pcall(L, 3, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        return TrustAI::askForCardShow(requester, reason);
    }
    void *card_ptr;
    int result = SWIG_ConvertPtr(L, -1, &card_ptr, SWIGTYPE_p_Card, 0);
    lua_pop(L, 1);
    if (SWIG_IsOK(result))
        return static_cast<const Card *>(card_ptr);
    else
        return TrustAI::askForCardShow(requester, reason);
}

bool LuaAI::askForSkillInvoke(const QString &skill_name, const QVariant &data)
{
    if (callback == 0)
        return TrustAI::askForSkillInvoke(skill_name, data);

    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    lua_pushstring(L, skill_name.toLatin1());
    SWIG_NewPointerObj(L, &data, SWIGTYPE_p_QVariant, 0);

    int error = lua_pcall(L, 3, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);
    } else {
        bool invoke = lua_toboolean(L, -1);
        lua_pop(L, 1);
        return invoke;
    }

    return false;
}

void LuaAI::activate(CardUseStruct &card_use)
{
    Q_ASSERT(callback);

    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    SWIG_NewPointerObj(L, &card_use, SWIGTYPE_p_CardUseStruct, 0);

    int error = lua_pcall(L, 2, 0, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        TrustAI::activate(card_use);
    }
}

const Card *LuaAI::askForNullification(const Card *trick, ServerPlayer *from, ServerPlayer *to, bool positive)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    SWIG_NewPointerObj(L, trick, SWIGTYPE_p_Card, 0);
    SWIG_NewPointerObj(L, from, SWIGTYPE_p_ServerPlayer, 0);
    SWIG_NewPointerObj(L, to, SWIGTYPE_p_ServerPlayer, 0);
    lua_pushboolean(L, positive);

    int error = lua_pcall(L, 5, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        return TrustAI::askForNullification(trick, from, to, positive);
    }

    void *card_ptr;
    int result = SWIG_ConvertPtr(L, -1, &card_ptr, SWIGTYPE_p_Card, 0);
    lua_pop(L, 1);
    if (SWIG_IsOK(result))
        return static_cast<const Card *>(card_ptr);
    else
        return TrustAI::askForNullification(trick, from, to, positive);
}

QString LuaAI::askForChoice(const QString &skill_name, const QString &choices, const QVariant &data)
{
    if (callback == 0)
        return TrustAI::askForChoice(skill_name, choices, data);

    lua_State *L = room->getLuaState();
    pushCallback(L, __FUNCTION__);
    lua_pushstring(L, skill_name.toLatin1());
    lua_pushstring(L, choices.toLatin1());
    SWIG_NewPointerObj(L, &data, SWIGTYPE_p_QVariant, 0);
    int error = lua_pcall(L, 4, 1, 0);
    const char *result = lua_tostring(L, -1);
    lua_pop(L, 1);
    if (error) {
        room->output(result);
        return TrustAI::askForChoice(skill_name, choices, data);
    }
    return result;
}

int LuaAI::askForCardChosen(ServerPlayer *who, const QString &flags, const QString &reason, Card::HandlingMethod method)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    SWIG_NewPointerObj(L, who, SWIGTYPE_p_ServerPlayer, 0);
    lua_pushstring(L, flags.toLatin1());
    lua_pushstring(L, reason.toLatin1());
    lua_pushinteger(L, (int)method);

    int error = lua_pcall(L, 5, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        return TrustAI::askForCardChosen(who, flags, reason, method);
    }

    if (lua_isnumber(L, -1)) {
        int result = lua_tointeger(L, -1);
        lua_pop(L, 1);
        return result;
    }

    room->output(QString("The result of function %1 should be an integer!").arg(__FUNCTION__));
    lua_pop(L, 1);
    return TrustAI::askForCardChosen(who, flags, reason, method);
}

const Card *LuaAI::askForCard(const QString &pattern, const QString &prompt, const QVariant &data)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    lua_pushstring(L, pattern.toLatin1());
    lua_pushstring(L, prompt.toLatin1());
    SWIG_NewPointerObj(L, &data, SWIGTYPE_p_QVariant, 0);

    int error = lua_pcall(L, 4, 1, 0);
    const char *result = lua_tostring(L, -1);
    lua_pop(L, 1);
    if (error) {
        room->output(result);
        return TrustAI::askForCard(pattern, prompt, data);
    }

    if (result == nullptr)
        return TrustAI::askForCard(pattern, prompt, data);

    return Card::Parse(result);
}

ServerPlayer *LuaAI::askForPlayerChosen(const QList<ServerPlayer *> &targets, const QString &reason,bool optional)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    SWIG_NewPointerObj(L, &targets, SWIGTYPE_p_QListT_ServerPlayer_p_t, 0);
    lua_pushstring(L, reason.toLatin1());
    lua_pushboolean(L, optional);

    int error = lua_pcall(L, 4, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        return TrustAI::askForPlayerChosen(targets, reason, optional);
    }

    void *player_ptr;
    int result = SWIG_ConvertPtr(L, -1, &player_ptr, SWIGTYPE_p_ServerPlayer, 0);
    lua_pop(L, 1);
    if (SWIG_IsOK(result))
        return static_cast<ServerPlayer *>(player_ptr);
    else
        return TrustAI::askForPlayerChosen(targets, reason, optional);
}

const Card *LuaAI::askForSinglePeach(ServerPlayer *dying)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    SWIG_NewPointerObj(L, dying, SWIGTYPE_p_ServerPlayer, 0);

    int error = lua_pcall(L, 2, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        return TrustAI::askForSinglePeach(dying);
    }
    const char *result = lua_tostring(L, -1);
    lua_pop(L, 1);
    if (result == nullptr)
        return TrustAI::askForSinglePeach(dying);

    return Card::Parse(result);
}

const Card *LuaAI::askForPindian(ServerPlayer *requester, const QString &reason)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    SWIG_NewPointerObj(L, requester, SWIGTYPE_p_ServerPlayer, 0);
    lua_pushstring(L, reason.toLatin1());

    int error = lua_pcall(L, 3, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        return TrustAI::askForPindian(requester, reason);
    }

    void *card_ptr;
    int result = SWIG_ConvertPtr(L, -1, &card_ptr, SWIGTYPE_p_Card, 0);
    lua_pop(L, 1);
    if (SWIG_IsOK(result))
        return static_cast<const Card *>(card_ptr);
    else
        return TrustAI::askForPindian(requester, reason);
}

Card::Suit LuaAI::askForSuit(const QString &reason)
{
    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    lua_pushstring(L, reason.toLatin1());
    int error = lua_pcall(L, 2, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);

        return TrustAI::askForSuit(reason);
    }

    if (lua_isnumber(L, -1)) {
        Card::Suit result = (Card::Suit)lua_tointeger(L, -1);
        lua_pop(L, 1);
        return result;
    }

    return TrustAI::askForSuit(reason);
}

QString LuaAI::askForGeneral(const QStringList &generals)
{
    if (callback == 0)
        return TrustAI::askForGeneral(generals);

    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    lua_createtable(L, generals.length(), 0);
    for (int i = 0; i < generals.length(); i++) {
        lua_pushstring(L, generals.at(i).toUtf8().constData());
        lua_rawseti(L, -2, i + 1);
    }

    int error = lua_pcall(L, 2, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);
        return TrustAI::askForGeneral(generals);
    }

    if (lua_isstring(L, -1)) {
        QString result = QString::fromUtf8(lua_tostring(L, -1));
        lua_pop(L, 1);
        if (!result.isEmpty())
            return result;
        return TrustAI::askForGeneral(generals);
    }

    lua_pop(L, 1);
    return TrustAI::askForGeneral(generals);
}

QString LuaAI::askForKingdom()
{
    if (callback == 0)
        return TrustAI::askForKingdom();

    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);

    int error = lua_pcall(L, 1, 1, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);
        return TrustAI::askForKingdom();
    }

    if (lua_isstring(L, -1)) {
        QString result = QString::fromUtf8(lua_tostring(L, -1));
        lua_pop(L, 1);
        if (!result.isEmpty())
            return result;
        return TrustAI::askForKingdom();
    }

    lua_pop(L, 1);
    return TrustAI::askForKingdom();
}

ServerPlayer *LuaAI::askForYiji(const QList<int> &cards, const QString &reason, int &card_id)
{
    if (callback == 0)
        return TrustAI::askForYiji(cards, reason, card_id);

    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    lua_createtable(L, cards.length(), 0);
    lua_pushstring(L, reason.toLatin1());

    for (int i = 0; i < cards.length(); i++) {
        int elem = cards.at(i);
        lua_pushnumber(L, elem);
        lua_rawseti(L, -3, i + 1);
    }

    int error = lua_pcall(L, 3, 2, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);
        return nullptr;
    }

    void *player_ptr;
    int result = SWIG_ConvertPtr(L, -2, &player_ptr, SWIGTYPE_p_ServerPlayer, 0);
    int number = lua_tonumber(L, -1);
    lua_pop(L, 2);

    if (SWIG_IsOK(result)) {
        card_id = number;
        return static_cast<ServerPlayer *>(player_ptr);
    }

    return nullptr;
}

void LuaAI::filterEvent(TriggerEvent event, const QVariant &data)
{
    if (callback == 0)
        return;

    lua_State *L = room->getLuaState();

    pushCallback(L, __FUNCTION__);
    lua_pushinteger(L, event);
    SWIG_NewPointerObj(L, nullptr, SWIGTYPE_p_ServerPlayer, 0);
    SWIG_NewPointerObj(L, &data, SWIGTYPE_p_QVariant, 0);

    int error = lua_pcall(L, 4, 0, 0);
    if (error) {
        const char *error_msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        room->output(error_msg);
    }
}

%}
