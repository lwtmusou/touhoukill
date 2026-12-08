#include "updatedialog.h"
#include "engine.h"
#include "settings.h"
#include "updateverifier.h"

#include <QApplication>
#include <QDesktopServices>
#include <QFile>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QString>
#include <QUrl>
#include <QVBoxLayout>
#include <QVersionNumber>
#ifdef Q_OS_WIN
#include <QWinTaskbarButton>
#include <QWinTaskbarProgress>
#endif

namespace {

// Every artefact is signed as a sibling: UpdatePack.7z.sig sits next to
// UpdatePack.7z. The JSON never names the signature file, so a signature can
// never be pointed at a different object than the payload it arrived with.
QUrl signatureUrlFor(const QUrl &url)
{
    return QUrl(url.toString() + QString(".sig"));
}

} // namespace

UpdateDialog::UpdateDialog(QWidget *parent)
    : QDialog(parent)
    , bar(new QProgressBar)
    , lbl(new QLabel)
    , downloadManager(new QNetworkAccessManager(this))
#ifdef Q_OS_WIN
    , taskbarButton(nullptr)
#endif
    , m_stage(StageIdle)
    , m_busy(false)
{
    setWindowTitle(tr("Download/Update contents"));
    lbl->setVisible(false);

    connect(this, &UpdateDialog::busy, [this](bool busy) -> void {
        m_busy = busy;
    });

    for (int i = 0; i < UiMax; ++i) {
        currentVersion[i] = new QLabel;
        currentVersion[i]->setText(getVersionNumberForItem(static_cast<UpdateItem>(i)).toString());
        currentVersion[i]->setAlignment(Qt::AlignCenter);
        latestVersion[i] = new QLabel("X.X.X");
        latestVersion[i]->setAlignment(Qt::AlignCenter);
        updateButton[i] = new QPushButton(tr("Update"));
        // save the update item here for later use. See UpdateDialog::updateClicked
        updateButton[i]->setObjectName(QString::number(i));
        if (i == UiBase)
            updateButton[i]->setDefault(true);
        connect(updateButton[i], &QPushButton::clicked, this, &UpdateDialog::updateClicked);
        connect(this, &UpdateDialog::busy, updateButton[i], &QPushButton::setDisabled);
    }

    changelogBtn = new QPushButton(tr("Show Changelog"));
    connect(changelogBtn, &QPushButton::clicked, this, [this]() -> void {
        QDesktopServices::openUrl(QUrl(m_baseChangeLog));
    });

    bar->setMaximum(10000);

    QGridLayout *upperLayout = new QGridLayout;

    QLabel *c = new QLabel(tr("Current Version"));
    c->setAlignment(Qt::AlignCenter);
    QLabel *l = new QLabel(tr("Latest Version"));
    l->setAlignment(Qt::AlignCenter);

    upperLayout->addWidget(lbl, 0, 0, 1, 5);
    upperLayout->addWidget(c, 1, 1);
    upperLayout->addWidget(l, 1, 2);
    upperLayout->addWidget(new QLabel(tr("Base Contents")), 2, 0);
    upperLayout->addWidget(currentVersion[UiBase], 2, 1);
    upperLayout->addWidget(latestVersion[UiBase], 2, 2);
    upperLayout->addWidget(changelogBtn, 2, 3);
    upperLayout->addWidget(updateButton[UiBase], 2, 4);
    upperLayout->addWidget(new QLabel(tr("Hero Skin")), 3, 0);
    upperLayout->addWidget(currentVersion[UiSkin], 3, 1);
    upperLayout->addWidget(latestVersion[UiSkin], 3, 2);
    upperLayout->addWidget(updateButton[UiSkin], 3, 4);
    upperLayout->addWidget(new QLabel(tr("BGM")), 4, 0);
    upperLayout->addWidget(currentVersion[UiBgm], 4, 1);
    upperLayout->addWidget(latestVersion[UiBgm], 4, 2);
    upperLayout->addWidget(updateButton[UiBgm], 4, 4);

    upperLayout->addWidget(bar, 5, 0, 1, 5);

    setLayout(upperLayout);
}

void UpdateDialog::checkForUpdate()
{
    m_stage = StageJson;
    m_json.url = QUrl("https://www.touhousatsu.rocks/TouhouKillUpdate0.10.json");
    m_jsonSig.url = signatureUrlFor(m_json.url);
    beginFetch(m_json);
    beginFetch(m_jsonSig);
}

