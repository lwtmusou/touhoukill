# Standalone checker for the update signature format.
#
#   qmake && jom        -> updateverify.exe
#   updateverify <payload> <signature.sig> <public key>
#
# Not part of the game build; it exists so the C++ verifier and the Python
# signing script can be tested against each other without shipping a game.

TEMPLATE = app
TARGET = updateverify
QT = core
CONFIG += console c++11
CONFIG -= app_bundle

INCLUDEPATH += ../../src/core

SOURCES += \
    verify.cpp \
    ../../src/core/updateverifier.cpp \
    ../../src/core/crypto/p256.c

HEADERS += \
    ../../src/core/updateverifier.h \
    ../../src/core/crypto/p256.h
