#ifndef _CARD_OVERVIEW_H
#define _CARD_OVERVIEW_H

#include "card.h"

#include <QDialog>
#include <QMap>
#include <QTableWidgetItem>

class MainWindow;
class QAction;
class QLabel;
class QLineEdit;
class QMenu;
class QTimer;
class QToolButton;

namespace Ui {
class CardOverview;
}

class CardOverview;

// One entry of a filter drop-down: the raw value the engine uses and the label shown to the player
typedef QPair<QString, QString> SearchChoice;

class CardSearch : public QDialog
{
    Q_OBJECT

public:
    explicit CardSearch(CardOverview *parent);

    // Drops every condition without asking for a new search; the overview calls this whenever the
    // filter is discarded, so that reopening the dialog starts from a clean state
    void resetFields();
    // Rebuilds the drop-down choices from the cards the table currently holds, so the menus only
    // offer values that can actually be found
    void setAvailableCards(const QList<int> &card_ids);

    // Empty value means "any"; both the keyword and the drop-downs are read by the overview
    QMap<QString, QString> filters() const;
    QString keyword() const;

private:
    QLineEdit *keyword_edit;
    QLabel *result_label;
    QTimer *refresh_timer;
    QMap<QString, QToolButton *> filter_buttons;
    QMap<QString, QString> filter_values;
    // Set while the fields are being reset in code, so the text signals stay quiet
    bool suppress_search = false;

    QToolButton *createFilterButton(const QString &category, const QString &title);
    void rebuildMenu(const QString &category, const QList<QPair<QString, QString> > &choices);
    void updateFilterButton(const QString &category);

signals:
    void search();

protected:
    void accept() override;

private slots:
    void clearAll();
    void emitSearch();
    void scheduleSearch();
    void setResultCount(int count);
    void onFilterTriggered(QAction *action);
};

class CardOverview : public QDialog
{
    Q_OBJECT

public:
    static CardOverview *getInstance(QWidget *main_window);

    explicit CardOverview(QWidget *parent = nullptr);
    void loadFromAll();
    void loadFromList(const QList<const Card *> &list);

    ~CardOverview() override;

    // Right-clicking a type in the filter menu drops the other two, leaving only the clicked one
    void soloTypeFilter(QAction *action);

signals:
    // Emitted after every render so the search dialog can show how many cards are listed
    void searchFinished(int count);

private:
    Ui::CardOverview *ui;
    CardSearch *card_search;

    // Every card id, before the mode and condition split; empty while the table shows an ad hoc list
    QList<int> all_card_ids;
    // Which card pool the table currently lists
    enum Page { NormalPage, HegemonyPage, ReformPage };
    Page current_page = NormalPage;

    QAction *basic_filter_action;
    QAction *trick_filter_action;
    QAction *equip_filter_action;

    void addCard(int i, const Card *card);
    bool cardInPage(const Card *card) const;
    void refreshList();
    void fillRows(const QList<int> &card_ids);
    bool isTypeShown(Card::CardType type) const;
    void relayoutSearchChoices();

private slots:
    void on_femalePlayButton_clicked();
    void on_malePlayButton_clicked();
    void on_playAudioEffectButton_clicked();
    void on_tableWidget_itemDoubleClicked(QTableWidgetItem *item);
    void on_tableWidget_itemSelectionChanged();
    void onModeToggled(bool hegemony);
    void onTypeFilterTriggered();
    void askCard();

public slots:
    void startSearch();
};

#endif
