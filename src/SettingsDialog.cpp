#include "SettingsDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFontComboBox>
#include <QFrame>
#include <QGroupBox>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(const AppSettings::UiConfig &uiConfig,
                               const McpController::Config &mcpConfig,
                               const QStringList &algorithms,
                               QWidget *parent)
    : QDialog(parent)
{
    setObjectName("settingsDialog");
    setWindowTitle("设置");
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    resize(560, 520);
    QString dialogBg = "#0f141b";
    QString panelBg = "#111820";
    QString elevatedBg = "#0d131a";
    QString selectedBg = "#18212b";
    QString textColor = "#d7dde7";
    QString mutedColor = "#aeb8c7";
    QString borderColor = "#2d3744";
    QString accentColor = "#007acc";
    QString buttonBg = "#ffb454";
    QString buttonText = "#101418";
    QString popupBg = "#111820";
    QString popupSelected = "#1f6feb";

    if (uiConfig.themeName == "Classic") {
        dialogBg = "#f3f6fb";
        panelBg = "#ffffff";
        elevatedBg = "#f8fafc";
        selectedBg = "#e8eef7";
        textColor = "#1f2937";
        mutedColor = "#5b6472";
        borderColor = "#d0d7de";
        accentColor = "#1f6feb";
        buttonBg = "#1f6feb";
        buttonText = "#ffffff";
        popupBg = "#ffffff";
        popupSelected = "#dbeafe";
    } else if (uiConfig.themeName == "Graphite") {
        dialogBg = "#e4e8ed";
        panelBg = "#f5f7fa";
        elevatedBg = "#ffffff";
        selectedBg = "#e4e8ed";
        textColor = "#202124";
        mutedColor = "#5f6670";
        borderColor = "#cfd5dc";
        accentColor = "#38bdf8";
        buttonBg = "#38bdf8";
        buttonText = "#111827";
        popupBg = "#ffffff";
        popupSelected = "#d9f2ff";
    } else if (uiConfig.themeName == "Forest") {
        dialogBg = "#edf3eb";
        panelBg = "#fbfdf8";
        elevatedBg = "#ffffff";
        selectedBg = "#e2ecdf";
        textColor = "#1f2a22";
        mutedColor = "#607568";
        borderColor = "#cdd9cf";
        accentColor = "#2e7d32";
        buttonBg = "#2e7d32";
        buttonText = "#ffffff";
        popupBg = "#ffffff";
        popupSelected = "#dff0dc";
    } else if (uiConfig.themeName == "Solarized Light") {
        dialogBg = "#eee8d5";
        panelBg = "#fdf6e3";
        elevatedBg = "#fffdf4";
        selectedBg = "#eee8d5";
        textColor = "#073642";
        mutedColor = "#657b83";
        borderColor = "#d8cfb7";
        accentColor = "#268bd2";
        buttonBg = "#268bd2";
        buttonText = "#ffffff";
        popupBg = "#fffdf4";
        popupSelected = "#d7ecf8";
    } else if (uiConfig.themeName == "High Contrast") {
        dialogBg = "#000000";
        panelBg = "#0a0a0a";
        elevatedBg = "#000000";
        selectedBg = "#151515";
        textColor = "#ffffff";
        mutedColor = "#d7d7d7";
        borderColor = "#5f5f5f";
        accentColor = "#00a2ff";
        buttonBg = "#00a2ff";
        buttonText = "#000000";
        popupBg = "#000000";
        popupSelected = "#003f66";
    } else if (uiConfig.themeName == "Midnight") {
        dialogBg = "#0f1115";
        panelBg = "#181c22";
        elevatedBg = "#11161d";
        selectedBg = "#151a21";
        textColor = "#f6f7fb";
        mutedColor = "#e6ebf2";
        borderColor = "#232a34";
        accentColor = "#ffb454";
        buttonBg = "#ffb454";
        buttonText = "#101418";
        popupBg = "#181c22";
        popupSelected = "#3b2a12";
    }

    setStyleSheet(QString(R"(
        QDialog#settingsDialog {
            background: %1;
            color: %5;
        }
        QDialog#settingsDialog QTabWidget::pane,
        QDialog#settingsDialog QScrollArea,
        QDialog#settingsDialog QScrollArea > QWidget > QWidget {
            background: %2;
            border: none;
            color: %5;
        }
        QDialog#settingsDialog QTabBar::tab {
            background: %2;
            color: %5;
            padding: 10px 34px;
            border: none;
        }
        QDialog#settingsDialog QTabBar::tab:selected {
            background: %4;
            color: %5;
            border-top: 1px solid %8;
        }
        QDialog#settingsDialog QLabel,
        QDialog#settingsDialog QCheckBox,
        QDialog#settingsDialog QRadioButton {
            background: transparent;
            color: %5;
        }
        QDialog#settingsDialog QLabel#subtleLabel {
            color: %6;
        }
        QDialog#settingsDialog QComboBox,
        QDialog#settingsDialog QFontComboBox,
        QDialog#settingsDialog QSpinBox,
        QDialog#settingsDialog QLineEdit,
        QDialog#settingsDialog QKeySequenceEdit {
            background: %3;
            color: %5;
            border: 1px solid %7;
            border-radius: 4px;
            padding: 6px;
            min-height: 22px;
        }
        QDialog#settingsDialog QComboBox QAbstractItemView,
        QDialog#settingsDialog QFontComboBox QAbstractItemView {
            background: %11;
            color: %5;
            selection-background-color: %12;
            selection-color: %5;
            border: 1px solid %7;
            outline: none;
        }
        QDialog#settingsDialog QComboBox QAbstractItemView::item,
        QDialog#settingsDialog QFontComboBox QAbstractItemView::item {
            min-height: 24px;
            padding: 5px 8px;
            color: %5;
            background: transparent;
        }
        QDialog#settingsDialog QComboBox QAbstractItemView::item:selected,
        QDialog#settingsDialog QFontComboBox QAbstractItemView::item:selected {
            background: %12;
            color: %5;
        }
        QDialog#settingsDialog QComboBox:focus,
        QDialog#settingsDialog QSpinBox:focus,
        QDialog#settingsDialog QLineEdit:focus,
        QDialog#settingsDialog QKeySequenceEdit:focus {
            border: 1px solid %8;
        }
        QDialog#settingsDialog QPushButton {
            background: %9;
            color: %10;
            border: none;
            border-radius: 4px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QDialog#settingsDialog QPushButton:hover {
            background: %8;
            color: %10;
        }
    )").arg(dialogBg,
            panelBg,
            elevatedBg,
            selectedBg,
            textColor,
            mutedColor,
            borderColor,
            accentColor,
            buttonBg,
            buttonText,
            popupBg,
            popupSelected));

    auto *rootLayout = new QVBoxLayout(this);
    auto *tabs = new QTabWidget();
    auto wrapScrollableTab = [](QWidget *content) {
        auto *area = new QScrollArea();
        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);
        area->setWidget(content);
        return area;
    };

    auto *uiTab = new QWidget();
    auto *uiLayout = new QFormLayout(uiTab);
    m_algorithmCombo = new QComboBox();
    m_algorithmCombo->addItems(algorithms);
    m_algorithmCombo->setCurrentText(uiConfig.defaultAlgorithm);
    m_themeCombo = new QComboBox();
    m_themeCombo->addItems({"VS Code Dark", "Midnight", "Classic", "Graphite", "Forest", "Solarized Light", "High Contrast"});
    m_themeCombo->setCurrentText(uiConfig.themeName);
    m_fontFamilyCombo = new QFontComboBox();
    m_fontFamilyCombo->setCurrentFont(QFont(uiConfig.editorFontFamily));
    m_fontSizeSpin = new QSpinBox();
    m_fontSizeSpin->setRange(8, 48);
    m_fontSizeSpin->setValue(uiConfig.editorFontSize);
    m_reopenLastFile = new QCheckBox("启动时恢复上次文档");
    m_reopenLastFile->setChecked(uiConfig.reopenLastFile);
    m_markdownPreviewVisible = new QCheckBox("默认显示 Markdown 预览");
    m_markdownPreviewVisible->setChecked(uiConfig.markdownPreviewVisible);
    m_preferDefaultKey = new QCheckBox("打开和保存时优先使用内置密钥");
    m_preferDefaultKey->setChecked(uiConfig.preferDefaultKey);
    m_customKey = new QLineEdit(uiConfig.customKey);
    m_customKey->setEchoMode(QLineEdit::Password);
    m_customKey->setPlaceholderText("可选；不填写则需要手动输入");
    uiLayout->addRow("默认加密算法", m_algorithmCombo);
    uiLayout->addRow("界面主题", m_themeCombo);
    uiLayout->addRow("编辑字体", m_fontFamilyCombo);
    uiLayout->addRow("字体大小", m_fontSizeSpin);
    uiLayout->addRow("", m_reopenLastFile);
    uiLayout->addRow("", m_markdownPreviewVisible);
    uiLayout->addRow("", m_preferDefaultKey);
    uiLayout->addRow("自定义密钥", m_customKey);
    tabs->addTab(wrapScrollableTab(uiTab), "常规");

    auto *shortcutTab = new QWidget();
    auto *shortcutLayout = new QFormLayout(shortcutTab);
    m_findShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutFind));
    m_replaceShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutReplace));
    m_boldShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutBold));
    m_italicShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutItalic));
    m_underlineShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutUnderline));
    m_zoomInShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutZoomIn));
    m_zoomOutShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutZoomOut));
    m_zoomResetShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutZoomReset));
    m_markdownHeading1Shortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownHeading1));
    m_markdownHeading2Shortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownHeading2));
    m_markdownHeading3Shortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownHeading3));
    m_markdownQuoteShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownQuote));
    m_markdownBulletListShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownBulletList));
    m_markdownTaskListShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownTaskList));
    m_markdownLinkShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownLink));
    m_markdownCodeBlockShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownCodeBlock));
    m_markdownStrikethroughShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownStrikethrough));
    m_markdownHorizontalRuleShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownHorizontalRule));
    m_markdownTableShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownTable));
    m_markdownImageShortcut = new QKeySequenceEdit(QKeySequence(uiConfig.shortcutMarkdownImage));
    shortcutLayout->addRow("查找", m_findShortcut);
    shortcutLayout->addRow("替换", m_replaceShortcut);
    shortcutLayout->addRow("加粗", m_boldShortcut);
    shortcutLayout->addRow("斜体", m_italicShortcut);
    shortcutLayout->addRow("下划线", m_underlineShortcut);
    shortcutLayout->addRow("放大", m_zoomInShortcut);
    shortcutLayout->addRow("缩小", m_zoomOutShortcut);
    shortcutLayout->addRow("重置缩放", m_zoomResetShortcut);
    shortcutLayout->addRow("Markdown 标题 1", m_markdownHeading1Shortcut);
    shortcutLayout->addRow("Markdown 标题 2", m_markdownHeading2Shortcut);
    shortcutLayout->addRow("Markdown 标题 3", m_markdownHeading3Shortcut);
    shortcutLayout->addRow("Markdown 引用", m_markdownQuoteShortcut);
    shortcutLayout->addRow("Markdown 无序列表", m_markdownBulletListShortcut);
    shortcutLayout->addRow("Markdown 任务列表", m_markdownTaskListShortcut);
    shortcutLayout->addRow("Markdown 链接", m_markdownLinkShortcut);
    shortcutLayout->addRow("Markdown 代码块", m_markdownCodeBlockShortcut);
    shortcutLayout->addRow("Markdown 删除线", m_markdownStrikethroughShortcut);
    shortcutLayout->addRow("Markdown 分割线", m_markdownHorizontalRuleShortcut);
    shortcutLayout->addRow("Markdown 表格", m_markdownTableShortcut);
    shortcutLayout->addRow("Markdown 图片", m_markdownImageShortcut);
    tabs->addTab(wrapScrollableTab(shortcutTab), "快捷键");

    auto *mcpTab = new QWidget();
    auto *mcpLayout = new QFormLayout(mcpTab);
    m_mcpEnabled = new QCheckBox("启用 MCP 接口");
    m_mcpEnabled->setChecked(mcpConfig.enabled);
    m_mcpEndpoint = new QLineEdit(mcpConfig.endpoint);
    m_mcpLaunchCommand = new QLineEdit(mcpConfig.launchCommand);
    m_mcpTimeout = new QSpinBox();
    m_mcpTimeout->setRange(200, 10000);
    m_mcpTimeout->setValue(mcpConfig.connectTimeoutMs);
    auto *mcpHint = new QLabel("外部 AI 建议优先通过 MCP 启动命令以 stdio 方式连接 SecureTxtMcpServer。地址项可保留给后续网络模式扩展。");
    mcpHint->setWordWrap(true);
    mcpHint->setObjectName("subtleLabel");
    mcpLayout->addRow("", m_mcpEnabled);
    mcpLayout->addRow("MCP 启动命令", m_mcpLaunchCommand);
    mcpLayout->addRow("MCP 地址", m_mcpEndpoint);
    mcpLayout->addRow("超时(ms)", m_mcpTimeout);
    mcpLayout->addRow("", mcpHint);
    tabs->addTab(wrapScrollableTab(mcpTab), "MCP");

    rootLayout->addWidget(tabs);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    rootLayout->addWidget(buttons);
}

