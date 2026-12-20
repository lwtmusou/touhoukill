#include "configdialog.h"
#include "audio.h"
#include "engine.h"
#include "hotkeys.h"
#include "replaystatsdialog.h"
#include "settings.h"
#include "ui_configdialog.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFontDialog>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QStyleOption>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

// QKeySequenceEdit keeps the key name inside an internal QLineEdit, and that
// line edit likes to leave its text caret behind: a thin vertical bar glued to
// the shortcut that reads like an extra character. The caret belongs to the
// line edit and cannot be switched off from outside, so this subclass hides the
// line edit and paints the field itself, with the same style primitive the line
// edit would use. The result looks identical, minus the caret.
class KeySequenceField : public QKeySequenceEdit
{
public:
    explicit KeySequenceField(const QKeySequence &sequence, QWidget *parent)
        : QKeySequenceEdit(sequence, parent)
    {
        QLineEdit *source = findChild<QLineEdit *>();
        if (source != nullptr) {
            setFont(source->font());
            source->hide();
        }
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        // The line edit sits one pixel inside the widget; keep that inset so the
        // painted field lands exactly where the original one did.
        const QRect area = rect().adjusted(1, 1, -1, -1);

        QStyleOptionFrame option;
        option.initFrom(this);
        option.rect = area;
        option.state |= QStyle::State_Sunken;
        option.lineWidth = style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &option, this);
        option.midLineWidth = 0;

        QPainter painter(this);
        style()->drawPrimitive(QStyle::PE_PanelLineEdit, &option, &painter, this);

        const QRect contents = style()->subElementRect(QStyle::SE_LineEditContents, &option, this);
        painter.setPen(palette().color(QPalette::Text));
        painter.drawText(contents.adjusted(2, 0, -2, 0), Qt::AlignLeft | Qt::AlignVCenter,
                         keySequence().toString(QKeySequence::NativeText));
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        QKeySequenceEdit::keyPressEvent(event);
        update();
    }

    void keyReleaseEvent(QKeyEvent *event) override
    {
        QKeySequenceEdit::keyReleaseEvent(event);
        update();
    }
};

} // namespace

