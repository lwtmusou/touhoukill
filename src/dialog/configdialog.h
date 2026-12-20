#ifndef _CONFIG_DIALOG_H
#define _CONFIG_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QStringList>

class QCheckBox;
class QListWidget;
class QTableWidget;

namespace Ui {
class ConfigDialog;
}

class ConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConfigDialog(QWidget *parent = nullptr);
    ~ConfigDialog() override;

    void accept() override;

private:
    Ui::ConfigDialog *ui;

    QCheckBox *enableHotkeyCheckBox;
    QTableWidget *hotkeyTable;
    QListWidget *easyTextList;
    QStringList initialEasyTexts;

    void showFont(QLineEdit *lineedit, const QFont &font);
    void buildHotkeyTab();
    void buildPhraseTab();
    void moveEasyText(int delta);
    bool validateHotkeys();
    void saveShortcutSettings();

private slots:
    void on_setTextEditColorButton_clicked();
    void on_setTextEditFontButton_clicked();
    void on_changeAppFontButton_clicked();
    void on_resetBgMusicButton_clicked();
    void on_browseBgMusicButton_clicked();
    void on_resetBgButton_clicked();
    void on_browseBgButton_clicked();
    void on_resetTableBgButton_clicked();
    void on_browseTableBgButton_clicked();
    void on_resetRecordPathButton_clicked();
    void on_browseRecordPathButton_clicked();
    void on_replayStatsButton_clicked();
    void resetHotkeyTable();
    void addEasyText();
    void editEasyText();
    void removeEasyText();
    void moveEasyTextUp();
    void moveEasyTextDown();
    void resetEasyTexts();
    void saveConfig();

signals:
    void bg_changed();
    void tableBg_changed();
};

#endif