AppSettings::UiConfig SettingsDialog::uiConfig() const
{
    AppSettings::UiConfig config;
    config.defaultAlgorithm = m_algorithmCombo->currentText();
    config.themeName = m_themeCombo->currentText();
    config.editorFontFamily = m_fontFamilyCombo->currentFont().family();
    config.editorFontSize = m_fontSizeSpin->value();
    config.reopenLastFile = m_reopenLastFile->isChecked();
    config.markdownPreviewVisible = m_markdownPreviewVisible->isChecked();
    config.preferDefaultKey = m_preferDefaultKey->isChecked();
    config.customKey = m_customKey->text();
    config.shortcutFind = m_findShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutReplace = m_replaceShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutBold = m_boldShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutItalic = m_italicShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutUnderline = m_underlineShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutZoomIn = m_zoomInShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutZoomOut = m_zoomOutShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutZoomReset = m_zoomResetShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownHeading1 = m_markdownHeading1Shortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownHeading2 = m_markdownHeading2Shortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownHeading3 = m_markdownHeading3Shortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownQuote = m_markdownQuoteShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownBulletList = m_markdownBulletListShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownTaskList = m_markdownTaskListShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownLink = m_markdownLinkShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownCodeBlock = m_markdownCodeBlockShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownStrikethrough = m_markdownStrikethroughShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownHorizontalRule = m_markdownHorizontalRuleShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownTable = m_markdownTableShortcut->keySequence().toString(QKeySequence::PortableText);
    config.shortcutMarkdownImage = m_markdownImageShortcut->keySequence().toString(QKeySequence::PortableText);
    return config;
}

McpController::Config SettingsDialog::mcpConfig() const
{
    McpController::Config config;
    config.enabled = m_mcpEnabled->isChecked();
    config.endpoint = m_mcpEndpoint->text().trimmed();
    config.launchCommand = m_mcpLaunchCommand->text().trimmed();
    config.connectTimeoutMs = m_mcpTimeout->value();
    return config;
}
