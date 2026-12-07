#ifndef _GENERAL_OVERVIEW_H
#define _GENERAL_OVERVIEW_H

class General;
class Skill;
class QCommandLinkButton;

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDialog>
#include <QElapsedTimer>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidgetItem>
#include <QVBoxLayout>

class GeneralOverview;
class QShowEvent;
class QTimer;
class QToolButton;

class GeneralSearch : public QDialog
{
    Q_OBJECT

public:
    explicit GeneralSearch(GeneralOverview *parent);

    // Drops every condition without asking for a new search; the overview calls this whenever
    // the filter is discarded, so that reopening the dialog starts from a clean state
    void resetFields();

private:
    QCheckBox *include_hidden_checkbox;
    QLineEdit *keyword_edit;
    QButtonGroup *gender_buttons;
    QButtonGroup *kingdom_buttons;
    QSpinBox *maxhp_lower_spinbox;
    QSpinBox *maxhp_upper_spinbox;
    QPushButton *select_all_button;
    QPushButton *unselect_all_button;
    QPushButton *select_all_kingdoms_button;
    QPushButton *unselect_all_kingdoms_button;
    QButtonGroup *package_buttons;
    QLabel *result_label;
    QToolButton *more_button;
    QWidget *more_panel;
    QTimer *refresh_timer;
    // Set while the fields are being reset in code, so the toggled signals stay quiet
    bool suppress_search = false;

signals:
    void search(bool include_hidden, const QString &keyword, const QStringList &genders, const QStringList &kingdoms, int lower, int upper,
                const QStringList &packages);

protected:
    void accept() override;

private:
    QWidget *createInfoTab();
    QLayout *createButtonLayout();
    QWidget *createSectionHeader(const QString &title, QPushButton *select_all, QPushButton *unselect_all);

private slots:
    void clearAll();
    void emitSearch();
    void scheduleSearch();
    void onMoreToggled(bool checked);
    void fitToContents();
    void setResultCount(int count);
    void selectAllKingdoms();
    void unselectAllKingdoms();
    void selectAllPackages();
    void unselectAllPackages();
};

namespace Ui {
class GeneralOverview;
}

class GeneralOverview : public QDialog
{
    Q_OBJECT

public:
    explicit GeneralOverview(QWidget *parent = nullptr);
    ~GeneralOverview() override;
    void fillGenerals(const QList<const General *> &generals, bool init = true);

    static GeneralOverview *getInstance(QWidget *main_window);

signals:
    // Emitted after every render so the search dialog can show how many generals are listed
    void searchFinished(int count);

private:
    Ui::GeneralOverview *ui;
    QVBoxLayout *button_layout;
    GeneralSearch *general_search;

    QString origin_window_title;
    QList<const General *> all_generals;
    // Every general handed in by the caller, before the mode split
    QList<const General *> total_generals;
    // Whether the table currently shows the hegemony generals
    bool hegemony_page = false;
    // Guards the cheat request against a double click on the same row
    QString last_swap_general;
    QElapsedTimer last_swap_clock;

    void resetButtons();
    void addLines(const Skill *skill);
    void showGeneralCard(const QPixmap &pixmap);
    void addCopyAction(QCommandLinkButton *button);
    bool hasSkin(const QString &general_name);
    QString getIllustratorInfo(const QString &general_name);
    QString getOriginInfo(const QString &general_name);
    QList<const General *> generalsInCurrentMode() const;
    void renderGenerals(const QList<const General *> &generals);
    void refreshByMode();
    // slot_known is false for the double click path, which still has to ask which slot to replace
    void applyTransfiguration(bool isSecondaryHero, bool slot_known);
    bool askGeneralSlot(bool &isSecondaryHero);
    void updateChangeButtons(const General *general);
    void updateCheatButtons();

protected:
    void showEvent(QShowEvent *event) override;

public slots:
    void startSearch(bool include_hidden, const QString &keyword, const QStringList &genders, const QStringList &kingdoms, int lower, int upper,
                     const QStringList &packages);

private slots:
    void playAudioEffect();
    void copyLines();
    void askTransfiguration();
    void askChangeSkin();
    void fillAllGenerals();
    void onModeToggled(bool hegemony);
    void on_tableWidget_itemSelectionChanged();
    void on_tableWidget_itemDoubleClicked(QTableWidgetItem *item);
};

#endif
