#ifndef _CHOOSE_GENERAL_DIALOG_H
#define _CHOOSE_GENERAL_DIALOG_H

class General;

#include "TimedProgressBar.h"

#include <QButtonGroup>
#include <QDialog>
#include <QGroupBox>
#include <QLabel>
#include <QMap>
#include <QSet>
#include <QToolButton>

class OptionButton : public QToolButton
{
    Q_OBJECT

public:
    explicit OptionButton(const QString &icon_path, const QString &caption = "", QWidget *parent = nullptr);

protected:
    void mouseDoubleClickEvent(QMouseEvent * /*event*/) override;

signals:
    void double_clicked();
};

class ChooseGeneralDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ChooseGeneralDialog(const QStringList &general_names, QWidget *parent, bool view_only = false, const QString &title = QString());

public slots:
    void done(int /*unused*/) override;

protected:
    QDialog *m_freeChooseDialog;

    void showEvent(QShowEvent *event) override;

private:
    QSanCommandProgressBar *progress_bar;
    // Teammate sharing: every partner gets his own strip below ours and a click only
    // recommends. The choice itself stays with the seat that owns the pool. Each partner
    // gets his own strip, so a mode with more partners needs no change here.
    QStringList m_mate_names;
    QMap<QString, QLabel *> m_mate_hints;
    QMap<QString, OptionButton *> m_own_buttons;
    QMap<QString, QMap<QString, OptionButton *>> m_mate_buttons;
    // Names our partners have recommended: the mark has to survive the first layout pass
    QSet<QString> m_recommended;
    // Names a partner already picked, marked in both his strip and ours
    QSet<QString> m_picked;
    // The general we suggested to each partner, so our own suggestion stays visible on his card
    QMap<QString, QString> m_mine_recommends;

    void markRecommended(const QString &generalName);
    void markPicked(const QString &generalName);
    void markMineRecommend(const QString &mateName, const QString &generalName);

private slots:
    void freeChoose();
    void recommendToMate();
    void onMatePicked(const QString &mateName, const QString &generalName);
    void onMateRecommend(const QString &mateName, const QString &generalName);
};

class FreeChooseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FreeChooseDialog(QWidget *parent, bool pair_choose = false);

private:
    QButtonGroup *group;
    bool pair_choose;
    QWidget *createTab(const QList<const General *> &generals);

private slots:
    void chooseGeneral();
    void uncheckExtraButton(QAbstractButton *button);

signals:
    void general_chosen(const QString &name);
    void pair_chosen(const QString &first, const QString &second);
};

#endif
