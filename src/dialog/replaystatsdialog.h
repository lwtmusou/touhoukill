#ifndef _REPLAY_STATS_DIALOG_H
#define _REPLAY_STATS_DIALOG_H

#include "replaystats.h"

#include <QDialog>
#include <QList>
#include <QMap>
#include <QStringList>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;

// Lets the player pick a data source (saved replays, server winner logs or
// the structured server game log) and the modes to count (each mode carries
// its seat count).
class ReplayStatsDialog : public QDialog
{
    Q_OBJECT

public:
    // Values match the source kinds used by ReplayStatsStore::fingerprint().
    enum Source { ReplaySource = 0, WinnerLogSource = 1, GameLogSource = 2 };

    explicit ReplayStatsDialog(const QString &folder, QWidget *parent = nullptr);

    QString folder() const { return m_folder; }
    QStringList selectedModes() const { return m_modes; }
    QMap<QString, ReplayModeStats> stats() const { return m_stats; }
    QMap<QString, QMap<QString, ReplayModeStats> > versionStats() const { return m_versionStats; }
    Source source() const { return m_source; }
    int scannedFiles() const { return m_scannedFiles; }

private slots:
    void sourceChanged(int index);
    void changeFolder();
    void selectAll();
    void clearSelection();
    void restoreDefaults();
    void startCount();
    void openSaved();
    void deleteSaved();

private:
    void setFolder(const QString &folder);
    QStringList defaultModes() const;
    QString defaultWinnerFolder() const;
    QStringList checkedModes() const;
    void reloadSavedList();
    void applySnapshot(const ReplayStatsSnapshot &snapshot);
    void rememberFolder();

    QString m_folder;
    QString m_recordFolder;
    QString m_winnerFolder;
    Source m_source;
    int m_scannedFiles;
    QLabel *m_folderLabel;
    QComboBox *m_sourceCombo;
    QListWidget *m_modeList;
    QListWidget *m_savedList;
    QPushButton *m_openSavedButton;
    QPushButton *m_deleteSavedButton;
    QList<ReplayStatsSnapshot> m_saved;
    QStringList m_modes;
    QMap<QString, ReplayModeStats> m_stats;
    QMap<QString, QMap<QString, ReplayModeStats> > m_versionStats;
};

// One tab per counted mode, laid out like the reference spreadsheet: a role
// sheet (identity / total games / wins / win rate), a general sheet (English
// and Chinese name, pick rate, per-role games / wins / win rate / tendency and
// a total group) with click-to-sort headers, search and filters, plus a
// version comparison sheet when replays come from more than one version.
class ReplayStatsResultDialog : public QDialog
{
    Q_OBJECT

public:
    ReplayStatsResultDialog(const QString &folder, const QStringList &modes,
                            const QMap<QString, ReplayModeStats> &stats,
                            const QMap<QString, QMap<QString, ReplayModeStats> > &versionStats,
                            int sourceKind, int scannedFiles, QWidget *parent = nullptr);

    // The exported table as CSV text (without the UTF-8 BOM).
    QString buildCsv() const;
    // One flat table: one row per camp / general / hegemony combo (with BOM added on save).
    QString buildFlatCsv() const;
    // Multi-sheet Excel workbook (.xlsx) with real numeric and percentage cells.
    QByteArray buildXlsx() const;

private slots:
    void exportCsv();
    void exportFlatCsv();
    void exportXlsx();

private:
    QWidget *buildModePage(const QString &mode, const ReplayModeStats &stats,
                           const QMap<QString, ReplayModeStats> &versions);

    QString m_folder;
    QStringList m_modes;
    QMap<QString, ReplayModeStats> m_stats;
    QMap<QString, QMap<QString, ReplayModeStats> > m_versionStats;
    bool m_winnerLog;
    bool m_gameLog;
    QMap<QString, QWidget *> m_modePages;   // filter state carriers per mode, built by buildModePage
};

#endif