ConfigDialog::ConfigDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ConfigDialog)
{
    ui->setupUi(this);

    // QDialogButtonBox takes its standard button labels from the platform theme,
    // which is not covered by the loaded translations; set them explicitly.
    ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("OK"));
    ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("Cancel"));

    // tab 1
    QString bg_path = Config.value("BackgroundImage").toString();
    if (!bg_path.startsWith(":"))
        ui->bgPathLineEdit->setText(bg_path);

    QString tableBg_path = Config.value("TableBgImage").toString();
    if (!tableBg_path.startsWith(":"))
        ui->tableBgPathLineEdit->setText(tableBg_path);

    ui->bgMusicPathLineEdit->setText(Config.value("BackgroundMusic", "audio/title/main.ogg").toString());

    ui->enableEffectCheckBox->setChecked(Config.EnableEffects);

    ui->enableLastWordCheckBox->setEnabled(Config.EnableEffects);
    ui->enableLastWordCheckBox->setChecked(Config.EnableLastWord);
    connect(ui->enableEffectCheckBox, SIGNAL(toggled(bool)), ui->enableLastWordCheckBox, SLOT(setEnabled(bool)));

    ui->enableBgMusicCheckBox->setChecked(Config.EnableBgMusic);
    ui->UseLordBGMBox->setChecked(Config.UseLordBGM);
    ui->noIndicatorCheckBox->setChecked(Config.value("NoIndicator", false).toBool());
    ui->noEquipAnimCheckBox->setChecked(Config.value("NoEquipAnim", false).toBool());
    ui->UseLordBackdropBox->setChecked(Config.UseLordBackdrop);

    ui->bgmVolumeSlider->setValue(100 * Config.BGMVolume);
    ui->effectVolumeSlider->setValue(100 * Config.EffectVolume);

    // tab 2
    ui->neverNullifyMyTrickCheckBox->setChecked(Config.NeverNullifyMyTrick);
    ui->autoTargetCheckBox->setChecked(Config.EnableAutoTarget);
    ui->intellectualSelectionCheckBox->setChecked(Config.EnableIntellectualSelection);
    ui->defaultHeroskinCheckBox->setChecked(Config.DefaultHeroSkin);
    ui->doubleClickCheckBox->setChecked(Config.EnableDoubleClick);
    ui->autoUpdateCheckBox->setChecked(Config.EnableAutoUpdate);
    ui->autoTrustCheckBox->setChecked(Config.AutoTrust);
    ui->autoTrustTimeoutSpinBox->setSuffix(tr(" times"));
    ui->autoTrustTimeoutSpinBox->setValue(Config.AutoTrustTimeoutCount);
    connect(ui->autoTrustCheckBox, SIGNAL(toggled(bool)), ui->autoTrustTimeoutSpinBox, SLOT(setEnabled(bool)));
    ui->autoTrustTimeoutSpinBox->setEnabled(Config.AutoTrust);
    ui->bubbleChatBoxDelaySpinBox->setSuffix(tr(" second"));
    ui->bubbleChatBoxDelaySpinBox->setValue(Config.BubbleChatBoxDelaySeconds);

    connect(this, SIGNAL(accepted()), this, SLOT(saveConfig()));

    QFont font = Config.AppFont;
    showFont(ui->appFontLineEdit, font);

    font = Config.UIFont;
    showFont(ui->textEditFontLineEdit, font);

    QPalette palette;
    palette.setColor(QPalette::Text, Config.TextEditColor);
    QColor color = Config.TextEditColor;
    int aver = (color.red() + color.green() + color.blue()) / 3;
    palette.setColor(QPalette::Base, aver >= 208 ? Qt::black : Qt::white);
    ui->textEditFontLineEdit->setPalette(palette);

    ui->enableAutoSaveCheckBox->setChecked(Config.EnableAutoSaveRecord);
    ui->networkOnlyCheckBox->setChecked(Config.NetworkOnly);

    ui->networkOnlyCheckBox->setEnabled(ui->enableAutoSaveCheckBox->isChecked());
    ui->recordPathSetupLabel->setEnabled(ui->enableAutoSaveCheckBox->isChecked());
    ui->recordPathSetupLineEdit->setEnabled(ui->enableAutoSaveCheckBox->isChecked());
    ui->browseRecordPathButton->setEnabled(ui->enableAutoSaveCheckBox->isChecked());
    ui->resetRecordPathButton->setEnabled(ui->enableAutoSaveCheckBox->isChecked());

    connect(ui->enableAutoSaveCheckBox, &QCheckBox::toggled, ui->networkOnlyCheckBox, &QCheckBox::setEnabled);
    connect(ui->enableAutoSaveCheckBox, &QCheckBox::toggled, ui->recordPathSetupLabel, &QLabel::setEnabled);
    connect(ui->enableAutoSaveCheckBox, &QCheckBox::toggled, ui->recordPathSetupLineEdit, &QLineEdit::setEnabled);
    connect(ui->enableAutoSaveCheckBox, &QCheckBox::toggled, ui->browseRecordPathButton, &QPushButton::setEnabled);
    connect(ui->enableAutoSaveCheckBox, &QCheckBox::toggled, ui->resetRecordPathButton, &QPushButton::setEnabled);

    ui->recordPathSetupLineEdit->setText(Config.RecordSavePath);

    buildHotkeyTab();
    buildPhraseTab();
}

void ConfigDialog::showFont(QLineEdit *lineedit, const QFont &font)
{
    lineedit->setFont(font);
    lineedit->setText(QString("%1 %2").arg(font.family()).arg(font.pointSize()));
}

ConfigDialog::~ConfigDialog()
{
    delete ui;
}

void ConfigDialog::on_browseBgButton_clicked()
{
    QString filename = QFileDialog::getOpenFileName(this, tr("Select a background image"), "backdrop/", tr("Images (*.png *.bmp *.jpg)"));

    if (!filename.isEmpty()) {
        ui->bgPathLineEdit->setText(filename);

        Config.BackgroundImage = filename;
        Config.setValue("BackgroundImage", filename);

        emit bg_changed();
    }
}

void ConfigDialog::on_resetBgButton_clicked()
{
    ui->bgPathLineEdit->clear();

    int length = 8;
    int index = (qrand() % length) + 1;
    QString filename = QString("%1%2%3").arg("backdrop/new-version").arg(index).arg(".jpg");

    Config.BackgroundImage = filename;
    Config.setValue("BackgroundImage", filename);

    emit bg_changed();

    Config.remove("BackgroundImage");
}

void ConfigDialog::on_browseTableBgButton_clicked()
{
    QString filename = QFileDialog::getOpenFileName(this, tr("Select a tableBg image"), "backdrop/", tr("Images (*.png *.bmp *.jpg)"));

    if (!filename.isEmpty()) {
        ui->tableBgPathLineEdit->setText(filename);

        Config.TableBgImage = filename;
        Config.setValue("TableBgImage", filename);

        emit tableBg_changed();
    }
}