void UpdateDialog::beginFetch(UpdateDialog::Fetch &fetch)
{
    fetch.done = false;
    fetch.ok = false;
    fetch.data.clear();

    QNetworkRequest request;
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    request.setUrl(fetch.url);

    fetch.reply = downloadManager->get(request);

    Fetch *target = &fetch;
    connect(fetch.reply, &QNetworkReply::finished, this, [this, target]() -> void {
        target->ok = (target->reply->error() == QNetworkReply::NoError);
        target->data = target->reply->readAll();
        target->reply->deleteLater();
        target->reply = nullptr;
        target->done = true;
        onFetchFinished();
    });

    // Only the pack is big enough for the progress bar to mean anything.
    if (&fetch == &m_pack)
        connect(fetch.reply, &QNetworkReply::downloadProgress, this, &UpdateDialog::downloadProgress);
}

bool UpdateDialog::verifyArtefact(const UpdateDialog::Fetch &payload, const UpdateDialog::Fetch &signature,
                                  const QString &what)
{
    if (!payload.ok) {
        Config.AutoUpdateNeedsRestart = true;
        QMessageBox::critical(this, tr("Update Error"),
                              tr("An error occurred when downloading packages.\nCannot download %1.").arg(what));
        return false;
    }
    if (!signature.ok) {
        // A missing signature is not "this one does not need signing". Nothing
        // reaches the disk without one, that is the whole point of the change.
        Config.AutoUpdateNeedsRestart = true;
        QMessageBox::critical(this, tr("Update Error"),
                              tr("%1 has no signature file, so it cannot be trusted.").arg(what));
        return false;
    }

    const int key = UpdateVerifier::matchingKey(payload.data, signature.data);
    if (key < 0) {
        Config.AutoUpdateNeedsRestart = true;
        QMessageBox::critical(this, tr("Update Error"),
                              tr("%1 failed signature verification and was discarded.").arg(what));
        return false;
    }

    qDebug() << "update:" << what << "is signed by" << UpdateVerifier::keyName(key);
    return true;
}

void UpdateDialog::onFetchFinished()
{
    if (m_stage == StageJson) {
        if (!m_json.done || !m_jsonSig.done)
            return;

        // At startup nobody asked for this, so a failure stays quiet: no update
        // is offered and the game starts as usual.
        if (!m_json.ok) {
            Config.AutoUpdateDataRececived = true;
            Config.AutoUpdateNeedsRestart = true;
            return;
        }
        if (!UpdateVerifier::verify(m_json.data, m_jsonSig.data)) {
            qWarning() << "update: the update information failed signature verification, ignoring it";
            Config.AutoUpdateDataRececived = true;
            Config.AutoUpdateNeedsRestart = true;
            return;
        }

        Config.AutoUpdateDataRececived = true;
        parseUpdateJson(m_json.data);
    } else if (m_stage == StagePack) {
        if (!m_pack.done || !m_packSig.done || !m_script.done || !m_scriptSig.done)
            return;

        if (!verifyArtefact(m_script, m_scriptSig, tr("the update script"))
                || !verifyArtefact(m_pack, m_packSig, tr("the update pack"))) {
#ifdef Q_OS_WIN
            taskbarButton->progress()->hide();
#endif
            QDialog::reject();
            return;
        }

        writeDownloads();
    }
}

void UpdateDialog::parseUpdateJson(const QByteArray &raw)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(raw, &err);

    if (err.error != QJsonParseError::NoError) {
        Config.AutoUpdateNeedsRestart = true;
        return;
    }
    if (!doc.isObject()) {
        qDebug() << "error document when parsing update data";
        Config.AutoUpdateNeedsRestart = true;
        return;
    }

    QJsonObject fullOb = doc.object();

    do {
        QJsonObject ob;
        ob = fullOb.value("Base").toObject();
        if (!ob.contains("LatestVersion") || !ob.value("LatestVersion").isString()) {
            qDebug() << "Base LatestVersion field is incorrect";
            break;
        }

        parseVersionInfo(UiBase, ob);
    } while (false);

    do {
        QJsonObject ob;
        ob = fullOb.value("HeroSkin").toObject();
        if (!ob.contains("LatestVersion") || !ob.value("LatestVersion").isString()) {
            qDebug() << "HeroSkin LatestVersion field is incorrect";
            break;
        }

        parseVersionInfo(UiSkin, ob);
    } while (false);

    do {
        QJsonObject ob;
        ob = fullOb.value("BGM").toObject();
        if (!ob.contains("LatestVersion") || !ob.value("LatestVersion").isString()) {
            qDebug() << "BGM LatestVersion field is incorrect";
            break;
        }

        parseVersionInfo(UiBgm, ob);
    } while (false);

    for (int i = 0; i < UiMax; ++i) {
        if (m_updateContents[i].updatePack.isEmpty())
            updateButton[i]->setEnabled(false);
    }

    if (updateButton[UiBase]->isEnabled()) {
        if (m_updateContents[UiBase].updateScript.isEmpty()) {
            lbl->setText(tr("New Version %1(%3) available.<br />"
                            "But we don\'t support auto-updating from %2 to %1 on this platform.<br />"
                            "Please download the full package by clicking \"Update\" button on the \"Base Contents\" column.")
                             .arg(latestVersion[UiBase]->text())
                             .arg(getVersionNumberForItem(UiBase).toString())
                             .arg(m_baseVersionNumber));
            lbl->setTextFormat(Qt::RichText);
        } else {
            lbl->setText(tr("New Version %1(%3) available.<br />"
                            "We support auto-updating from %2 to %1 on this platform.<br />"
                            "Click \"Update\" button on the \"Base Contents\" column to update now.")
                             .arg(latestVersion[UiBase]->text())
                             .arg(getVersionNumberForItem(UiBase).toString())
                             .arg(m_baseVersionNumber));
            lbl->setTextFormat(Qt::RichText);
        }

        lbl->setVisible(true);
        exec();
    }
}

