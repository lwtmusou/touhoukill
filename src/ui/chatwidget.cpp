#include "chatwidget.h"
#include "engine.h"
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSceneWheelEvent>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>

namespace {

// Layout of the easy-text board. The board is painted at runtime instead of
// being baked into a bitmap, so the number of entries is whatever lua/config.lua
// defines in easy_text. More than kEasyTextVisibleRows entries do not grow the
// board any further; the extra ones are reachable by scrolling.
//
// The metrics below were measured against the original easytextboard.png: SimSun
// at 12 px, normal weight, drawn with drawText (which hits the font's embedded
// bitmap strike and comes out pixel-crisp), first line ink at y=4, 22 px line
// pitch, text starting at x=17. Rendering that way reproduces the original
// bitmap's text area exactly.
const int kEasyTextRowHeight = 22;
const int kEasyTextPaddingTop = 4;
const int kEasyTextPaddingX = 17;
const int kEasyTextMinWidth = 180;
const int kEasyTextVisibleRows = 10;
const int kEasyTextScrollBarWidth = 7;
const int kEasyTextVerticalTrim = 2;
const int kEasyTextBorderRadius = 2;

QFont easyTextFont()
{
    QFont font(QStringLiteral("SimSun"));
    font.setPixelSize(12);
    font.setStyleHint(QFont::Serif);
    return font;
}

QColor easyTextColor()
{
    return QColor(228, 213, 160);
}

QColor easyTextBackground()
{
    return QColor(32, 30, 27);
}

QColor easyTextBorderColor()
{
    return QColor(116, 113, 95);
}

} // namespace

MyPixmapItem::MyPixmapItem(const QPixmap &pixmap, QGraphicsItem *parentItem)
    : QGraphicsPixmapItem(pixmap, parentItem)
    , easytext_width(0)
    , easytext_height(0)
    , easytext_scroll(0)
    , easytext_scroll_max(0)
    , dragging_scrollbar(false)
    , drag_origin_y(0)
    , drag_origin_scroll(0)
{
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    easytext = Sanguosha->getChattingEasyTexts();
    initFaceBoardPos();
    initEasyTextPos();
}

MyPixmapItem::~MyPixmapItem() = default;

void MyPixmapItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    if (itemName == "easytextboard" && easytext_scroll_max > 0
        && easyTextScrollTrack().adjusted(-2, -2, 2, 2).contains(event->pos().toPoint())) {
        dragging_scrollbar = true;
        drag_origin_y = event->pos().y();
        drag_origin_scroll = easytext_scroll;
        event->accept();
        return;
    }

    setVisible(false);
    QString msg = "";
    int result = mouseCanClick(event->pos().x(), event->pos().y());
    if (result == -1)
        return;
    if (itemName == "faceboard")
        msg = "<#" + QString::number(result + 1) + "#>";
    else if (itemName == "easytextboard")
        msg = easytext.at(result);
    emit my_pixmap_item_msg(msg);
}

void MyPixmapItem::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (!dragging_scrollbar) {
        QGraphicsPixmapItem::mouseMoveEvent(event);
        return;
    }

    const QRect track = easyTextScrollTrack();
    const QRect thumb = easyTextScrollThumb();
    const int movable = track.height() - thumb.height();
    if (movable > 0) {
        const int dy = event->pos().y() - drag_origin_y;
        int target = drag_origin_scroll + dy * easytext_scroll_max / movable;
        // Keep the board aligned to whole rows, otherwise a row is left clipped in half.
        target = qRound(static_cast<double>(target) / kEasyTextRowHeight) * kEasyTextRowHeight;
        easytext_scroll = qBound(0, target, easytext_scroll_max);
        update();
    }
    event->accept();
}

void MyPixmapItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    if (dragging_scrollbar) {
        dragging_scrollbar = false;
        event->accept();
        return;
    }
    QGraphicsPixmapItem::mouseReleaseEvent(event);
}

void MyPixmapItem::wheelEvent(QGraphicsSceneWheelEvent *event)
{
    if (itemName != "easytextboard" || easytext_scroll_max <= 0) {
        QGraphicsPixmapItem::wheelEvent(event);
        return;
    }

    scrollEasyTextBy(event->delta() > 0 ? -3 : 3);
    event->accept();
}

void MyPixmapItem::scrollEasyTextBy(int rows)
{
    const int target = easytext_scroll + rows * kEasyTextRowHeight;
    const int bounded = qBound(0, target, easytext_scroll_max);
    if (bounded == easytext_scroll)
        return;

    easytext_scroll = bounded;
    update();
}

void MyPixmapItem::hoverMoveEvent(QGraphicsSceneHoverEvent *event)
{
    if (mouseCanClick(event->pos().x(), event->pos().y()) != -1)
        setCursor(Qt::PointingHandCursor);
    else
        setCursor(Qt::ArrowCursor);
}

void MyPixmapItem::setSize(int x, int y)
{
    prepareGeometryChange();
    sizex = x;
    sizey = y;
}

