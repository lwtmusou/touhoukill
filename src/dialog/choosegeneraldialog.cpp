#include "choosegeneraldialog.h"
#include "SkinBank.h"
#include "client.h"
#include "engine.h"
#include "general.h"
#include "protocol.h"
#include "settings.h"

#include <QApplication>
#include <QCheckBox>
#include <QDesktopWidget>
#include <QFontMetrics>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSignalMapper>
#include <QTabWidget>
#include <QTimerEvent>

using namespace QSanProtocol;

OptionButton::OptionButton(const QString &icon_path, const QString &caption, QWidget *parent)
    : QToolButton(parent)
{
    QPixmap pixmap(icon_path);
    QIcon icon(pixmap);

    setIcon(icon);
    setIconSize(pixmap.size());

    if (!caption.isEmpty()) {
        setText(caption);
        setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

        QFont font = Config.SmallFont;
        font.setPixelSize(Config.SmallFont.pixelSize() - 8);
        setFont(font);
    }
}

void OptionButton::mouseDoubleClickEvent(QMouseEvent *e)
{
    emit double_clicked();
    QToolButton::mouseDoubleClickEvent(e);
}

ChooseGeneralDialog::ChooseGeneralDialog(const QStringList &general_names, QWidget *parent, bool view_only, const QString &title)
    : QDialog(parent)
{
    m_freeChooseDialog = nullptr;
    if (title.isEmpty())
        setWindowTitle(tr("Choose general"));
    else
        setWindowTitle(title);

    QString lord_name;

    QList<const General *> generals;
    foreach (QString general_name, general_names) {
        if (general_name.contains("(lord)")) {
            general_name.chop(6);
            lord_name = general_name;
            continue;
        }
        const General *general = Sanguosha->getGeneral(general_name);
        generals << general;
    }

    // Which partners have a pool to show. Decided before the icons are sized: the strip below
    // takes screen space that our own pool has to leave free.
    QStringList mate_names;
    if (!view_only && ServerInfo.TeamPoolShare && ClientInstance != nullptr) {
        foreach (const QString &name, ClientInstance->teamPoolNames()) {
            if (!ClientInstance->teamPoolOf(name).isEmpty())
                mate_names << name;
        }
    }

    QSignalMapper *mapper = new QSignalMapper(this);
    QList<OptionButton *> buttons;
    bool tooManyManyGenerals = (generals.length() > G_COMMON_LAYOUT.m_chooseGeneralBoxNoIconThreshold);
    bool tooManyGenerals = (generals.length() > G_COMMON_LAYOUT.m_chooseGeneralBoxSwitchIconSizeThreshold);
    bool no_icon = false;
    QSize icon_size;
    QSanRoomSkin::GeneralIconSize icon_type = QSanRoomSkin::S_GENERAL_ICON_SIZE_CARD;
    if (tooManyManyGenerals) {
        no_icon = true;
    } else {
        if (tooManyGenerals) {
            icon_type = QSanRoomSkin::S_GENERAL_ICON_SIZE_LARGE;
            icon_size = G_COMMON_LAYOUT.m_chooseGeneralBoxDenseIconSize;
        } else {
            icon_type = QSanRoomSkin::S_GENERAL_ICON_SIZE_CARD;
            icon_size = G_COMMON_LAYOUT.m_chooseGeneralBoxSparseIconSize;
        }
    }

    const int columns = tooManyGenerals ? G_COMMON_LAYOUT.m_chooseGeneralBoxSwitchIconEachRowForTooManyGenerals
                                        : G_COMMON_LAYOUT.m_chooseGeneralBoxSwitchIconEachRow;

    // The pool and the teammate strip have to share one screen. The size is settled at the end
    // of the constructor, once the real widget extents are known, because a scroll area only
    // reports its minimum width and would otherwise squeeze the grid and crop its last columns.
    const QRect avail = QApplication::desktop()->availableGeometry(this);
    QSize mate_icon_base;
    foreach (const QString &mate_name, mate_names) {
        const QStringList pool = ClientInstance->teamPoolOf(mate_name);
        if (!pool.isEmpty()) {
            mate_icon_base = G_ROOM_SKIN.getGeneralPixmap(pool.first(), QSanRoomSkin::S_GENERAL_ICON_SIZE_SMALL, false).size();
            break;
        }
    }

    // Shared pools are laid out against the real screen: pick the column count that gives the
    // largest cards while keeping our pool, the teammate strip and the prompts all on screen.
    // Everything below is derived from this box, so the dialog never gets stretched by a layout.
    const bool team_layout = (!mate_names.isEmpty() && !no_icon);
    int team_columns = 0;
    QSize team_icon = icon_size;
    QSize team_mate_icon = mate_icon_base;
    QSize team_cell;
    QFont mate_caption_font;
    if (team_layout) {
        QFont caption_font = Config.SmallFont;
        caption_font.setPixelSize(Config.SmallFont.pixelSize() - 8);
        const QFontMetrics caption_metrics(caption_font);
        int caption_width = 0;
        foreach (const General *general, generals)
            caption_width = qMax(caption_width, caption_metrics.width(Sanguosha->translate(general->objectName())));
        const int caption_height = caption_metrics.height() + 6;
        // A column is never narrower than its caption; overflow is handled sideways, not by
        // cutting the name.
        const int cell_min_width = caption_width + 10;

        // The teammate names use a smaller caption so ten thumbnails can share one row.
        mate_caption_font = Config.SmallFont;
        mate_caption_font.setPixelSize(qMax(11, Config.SmallFont.pixelSize() - 15));
        const QFontMetrics mate_metrics(mate_caption_font);
        const int mate_caption_height = mate_metrics.height() + 6;

        const double card_ratio = double(icon_size.width()) / icon_size.height();
        const int chrome_height = 64;   // seat/role label, progress row and dialog margins
        const int width_limit = qMax(360, avail.width() - 80);
        const int height_limit = qMax(300, avail.height() - 120);

        // Thumbnails stay on a single row. Scaled to our own card height they buried the pool
        // and pushed the dialog off the screen, and wrapping them only made it taller. A modest
        // fixed height is still recognisable, and a row that overflows scrolls sideways.
        const QSize mate_base = mate_icon_base.isNull() ? QSize(64, 150) : mate_icon_base;
        const double mate_aspect = double(mate_base.width()) / qMax(1, mate_base.height());
        const int mate_partners = qMax(1, mate_names.size());
        int mate_thumb_height = 84;
        int mate_strip_height = 0;
        for (;;) {
            // One group box per partner: thumbnails, caption, title, recommendation hint.
            mate_strip_height = mate_partners * (mate_thumb_height + mate_caption_height + 62);
            if (mate_thumb_height <= 56 || chrome_height + mate_strip_height + 200 <= height_limit)
                break;
            mate_thumb_height -= 8;
        }
        const int pool_height_limit = qMax(140, height_limit - chrome_height - mate_strip_height);

        // The column count follows the seat count alone. It used to be derived from how wide the
        // captions happened to be, so a pool of ten sat on one row when every name was short and
        // wrapped to two rows as soon as one name was long. Ten cards must look the same in every
        // game, so six or fewer stay on one row and seven to twelve get two even rows (ten -> 5+5).
        // When those rows are too wide, the cards shrink; the row count never changes.
        const int pool_count = generals.length();
        team_columns = (pool_count <= columns) ? pool_count : qMin(columns, (pool_count + 1) / 2);

        const int pool_rows = (pool_count + team_columns - 1) / team_columns;
        const int cell_width = qMax((width_limit - 8 * (team_columns - 1)) / team_columns, cell_min_width);
        const int cell_height = (pool_height_limit - 6 * (pool_rows - 1)) / pool_rows;
        double icon_height = qMin(double(cell_width - 8) / card_ratio, double(cell_height - caption_height - 8));
        icon_height = qMin(icon_height, double(icon_size.height()));
        icon_height = qMax(icon_height, 56.0);
        team_icon = QSize(qMax(40, qRound(icon_height * card_ratio)), qMax(56, qRound(icon_height)));

        team_mate_icon = QSize(qMax(28, qRound(mate_thumb_height * mate_aspect)), mate_thumb_height);

        // Every card gets exactly this box. Cells were previously sized by the widest caption
        // in their column and the cards were centred inside them, which left the frames at
        // different offsets; one shared cell keeps the grid square.
        team_cell = QSize(qMax(team_icon.width() + 8, caption_width + 14),
                          team_icon.height() + caption_height + 12);
    }

    foreach (const General *general, generals) {
        QString caption;
        caption = Sanguosha->translate(general->objectName());

        OptionButton *button = new OptionButton(QString(), caption);
        if (no_icon) {
            button->setIcon(QIcon("image/system/no-general-icon.png"));
            button->setIconSize(QSize(G_COMMON_LAYOUT.m_chooseGeneralBoxDenseIconSize.width(), 1));
        } else if (team_layout) {
            // Pre-scaled to the shared box: the card sources differ in size, and letting Qt
            // scale each one by its own aspect ratio is what made the frames uneven.
            const QPixmap pixmap = G_ROOM_SKIN.getGeneralPixmap(general->objectName(), icon_type, false);
            button->setIcon(QIcon(pixmap.scaled(team_icon, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)));
            button->setIconSize(team_icon);
            button->setFixedSize(team_cell);
        } else {
            button->setIcon(QIcon(G_ROOM_SKIN.getGeneralPixmap(general->objectName(), icon_type, false)));
            button->setIconSize(icon_size);
        }
        button->setToolTip(general->getSkillDescription(true));
        buttons << button;

        if (!view_only) {
            m_own_buttons[general->objectName()] = button;
            mapper->setMapping(button, general->objectName());
            connect(button, SIGNAL(double_clicked()), mapper, SLOT(map()));
            connect(button, SIGNAL(double_clicked()), this, SLOT(accept()));
        }
    }

    QLayout *layout = nullptr;
    const bool single_row = team_layout ? (team_columns >= generals.length()) : (generals.length() <= columns);
    if (single_row) {
        layout = new QHBoxLayout;

        if ((lord_name.size() != 0) && !no_icon) {
            const General *lord = Sanguosha->getGeneral(lord_name);

            QLabel *label = new QLabel;
            label->setPixmap(G_ROOM_SKIN.getGeneralPixmap(lord->objectName(), icon_type, false));
            label->setToolTip(lord->getSkillDescription(true));
            layout->addWidget(label);
        }

        foreach (OptionButton *button, buttons)
            layout->addWidget(button);
    } else {
        QGridLayout *grid_layout = new QGridLayout;
        QHBoxLayout *hlayout = new QHBoxLayout;
        QVBoxLayout *lord_layout = new QVBoxLayout;

        if ((lord_name.size() != 0) && !no_icon) {
            const General *lord = Sanguosha->getGeneral(lord_name);

            QLabel *label = new QLabel;
            label->setPixmap(G_ROOM_SKIN.getCardMainPixmap(lord->objectName(), false, false));
            label->setToolTip(lord->getSkillDescription(true));
            lord_layout->addWidget(label);
        }
        lord_layout->addStretch();
        hlayout->addLayout(lord_layout);

        int columns_x = team_layout ? team_columns : qMin(columns, (buttons.length() + 1) / 2);
        for (int i = 0; i < buttons.length(); i++) {
            int row = i / columns_x;
            int column = i % columns_x;
            grid_layout->addWidget(buttons.at(i), row, column);
        }
        hlayout->addLayout(grid_layout);
        layout = hlayout;
    }

    QString default_name = generals.first()->objectName();
    for (int i = 0; i < buttons.size(); i++) {
        if (buttons.at(i)->isEnabled()) {
            default_name = generals.at(i)->objectName();
            break;
        }
    }

    if (!view_only) {
        mapper->setMapping(this, default_name);
        connect(this, SIGNAL(rejected()), mapper, SLOT(map()));

        connect(mapper, SIGNAL(mapped(QString)), ClientInstance, SLOT(onPlayerChooseGeneral(QString)));
    }

    QVBoxLayout *dialog_layout = new QVBoxLayout;

    QWidget *candidate_host = new QWidget;
    candidate_host->setLayout(layout);
    QScrollArea *candidate_scroll = nullptr;
    if (mate_names.isEmpty()) {
        dialog_layout->addWidget(candidate_host);
    } else {
        // Ten or twelve large candidate cards are taller than some screens, and the strip
        // below is exactly what used to fall off the bottom edge. Let the pool scroll.
        candidate_scroll = new QScrollArea;
        candidate_scroll->setFrameShape(QFrame::NoFrame);
        // Keep the host at its own size: with widgetResizable the grid is stretched to the
        // viewport, spreading the cards apart and enlarging the window for nothing.
        candidate_scroll->setWidgetResizable(false);
        candidate_scroll->setWidget(candidate_host);
        candidate_scroll->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
        // Only reachable when even the smallest card is wider than the screen (a very long
        // caption); the row count never grows to avoid it.
        candidate_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        dialog_layout->addWidget(candidate_scroll);
    }

    if (!view_only) {
        if (isHegemonyGameMode(ServerInfo.GameMode) || ServerInfo.GameMode == "04_2v2") {
            //need a seat prompt
            QLabel *seat_label = new QLabel(
                tr("Your seat is %1. role is %2").arg(Sanguosha->translate("CAPITAL(" + QString::number(Self->getSeat()) + ")")).arg(Sanguosha->translate(Self->getRole())));
            dialog_layout->addWidget(seat_label);
        } else {
            // role prompt
            QLabel *role_label = new QLabel(tr("Your role is %1").arg(Sanguosha->translate(Self->getRole())));
            if (lord_name.size() != 0)
                role_label->setText(tr("The lord has chosen %1. Your seat is %2. %3")
                                        .arg(Sanguosha->translate(lord_name))
                                        .arg(Sanguosha->translate("CAPITAL(" + QString::number(Self->getSeat()) + ")"))
                                        .arg(role_label->text()));
            dialog_layout->addWidget(role_label);
        }
    }

    // progress bar & free choose button
    QHBoxLayout *last_layout = new QHBoxLayout;
    if (view_only || ServerInfo.OperationTimeout == 0) {
        progress_bar = nullptr;
    } else {
        progress_bar = new QSanCommandProgressBar();
        progress_bar->setFixedWidth(300);
        progress_bar->setTimerEnabled(true);
        progress_bar->setCountdown(S_COMMAND_CHOOSE_GENERAL);
        progress_bar->show();
        last_layout->addWidget(progress_bar);
    }

    bool free_choose = ServerInfo.FreeChoose;

    if (!view_only && free_choose) {
        QPushButton *free_choose_button = new QPushButton(tr("Free choose ..."));
        connect(free_choose_button, SIGNAL(clicked()), this, SLOT(freeChoose()));
        last_layout->addWidget(free_choose_button);
    }

    last_layout->addStretch();

    if (last_layout->count() != 0) {
        dialog_layout->addLayout(last_layout);
    }

    // Teammate sharing: each partner gets his own strip and a click only recommends.
    // The pools stay separate, so nothing here changes what we ourselves may pick.
    m_mate_names.clear();
    m_mate_hints.clear();
    m_mate_buttons.clear();
    QWidget *mate_host = nullptr;
    QScrollArea *mate_scroll = nullptr;
    if (!mate_names.isEmpty()) {
        mate_host = new QWidget;
        QVBoxLayout *mate_host_layout = new QVBoxLayout(mate_host);
        mate_host_layout->setContentsMargins(0, 0, 0, 0);

        const QSize mate_icon = team_layout ? team_mate_icon
                                            : (mate_icon_base.isNull() ? QSize(64, 150) : mate_icon_base);

        foreach (const QString &mate_name, mate_names) {
            const QStringList pool = ClientInstance->teamPoolOf(mate_name);

            QGroupBox *mate_box = new QGroupBox(QString("%1 %2")
                                                    .arg(ClientInstance->getPlayerName(mate_name))
                                                    .arg(tr("Teammate's candidates (click to recommend)")));
            // One row, never wrapped: the strip is sized for a single row and scrolls sideways
            // when a long pool does not fit, so its height stays the same whatever the count.
            QHBoxLayout *mate_layout = new QHBoxLayout;
            mate_layout->setSpacing(6);
            QMap<QString, OptionButton *> buttons;
            foreach (const QString &name, pool) {
                const General *mate_general = Sanguosha->getGeneral(name);
                if (mate_general == nullptr)
                    continue;

                const QPixmap mate_pixmap = G_ROOM_SKIN.getGeneralPixmap(name, QSanRoomSkin::S_GENERAL_ICON_SIZE_SMALL, false);
                OptionButton *mate_button = new OptionButton(QString(), Sanguosha->translate(name));
                mate_button->setObjectName(name);
                mate_button->setProperty("mateName", mate_name);
                mate_button->setIcon(QIcon(mate_pixmap.scaled(mate_icon, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)));
                mate_button->setIconSize(mate_icon);
                if (team_layout)
                    mate_button->setFont(mate_caption_font);
                mate_button->setToolTip(mate_general->getSkillDescription(true));
                connect(mate_button, SIGNAL(clicked()), this, SLOT(recommendToMate()));

                buttons[name] = mate_button;
                mate_layout->addWidget(mate_button);
            }
            mate_layout->addStretch();
            mate_box->setLayout(mate_layout);
            mate_host_layout->addWidget(mate_box);

            QLabel *mate_hint = new QLabel(tr("You can recommend a general to %1, but the choice is still his.")
                                               .arg(ClientInstance->getPlayerName(mate_name)));
            mate_hint->setWordWrap(true);
            // Small font here too: the hint must not decide how wide the whole dialog gets.
            mate_hint->setFont(mate_caption_font);
            mate_hint->setStyleSheet("color: #a06800; font-weight: bold;");
            mate_host_layout->addWidget(mate_hint);

            m_mate_names << mate_name;
            m_mate_buttons[mate_name] = buttons;
            m_mate_hints[mate_name] = mate_hint;

            // He may have answered before this dialog was built
            const QString picked = ClientInstance->teamPickOf(mate_name);
            if (!picked.isEmpty())
                onMatePicked(mate_name, picked);
        }

        // A single row that scrolls sideways instead of growing, so the strip keeps a fixed height
        mate_scroll = new QScrollArea;
        mate_scroll->setFrameShape(QFrame::NoFrame);
        mate_scroll->setWidgetResizable(false);
        mate_scroll->setWidget(mate_host);
        mate_scroll->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        mate_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        mate_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        dialog_layout->addWidget(mate_scroll);

        connect(ClientInstance, &Client::team_pick_got, this, &ChooseGeneralDialog::onMatePicked);
        connect(ClientInstance, &Client::team_recommend_got, this, &ChooseGeneralDialog::onMateRecommend);
    }

    setLayout(dialog_layout);

    // The shared-pool dialog is sized from the real widget extents, never from the layout hint:
    // a QScrollArea is expanding, so the hint used to grow until the window filled the screen.
    // The plain dialog keeps the engine's own size behaviour, which every other mode relies on.
    if (team_layout) {
        const QSize pool_hint = candidate_host->sizeHint();
        const QSize mate_hint = mate_host->sizeHint();
        // Everything that is not one of the two pools: seat/role label, progress row, margins.
        const int chrome = qMax(48, dialog_layout->sizeHint().height() - pool_hint.height() - mate_hint.height());

        const int win_width = qMin(qMax(pool_hint.width(), mate_hint.width()) + 32, avail.width() - 40);
        // A sideways bar takes a strip away from the row it belongs to.
        const int pool_view_height = pool_hint.height() + (pool_hint.width() > win_width - 40 ? 16 : 0);
        const int mate_view_height = mate_hint.height() + (mate_hint.width() > win_width - 40 ? 16 : 0);
        const int win_height = qMin(pool_view_height + mate_view_height + chrome, avail.height() - 40);

        candidate_scroll->setFixedWidth(win_width - 32);
        mate_scroll->setFixedWidth(win_width - 32);
        // Our own pool keeps priority; the teammate strip gives way, and it is only one row tall.
        candidate_scroll->setFixedHeight(qMin(pool_view_height, qMax(140, win_height - chrome - mate_view_height)));
        mate_scroll->setFixedHeight(qMin(mate_view_height, qMax(120, win_height - chrome - 160)));

        setFixedSize(win_width, win_height);
    }
}

