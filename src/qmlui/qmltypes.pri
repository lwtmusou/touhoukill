# Tooling-only QML module metadata for rocks.touhousatsu (qmllint / qmlls).
# Normal builds produce qml-modules/rocks/touhousatsu/{qmldir,rocks.qmltypes}
# under $$OUT_PWD. Runtime QML registration stays in qmlui.cpp and roomscene.cpp;
# none of the moc or qmltyperegistrar C++ files generated here is compiled/linked.

qtPrepareLibExecTool(QML_TYPEREGISTRAR, qmltyperegistrar)

# Resolve Qt metatypes JSON for base/foreign classes. Filenames on disk are
# qt6<module>_metatypes.json, optionally with ABI/build-type suffixes.
QML_FOREIGN_QT_DEPS = $$replace(QT, -private$, '')
QML_FOREIGN_QT_DEPS += $$replace(QT_PRIVATE, -private$, '')
QML_FOREIGN_QT_DEPS = $$resolve_depends(QML_FOREIGN_QT_DEPS, "QT.", ".depends" ".run_depends")
QML_FOREIGN_QT_DEPS = $$replace(QML_FOREIGN_QT_DEPS, _private$, '')
QML_FOREIGN_QT_DEPS = $$unique(QML_FOREIGN_QT_DEPS)

QML_FOREIGN_BUILD_TYPES = minsizerel release relwithdebinfo debug
CONFIG(debug, debug|release): QML_FOREIGN_BUILD_TYPES = $$reverse(QML_FOREIGN_BUILD_TYPES)

QML_FOREIGN_METATYPES_DIR = $$[QT_INSTALL_ARCHDATA]/metatypes
for(dep, QML_FOREIGN_QT_DEPS) {
    qt_class_name = $$eval(QT.$${dep}.module)
    !isEmpty(qt_class_name) {
        mt_base = $$lower($$replace(qt_class_name, "^Qt", "qt6"))
        found_mt =
        for(build_type, QML_FOREIGN_BUILD_TYPES) {
            mt_candidate = $$QML_FOREIGN_METATYPES_DIR/$${mt_base}$${ABI}_$${build_type}_metatypes.json
            exists($$mt_candidate) {
                found_mt = $$mt_candidate
                break()
            }
        }
        isEmpty(found_mt) {
            mt_plain = $$QML_FOREIGN_METATYPES_DIR/$${mt_base}_metatypes.json
            exists($$mt_plain): found_mt = $$mt_plain
        }
        !isEmpty(found_mt): QML_FOREIGN_QT_METATYPES += $$found_mt
    }
}
QML_FOREIGN_TYPES_ARG = $$join(QML_FOREIGN_QT_METATYPES, ',', '--foreign-types=')

QML_MODULE_IMPORT_ROOT = $$OUT_PWD/qml-modules
QML_MODULE_DIR = $$QML_MODULE_IMPORT_ROOT/rocks/touhousatsu
QML_MODULE_QMLTYPES_REL = qml-modules/rocks/touhousatsu/rocks.qmltypes
QML_MODULE_QMLDIR_FILE = $$QML_MODULE_DIR/qmldir

QML_MODULE_QMLDIR_CONTENT = \
    "module rocks.touhousatsu" \
    "import QtQuick" \
    "import QtQml" \
    "typeinfo rocks.qmltypes"
write_file($$QML_MODULE_QMLDIR_FILE, QML_MODULE_QMLDIR_CONTENT)|error("Failed to write qmldir")

# Headers containing the foreign QML types and their project base classes.
QML_FOREIGN_HEADER = $$_PRO_FILE_PWD_/src/qmlui/qmltypesforeign.h
QML_FOREIGN_META_HEADERS = \
    $$QML_FOREIGN_HEADER \
    $$_PRO_FILE_PWD_/src/qmlui/roomscene.h \
    $$_PRO_FILE_PWD_/src/qmlui/photo.h \
    $$_PRO_FILE_PWD_/src/qmlui/cardcontainer.h \
    $$_PRO_FILE_PWD_/src/qmlui/qmlui.h \
    $$_PRO_FILE_PWD_/src/core/card.h \
    $$_PRO_FILE_PWD_/src/core/player.h \
    $$_PRO_FILE_PWD_/src/client/client.h \
    $$_PRO_FILE_PWD_/src/client/clientplayer.h \
    $$_PRO_FILE_PWD_/src/core/general.h \
    $$_PRO_FILE_PWD_/src/core/skill.h \
    $$_PRO_FILE_PWD_/src/core/protocol.h \
    $$_PRO_FILE_PWD_/src/package/standard.h \
    $$_PRO_FILE_PWD_/src/core/engine.h \
    $$_PRO_FILE_PWD_/src/core/settings.h \
    $$_PRO_FILE_PWD_/src/dialog/mainwindow.h

# Keep in sync with QML_FOREIGN_META_HEADERS above (qmltype_meta_<base>.cpp.json).
QML_FOREIGN_META_JSONS = \
    qmltype_meta_qmltypesforeign.cpp.json \
    qmltype_meta_roomscene.cpp.json \
    qmltype_meta_photo.cpp.json \
    qmltype_meta_cardcontainer.cpp.json \
    qmltype_meta_qmlui.cpp.json \
    qmltype_meta_card.cpp.json \
    qmltype_meta_player.cpp.json \
    qmltype_meta_client.cpp.json \
    qmltype_meta_clientplayer.cpp.json \
    qmltype_meta_general.cpp.json \
    qmltype_meta_skill.cpp.json \
    qmltype_meta_protocol.cpp.json \
    qmltype_meta_standard.cpp.json \
    qmltype_meta_engine.cpp.json \
    qmltype_meta_settings.cpp.json \
    qmltype_meta_mainwindow.cpp.json

# Each rule has a real command producing its .json target (safe for clean and
# incremental builds, including parallel make). Prefix qmltype_meta_ avoids
# colliding with the normal moc_*.cpp outputs in $$OUT_PWD.
qml_meta_moc.input = QML_FOREIGN_META_HEADERS
qml_meta_moc.output = qmltype_meta_${QMAKE_FILE_BASE}.cpp.json
qml_meta_moc.commands = ${QMAKE_FUNC_mocCmdBase} --output-json ${QMAKE_FILE_IN} -o qmltype_meta_${QMAKE_FILE_BASE}.cpp
qml_meta_moc.depends = $$moc_predefs.output
qml_meta_moc.CONFIG = no_link
QMAKE_EXTRA_COMPILERS += qml_meta_moc

QML_FOREIGN_REG_OUT = $$OUT_PWD/qmltype_meta_reg.cpp
qml_module_qmltypes.input = QML_FOREIGN_HEADER
qml_module_qmltypes.output = $$QML_MODULE_QMLTYPES_REL
qml_module_qmltypes.commands = $$QML_TYPEREGISTRAR --generate-qmltypes=$$QML_MODULE_QMLTYPES_REL --import-name=rocks.touhousatsu --major-version=1 --minor-version=0 $$QML_FOREIGN_TYPES_ARG -o $$QML_FOREIGN_REG_OUT $$QML_FOREIGN_META_JSONS
qml_module_qmltypes.depends = $$QML_FOREIGN_META_JSONS $$QML_MODULE_QMLDIR_FILE
qml_module_qmltypes.CONFIG = no_link target_predeps
QMAKE_EXTRA_COMPILERS += qml_module_qmltypes
