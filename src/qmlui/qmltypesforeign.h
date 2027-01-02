#ifndef QMLTYPESFOREIGN_H
#define QMLTYPESFOREIGN_H

// Tooling-only QML type descriptors for rocks.touhousatsu.
// This header is NEVER compiled into the application binary and its generated
// moc/registrar C++ output is never linked. It is only run through
// "moc --output-json" + qmltyperegistrar --generate-qmltypes by qmltypes.pri to
// produce .qmltypes metadata for qmllint / qmlls (VS Code QML extension).
// Runtime registration stays in qmlui.cpp and roomscene.cpp.
// Keep the wrappers below in sync with the qmlRegister* calls there.

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include "card.h"
#include "cardcontainer.h"
#include "client.h"
#include "clientplayer.h"
#include "engine.h"
#include "general.h"
#include "mainwindow.h"
#include "photo.h"
#include "player.h"
#include "protocol.h"
#include "qmlui.h"
#include "roomscene.h"
#include "settings.h"
#include "skill.h"
#include "standard.h"

#undef Sanguosha
#undef Config

class QmlTypesCppRoomScene : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CppRoomScene)
    QML_FOREIGN(RoomScene)
};

class QmlTypesCppPhoto : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CppPhoto)
    QML_FOREIGN(Photo)
};

class QmlTypesCppCardContainer : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CppCardContainer)
    QML_FOREIGN(CardContainer)
};

class QmlTypesG : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(G)
    QML_SINGLETON
    QML_FOREIGN(TouhouKillQmlUiGlobal)
};

class QmlTypesServerInfo : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ServerInfo)
    QML_SINGLETON
    QML_FOREIGN(TouhouKillServerInfoStruct)
};

class QmlTypesSanguosha : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Sanguosha)
    QML_SINGLETON
    QML_FOREIGN(Engine)
};

class QmlTypesConfig : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Config)
    QML_SINGLETON
    QML_FOREIGN(Settings)
};

class QmlTypesMainWindowInstance : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(MainWindowInstance)
    QML_SINGLETON
    QML_FOREIGN(MainWindow)
};

class QmlTypesCard : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Card)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(Card)
};

class QmlTypesEquipCard : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(EquipCard)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(EquipCard)
};

class QmlTypesPlayer : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Player)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(Player)
};

class QmlTypesClient : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Client)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(Client)
};

class QmlTypesClientPlayer : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ClientPlayer)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(ClientPlayer)
};

class QmlTypesGeneral : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(General)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(General)
};

class QmlTypesSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Skill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(Skill)
};

class QmlTypesViewAsSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ViewAsSkill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(ViewAsSkill)
};

class QmlTypesFilterSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(FilterSkill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(FilterSkill)
};

class QmlTypesProhibitSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ProhibitSkill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(ProhibitSkill)
};

class QmlTypesDistanceSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(DistanceSkill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(DistanceSkill)
};

class QmlTypesMaxCardsSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(MaxCardsSkill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(MaxCardsSkill)
};

class QmlTypesTargetModSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(TargetModSkill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(TargetModSkill)
};

class QmlTypesAttackRangeSkill : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AttackRangeSkill)
    QML_UNCREATABLE("Not creatable")
    QML_FOREIGN(AttackRangeSkill)
};

class QmlTypesQSanProtocol : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(QSanProtocol)
    QML_UNCREATABLE("Namespace")
    QML_FOREIGN_NAMESPACE(QSanProtocol)
};

#endif // QMLTYPESFOREIGN_H