static void addCornerBadge(OptionButton *button, const QString &object_name, const QString &text,
                           const QString &background);
static void removeCornerBadge(OptionButton *button, const QString &object_name);

void ChooseGeneralDialog::recommendToMate()
{
    OptionButton *button = qobject_cast<OptionButton *>(sender());
    if (button == nullptr)
        return;

    const QString mate_name = button->property("mateName").toString();
    if (mate_name.isEmpty())
        return;

    const QString general_name = button->objectName();
    // Only one suggestion per partner is in force; the previous card loses its tag.
    const QString previous = m_mine_recommends.value(mate_name);
    if (!previous.isEmpty() && previous != general_name)
        removeCornerBadge(m_mate_buttons.value(mate_name).value(previous, nullptr), "mineBadge");
    m_mine_recommends[mate_name] = general_name;
    markMineRecommend(mate_name, general_name);

    ClientInstance->recommendGeneral(mate_name, general_name);
}

// A suggestion we sent out. Amber like the incoming one, because both mean "this one was
// proposed"; the wording on the tag is what tells the two directions apart.
void ChooseGeneralDialog::markMineRecommend(const QString &mateName, const QString &generalName)
{
    OptionButton *button = m_mate_buttons.value(mateName).value(generalName, nullptr);
    if (button == nullptr)
        return;

    button->setStyleSheet("QToolButton { border: 3px solid #ffb300; border-radius: 4px; }");
    if (qobject_cast<QGraphicsDropShadowEffect *>(button->graphicsEffect()) == nullptr) {
        QGraphicsDropShadowEffect *glow = new QGraphicsDropShadowEffect(button);
        glow->setBlurRadius(28);
        glow->setOffset(0, 0);
        glow->setColor(QColor(255, 179, 0));
        button->setGraphicsEffect(glow);
    }

    if (button->property("baseToolTip").toString().isEmpty())
        button->setProperty("baseToolTip", button->toolTip());
    button->setToolTip(QString("%1\n\n%2").arg(tr("You recommended this general")).arg(button->property("baseToolTip").toString()));

    addCornerBadge(button, "mineBadge", tr("You recommended this general"), "#a86800");
}