void UpdateDialog::parseVersionInfo(UpdateDialog::UpdateItem item, const QJsonObject &ob)
{
    QVersionNumber ver = QVersionNumber::fromString(ob.value("LatestVersionNumber").toString());
    latestVersion[item]->setText(ver.toString());

    if (item == UiBase) {
        if (ob.contains("ChangeLog"))
            m_baseChangeLog = ob.value("ChangeLog").toString();
        else
            changelogBtn->setVisible(false);

        m_baseVersionNumber = ob.value("LatestVersion").toString();
    }

    // Strictly newer only: a replayed old JSON must never install an older
    // build, that is what "signed" alone would still allow.
    if (ver > getVersionNumberForItem(item)) {
        // there is a new version available now!!
        QString from = QString("From") + getVersionNumberForItem(item).toString();
        if (ob.contains(from))
            parsePackageInfo(item, ob.value(from).toObject());
        else {
            QVersionNumber pref = QVersionNumber::commonPrefix(Sanguosha->getQVersionNumber(), ver);
            from = QString("From") + pref.toString();
            if (ob.contains(from))
                parsePackageInfo(item, ob.value(from).toObject());
            else
                parsePackageInfo(item, ob.value("FullPack").toObject());
        }
    }
}

QVersionNumber UpdateDialog::getVersionNumberForItem(UpdateDialog::UpdateItem item)
{
    switch (item) {
    case UiBase:
        return Sanguosha->getQVersionNumber();
    case UiSkin: {
        QVariant v = GetConfigFromLuaState(Sanguosha->getLuaState(), "withHeroSkin");

        QString s = v.toString();
        if (s == "N/A")
            return {};
        else if (s.length() != 0)
            return QVersionNumber::fromString(s);

        break;
    }
    case UiBgm: {
        QVariant v = GetConfigFromLuaState(Sanguosha->getLuaState(), "withBgm");

        QString s = v.toString();
        if (s == "N/A")
            return {};
        else if (s.length() != 0)
            return QVersionNumber::fromString(s);

        break;
    }
    default:
        break;
    }

    return {};
}

void UpdateDialog::updateClicked()
{
    QPushButton *btn = qobject_cast<QPushButton *>(sender());
    if (btn != nullptr) {
        // previously we save the update item to objectName, so we need to extract the update item from objectName
        bool ok = false;
        UpdateItem item = static_cast<UpdateItem>(btn->objectName().toInt(&ok));
        if (ok) {
            if (m_updateContents[item].updateScript.isEmpty())
                QDesktopServices::openUrl(QUrl(m_updateContents[item].updatePack));
            else {
                m_updateScript = m_updateContents[item].updateScript;
                m_updatePack = m_updateContents[item].updatePack;
                startDownload();
            }
        }
    }
}

void UpdateDialog::parsePackageInfo(UpdateDialog::UpdateItem item, const QJsonObject &ob)
{
#if defined(Q_OS_WIN)
    QJsonValue value = ob.value("Win");
#elif defined(Q_OS_ANDROID)
    QJsonValue value = ob.value("And");
#elif defined(Q_OS_MACOS)
    QJsonValue value = ob.value("Mac");
#else
    QJsonValue value = ob.value("Oth");
#endif
    if (value.isString()) {
        m_updateContents[item].updatePack = value.toString();
    } else if (value.isObject()) {
        QJsonObject updateOb = value.toObject();
        QString updateScript = updateOb.value("UpdateScript").toString();
        QString updatePack = updateOb.value("UpdatePack").toString();
        if (!updateScript.isEmpty() && !updatePack.isEmpty()) {
            m_updateContents[item].updateScript = updateScript;
            m_updateContents[item].updatePack = updatePack;
        }
    }
}

