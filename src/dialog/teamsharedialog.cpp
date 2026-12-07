#include "teamsharedialog.h"

#include "settings.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QVBoxLayout>

TeamShareDialog::TeamShareDialog(const QString &mode, QWidget *parent)
    : QDialog(parent)
    , m_mode(mode)
{
    setWindowTitle(tr("Team sharing"));

    m_pool = new QCheckBox(tr("Share general candidates with teammates"));
    m_hand = new QCheckBox(tr("Share hand cards with teammates"));
    m_pool->setChecked(Config.value(QString("TeamShare/%1/Pool").arg(m_mode), true).toBool());
    m_hand->setChecked(Config.value(QString("TeamShare/%1/Hand").arg(m_mode), true).toBool());

    QLabel *hint = new QLabel(tr("Only teammates of the same side are affected. Every seat still chooses from its own "
                                 "candidates; clicking a teammate's candidate only recommends it to him."));
    hint->setWordWrap(true);
    hint->setMinimumWidth(360);

    QLabel *hand_hint = new QLabel(tr("With hand sharing on, right-click a teammate's avatar during the game to view "
                                      "his hand as large cards; close that view with the X in its top-right corner."));
    hand_hint->setWordWrap(true);
    hand_hint->setMinimumWidth(360);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &TeamShareDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(m_pool);
    layout->addWidget(m_hand);
    layout->addWidget(hint);
    layout->addWidget(hand_hint);
    layout->addWidget(buttons);
    setLayout(layout);
}

void TeamShareDialog::save()
{
    Config.setValue(QString("TeamShare/%1/Pool").arg(m_mode), m_pool->isChecked());
    Config.setValue(QString("TeamShare/%1/Hand").arg(m_mode), m_hand->isChecked());
    accept();
}