void ChooseGeneralDialog::onMatePicked(const QString &mateName, const QString &generalName)
{
    if (!m_mate_names.contains(mateName))
        return;

    m_picked.insert(generalName);
    markPicked(generalName);

    QLabel *mate_hint = m_mate_hints.value(mateName, nullptr);
    if (mate_hint != nullptr)
        mate_hint->setText(tr("Your teammate has chosen %1.").arg(Sanguosha->translate(generalName)));
}

void ChooseGeneralDialog::onMateRecommend(const QString &mateName, const QString &generalName)
{
    if (!m_mate_names.contains(mateName))
        return;

    m_recommended.insert(generalName);
    markRecommended(generalName);

    QLabel *mate_hint = m_mate_hints.value(mateName, nullptr);
    if (mate_hint != nullptr)
        mate_hint->setText(tr("Your teammate recommends %1.").arg(Sanguosha->translate(generalName)));
}

// Tags sit in the top-right corner of a card. They are stacked, because a card can carry a
// recommendation and a pick at the same time (one from each partner in a three-seat team).
static const char *const kBadgeNames[] = {"recommendBadge", "pickedBadge", "mineBadge"};

static const int kBadgeCount = 3;

static bool isCornerBadge(const QString &object_name)
{
    for (int i = 0; i < kBadgeCount; ++i) {
        if (object_name == QLatin1String(kBadgeNames[i]))
            return true;
    }
    return false;
}