void ConfigDialog::on_resetTableBgButton_clicked()
{
    ui->tableBgPathLineEdit->clear();

    QString filename = "backdrop/default.jpg";
    Config.TableBgImage = filename;
    Config.setValue("TableBgImage", filename);

    emit tableBg_changed();
}

void ConfigDialog::on_browseRecordPathButton_clicked()
{
    QString path = QFileDialog::getExistingDirectory(this, tr("Select a Record Paths"), "records/");

    if (!path.isEmpty() && ui->recordPathSetupLineEdit->text() != path) {
        ui->recordPathSetupLineEdit->setText(path);
        Config.RecordSavePath = path;
    }
}

void ConfigDialog::on_resetRecordPathButton_clicked()
{
    ui->recordPathSetupLineEdit->clear();

    QString path = "records/";
    if (ui->recordPathSetupLineEdit->text() != path) {
        ui->recordPathSetupLineEdit->setText(path);
        Config.RecordSavePath = path;
    }
}

void ConfigDialog::on_replayStatsButton_clicked()
{
    QString folder = ui->recordPathSetupLineEdit->text().trimmed();
    if (folder.isEmpty())
        folder = Config.RecordSavePath;
    if (folder.isEmpty())
        folder = "records/";

    ReplayStatsDialog dialog(folder, this);
    if (dialog.exec() == QDialog::Accepted) {
        ReplayStatsResultDialog result(dialog.folder(), dialog.selectedModes(), dialog.stats(), dialog.versionStats(),
                                       static_cast<int>(dialog.source()), dialog.scannedFiles(), this);
        result.exec();
    }
}

void ConfigDialog::saveConfig()
{
    float volume = ui->bgmVolumeSlider->value() / 100.0;
    Config.BGMVolume = volume;
    Config.setValue("BGMVolume", volume);
    volume = ui->effectVolumeSlider->value() / 100.0;
    Config.EffectVolume = volume;
    Config.setValue("EffectVolume", volume);
#ifdef AUDIO_SUPPORT
    Audio::setBGMVolume(Config.BGMVolume);
#endif
    bool enabled = ui->enableEffectCheckBox->isChecked();
    Config.EnableEffects = enabled;
    Config.setValue("EnableEffects", enabled);

    enabled = ui->enableLastWordCheckBox->isChecked();
    Config.EnableLastWord = enabled;
    Config.setValue("EnableLastWord", enabled);

    enabled = ui->enableBgMusicCheckBox->isChecked();
    Config.EnableBgMusic = enabled;
    Config.setValue("EnableBgMusic", enabled);

    enabled = ui->UseLordBGMBox->isChecked();
    Config.UseLordBGM = enabled;
    Config.setValue("UseLordBGM", enabled);

    enabled = ui->UseLordBackdropBox->isChecked();
    Config.UseLordBackdrop = enabled;
    Config.setValue("UseLordBackdrop", enabled);

    Config.setValue("NoIndicator", ui->noIndicatorCheckBox->isChecked());
    Config.setValue("NoEquipAnim", ui->noEquipAnimCheckBox->isChecked());

    Config.NeverNullifyMyTrick = ui->neverNullifyMyTrickCheckBox->isChecked();
    Config.setValue("NeverNullifyMyTrick", Config.NeverNullifyMyTrick);

    Config.EnableAutoTarget = ui->autoTargetCheckBox->isChecked();
    Config.setValue("EnableAutoTarget", Config.EnableAutoTarget);

    Config.EnableIntellectualSelection = ui->intellectualSelectionCheckBox->isChecked();
    Config.setValue("EnableIntellectualSelection", Config.EnableIntellectualSelection);

    Config.EnableDoubleClick = ui->doubleClickCheckBox->isChecked();
    Config.setValue("EnableDoubleClick", Config.EnableDoubleClick);

    Config.DefaultHeroSkin = ui->defaultHeroskinCheckBox->isChecked();
    Config.setValue("DefaultHeroSkin", Config.DefaultHeroSkin);

    Config.BubbleChatBoxDelaySeconds = ui->bubbleChatBoxDelaySpinBox->value();
    Config.setValue("BubbleChatBoxDelaySeconds", Config.BubbleChatBoxDelaySeconds);

    Config.EnableAutoSaveRecord = ui->enableAutoSaveCheckBox->isChecked();
    Config.setValue("EnableAutoSaveRecord", Config.EnableAutoSaveRecord);

    Config.NetworkOnly = ui->networkOnlyCheckBox->isChecked();
    Config.setValue("NetworkOnly", Config.NetworkOnly);

    const QString recordPath = ui->recordPathSetupLineEdit->text().trimmed();
    if (!recordPath.isEmpty())
        Config.RecordSavePath = recordPath;
    Config.setValue("RecordSavePath", Config.RecordSavePath);

    Config.setValue("EnableAutoUpdate", ui->autoUpdateCheckBox->isChecked());
    Config.EnableAutoUpdate = ui->autoUpdateCheckBox->isChecked();

    Config.setValue("AutoTrust", ui->autoTrustCheckBox->isChecked());
    Config.AutoTrust = ui->autoTrustCheckBox->isChecked();
    Config.setValue("AutoTrustTimeoutCount", ui->autoTrustTimeoutSpinBox->value());
    Config.AutoTrustTimeoutCount = ui->autoTrustTimeoutSpinBox->value();

    saveShortcutSettings();
}