void UpdateDialog::startDownload()
{
    if (m_updatePack.isEmpty() || m_updateScript.isEmpty()) {
        QMessageBox::critical(this, tr("Update Error"), tr("An error occurred when downloading packages.\nURL is empty."));
        return;
    }

    emit busy(true);
    m_stage = StagePack;

    m_script.url = QUrl(m_updateScript);
    m_scriptSig.url = signatureUrlFor(m_script.url);
    m_pack.url = QUrl(m_updatePack);
    m_packSig.url = signatureUrlFor(m_pack.url);

    beginFetch(m_script);
    beginFetch(m_scriptSig);
    beginFetch(m_pack);
    beginFetch(m_packSig);

#ifdef Q_OS_WIN
    taskbarButton->progress()->reset();
    taskbarButton->progress()->show();
#endif
}

void UpdateDialog::writeDownloads()
{
#if defined(Q_OS_WIN)
    const QString pack_suffix = ".7z";
    const QString script_suffix = ".lua";
#elif defined(Q_OS_ANDROID)
    const QString pack_suffix = ".apk";
    const QString script_suffix = ".lua";
#else
    const QString pack_suffix = ".tar.xz";
    const QString script_suffix = ".sh";
#endif

    // Written from the buffers that were just verified, never re-read from the
    // network layer, so what runs is exactly what was signed.
    QFile script(QString("UpdateScript") + script_suffix);
    if (!script.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        Config.AutoUpdateNeedsRestart = true;
        QMessageBox::critical(this, tr("Update Error"),
                              tr("An error occurred when downloading packages.\nCannot write the update script."));
        QDialog::reject();
        return;
    }
    script.write(m_script.data);
    script.close();

#ifdef Q_OS_UNIX
    script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | QFile::ReadGroup | QFile::ExeGroup | QFile::ReadOther | QFile::ExeOther);
#endif

    QFile pack(QString("UpdatePack") + pack_suffix);
    if (!pack.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        Config.AutoUpdateNeedsRestart = true;
        QMessageBox::critical(this, tr("Update Error"),
                              tr("An error occurred when downloading packages.\nCannot write the update pack."));
        QDialog::reject();
        return;
    }
    pack.write(m_pack.data);
    pack.close();

    startUpdate();
}

void UpdateDialog::startUpdate()
{
#ifdef Q_OS_WIN
    taskbarButton->progress()->hide();
#endif
// we should run update script and then exit this main program.
#if defined(Q_OS_WIN)
    // The Lua interpreter ships with the game and is itself replaced by signed
    // updates only, so it is as trustworthy as this executable.
    QStringList arg;
    arg << "UpdateScript.lua" << QString::number(QCoreApplication::applicationPid());
    if (!QProcess::startDetached("lua.exe", arg, QCoreApplication::applicationDirPath())) {
        Config.AutoUpdateNeedsRestart = true;
        QMessageBox::critical(this, tr("Update Error"),
                              tr("Cannot start lua.exe, so the update cannot be installed."));
        QDialog::reject();
        return;
    }
#else
#ifdef Q_OS_ANDROID
    if (m_updateScript == "jni") {
        // call jni
    } else {
#endif
        QStringList arg;
        arg << "-c" << ("\"./UpdateScript.sh " + QString::number(QCoreApplication::applicationPid()) + "\"");
        QProcess::startDetached("sh", arg, QCoreApplication::applicationDirPath());
#ifdef Q_OS_ANDROID
    }
#endif
#endif

    QCoreApplication::exit(0);
    QDialog::accept();
}

void UpdateDialog::downloadProgress(quint64 downloaded, quint64 total)
{
    if (total == 0)
        return;
    bar->setValue(10000 * downloaded / total);
#ifdef Q_OS_WIN
    taskbarButton->progress()->setValue(10000 * downloaded / total);
#endif
}

void UpdateDialog::accept()
{
}

void UpdateDialog::reject()
{
    if (!m_busy)
        QDialog::reject();
}

void UpdateDialog::showEvent(QShowEvent *e)
{
    QDialog::showEvent(e);

#ifdef Q_OS_WIN
    taskbarButton = new QWinTaskbarButton(this);
    taskbarButton->setWindow(windowHandle());
    QWinTaskbarProgress *prog = taskbarButton->progress();
    prog->setVisible(false);
    prog->setMinimum(0);
    prog->reset();
    prog->setMaximum(10000);
#endif
}