static void addCornerBadge(OptionButton *button, const QString &object_name, const QString &text,
                           const QString &background)
{
    QLabel *badge = button->findChild<QLabel *>(object_name);
    if (badge == nullptr) {
        badge = new QLabel(text, button);
        badge->setObjectName(object_name);
        badge->setStyleSheet(QString("background: %1; color: #ffffff; border-radius: 3px;"
                                     " padding: 1px 5px; font-weight: bold;")
                                 .arg(background));
        // Readable at a glance. Thumbnails in the teammate strip are far narrower than a pool
        // card, so the size steps down there until the tag fits instead of hanging off the edge.
        for (int pixel = qMax(18, Config.SmallFont.pixelSize() - 7); pixel >= 12; pixel -= 2) {
            QFont font = Config.SmallFont;
            font.setPixelSize(pixel);
            font.setBold(true);
            badge->setFont(font);
            badge->adjustSize();
            if (badge->width() <= button->width() - 4)
                break;
        }
    }
    badge->show();

    int y = 2;
    for (int i = 0; i < kBadgeCount; ++i) {
        QLabel *other = button->findChild<QLabel *>(QLatin1String(kBadgeNames[i]));
        if (other == nullptr || other->isHidden())
            continue;
        other->adjustSize();
        other->move(qMax(0, button->width() - other->width() - 2), y);
        y += other->height() + 2;
    }
}

