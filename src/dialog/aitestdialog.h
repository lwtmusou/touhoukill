#ifndef AITESTDIALOG_H
#define AITESTDIALOG_H

#include <QDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QSet>
#include <QStringList>
#include <QVector>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QPushButton;
class QShowEvent;
class QSpinBox;
class QTableWidget;
class QVBoxLayout;

// 标记牌：一个牌堆里的牌。cards 为空表示「随机 count 张」，非空表示精确指定
struct AITestPileSpec
{
    QJsonArray cards;
    int count = 1;
};

// 「自定义测试」模式的设定入口：可视化编辑座位方案，不再要求手写 JSON
class AITestDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AITestDialog(QWidget *parent = nullptr);
    static AITestDialog *getInstance(QWidget *parent = nullptr);

    // 预设与自定义方案存放目录
    static QString sceneDir();

protected:
    // 武将下拉里右键删除「记忆过」的武将（随机 / 自选 两项不可删）
    bool eventFilter(QObject *watched, QEvent *event) override;
    // 每次打开都从「全随机」的新方案开始
    void showEvent(QShowEvent *event) override;

private slots:
    void loadPreset(int index);
    void reloadPresets();
    void onModeChanged(int index);
    void setSeatCount(int count);
    void addSeat();
    void removeSeat();
    void moveSeatUp();
    void moveSeatDown();
    void onGeneralChanged(int row, int comboIndex);
    void saveAs();
    void importScene();
    void apply();
    void refreshSummary();

private:
    struct SeatRow
    {
        QComboBox *controller = nullptr;
        QComboBox *general = nullptr;
        QSpinBox *hp = nullptr;
        QSpinBox *maxHp = nullptr;
        QSpinBox *minHp = nullptr;
        QCheckBox *draw = nullptr;
        QSpinBox *resume = nullptr;
        QPushButton *hand = nullptr;
        QPushButton *equips = nullptr;
        QPushButton *judge = nullptr;
        QPushButton *marks = nullptr;
        QPushButton *extra = nullptr;

        int handCount = -1;      // -1 = 未设置（引擎默认 4 张）
        QJsonArray handSpec;     // [{name,suit,number,count}]
        QJsonArray equipSpec;    // [{name,suit,number}]
        QJsonArray judgeSpec;    // [{name,suit,number,as}]
        QStringList extraGenerals;
        QMap<QString, int> markValues;
        QMap<QString, AITestPileSpec> pileValues; // 标记牌：牌堆名 -> 指定牌 / 随机张数
    };

    void buildUi();
    void newScene(int count = 5, const QString &modeType = QStringLiteral("normal"));
    void clearSeats();
    void appendSeatRow(const QJsonObject &seat);
    void renumberSeats();
    void moveSeat(int delta);
    QJsonObject collectSeat(int index) const;
    QJsonObject collectScene() const;
    bool writeScene(const QString &path);
    void refreshSeatButton(int index);
    void updateXColumn();
    void refreshModeUi();
    // 内奸数量下拉：按人数重建可选项（6 人可双内奸；8/10 人还可无内奸）
    void refreshRenegadeCombo(bool reset = false);
    int renegadeCount() const;
    // 已经出现在「别的座位 / 别的区域」里的牌（牌名 + 花色点数），选牌时直接隐藏。
    // region: 0 手牌 / 1 装备 / 2 判定 / 3 标记牌
    QSet<QString> usedCardKeys(int exceptSeat, int exceptRegion) const;
    // 座位表固定按 10 人的高度，改人数时窗口不再忽大忽小
    void fixWindowSize();

    QString modeType() const;   // normal / 1v2 / 2v2 / hegemony
    QString modeKey() const;    // 交给引擎的模式 key
    bool isHegemony() const;

    static QStringList stringListOf(const QJsonValue &value);

    void editHand(int index);
    void editCardSlot(int index, int slot); // slot: 0 装备 / 1 判定
    void editMarks(int index);
    void editExtras(int index);

    QComboBox *preset_combo;
    QComboBox *mode_combo;
    QComboBox *count_combo;
    QLabel *preset_info;
    QTableWidget *table;
    QSpinBox *seed_spin;
    QCheckBox *seed_lock;
    QCheckBox *lock_check;
    QLabel *summary_label;
    QVBoxLayout *main_layout = nullptr;

    QGroupBox *role_box;
    QComboBox *renegade_combo;
    QSpinBox *renegade_loyalist;
    QSpinBox *renegade_rebel;

    QGroupBox *hegemony_box;
    QComboBox *hegemony_first;
    QComboBox *hegemony_companion;
    QComboBox *hegemony_half;
    QComboBox *hegemony_careerist;

    QVector<SeatRow> rows;
    bool loading = false;
};

#endif // AITESTDIALOG_H