void ConfigDialog::on_browseBgMusicButton_clicked()
{
    QString filename = QFileDialog::getOpenFileName(this, tr("Select a background music"), "audio/system", tr("Audio files (*.wav *.mp3 *.ogg)"));
    if (!filename.isEmpty()) {
        ui->bgMusicPathLineEdit->setText(filename);
        Config.setValue("BackgroundMusic", filename);
    }
}

void ConfigDialog::on_resetBgMusicButton_clicked()
{
    QString default_music = "audio/title/main.ogg";
    Config.setValue("BackgroundMusic", default_music);
    ui->bgMusicPathLineEdit->setText(default_music);
}

void ConfigDialog::on_changeAppFontButton_clicked()
{
    bool ok = false;
    QFont font = QFontDialog::getFont(&ok, Config.AppFont, this);
    if (ok) {
        Config.AppFont = font;
        showFont(ui->appFontLineEdit, font);

        Config.setValue("AppFont", font);
        QApplication::setFont(font);
    }
}

void ConfigDialog::on_setTextEditFontButton_clicked()
{
    bool ok = false;
    QFont font = QFontDialog::getFont(&ok, Config.UIFont, this);
    if (ok) {
        Config.UIFont = font;
        showFont(ui->textEditFontLineEdit, font);

        Config.setValue("UIFont", font);
        QApplication::setFont(font, "QTextEdit");
    }
}

void ConfigDialog::on_setTextEditColorButton_clicked()
{
    QColor color = QColorDialog::getColor(Config.TextEditColor, this);
    if (color.isValid()) {
        Config.TextEditColor = color;
        Config.setValue("TextEditColor", color);
        QPalette palette;
        palette.setColor(QPalette::Text, color);
        int aver = (color.red() + color.green() + color.blue()) / 3;
        palette.setColor(QPalette::Base, aver >= 208 ? Qt::black : Qt::white);
        ui->textEditFontLineEdit->setPalette(palette);
    }
}