// Drops one tag again, and the amber frame with it once the card carries nothing else.
static void removeCornerBadge(OptionButton *button, const QString &object_name)
{
    if (button == nullptr)
        return;

    QLabel *badge = button->findChild<QLabel *>(object_name);
    if (badge == nullptr)
        return;
    badge->hide();
    badge->deleteLater();

    foreach (QLabel *other, button->findChildren<QLabel *>()) {
        if (!other->isHidden() && isCornerBadge(other->objectName()))
            return;
    }
    button->setStyleSheet(QString());
    button->setGraphicsEffect(nullptr);
}

// A one-line hint under the pool is easy to miss, so a general is marked on the card itself.
void ChooseGeneralDialog::markRecommended(const QString &generalName)
{
    OptionButton *button = m_own_buttons.value(generalName, nullptr);
    if (button == nullptr)
        return;

    button->setStyleSheet("QToolButton { border: 3px solid #ffb300; border-radius: 4px; }");

    if (qobject_cast<QGraphicsDropShadowEffect *>(button->graphicsEffect()) == nullptr) {
        QGraphicsDropShadowEffect *glow = new QGraphicsDropShadowEffect(button);
        glow->setBlurRadius(28);
        glow->setOffset(0, 0);
        glow->setColor(QColor(255, 179, 0));
        button->setGraphicsEffect(glow);
    }

    if (button->property("baseToolTip").toString().isEmpty())
        button->setProperty("baseToolTip", button->toolTip());
    button->setToolTip(QString("%1\n\n%2").arg(tr("Recommended by your teammate")).arg(button->property("baseToolTip").toString()));

    addCornerBadge(button, "recommendBadge", tr("Recommended by your teammate"), "#d81b00");
}

