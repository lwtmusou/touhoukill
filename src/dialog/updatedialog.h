#ifndef UPDATE_DIALOG_H_
#define UPDATE_DIALOG_H_

#include <QByteArray>
#include <QDialog>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUrl>

class QWidget;
class QString;
class QVersionNumber;
class QProgressBar;
class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
#ifdef Q_OS_WIN
class QWinTaskbarButton;
#endif
class QShowEvent;

class UpdateDialog : public QDialog
{
    Q_OBJECT

private:
    struct UpdateContents
    {
        QString updateScript;
        QString updatePack;
    };

    enum UpdateItem
    {
        UiBase,
        UiSkin,
        UiBgm,

        UiMax,
    };

    // One download together with the .sig that has to arrive beside it.
    struct Fetch
    {
        Fetch()
            : reply(nullptr)
            , done(false)
            , ok(false)
        {
        }

        QUrl url;
        QByteArray data;
        QNetworkReply *reply;
        bool done;
        bool ok;
    };

    enum Stage
    {
        StageIdle,
        StageJson,
        StagePack,
    };

public:
    explicit UpdateDialog(QWidget *parent = nullptr);

private:
    QProgressBar *bar;
    QLabel *lbl;
    QNetworkAccessManager *downloadManager;
    QPushButton *changelogBtn;

    QLabel *currentVersion[UiMax];
    QLabel *latestVersion[UiMax];
    QPushButton *updateButton[UiMax];

#ifdef Q_OS_WIN
    QWinTaskbarButton *taskbarButton;
#endif

    UpdateContents m_updateContents[UiMax];
    QString m_baseChangeLog;
    QString m_baseVersionNumber;

    QString m_updateScript;
    QString m_updatePack;

    Fetch m_json;
    Fetch m_jsonSig;
    Fetch m_script;
    Fetch m_scriptSig;
    Fetch m_pack;
    Fetch m_packSig;

    Stage m_stage;
    bool m_busy;

    void startUpdate();
    void beginFetch(Fetch &fetch);
    void onFetchFinished();
    bool verifyArtefact(const Fetch &payload, const Fetch &signature, const QString &what);
    void writeDownloads();
    void parseUpdateJson(const QByteArray &raw);

    void parseVersionInfo(UpdateItem item, const QJsonObject &ob);
    void parsePackageInfo(UpdateItem item, const QJsonObject &ob);
    QVersionNumber getVersionNumberForItem(UpdateItem item);

signals:
    void busy(bool);

private slots:
    void updateClicked();
    void startDownload();
    void downloadProgress(quint64 downloaded, quint64 total);

public slots:
    void accept() override;
    void reject() override;

    void checkForUpdate();

protected:
    void showEvent(QShowEvent *event) override;
};

#endif