void ConfigDialog::buildHotkeyTab()
{
    QWidget *tab = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(tab);

    enableHotkeyCheckBox = new QCheckBox(tr("Enable in-game hotkeys"), tab);
    enableHotkeyCheckBox->setChecked(Config.EnableHotKey);
    layout->addWidget(enableHotkeyCheckBox);

    QLabel *hint = new QLabel(tr("Click a key field and press the new combination."), tab);
    hint->setWordWrap(true);
    layout->addWidget(hint);

    hotkeyTable = new QTableWidget(tab);
    hotkeyTable->setColumnCount(3);
    QStringList headers;
    headers << tr("Action") << tr("Shortcut") << tr("Default");
    hotkeyTable->setHorizontalHeaderLabels(headers);
    hotkeyTable->verticalHeader()->setVisible(false);
    hotkeyTable->verticalHeader()->setDefaultSectionSize(24);
    hotkeyTable->setSelectionMode(QAbstractItemView::NoSelection);
    hotkeyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    hotkeyTable->setAlternatingRowColors(true);
    hotkeyTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    hotkeyTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    hotkeyTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    hotkeyTable->setColumnWidth(1, 150);
    hotkeyTable->setColumnWidth(2, 110);
    hotkeyTable->setMinimumHeight(200);

    int row = 0;
    for (int group = 0; group < Hotkeys::groupCount(); ++group) {
        hotkeyTable->insertRow(row);
        QTableWidgetItem *title = new QTableWidgetItem(Hotkeys::groupName(group));
        QFont titleFont = title->font();
        titleFont.setBold(true);
        title->setFont(titleFont);
        title->setFlags(Qt::ItemIsEnabled);
        title->setBackground(QBrush(QColor(228, 228, 228)));
        hotkeyTable->setItem(row, 0, title);
        hotkeyTable->setSpan(row, 0, 1, 3);
        ++row;

        const QList<Hotkeys::Action> actions = Hotkeys::groupActions(group);
        for (int i = 0; i < actions.size(); ++i) {
            const Hotkeys::Action action = actions.at(i);
            hotkeyTable->insertRow(row);

            QTableWidgetItem *name = new QTableWidgetItem(Hotkeys::actionName(action));
            name->setFlags(Qt::ItemIsEnabled);
            hotkeyTable->setItem(row, 0, name);

            KeySequenceField *editor = new KeySequenceField(Hotkeys::key(action), hotkeyTable);
            editor->setFixedHeight(22);
            editor->setProperty("hotkeyAction", int(action));
            hotkeyTable->setCellWidget(row, 1, editor);

            const QKeySequence fallback = Hotkeys::defaultKey(action);
            QTableWidgetItem *defaultItem = new QTableWidgetItem(fallback.toString(QKeySequence::NativeText));
            defaultItem->setFlags(Qt::ItemIsEnabled);
            defaultItem->setForeground(QBrush(QColor(128, 128, 128)));
            hotkeyTable->setItem(row, 2, defaultItem);
            ++row;
        }
    }
    layout->addWidget(hotkeyTable, 1);

    QHBoxLayout *keyButtons = new QHBoxLayout;
    QPushButton *resetKeys = new QPushButton(tr("Restore default shortcuts"), tab);
    connect(resetKeys, SIGNAL(clicked()), this, SLOT(resetHotkeyTable()));
    keyButtons->addWidget(resetKeys);
    keyButtons->addStretch();
    layout->addLayout(keyButtons);

    ui->tabWidget->addTab(tab, tr("Hotkey"));
}

void ConfigDialog::buildPhraseTab()
{
    QWidget *tab = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(tab);

    QLabel *hint = new QLabel(tr("These entries are shown on the quick-chat panel of the chat box. Double-click an entry, or select it and click Edit, to change it."), tab);
    hint->setWordWrap(true);
    layout->addWidget(hint);

    QLabel *scrollHint = new QLabel(tr("When there are more than 10 entries the panel keeps its height and the rest can be scrolled."), tab);
    scrollHint->setWordWrap(true);
    layout->addWidget(scrollHint);

    easyTextList = new QListWidget(tab);
    easyTextList->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked
                                  | QAbstractItemView::EditKeyPressed);
    easyTextList->setMinimumHeight(240);
    initialEasyTexts = Sanguosha->getChattingEasyTexts();
    easyTextList->addItems(initialEasyTexts);
    for (int i = 0; i < easyTextList->count(); ++i)
        easyTextList->item(i)->setFlags(easyTextList->item(i)->flags() | Qt::ItemIsEditable);
    layout->addWidget(easyTextList, 1);

    QHBoxLayout *easyButtons = new QHBoxLayout;
    QPushButton *addButton = new QPushButton(tr("Add"), tab);
    QPushButton *editButton = new QPushButton(tr("Edit"), tab);
    QPushButton *removeButton = new QPushButton(tr("Remove"), tab);
    QPushButton *upButton = new QPushButton(tr("Move up"), tab);
    QPushButton *downButton = new QPushButton(tr("Move down"), tab);
    QPushButton *resetTexts = new QPushButton(tr("Restore defaults"), tab);
    connect(addButton, SIGNAL(clicked()), this, SLOT(addEasyText()));
    connect(editButton, SIGNAL(clicked()), this, SLOT(editEasyText()));
    connect(removeButton, SIGNAL(clicked()), this, SLOT(removeEasyText()));
    connect(upButton, SIGNAL(clicked()), this, SLOT(moveEasyTextUp()));
    connect(downButton, SIGNAL(clicked()), this, SLOT(moveEasyTextDown()));
    connect(resetTexts, SIGNAL(clicked()), this, SLOT(resetEasyTexts()));
    easyButtons->addWidget(addButton);
    easyButtons->addWidget(editButton);
    easyButtons->addWidget(removeButton);
    easyButtons->addWidget(upButton);
    easyButtons->addWidget(downButton);
    easyButtons->addWidget(resetTexts);
    easyButtons->addStretch();
    layout->addLayout(easyButtons);

    ui->tabWidget->addTab(tab, tr("Phrase"));

    // The two extra pages need more room than the two original ones.
    resize(qMax(width(), 560), qMax(height(), 660));
}