int MyPixmapItem::mouseCanClick(int x, int y)
{
    int result = -1;
    if (itemName == "faceboard")
        result = mouseOnIcon(x, y);
    else if (itemName == "easytextboard")
        result = mouseOnText(x, y);
    return result;
}

int MyPixmapItem::mouseOnIcon(int x, int y)
{
    int result = -1;
    for (int i = 0; i < faceboardPos.size(); i++) {
        QRect rect = faceboardPos.at(i);
        if (rect.contains(x, y)) {
            result = i;
            break;
        }
    }

    return result;
}

int MyPixmapItem::mouseOnText(int x, int y)
{
    if (easytext_scroll_max > 0 && easyTextScrollTrack().adjusted(-2, -2, 2, 2).contains(x, y))
        return -1;

    int result = -1;
    for (int i = 0; i < easytextPos.size(); i++) {
        QRect rect = easytextPos.at(i);
        rect.translate(0, -easytext_scroll);
        if (rect.intersected(QRect(0, 0, sizex, sizey)).contains(x, y)) {
            result = i;
            break;
        }
    }
    return result;
}

QRectF MyPixmapItem::boundingRect() const
{
    return QRectF(QPointF(0, 0), QSizeF(sizex, sizey));
}

// The easy-text board carries no pixmap at all, and QGraphicsPixmapItem::shape()
// returns an empty path for a null pixmap -- which makes the whole item
// unhittable. Give it a plain rectangle so clicks and hover reach it.
QPainterPath MyPixmapItem::shape() const
{
    if (itemName != "easytextboard")
        return QGraphicsPixmapItem::shape();

    QPainterPath path;
    path.addRect(boundingRect());
    return path;
}

void MyPixmapItem::paint(QPainter *painter, const QStyleOptionGraphicsItem * /*option*/, QWidget * /*widget*/)
{
    if (itemName == "easytextboard") {
        paintEasyTextBoard(painter);
        return;
    }
    painter->drawPixmap(boundingRect().toRect(), pixmap());
}

void MyPixmapItem::paintEasyTextBoard(QPainter *painter)
{
    const QRectF rect = boundingRect();
    painter->setRenderHint(QPainter::Antialiasing);

    painter->setPen(QPen(easyTextBorderColor(), 1));
    painter->setBrush(easyTextBackground());
    painter->drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5),
                             kEasyTextBorderRadius, kEasyTextBorderRadius);

    const QFont font = easyTextFont();
    const QFontMetrics metrics(font);

    painter->save();
    painter->setClipRect(rect.adjusted(1, 1, -1, -1));
    painter->setFont(font);
    painter->setPen(easyTextColor());
    for (int i = 0; i < easytextPos.size(); ++i) {
        const QRect row = easytextPos.at(i);
        const int row_top = row.top() - easytext_scroll;
        if (row_top + row.height() <= 0 || row_top >= rect.height())
            continue;

        painter->drawText(QPointF(kEasyTextPaddingX, row_top + metrics.ascent()),
                          easytext.at(i));
    }
    painter->restore();

    if (easytext_scroll_max > 0) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(58, 55, 48));
        painter->drawRoundedRect(easyTextScrollTrack(), 3, 3);

        painter->setBrush(QColor(228, 213, 160, 235));
        painter->drawRoundedRect(easyTextScrollThumb(), 3, 3);
    }
}

QRect MyPixmapItem::easyTextScrollTrack() const
{
    return QRect(sizex - kEasyTextScrollBarWidth - 2, kEasyTextPaddingTop,
                 kEasyTextScrollBarWidth, sizey - kEasyTextPaddingTop * 2);
}

QRect MyPixmapItem::easyTextScrollThumb() const
{
    const QRect track = easyTextScrollTrack();
    const int content = easytext.size() * kEasyTextRowHeight;
    if (content <= 0 || easytext_scroll_max <= 0)
        return track;

    const int thumb = qMax(20, track.height() * track.height() / content);
    const int movable = track.height() - thumb;
    const int offset = movable * easytext_scroll / easytext_scroll_max;
    return QRect(track.left(), track.top() + offset, track.width(), thumb);
}

void MyPixmapItem::initFaceBoardPos()
{
    const int start_x = 5;
    const int start_y = 5;
    int x = 0;
    int y = 0;
    int icon_w = 16;
    int icon_h = 16;
    int x_offset = 6;
    int y_offset = 6;

    // total 7 x 8 icons in QList <QRect> faceboardPos;
    for (int j = 0; j < 8; j++) {
        y = (j * (icon_h + y_offset)) + start_y;
        for (int i = 0; i < 7; i++) {
            x = (i * (icon_w + x_offset)) + start_x;
            faceboardPos << QRect(x, y, icon_w, icon_h);
        }
    }
}