// The general a partner already picked. Blue instead of the amber recommendation mark, and no
// glow: this one is final, the recommendation is only a hint.
void ChooseGeneralDialog::markPicked(const QString &generalName)
{
    OptionButton *own = m_own_buttons.value(generalName, nullptr);
    if (own != nullptr) {
        own->setEnabled(false);
        if (own->property("baseToolTip").toString().isEmpty())
            own->setProperty("baseToolTip", own->toolTip());
        own->setToolTip(QString("%1\n\n%2")
                            .arg(tr("Your teammate has already chosen this general"))
                            .arg(own->property("baseToolTip").toString()));
        addCornerBadge(own, "pickedBadge", tr("Picked by teammate"), "#1565c0");
    }

    foreach (const QString &mateName, m_mate_names) {
        OptionButton *mate = m_mate_buttons.value(mateName).value(generalName, nullptr);
        if (mate == nullptr)
            continue;
        mate->setEnabled(false);
        addCornerBadge(mate, "pickedBadge", tr("Picked by teammate"), "#1565c0");
    }
}

void ChooseGeneralDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);

    // Marks applied before the first layout pass sit on a placeholder geometry, so the tags
    // are placed again once the real one is known.
    foreach (const QString &generalName, m_recommended)
        markRecommended(generalName);
    foreach (const QString &generalName, m_picked)
        markPicked(generalName);
    for (QMap<QString, QString>::const_iterator it = m_mine_recommends.constBegin(); it != m_mine_recommends.constEnd(); ++it)
        markMineRecommend(it.key(), it.value());
}