void ConfigDialog::resetHotkeyTable()
{
    for (int row = 0; row < hotkeyTable->rowCount(); ++row) {
        QKeySequenceEdit *editor = qobject_cast<QKeySequenceEdit *>(hotkeyTable->cellWidget(row, 1));
        if (editor == nullptr)
            continue;
        const Hotkeys::Action action = static_cast<Hotkeys::Action>(editor->property("hotkeyAction").toInt());
        editor->setKeySequence(Hotkeys::defaultKey(action));
    }
}

void ConfigDialog::addEasyText()
{
    QListWidgetItem *item = new QListWidgetItem(QString(), easyTextList);
    item->setFlags(item->flags() | Qt::ItemIsEditable);
    easyTextList->setCurrentItem(item);
    easyTextList->editItem(item);
}

void ConfigDialog::editEasyText()
{
    if (easyTextList->count() == 0)
        return;
    if (easyTextList->currentItem() == nullptr)
        easyTextList->setCurrentRow(0);
    easyTextList->editItem(easyTextList->currentItem());
}

void ConfigDialog::removeEasyText()
{
    const int row = easyTextList->currentRow();
    if (row < 0)
        return;
    delete easyTextList->takeItem(row);
}

void ConfigDialog::moveEasyText(int delta)
{
    const int row = easyTextList->currentRow();
    const int target = row + delta;
    if (row < 0 || target < 0 || target >= easyTextList->count())
        return;

    QListWidgetItem *item = easyTextList->takeItem(row);
    easyTextList->insertItem(target, item);
    easyTextList->setCurrentRow(target);
}

void ConfigDialog::moveEasyTextUp()
{
    moveEasyText(-1);
}

void ConfigDialog::moveEasyTextDown()
{
    moveEasyText(1);
}

void ConfigDialog::resetEasyTexts()
{
    easyTextList->clear();
    easyTextList->addItems(Sanguosha->getDefaultChattingEasyTexts());
}

bool ConfigDialog::validateHotkeys()
{
    QHash<int, QString> used;
    for (int row = 0; row < hotkeyTable->rowCount(); ++row) {
        QKeySequenceEdit *editor = qobject_cast<QKeySequenceEdit *>(hotkeyTable->cellWidget(row, 1));
        if (editor == nullptr)
            continue;

        const QKeySequence sequence = editor->keySequence();
        if (sequence.isEmpty())
            continue;

        const int combined = sequence[0];
        const Hotkeys::Action action = static_cast<Hotkeys::Action>(editor->property("hotkeyAction").toInt());
        if (used.contains(combined)) {
            QMessageBox::warning(this, tr("Conflicting shortcuts"),
                                 tr("%1 and %2 are both assigned to %3.")
                                     .arg(used.value(combined),
                                          Hotkeys::actionName(action),
                                          sequence.toString(QKeySequence::NativeText)));
            return false;
        }
        used.insert(combined, Hotkeys::actionName(action));
    }
    return true;
}

void ConfigDialog::saveShortcutSettings()
{
    Config.EnableHotKey = enableHotkeyCheckBox->isChecked();
    Config.setValue("EnableHotKey", Config.EnableHotKey);

    for (int row = 0; row < hotkeyTable->rowCount(); ++row) {
        QKeySequenceEdit *editor = qobject_cast<QKeySequenceEdit *>(hotkeyTable->cellWidget(row, 1));
        if (editor == nullptr)
            continue;
        const Hotkeys::Action action = static_cast<Hotkeys::Action>(editor->property("hotkeyAction").toInt());
        Hotkeys::setKey(action, editor->keySequence());
    }
    Hotkeys::save();

    QStringList entries;
    for (int i = 0; i < easyTextList->count(); ++i) {
        const QString text = easyTextList->item(i)->text();
        if (!text.trimmed().isEmpty())
            entries << text;
    }

    // Only persist the list once it differs from the lua defaults, so a future
    // change of lua/config.lua still reaches players who never edited it.
    if (Config.contains("EasyText") || entries != initialEasyTexts) {
        Config.setValue("EasyText", entries);
        Config.sync();
    }
}

void ConfigDialog::accept()
{
    if (!validateHotkeys())
        return;

    QDialog::accept();
}