void MyPixmapItem::initEasyTextPos()
{
    const QFontMetrics metrics(easyTextFont());
    int text_width = 0;
    for (int i = 0; i < easytext.size(); ++i)
        text_width = qMax(text_width, metrics.width(easytext.at(i)));

    easytext_width = qMax(kEasyTextMinWidth, text_width + kEasyTextPaddingX * 2);

    const int rows = easytext.size();
    const int visible_rows = qMin(rows, kEasyTextVisibleRows);
    easytext_height = kEasyTextVerticalTrim + visible_rows * kEasyTextRowHeight;
    easytext_scroll = 0;
    easytext_scroll_max = (rows - visible_rows) * kEasyTextRowHeight;

    for (int i = 0; i < rows; ++i) {
        const int y = kEasyTextPaddingTop + i * kEasyTextRowHeight;
        easytextPos << QRect(4, y, easytext_width - 8, kEasyTextRowHeight);
    }
}

QSize MyPixmapItem::easyTextPanelSize() const
{
    return QSize(easytext_width, easytext_height);
}

void MyPixmapItem::resetEasyTextScroll()
{
    if (easytext_scroll == 0)
        return;

    easytext_scroll = 0;
    update();
}

ChatWidget::ChatWidget()
    : base_pixmap("image/system/chatface/base.png")
{
    setFlags(ItemIsFocusable);
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);

    base = new QGraphicsRectItem(QRectF(base_pixmap.rect()), this);
    QPushButton *returnButton = nullptr;
    QPushButton *chatfaceButton = nullptr;
    QPushButton *easytextButton = nullptr;

    returnButton = addButton("returnBt", -1);
    chatfaceButton = addButton("chatfaceBt", 24);
    easytextButton = addButton("easytextBt", 48 + 1);

    chat_face_board = new MyPixmapItem(QPixmap("image/system/chatface/faceboard.png"), this);
    chat_face_board->setSize(160, 180);
    chat_face_board->setPos(-160 + 74, -180 - 1); // 24 + 24 + 24 + 2 = 74
    chat_face_board->setZValue(10000);
    chat_face_board->setVisible(false);
    chat_face_board->itemName = "faceboard";

    easy_text_board = new MyPixmapItem(QPixmap(), this);
    const QSize easytext_panel = easy_text_board->easyTextPanelSize();
    easy_text_board->setSize(easytext_panel.width(), easytext_panel.height());
    easy_text_board->setPos(-106, -easytext_panel.height() - 1);
    easy_text_board->setZValue(10000);
    easy_text_board->setVisible(false);
    easy_text_board->itemName = "easytextboard";

    connect(chat_face_board, SIGNAL(my_pixmap_item_msg(QString)), this, SIGNAL(chat_widget_msg(QString)));
    connect(easy_text_board, SIGNAL(my_pixmap_item_msg(QString)), this, SIGNAL(chat_widget_msg(QString)));
    connect(chatfaceButton, SIGNAL(clicked()), this, SLOT(showFaceBoard()));
    connect(easytextButton, SIGNAL(clicked()), this, SLOT(showEasyTextBoard()));
    connect(returnButton, SIGNAL(clicked()), this, SLOT(sendText()));
}

ChatWidget::~ChatWidget() = default;

void ChatWidget::showEasyTextBoard()
{
    easy_text_board->setVisible(!easy_text_board->isVisible());
    chat_face_board->setVisible(false);
    if (easy_text_board->isVisible())
        easy_text_board->resetEasyTextScroll();
}

void ChatWidget::showFaceBoard()
{
    chat_face_board->setVisible(!chat_face_board->isVisible());
    easy_text_board->setVisible(false);
}

void ChatWidget::sendText()
{
    chat_face_board->setVisible(false);
    easy_text_board->setVisible(false);
    emit(return_button_click());
}

QRectF ChatWidget::boundingRect() const
{
    return QRectF(-1, 0, (24 * 3) + 2, 24);
}

void ChatWidget::paint(QPainter *painter, const QStyleOptionGraphicsItem * /*option*/, QWidget * /*widget*/)
{
    painter->drawPixmap(base->pos(), base_pixmap);
}

QPushButton *ChatWidget::createButton(const QString &name)
{
    QPushButton *button = new QPushButton;
    button->setEnabled(true);

    QPixmap iconOn(QString("image/system/chatface/%1On.png").arg(name));
    QPixmap iconOff(QString("image/system/chatface/%1.png").arg(name));

    QIcon icon;
    icon.addPixmap(iconOff, QIcon::Normal, QIcon::Off);
    icon.addPixmap(iconOn, QIcon::Active, QIcon::Off);

    button->setIcon(icon);
    button->setIconSize(iconOn.size());
    button->setFixedSize(iconOn.size());
    button->setObjectName(name);

    button->setAttribute(Qt::WA_TranslucentBackground);
    return button;
}

QPushButton *ChatWidget::addButton(const QString &name, int x)
{
    QPushButton *button = createButton(name);
    addWidget(button, x);
    return button;
}

QGraphicsProxyWidget *ChatWidget::addWidget(QWidget *widget, int x)
{
    QGraphicsProxyWidget *proxy_widget = new QGraphicsProxyWidget(this);
    proxy_widget->setWidget(widget);
    proxy_widget->setParentItem(base);
    proxy_widget->setPos(x, 0);

    return proxy_widget;
}