void ChooseGeneralDialog::done(int result)
{
    if (m_freeChooseDialog != nullptr) {
        m_freeChooseDialog->reject();
        delete m_freeChooseDialog;
        m_freeChooseDialog = nullptr;
    }
    QDialog::done(result);
}

void ChooseGeneralDialog::freeChoose()
{
    QDialog *dialog = new FreeChooseDialog(this);

    connect(dialog, SIGNAL(accepted()), this, SLOT(accept()));
    connect(dialog, SIGNAL(general_chosen(QString)), ClientInstance, SLOT(onPlayerChooseGeneral(QString)));

    m_freeChooseDialog = dialog;

    dialog->exec();
}

FreeChooseDialog::FreeChooseDialog(QWidget *parent, bool pair_choose)
    : QDialog(parent)
    , pair_choose(pair_choose)
{
    setWindowTitle(tr("Free choose generals"));

    QTabWidget *tab_widget = new QTabWidget;

    group = new QButtonGroup(this);
    group->setExclusive(!pair_choose);

    QList<const General *> all_generals = Sanguosha->findChildren<const General *>();
    QMap<QString, QList<const General *>> map;
    foreach (const General *general, all_generals) {
        if (general->isTotallyHidden())
            continue;

        map[general->getKingdom()] << general;
    }

    QStringList kingdoms; // = Sanguosha->getKingdoms();
    if (isHegemonyGameMode(ServerInfo.GameMode)) {
        kingdoms << Sanguosha->getHegemonyKingdoms();
        kingdoms << "zhu";
    } else
        kingdoms << Sanguosha->getKingdoms();

    foreach (QString kingdom, kingdoms) {
        QList<const General *> generals = map[kingdom];

        if (kingdom == "zhu") {
            QList<const General *> addGgenerals;
            foreach (const General *g, generals) {
                if (g->objectName().endsWith("hegemony") && isHegemonyGameMode(ServerInfo.GameMode) && ServerInfo.Enable2ndGeneral)
                    addGgenerals << g;
                else if (!g->objectName().endsWith("hegemony") && (!isHegemonyGameMode(ServerInfo.GameMode) || !ServerInfo.Enable2ndGeneral))
                    addGgenerals << g;
            }
            if (!addGgenerals.isEmpty())
                generals = addGgenerals;
        }

        if (!generals.isEmpty()) {
            QWidget *tab = createTab(generals);
            tab_widget->addTab(tab, QIcon(G_ROOM_SKIN.getPixmap(QSanRoomSkin::S_SKIN_KEY_KINGDOM_ICON, kingdom)), Sanguosha->translate(kingdom));
        }
    }

    QPushButton *ok_button = new QPushButton(tr("OK"));
    connect(ok_button, SIGNAL(clicked()), this, SLOT(chooseGeneral()));

    QPushButton *cancel_button = new QPushButton(tr("Cancel"));
    connect(cancel_button, SIGNAL(clicked()), this, SLOT(reject()));

    QHBoxLayout *button_layout = new QHBoxLayout;
    button_layout->addStretch();
    button_layout->addWidget(ok_button);
    button_layout->addWidget(cancel_button);

    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(tab_widget);
    layout->addLayout(button_layout);

    setLayout(layout);

    if (!pair_choose)
        group->buttons().first()->click();
}

