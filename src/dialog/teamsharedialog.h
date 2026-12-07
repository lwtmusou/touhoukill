#ifndef _TEAM_SHARE_DIALOG_H
#define _TEAM_SHARE_DIALOG_H

#include <QDialog>

class QCheckBox;

// Per mode switches for the teammate sharing feature. They live in the game
// mode list instead of the room panel, because they have to be decided before
// the room is created and they are part of the setup sent to every client.
class TeamShareDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TeamShareDialog(const QString &mode, QWidget *parent = nullptr);

private:
    QString m_mode;
    QCheckBox *m_pool;
    QCheckBox *m_hand;

private slots:
    void save();
};

#endif
