# Standalone Lua interpreter used by the external updater script.
#
#   qmake lua_updater.pro && jom     -> lua.exe
#
# Same 5.2.4 sources as the game, with LUA_UPDATER defined so that:
#   * os.execute really runs a command (the game build keeps the empty stub),
#   * os.waitprocess is available, which the standard library does not have.
# Console subsystem, dynamic CRT (/MD) like QSanguosha.exe, so no extra runtime
# has to be shipped next to it.

TEMPLATE = app
TARGET = lua
QT =
CONFIG += console c++11
CONFIG -= app_bundle
CONFIG -= qt

DEFINES += LUA_UPDATER
win32:DEFINES += _CRT_SECURE_NO_WARNINGS

INCLUDEPATH += $$PWD

# Every .c in this directory except the bytecode compiler, which the updater
# never uses.
LUA_SOURCES = $$files($$PWD/*.c)
LUA_SOURCES -= $$PWD/luac.c

SOURCES += $$LUA_SOURCES

HEADERS += \
    lapi.h \
    lcode.h \
    lctype.h \
    ldebug.h \
    ldo.h \
    lfunc.h \
    lgc.h \
    llex.h \
    llimits.h \
    lmem.h \
    lobject.h \
    lopcodes.h \
    lparser.h \
    lstate.h \
    lstring.h \
    ltable.h \
    ltm.h \
    lua.h \
    lua.hpp \
    luaconf.h \
    lualib.h \
    lundump.h \
    lvm.h \
    lzio.h