void FreeChooseDialog::chooseGeneral()
{
    if (pair_choose) {
        QList<QAbstractButton *> buttons = group->buttons();
        QString first;
        QString second;
        foreach (QAbstractButton *button, buttons) {
            if (!button->isChecked())
                continue;

            if (first.isEmpty())
                first = button->objectName();
            else {
                second = button->objectName();
                emit pair_chosen(first, second);
                break;
            }
        }
        if (second.isEmpty())
            emit general_chosen(first);
    } else {
        QAbstractButton *button = group->checkedButton();
        if (button != nullptr)
            emit general_chosen(button->objectName());
    }

    accept();
}

QWidget *FreeChooseDialog::createTab(const QList<const General *> &generals)
{
    QWidget *tab = new QWidget;

    QGridLayout *layout = new QGridLayout;
    layout->setOriginCorner(Qt::TopLeftCorner);
    QIcon lord_icon("image/system/roles/lord.png");

    const int columns = 4;

    for (int i = 0; i < generals.length(); i++) {
        const General *general = generals.at(i);
        QString general_name = general->objectName();
        QString text = QString("%1[%2]").arg(Sanguosha->translate(general_name)).arg(Sanguosha->translate(general->getPackage()));

        QAbstractButton *button = nullptr;
        if (pair_choose)
            button = new QCheckBox(text);
        else
            button = new QRadioButton(text);
        button->setObjectName(general_name);
        button->setToolTip(general->getSkillDescription(true));
        if (general->isLord())
            button->setIcon(lord_icon);

        group->addButton(button);

        int row = i / columns;
        int column = i % columns;
        layout->addWidget(button, row, column);
    }

    QVBoxLayout *layout2 = new QVBoxLayout;
    layout2->addStretch();

    QVBoxLayout *tablayout = new QVBoxLayout;
    tablayout->addLayout(layout);
    tablayout->addLayout(layout2);

    tab->setLayout(tablayout);

    if (pair_choose) {
        connect(group, SIGNAL(buttonClicked(QAbstractButton *)), this, SLOT(uncheckExtraButton(QAbstractButton *)));
    }

    return tab;
}

void FreeChooseDialog::uncheckExtraButton(QAbstractButton *click_button)
{
    QAbstractButton *first = nullptr;
    QList<QAbstractButton *> buttons = group->buttons();
    foreach (QAbstractButton *button, buttons) {
        if (!button->isChecked())
            continue;

        if (button == click_button)
            continue;

        if (first == nullptr)
            first = button;
        else {
            first->setChecked(false);
            break;
        }
    }
}
