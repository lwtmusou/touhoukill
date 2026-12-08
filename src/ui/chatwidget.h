#ifndef _CHAT_WIDGET_H
#define _CHAT_WIDGET_H

#include <QGraphicsObject>
#include <QGraphicsPixmapItem>
#include <QGraphicsProxyWidget>
#include <QIcon>
#include <QObject>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>

class QGraphicsSceneWheelEvent;

class MyPixmapItem
    : public QObject
    , public QGraphicsPixmapItem
{
    Q_OBJECT

public:
    explicit MyPixmapItem(const QPixmap &pixmap, QGraphicsItem *parentItem = nullptr);
    ~MyPixmapItem() override;

public:
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;
    void setSize(int x, int y);
    QSize easyTextPanelSize() const;
    void resetEasyTextScroll();
    QString itemName;

private:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
    void wheelEvent(QGraphicsSceneWheelEvent *event) override;
    void hoverMoveEvent(QGraphicsSceneHoverEvent *event) override;
    void initFaceBoardPos();
    void initEasyTextPos();
    void paintEasyTextBoard(QPainter *painter);
    QRect easyTextScrollTrack() const;
    QRect easyTextScrollThumb() const;
    void scrollEasyTextBy(int delta);
    int mouseCanClick(int x, int y);
    int mouseOnIcon(int x, int y);
    int mouseOnText(int x, int y);

    int sizex;
    int sizey;
    int easytext_width;
    int easytext_height;
    int easytext_scroll;
    int easytext_scroll_max;
    bool dragging_scrollbar;
    int drag_origin_y;
    int drag_origin_scroll;
    QList<QRect> faceboardPos;
    QList<QRect> easytextPos;
    QList<QString> easytext;

signals:
    void my_pixmap_item_msg(QString);
};

class ChatWidget : public QGraphicsObject
{
    Q_OBJECT

public:
    ChatWidget();
    ~ChatWidget() override;
    QRectF boundingRect() const override;

protected:
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    QPixmap base_pixmap;
    QPushButton *returnButton;
    QPushButton *chatfaceButton;
    QPushButton *easytextButton;
    MyPixmapItem *chat_face_board, *easy_text_board;
    QGraphicsRectItem *base;

    QGraphicsProxyWidget *addWidget(QWidget *widget, int x);
    QPushButton *addButton(const QString &name, int x);
    QPushButton *createButton(const QString &name);

private slots:
    void showEasyTextBoard();
    void showFaceBoard();
    void sendText();

signals:
    void chat_widget_msg(QString);
    void return_button_click();
};

#endif
