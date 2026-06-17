#include "FindReplaceDialog.h"
#include "MainWindow.h"
#include "PasswordDialog.h"
#include "SettingsDialog.h"
#include "WelcomeDialog.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QClipboard>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QMenuBar>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QToolBar>
#include <QToolButton>
#include <QTimer>
#include <QTreeWidget>
#include <QMimeData>
#include <QTextStream>
#include <QVariant>
#include <QVBoxLayout>

namespace {
bool isEncryptedExtension(const QString &suffix)
{
    return suffix == "detxt" || suffix == "demd";
}

bool isSupportedPlainImportExtension(const QString &suffix)
{
    static const QStringList supported = {
        "txt", "md", "markdown", "html", "htm", "json", "xml", "csv",
        "log", "ini", "cfg", "qml", "cpp", "h", "hpp", "c", "py"
    };
    return supported.contains(suffix);
}

DocumentKind detectDocumentKindFromSuffix(const QString &suffix)
{
    if (suffix == "md" || suffix == "markdown" || suffix == "demd") {
        return DocumentKind::Markdown;
    }
    if (suffix == "html" || suffix == "htm") {
        return DocumentKind::RichText;
    }
    return DocumentKind::PlainText;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    resize(1380, 860);
    setWindowTitle("SecureTXT");
    setAcceptDrops(true);

    buildVsCodeShell();

    auto *fileMenu = menuBar()->addMenu("文件");
    fileMenu->addAction("新建", this, &MainWindow::newDocument, QKeySequence::New);
    fileMenu->addAction("打开", this, &MainWindow::openDocument, QKeySequence::Open);
    fileMenu->addAction("打开文件夹", this, &MainWindow::openFolder);
    fileMenu->addAction("批量导入并加密", this, &MainWindow::batchImportAndEncrypt);
    fileMenu->addAction("保存", this, &MainWindow::saveDocument, QKeySequence::Save);
    fileMenu->addAction("另存为", this, &MainWindow::saveDocumentAs, QKeySequence::SaveAs);
    fileMenu->addAction("关闭标签", this, [this]() { onTabCloseRequested(currentTabIndex()); }, QKeySequence::Close);
    fileMenu->addSeparator();
    fileMenu->addAction("设置", this, &MainWindow::showSettings);

    auto *editMenu = menuBar()->addMenu("编辑");
    editMenu->addAction("撤销", this, [this]() {
        if (auto *editor = currentEditor()) {
            editor->undo();
        }
    }, QKeySequence::Undo);
    editMenu->addAction("恢复", this, [this]() {
        if (auto *editor = currentEditor()) {
            editor->redo();
        }
    }, QKeySequence::Redo);
    editMenu->addSeparator();
    editMenu->addAction("剪切", this, [this]() {
        if (auto *editor = currentEditor()) {
            editor->cut();
        }
    }, QKeySequence::Cut);
    editMenu->addAction("复制", this, [this]() {
        if (auto *editor = currentEditor()) {
            editor->copy();
        }
    }, QKeySequence::Copy);
    editMenu->addAction("粘贴", this, [this]() {
        if (auto *editor = currentEditor()) {
            editor->paste();
        }
    }, QKeySequence::Paste);
    editMenu->addAction("全选", this, [this]() {
        if (auto *editor = currentEditor()) {
            editor->selectAll();
        }
    }, QKeySequence::SelectAll);
    editMenu->addSeparator();
    m_findAction = editMenu->addAction("查找", this, &MainWindow::findInCurrentDocument);
    m_replaceAction = editMenu->addAction("替换", this, &MainWindow::replaceInCurrentDocument);
    editMenu->addSeparator();
    m_zoomInAction = editMenu->addAction("放大", this, &MainWindow::zoomInCurrentDocument);
    m_zoomOutAction = editMenu->addAction("缩小", this, &MainWindow::zoomOutCurrentDocument);
    m_zoomResetAction = editMenu->addAction("重置缩放", this, &MainWindow::resetCurrentZoom);

    auto *viewMenu = menuBar()->addMenu("查看");
    viewMenu->addAction("显示资源管理器", this, [this]() {
        m_sidePanelStack->setCurrentIndex(0);
        m_activityBar->setCurrentRow(0);
    });
    viewMenu->addAction("显示搜索", this, [this]() {
        m_sidePanelStack->setCurrentIndex(1);
        m_activityBar->setCurrentRow(1);
    });
    viewMenu->addAction("显示加密面板", this, [this]() {
        m_sidePanelStack->setCurrentIndex(2);
        m_activityBar->setCurrentRow(2);
    });

    auto *markdownMenu = menuBar()->addMenu("Markdown");
    m_markdownHeading1Action = markdownMenu->addAction("标题 1", this, &MainWindow::applyMarkdownHeading1);
    m_markdownHeading2Action = markdownMenu->addAction("标题 2", this, &MainWindow::applyMarkdownHeading2);
    m_markdownHeading3Action = markdownMenu->addAction("标题 3", this, &MainWindow::applyMarkdownHeading3);
    m_markdownHeading4Action = markdownMenu->addAction("标题 4", this, &MainWindow::applyMarkdownHeading4);
    m_markdownHeading5Action = markdownMenu->addAction("标题 5", this, &MainWindow::applyMarkdownHeading5);
    m_markdownHeading6Action = markdownMenu->addAction("标题 6", this, &MainWindow::applyMarkdownHeading6);
    markdownMenu->addSeparator();
    m_markdownParagraphAction = markdownMenu->addAction("段落", this, &MainWindow::applyMarkdownParagraph);
    m_markdownPromoteHeadingAction = markdownMenu->addAction("提升标题级别", this, &MainWindow::promoteMarkdownHeading);
    m_markdownDemoteHeadingAction = markdownMenu->addAction("降低标题级别", this, &MainWindow::demoteMarkdownHeading);
    markdownMenu->addSeparator();
    markdownMenu->addAction("加粗", this, &MainWindow::applyBoldOrMarkdown);
    markdownMenu->addAction("斜体", this, &MainWindow::applyItalicOrMarkdown);
    m_markdownLinkAction = markdownMenu->addAction("链接", this, &MainWindow::applyMarkdownLink);
    m_markdownCodeBlockAction = markdownMenu->addAction("代码块", this, &MainWindow::applyMarkdownCodeBlock);
    m_markdownInlineCodeAction = markdownMenu->addAction("行内代码", this, &MainWindow::applyMarkdownInlineCode);
    m_markdownFormulaBlockAction = markdownMenu->addAction("公式块", this, &MainWindow::applyMarkdownFormulaBlock);
    m_markdownHighlightAction = markdownMenu->addAction("高亮", this, &MainWindow::applyMarkdownHighlight);
    m_markdownSuperscriptAction = markdownMenu->addAction("上标", this, &MainWindow::applyMarkdownSuperscript);
    m_markdownSubscriptAction = markdownMenu->addAction("下标", this, &MainWindow::applyMarkdownSubscript);
    m_markdownCommentAction = markdownMenu->addAction("注释", this, &MainWindow::applyMarkdownComment);
    m_markdownFootnoteAction = markdownMenu->addAction("脚注", this, &MainWindow::applyMarkdownFootnote);
    m_markdownStrikethroughAction = markdownMenu->addAction("删除线", this, &MainWindow::applyMarkdownStrikethrough);
    m_markdownHorizontalRuleAction = markdownMenu->addAction("分割线", this, &MainWindow::applyMarkdownHorizontalRule);
    m_markdownTableAction = markdownMenu->addAction("表格", this, &MainWindow::applyMarkdownTable);
    m_markdownImageAction = markdownMenu->addAction("图片", this, &MainWindow::applyMarkdownImage);
    m_markdownQuoteAction = markdownMenu->addAction("引用", this, &MainWindow::applyMarkdownQuote);
    m_markdownBulletListAction = markdownMenu->addAction("无序列表", this, &MainWindow::applyMarkdownBulletList);
    m_markdownOrderedListAction = markdownMenu->addAction("有序列表", this, &MainWindow::applyMarkdownOrderedList);
    m_markdownTaskListAction = markdownMenu->addAction("任务列表", this, &MainWindow::applyMarkdownTaskList);
    m_markdownTocAction = markdownMenu->addAction("内容目录", this, &MainWindow::applyMarkdownToc);
    m_markdownFrontMatterAction = markdownMenu->addAction("YAML Front Matter", this, &MainWindow::applyMarkdownFrontMatter);
    markdownMenu->addSeparator();
    m_markdownClearStyleAction = markdownMenu->addAction("清除样式", this, &MainWindow::clearMarkdownStyle);

    auto *toolBar = addToolBar("命令");
    toolBar->setMovable(false);
    toolBar->setFloatable(false);
    toolBar->setIconSize(QSize(14, 14));
    m_boldAction = toolBar->addAction("加粗");
    m_boldAction->setCheckable(true);
    m_italicAction = toolBar->addAction("斜体");
    m_italicAction->setCheckable(true);
    m_underlineAction = toolBar->addAction("下划线");
    m_underlineAction->setCheckable(true);
    toolBar->addSeparator();
    toolBar->addAction(m_findAction);
    toolBar->addAction(m_replaceAction);
    toolBar->addAction(m_zoomInAction);
    toolBar->addAction(m_zoomOutAction);
    toolBar->addAction("测试 MCP", this, &MainWindow::testMcpConnection);

    editMenu->addSeparator();
    editMenu->addAction(m_boldAction);
    editMenu->addAction(m_italicAction);
    editMenu->addAction(m_underlineAction);

    auto *helpMenu = menuBar()->addMenu("帮助");
    helpMenu->addAction("中文输入自检", this, &MainWindow::showImeDiagnostics);

    m_statusLabel = new QLabel("就绪");
    m_modeLabel = new QLabel("Plain Text");
    m_cryptoLabel = new QLabel("AES-256-CBC · 内置密钥");
    m_fileLabel = new QLabel("untitled.detxt");
    m_fontLabel = new QLabel("Consolas 12pt");
    m_zoomLabel = new QLabel("100%");
    m_positionLabel = new QLabel("Ln 1, Col 1");
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_modeLabel);
    statusBar()->addPermanentWidget(m_fontLabel);
    statusBar()->addPermanentWidget(m_zoomLabel);
    statusBar()->addPermanentWidget(m_positionLabel);
    statusBar()->addPermanentWidget(m_cryptoLabel);
    statusBar()->addPermanentWidget(m_fileLabel);

    wireFormattingActions();
    wireMarkdownActions();
    loadSettings();
    applyEditorPreferences();
    applyShortcutConfig();

    connect(m_tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    connect(m_tabWidget, &QTabWidget::tabCloseRequested, this, &MainWindow::onTabCloseRequested);
    connect(m_activityBar, &QListWidget::currentRowChanged, this, &MainWindow::onSidebarChanged);
    connect(m_explorerTree, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem *item) {
        activateExplorerItem(item);
    });
    connect(m_explorerTree, &QTreeWidget::customContextMenuRequested, this, &MainWindow::showExplorerContextMenu);
    connect(m_tabWidget->tabBar(), &QWidget::customContextMenuRequested, this, &MainWindow::showTabContextMenu);

    newDocument();

    if (!m_settings.hasShownWelcome()) {
        QTimer::singleShot(0, this, [this]() {
            WelcomeDialog dialog(this);
            dialog.exec();
            m_settings.setShownWelcome(true);
        });
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSaveAll()) {
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        const auto urls = event->mimeData()->urls();
        if (!urls.isEmpty() && urls.first().isLocalFile()) {
            event->acceptProposedAction();
            return;
        }
    }
    event->ignore();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const auto urls = event->mimeData()->urls();
    if (urls.isEmpty() || !urls.first().isLocalFile()) {
        event->ignore();
        return;
    }

    const QString localPath = urls.first().toLocalFile();
    const QFileInfo info(localPath);
    if (info.isDir()) {
        openFolderPath(localPath);
    } else {
        openDocumentFromPath(localPath);
    }
    event->acceptProposedAction();
}

void MainWindow::newDocument()
{
    createEditorTab("untitled.detxt");
    m_statusLabel->setText("已新建标签");
}

void MainWindow::openDocument()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "打开文档",
        QString(),
        "支持的文档 (*.detxt *.demd *.txt *.md *.markdown *.html *.htm *.json *.xml *.csv *.log *.ini *.cfg *.qml *.cpp *.h *.hpp *.c *.py);;SecureTXT 文档 (*.detxt *.demd);;普通文档 (*.txt *.md *.markdown *.html *.htm *.json *.xml *.csv *.log *.ini *.cfg *.qml *.cpp *.h *.hpp *.c *.py)");

    if (filePath.isEmpty()) {
        return;
    }

    openDocumentFromPath(filePath);
}

void MainWindow::openFolder()
{
    const QString folderPath = QFileDialog::getExistingDirectory(
        this,
        "打开文件夹",
        m_workspaceRootPath.isEmpty() ? QString() : m_workspaceRootPath);
    if (folderPath.isEmpty()) {
        return;
    }

    openFolderPath(folderPath);
}

void MainWindow::batchImportAndEncrypt()
{
    const QStringList filePaths = QFileDialog::getOpenFileNames(
        this,
        "选择要批量导入并加密的文件",
        m_workspaceRootPath.isEmpty() ? QString() : m_workspaceRootPath,
        "普通文档 (*.txt *.md *.markdown *.html *.htm *.json *.xml *.csv *.log *.ini *.cfg *.qml *.cpp *.h *.hpp *.c *.py)");
    QString folderPath;
    if (filePaths.isEmpty()) {
        folderPath = QFileDialog::getExistingDirectory(
            this,
            "或选择一个文件夹进行递归扫描",
            m_workspaceRootPath.isEmpty() ? QString() : m_workspaceRootPath);
        if (folderPath.isEmpty()) {
            return;
        }
    }

    QStringList inputs = filePaths;
    QString baseRoot;
    if (!folderPath.isEmpty()) {
        inputs = collectSupportedFilesRecursively(folderPath);
        baseRoot = QDir::cleanPath(folderPath);
        if (inputs.isEmpty()) {
            QMessageBox::information(this, "批量导入并加密", "所选文件夹中没有找到当前版本支持导入的文本文件。");
            return;
        }
    } else if (!inputs.isEmpty()) {
        baseRoot = QFileInfo(inputs.first()).absolutePath();
    }

    const QString outputFolder = QFileDialog::getExistingDirectory(
        this,
        "选择加密文件输出目录",
        m_workspaceRootPath.isEmpty() ? QFileInfo(inputs.first()).absolutePath() : m_workspaceRootPath);
    if (outputFolder.isEmpty()) {
        return;
    }

    bool keepStructure = false;
    if (!folderPath.isEmpty()) {
        QMessageBox confirmBox(this);
        confirmBox.setWindowTitle("批量导入并加密");
        confirmBox.setText("是否在输出目录中保持原目录结构？");
        auto *checkBox = new QCheckBox("保持原目录结构");
        checkBox->setChecked(true);
        confirmBox.setCheckBox(checkBox);
        confirmBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
        confirmBox.setDefaultButton(QMessageBox::Ok);
        if (confirmBox.exec() != QMessageBox::Ok) {
            return;
        }
        keepStructure = checkBox->isChecked();
    }

    const QString password = resolveSavePassword();
    if (password.isEmpty()) {
        return;
    }

    int successCount = 0;
    QStringList failures;
    for (const QString &filePath : inputs) {
        DocumentData document;
        QString error;
        if (!loadPlainDocumentData(filePath, document, error)) {
            failures << QString("%1: %2").arg(QFileInfo(filePath).fileName(), error);
            continue;
        }

        const QFileInfo info(filePath);
        const QString extension = m_documentService.suggestedExtension(document.kind);
        QString outputPath;
        if (keepStructure && !baseRoot.isEmpty()) {
            const QString relativeDir = QDir(baseRoot).relativeFilePath(info.absolutePath());
            QDir outputDir(outputFolder);
            if (relativeDir != "." && !outputDir.mkpath(relativeDir)) {
                failures << QString("%1: 无法创建输出目录结构").arg(info.fileName());
                continue;
            }
            outputPath = outputDir.filePath(relativeDir == "." ? QString("%1.%2").arg(info.completeBaseName(), extension)
                                                               : QString("%1/%2.%3").arg(relativeDir, info.completeBaseName(), extension));
        } else {
            outputPath = QDir(outputFolder).filePath(QString("%1.%2").arg(info.completeBaseName(), extension));
        }
        if (!m_documentService.saveDocument(outputPath, document, password, m_uiConfig.defaultAlgorithm, error)) {
            failures << QString("%1: %2").arg(info.fileName(), error);
            continue;
        }
        ++successCount;
    }

    QString summary = QString("批量导入并加密完成。\n成功：%1\n失败：%2")
                          .arg(successCount)
                          .arg(failures.size());
    if (!failures.isEmpty()) {
        summary += "\n\n失败详情：\n" + failures.join('\n');
    }
    QMessageBox::information(this, "批量导入并加密", summary);
    m_statusLabel->setText(QString("批量加密完成：成功 %1 个，失败 %2 个").arg(successCount).arg(failures.size()));
}

void MainWindow::saveDocument()
{
    if (!currentEditor()) {
        return;
    }

    DocumentTabState &state = m_documents[currentEditor()];
    if (state.filePath.isEmpty()) {
        saveDocumentAs();
        return;
    }
    saveToPath(state.filePath);
}

void MainWindow::saveDocumentAs()
{
    EditorPage *editor = currentEditor();
    if (!editor) {
        return;
    }

    const DocumentKind kind = editor->currentKind();
    const QString extension = m_documentService.suggestedExtension(kind);
    const QString filePath = QFileDialog::getSaveFileName(
        this,
        "保存加密文档",
        QString("untitled.%1").arg(extension),
        kind == DocumentKind::Markdown ? "SecureTXT Markdown (*.demd)" : "SecureTXT Text (*.detxt)");

    if (filePath.isEmpty()) {
        return;
    }

    saveToPath(filePath);
}

void MainWindow::showSettings()
{
    SettingsDialog dialog(m_uiConfig, m_mcpController.config(), m_documentService.supportedAlgorithms(), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_uiConfig = dialog.uiConfig();
    m_settings.saveUiConfig(m_uiConfig);
    m_mcpController.setConfig(dialog.mcpConfig());
    m_settings.saveMcpConfig(dialog.mcpConfig());

    for (auto it = m_documents.begin(); it != m_documents.end(); ++it) {
        it.key()->setMarkdownPreviewVisible(m_uiConfig.markdownPreviewVisible);
    }
    applyTheme(m_uiConfig.themeName);
    applyEditorPreferences();
    applyShortcutConfig();
    m_statusLabel->setText("设置已更新");
}

void MainWindow::testMcpConnection()
{
    QString message;
    const bool ok = m_mcpController.testConnection(message);
    if (m_mcpOutput) {
        m_mcpOutput->setPlainText(QString("%1\n%2")
                                      .arg(ok ? "MCP 连接测试通过" : "MCP 连接测试失败",
                                           message));
    }
    m_statusLabel->setText(ok ? "MCP 连接测试通过" : "MCP 连接测试失败");
}

void MainWindow::showImeDiagnostics()
{
    QDialog dialog(this);
    dialog.setWindowTitle("中文输入自检");
    dialog.resize(620, 420);
    dialog.setWindowFlag(Qt::WindowContextHelpButtonHint, false);

    auto *layout = new QVBoxLayout(&dialog);
    auto *tip = new QLabel("请分别在下面三个原生 Qt 输入框里切换中文输入法并输入中文。若这里也不能输入中文，问题在 Qt5 运行时或系统输入法兼容层；若这里可以，问题在 SecureTXT 编辑器容器。");
    tip->setWordWrap(true);
    auto *line = new QLineEdit();
    line->setPlaceholderText("QLineEdit 中文输入测试");
    auto *text = new QTextEdit();
    text->setPlaceholderText("QTextEdit 中文输入测试");
    auto *plain = new QPlainTextEdit();
    plain->setPlaceholderText("QPlainTextEdit 中文输入测试");
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    layout->addWidget(tip);
    layout->addWidget(new QLabel("单行输入框"));
    layout->addWidget(line);
    layout->addWidget(new QLabel("富文本输入框"));
    layout->addWidget(text, 1);
    layout->addWidget(new QLabel("纯文本输入框"));
    layout->addWidget(plain, 1);
    layout->addWidget(buttons);
    dialog.exec();
}

void MainWindow::updateWindowTitle()
{
    EditorPage *editor = currentEditor();
    if (!editor || !m_documents.contains(editor)) {
        setWindowTitle("SecureTXT");
        m_fileLabel->setText("untitled.detxt");
        m_cryptoLabel->setText("AES-256-CBC · 内置密钥");
        return;
    }

    const DocumentTabState &state = m_documents[editor];
    setWindowTitle(QString("%1%2 - SecureTXT").arg(state.displayName, state.modified ? " *" : ""));
    m_fileLabel->setText(state.displayName);
    m_cryptoLabel->setText(QString("%1 · %2").arg(state.algorithmName, state.cryptoMode));
}

void MainWindow::updateFormattingState(DocumentKind kind)
{
    const bool rich = kind == DocumentKind::RichText;
    const bool markdown = kind == DocumentKind::Markdown;
    m_boldAction->setEnabled(rich || markdown);
    m_italicAction->setEnabled(rich || markdown);
    m_underlineAction->setEnabled(rich || markdown);
    m_markdownHeading1Action->setEnabled(markdown);
    m_markdownHeading2Action->setEnabled(markdown);
    m_markdownHeading3Action->setEnabled(markdown);
    m_markdownHeading4Action->setEnabled(markdown);
    m_markdownHeading5Action->setEnabled(markdown);
    m_markdownHeading6Action->setEnabled(markdown);
    m_markdownParagraphAction->setEnabled(markdown);
    m_markdownPromoteHeadingAction->setEnabled(markdown);
    m_markdownDemoteHeadingAction->setEnabled(markdown);
    m_markdownQuoteAction->setEnabled(markdown);
    m_markdownBulletListAction->setEnabled(markdown);
    m_markdownOrderedListAction->setEnabled(markdown);
    m_markdownTaskListAction->setEnabled(markdown);
    m_markdownLinkAction->setEnabled(markdown);
    m_markdownCodeBlockAction->setEnabled(markdown);
    m_markdownInlineCodeAction->setEnabled(markdown);
    m_markdownFormulaBlockAction->setEnabled(markdown);
    m_markdownHighlightAction->setEnabled(markdown);
    m_markdownSuperscriptAction->setEnabled(markdown);
    m_markdownSubscriptAction->setEnabled(markdown);
    m_markdownCommentAction->setEnabled(markdown);
    m_markdownFootnoteAction->setEnabled(markdown);
    m_markdownTocAction->setEnabled(markdown);
    m_markdownFrontMatterAction->setEnabled(markdown);
    m_markdownClearStyleAction->setEnabled(markdown);
    m_markdownStrikethroughAction->setEnabled(markdown);
    m_markdownHorizontalRuleAction->setEnabled(markdown);
    m_markdownTableAction->setEnabled(markdown);
    m_markdownImageAction->setEnabled(markdown);
    m_modeLabel->setText(kind == DocumentKind::Markdown ? "Markdown" : (kind == DocumentKind::RichText ? "Rich Text" : "Plain Text"));
    syncModeSelector();
}

void MainWindow::onSidebarChanged(int index)
{
    if (index >= 0 && index < m_sidePanelStack->count()) {
        m_sidePanelStack->setCurrentIndex(index);
    }
}

void MainWindow::onTabChanged(int index)
{
    Q_UNUSED(index);
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        updateTabVisual(i);
    }
    if (auto *editor = currentEditor()) {
        updateFormattingState(editor->currentKind());
    }
    syncModeSelector();
    updateWindowTitle();
    refreshExplorer();
    refreshFindPreview();
    refreshEditorStatus();
}

void MainWindow::onTabCloseRequested(int index)
{
    if (index < 0 || index >= m_tabWidget->count()) {
        return;
    }

    if (!maybeSaveTab(index)) {
        return;
    }

    QWidget *widget = m_tabWidget->widget(index);
    if (auto *editor = qobject_cast<EditorPage *>(widget)) {
        m_documents.remove(editor);
    }
    m_tabWidget->removeTab(index);
    delete widget;

    if (m_tabWidget->count() == 0) {
        newDocument();
    }
    refreshExplorer();
    updateWindowTitle();
}

void MainWindow::findInCurrentDocument()
{
    if (!currentEditor()) {
        return;
    }

    if (!m_findReplaceDialog) {
        m_findReplaceDialog = new FindReplaceDialog(this);
        connect(m_findReplaceDialog, &QDialog::finished, this, [this]() {
            clearFindPreview();
            m_findReplaceDialog = nullptr;
        });
        connect(m_findReplaceDialog, &FindReplaceDialog::criteriaChanged, this, &MainWindow::refreshFindPreview);
        connect(m_findReplaceDialog, &FindReplaceDialog::findNextRequested, this, [this]() {
            if (!currentEditor()) {
                return;
            }
            const auto options = EditorPage::SearchOptions{
                m_findReplaceDialog->options().caseSensitive,
                m_findReplaceDialog->options().wholeWord,
                m_findReplaceDialog->options().useRegex
            };
            const bool found = currentEditor()->findText(m_findReplaceDialog->findText(), options);
            m_findReplaceDialog->setResultText(found ? "找到匹配项" : "无结果");
            currentEditor()->highlightMatches(m_findReplaceDialog->findText(), options);
            refreshFindPreview();
        });
        connect(m_findReplaceDialog, &FindReplaceDialog::replaceRequested, this, [this]() {
            if (!currentEditor()) {
                return;
            }
            const auto options = EditorPage::SearchOptions{
                m_findReplaceDialog->options().caseSensitive,
                m_findReplaceDialog->options().wholeWord,
                m_findReplaceDialog->options().useRegex
            };
            const bool replaced = currentEditor()->replaceNext(m_findReplaceDialog->findText(),
                                                               m_findReplaceDialog->replaceText(),
                                                               options);
            m_findReplaceDialog->setResultText(replaced ? "已替换当前匹配项" : "无可替换匹配项");
            currentEditor()->highlightMatches(m_findReplaceDialog->findText(), options);
            refreshFindPreview();
            if (replaced && m_documents.contains(currentEditor())) {
                m_documents[currentEditor()].modified = true;
                updateTabVisual(currentTabIndex());
                updateWindowTitle();
                refreshExplorer();
            }
        });
        connect(m_findReplaceDialog, &FindReplaceDialog::replaceAllRequested, this, [this]() {
            if (!currentEditor()) {
                return;
            }
            const auto options = EditorPage::SearchOptions{
                m_findReplaceDialog->options().caseSensitive,
                m_findReplaceDialog->options().wholeWord,
                m_findReplaceDialog->options().useRegex
            };
            const int count = currentEditor()->replaceAll(m_findReplaceDialog->findText(),
                                                          m_findReplaceDialog->replaceText(),
                                                          options);
            m_findReplaceDialog->setResultText(QString("已替换 %1 处").arg(count));
            currentEditor()->highlightMatches(m_findReplaceDialog->findText(), options);
            refreshFindPreview();
            if (count > 0 && m_documents.contains(currentEditor())) {
                m_documents[currentEditor()].modified = true;
                updateTabVisual(currentTabIndex());
                updateWindowTitle();
                refreshExplorer();
            }
        });
    }

    m_findReplaceDialog->show();
    m_findReplaceDialog->raise();
    m_findReplaceDialog->activateWindow();
    refreshFindPreview();
}

void MainWindow::replaceInCurrentDocument()
{
    findInCurrentDocument();
}

void MainWindow::zoomInCurrentDocument()
{
    if (!currentEditor()) {
        return;
    }
    currentEditor()->zoomIn();
    m_statusLabel->setText("已放大编辑内容");
    refreshEditorStatus();
}

void MainWindow::zoomOutCurrentDocument()
{
    if (!currentEditor()) {
        return;
    }
    currentEditor()->zoomOut();
    m_statusLabel->setText("已缩小编辑内容");
    refreshEditorStatus();
}

void MainWindow::resetCurrentZoom()
{
    if (!currentEditor()) {
        return;
    }
    currentEditor()->resetZoom();
    m_statusLabel->setText("已重置缩放");
    refreshEditorStatus();
}

void MainWindow::applyBoldOrMarkdown()
{
    if (m_boldAction) {
        m_boldAction->trigger();
    }
}

void MainWindow::applyItalicOrMarkdown()
{
    if (m_italicAction) {
        m_italicAction->trigger();
    }
}

void MainWindow::applyUnderlineOrMarkdown()
{
    if (m_underlineAction) {
        m_underlineAction->trigger();
    }
}

void MainWindow::applyMarkdownHeading1()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownHeading(1);
    }
}

void MainWindow::applyMarkdownHeading2()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownHeading(2);
    }
}

void MainWindow::applyMarkdownHeading3()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownHeading(3);
    }
}

void MainWindow::applyMarkdownHeading4()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownHeading(4);
    }
}

void MainWindow::applyMarkdownHeading5()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownHeading(5);
    }
}

void MainWindow::applyMarkdownHeading6()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownHeading(6);
    }
}

void MainWindow::applyMarkdownParagraph()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownParagraph();
    }
}

void MainWindow::promoteMarkdownHeading()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->promoteMarkdownHeading();
    }
}

void MainWindow::demoteMarkdownHeading()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->demoteMarkdownHeading();
    }
}

void MainWindow::applyMarkdownQuote()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownLinePrefix("> ");
    }
}

void MainWindow::applyMarkdownBulletList()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->applyMarkdownLinePrefix("- ");
    }
}

void MainWindow::applyMarkdownOrderedList()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownOrderedList();
    }
}

void MainWindow::applyMarkdownTaskList()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownTaskItem();
    }
}

void MainWindow::applyMarkdownLink()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownLink();
    }
}

void MainWindow::applyMarkdownCodeBlock()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownCodeBlock();
    }
}

void MainWindow::applyMarkdownInlineCode()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownInlineCode();
    }
}

void MainWindow::applyMarkdownHighlight()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownHighlight();
    }
}

void MainWindow::applyMarkdownSuperscript()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownSuperscript();
    }
}

void MainWindow::applyMarkdownSubscript()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownSubscript();
    }
}

void MainWindow::applyMarkdownComment()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownComment();
    }
}

void MainWindow::applyMarkdownFormulaBlock()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownFormulaBlock();
    }
}

void MainWindow::applyMarkdownFootnote()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownFootnote();
    }
}

void MainWindow::applyMarkdownToc()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownToc();
    }
}

void MainWindow::applyMarkdownFrontMatter()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownFrontMatter();
    }
}

void MainWindow::clearMarkdownStyle()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->clearMarkdownStyle();
    }
}

void MainWindow::applyMarkdownStrikethrough()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownStrikethrough();
    }
}

void MainWindow::applyMarkdownHorizontalRule()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownHorizontalRule();
    }
}

void MainWindow::applyMarkdownTable()
{
    if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
        currentEditor()->insertMarkdownTable();
    }
}

void MainWindow::applyMarkdownImage()
{
    if (!currentEditor() || currentEditor()->currentKind() != DocumentKind::Markdown) {
        return;
    }

    const QString imagePath = QFileDialog::getOpenFileName(
        this,
        "选择图片",
        QString(),
        "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif *.webp *.svg)");
    if (imagePath.isEmpty()) {
        return;
    }

    currentEditor()->insertMarkdownImage(imagePath);
}

bool MainWindow::saveToPath(const QString &filePath)
{
    EditorPage *editor = currentEditor();
    if (!editor) {
        return false;
    }

    const QString password = resolveSavePassword();
    if (password.isEmpty()) {
        return false;
    }

    DocumentData document = editor->documentData();
    document.title = QFileInfo(filePath).completeBaseName();

    QString error;
    if (!m_documentService.saveDocument(filePath, document, password, m_uiConfig.defaultAlgorithm, error)) {
        QMessageBox::critical(this, "保存失败", error);
        return false;
    }

    DocumentTabState &state = m_documents[editor];
    state.filePath = filePath;
    state.sourcePath.clear();
    state.displayName = QFileInfo(filePath).fileName();
    state.modified = false;
    state.cryptoMode = password == PasswordDialog::defaultPassword() ? "内置密钥" : "自定义密钥";
    state.algorithmName = m_uiConfig.defaultAlgorithm;
    state.kind = editor->currentKind();

    updateTabVisual(currentTabIndex());
    updateWindowTitle();
    refreshExplorer();
    m_statusLabel->setText(QString("已加密保存：%1").arg(state.displayName));
    return true;
}

bool MainWindow::maybeSaveCurrent()
{
    return maybeSaveTab(currentTabIndex());
}

bool MainWindow::maybeSaveTab(int index)
{
    if (index < 0 || index >= m_tabWidget->count()) {
        return true;
    }

    auto *editor = qobject_cast<EditorPage *>(m_tabWidget->widget(index));
    if (!editor || !m_documents.contains(editor)) {
        return true;
    }

    const DocumentTabState state = m_documents.value(editor);
    if (!state.modified) {
        return true;
    }

    m_tabWidget->setCurrentIndex(index);
    const auto result = QMessageBox::question(this, "保存更改", QString("文档 %1 已修改，是否先保存？").arg(state.displayName));
    if (result == QMessageBox::Yes) {
        if (state.filePath.isEmpty()) {
            saveDocumentAs();
            return !m_documents[editor].modified;
        }
        return saveToPath(state.filePath);
    }
    return result != QMessageBox::Cancel;
}

bool MainWindow::maybeSaveAll()
{
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (!maybeSaveTab(i)) {
            return false;
        }
    }
    return true;
}

QString MainWindow::resolvePassword(const QString &title, const QString &label)
{
    PasswordDialog dialog(title, label, m_uiConfig.preferDefaultKey, this);
    const auto selection = dialog.result();
    if (!selection.accepted) {
        return QString();
    }
    if (!selection.useDefaultKey && selection.password.trimmed().isEmpty()) {
        QMessageBox::warning(this, title, "自定义密钥不能为空。");
        return QString();
    }
    return selection.password;
}

QString MainWindow::resolveSavePassword() const
{
    if (m_uiConfig.preferDefaultKey) {
        return PasswordDialog::defaultPassword();
    }
    if (!m_uiConfig.customKey.trimmed().isEmpty()) {
        return m_uiConfig.customKey.trimmed();
    }
    return promptForCustomPassword("保存文档", "请输入自定义加密密钥。");
}

QString MainWindow::promptForCustomPassword(const QString &title, const QString &label) const
{
    bool ok = false;
    const QString password = QInputDialog::getText(const_cast<MainWindow *>(this),
                                                   title,
                                                   label,
                                                   QLineEdit::Password,
                                                   QString(),
                                                   &ok);
    return ok ? password.trimmed() : QString();
}

bool MainWindow::openDocumentFromPath(const QString &filePath)
{
    const QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        QMessageBox::warning(this, "打开失败", "目标文件不存在或不是有效文件。");
        return false;
    }

    const QString suffix = fileInfo.suffix().toLower();
    if (!isEncryptedExtension(suffix)) {
        return importPlainDocumentFromPath(filePath);
    }

    DocumentData document;
    QString algorithm;
    QString error;

    const QString defaultPassword = PasswordDialog::defaultPassword();
    QString usedPassword = defaultPassword;
    bool loaded = m_documentService.loadDocument(filePath, defaultPassword, document, algorithm, error);
    if (!loaded && !m_uiConfig.customKey.trimmed().isEmpty()) {
        usedPassword = m_uiConfig.customKey.trimmed();
        loaded = m_documentService.loadDocument(filePath, usedPassword, document, algorithm, error);
    }
    if (!loaded) {
        m_statusLabel->setText("默认密钥失败，正在请求自定义密钥");
        const QString customPassword = promptForCustomPassword("打开文档", "默认密钥失败，正在请求自定义密钥。请输入文档密钥。");
        if (customPassword.isEmpty()) {
            return false;
        }
        usedPassword = customPassword;
        loaded = m_documentService.loadDocument(filePath, customPassword, document, algorithm, error);
        if (!loaded) {
            QMessageBox::critical(this, "打开失败", error);
            return false;
        }
    }

    EditorPage *editor = createEditorTab(QFileInfo(filePath).fileName(), document.kind);
    editor->setDocumentData(document);
    DocumentTabState &state = m_documents[editor];
    state.filePath = filePath;
    state.sourcePath.clear();
    state.displayName = QFileInfo(filePath).fileName();
    state.modified = false;
    state.cryptoMode = usedPassword == defaultPassword ? "内置密钥" : "自定义密钥";
    state.algorithmName = algorithm;
    state.kind = document.kind;
    updateTabVisual(currentTabIndex());
    updateWindowTitle();
    refreshExplorer();
    m_statusLabel->setText(QString("已打开：%1（%2）").arg(algorithm,
                                                 usedPassword == defaultPassword ? "内置密钥" : "自定义密钥"));
    return true;
}

bool MainWindow::importPlainDocumentFromPath(const QString &filePath)
{
    DocumentData document;
    QString error;
    if (!loadPlainDocumentData(filePath, document, error)) {
        QMessageBox::critical(this, "导入失败", error);
        return false;
    }
    const QFileInfo info(filePath);

    EditorPage *editor = createEditorTab(info.fileName(), document.kind);
    editor->setDocumentData(document);
    DocumentTabState &state = m_documents[editor];
    state.filePath.clear();
    state.sourcePath = filePath;
    state.displayName = info.fileName();
    state.modified = false;
    state.kind = document.kind;
    state.algorithmName = m_uiConfig.defaultAlgorithm;
    state.cryptoMode = "待加密";
    updateTabVisual(currentTabIndex());
    updateWindowTitle();
    refreshExplorer();
    refreshEditorStatus();
    m_statusLabel->setText(QString("已导入普通文档：%1，请保存为加密格式").arg(info.fileName()));
    return true;
}

bool MainWindow::loadPlainDocumentData(const QString &filePath, DocumentData &document, QString &error) const
{
    const QFileInfo info(filePath);
    const QString suffix = info.suffix().toLower();
    if (!isSupportedPlainImportExtension(suffix)) {
        error = "当前版本暂不支持该文件类型导入。";
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = QString("无法读取文件：%1").arg(file.errorString());
        return false;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    document.title = info.completeBaseName();
    document.kind = detectDocumentKindFromSuffix(suffix);
    document.content = stream.readAll();
    return true;
}

void MainWindow::openFolderPath(const QString &folderPath)
{
    const QFileInfo info(folderPath);
    if (!info.exists() || !info.isDir()) {
        QMessageBox::warning(this, "打开文件夹失败", "目标目录不存在。");
        return;
    }

    m_workspaceRootPath = QDir::cleanPath(folderPath);
    refreshExplorer();
    m_statusLabel->setText(QString("已打开文件夹：%1").arg(m_workspaceRootPath));
}

QStringList MainWindow::collectSupportedFilesRecursively(const QString &folderPath) const
{
    QStringList results;
    QDirIterator it(folderPath,
                    QDir::Files | QDir::NoSymLinks | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString filePath = it.next();
        const QString suffix = QFileInfo(filePath).suffix().toLower();
        if (isSupportedPlainImportExtension(suffix)) {
            results << QDir::cleanPath(filePath);
        }
    }
    return results;
}

void MainWindow::loadSettings()
{
    m_uiConfig = m_settings.uiConfig();
    m_mcpController.setConfig(m_settings.mcpConfig());
    if (m_mcpController.config().launchCommand.trimmed().isEmpty()) {
        McpController::Config config = m_mcpController.config();
        config.launchCommand = QCoreApplication::applicationDirPath() + "/SecureTxtMcpServer.exe --stdio";
        m_mcpController.setConfig(config);
        m_settings.saveMcpConfig(config);
    }
    applyTheme(m_uiConfig.themeName);
}

void MainWindow::wireFormattingActions()
{
    auto mergeFormat = [this](const QTextCharFormat &format) {
        if (!currentEditor()) {
            return;
        }
        QTextCursor cursor = currentEditor()->richEditor()->textCursor();
        if (!cursor.hasSelection()) {
            cursor.select(QTextCursor::WordUnderCursor);
        }
        cursor.mergeCharFormat(format);
        currentEditor()->richEditor()->mergeCurrentCharFormat(format);
    };

    connect(m_boldAction, &QAction::triggered, this, [this, mergeFormat](bool checked) {
        if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
            currentEditor()->applyMarkdownWrap("**", "**");
            return;
        }
        QTextCharFormat format;
        format.setFontWeight(checked ? QFont::Bold : QFont::Normal);
        mergeFormat(format);
    });

    connect(m_italicAction, &QAction::triggered, this, [this, mergeFormat](bool checked) {
        if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
            currentEditor()->applyMarkdownWrap("*", "*");
            return;
        }
        QTextCharFormat format;
        format.setFontItalic(checked);
        mergeFormat(format);
    });

    connect(m_underlineAction, &QAction::triggered, this, [this, mergeFormat](bool checked) {
        if (currentEditor() && currentEditor()->currentKind() == DocumentKind::Markdown) {
            currentEditor()->applyMarkdownWrap("<u>", "</u>");
            return;
        }
        QTextCharFormat format;
        format.setFontUnderline(checked);
        mergeFormat(format);
    });
}

void MainWindow::wireMarkdownActions()
{
}

void MainWindow::applyEditorPreferences()
{
    const QFont editorFont(m_uiConfig.editorFontFamily, m_uiConfig.editorFontSize);
    for (auto it = m_documents.begin(); it != m_documents.end(); ++it) {
        it.key()->setEditorFont(editorFont);
        it.key()->setMarkdownPreviewVisible(m_uiConfig.markdownPreviewVisible);
    }
    refreshEditorStatus();
}

void MainWindow::applyShortcutConfig()
{
    if (m_findAction) {
        m_findAction->setShortcut(QKeySequence(m_uiConfig.shortcutFind));
    }
    if (m_replaceAction) {
        m_replaceAction->setShortcut(QKeySequence(m_uiConfig.shortcutReplace));
    }
    if (m_boldAction) {
        m_boldAction->setShortcut(QKeySequence(m_uiConfig.shortcutBold));
    }
    if (m_italicAction) {
        m_italicAction->setShortcut(QKeySequence(m_uiConfig.shortcutItalic));
    }
    if (m_underlineAction) {
        m_underlineAction->setShortcut(QKeySequence(m_uiConfig.shortcutUnderline));
    }
    if (m_zoomInAction) {
        m_zoomInAction->setShortcut(QKeySequence(m_uiConfig.shortcutZoomIn));
    }
    if (m_zoomOutAction) {
        m_zoomOutAction->setShortcut(QKeySequence(m_uiConfig.shortcutZoomOut));
    }
    if (m_zoomResetAction) {
        m_zoomResetAction->setShortcut(QKeySequence(m_uiConfig.shortcutZoomReset));
    }
    if (m_markdownHeading1Action) {
        m_markdownHeading1Action->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownHeading1));
    }
    if (m_markdownHeading2Action) {
        m_markdownHeading2Action->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownHeading2));
    }
    if (m_markdownHeading3Action) {
        m_markdownHeading3Action->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownHeading3));
    }
    if (m_markdownQuoteAction) {
        m_markdownQuoteAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownQuote));
    }
    if (m_markdownBulletListAction) {
        m_markdownBulletListAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownBulletList));
    }
    if (m_markdownTaskListAction) {
        m_markdownTaskListAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownTaskList));
    }
    if (m_markdownLinkAction) {
        m_markdownLinkAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownLink));
    }
    if (m_markdownCodeBlockAction) {
        m_markdownCodeBlockAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownCodeBlock));
    }
    if (m_markdownStrikethroughAction) {
        m_markdownStrikethroughAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownStrikethrough));
    }
    if (m_markdownHorizontalRuleAction) {
        m_markdownHorizontalRuleAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownHorizontalRule));
    }
    if (m_markdownTableAction) {
        m_markdownTableAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownTable));
    }
    if (m_markdownImageAction) {
        m_markdownImageAction->setShortcut(QKeySequence(m_uiConfig.shortcutMarkdownImage));
    }
}

void MainWindow::applyTheme(const QString &themeName)
{
    QString accent = "#007acc";
    QString titleBar = "#181818";
    QString activity = "#202020";
    QString side = "#252526";
    QString editor = "#1e1e1e";
    QString text = "#d4d4d4";
    QString muted = "#c5c5c5";
    QString border = "#2d2d30";
    QString tabInactive = "#2d2d2d";
    QString hover = "rgba(255,255,255,0.06)";
    QString selection = "#094771";
    QString accentText = "#ffffff";
    QString popup = editor;

    if (themeName == "Classic") {
        accent = "#1f6feb";
        titleBar = "#f3f6fb";
        activity = "#eef2f7";
        side = "#ffffff";
        editor = "#ffffff";
        text = "#1f2937";
        muted = "#5b6472";
        border = "#d0d7de";
        tabInactive = "#e8eef7";
        hover = "#e8eef7";
        selection = "#dbeafe";
        accentText = "#ffffff";
        popup = "#ffffff";
    } else if (themeName == "Midnight") {
        accent = "#ffb454";
        titleBar = "#0f1115";
        activity = "#13161b";
        side = "#181c22";
        editor = "#11161d";
        text = "#f6f7fb";
        muted = "#e6ebf2";
        border = "#232a34";
        tabInactive = "#151a21";
        hover = "#232a34";
        selection = "#3b2a12";
        accentText = "#101418";
        popup = "#181c22";
    } else if (themeName == "Graphite") {
        accent = "#38bdf8";
        titleBar = "#e4e8ed";
        activity = "#dbe3ec";
        side = "#f5f7fa";
        editor = "#f5f7fa";
        text = "#202124";
        muted = "#5f6670";
        border = "#cfd5dc";
        tabInactive = "#e4e8ed";
        hover = "#dbe3ec";
        selection = "#d9f2ff";
        accentText = "#111827";
        popup = "#ffffff";
    } else if (themeName == "Forest") {
        accent = "#2e7d32";
        titleBar = "#edf3eb";
        activity = "#dfeade";
        side = "#fbfdf8";
        editor = "#fbfdf8";
        text = "#1f2a22";
        muted = "#607568";
        border = "#cdd9cf";
        tabInactive = "#edf3eb";
        hover = "#e2ecdf";
        selection = "#dff0dc";
        accentText = "#ffffff";
        popup = "#ffffff";
    } else if (themeName == "Solarized Light") {
        accent = "#268bd2";
        titleBar = "#eee8d5";
        activity = "#e7dfc8";
        side = "#fdf6e3";
        editor = "#fffdf4";
        text = "#073642";
        muted = "#657b83";
        border = "#d8cfb7";
        tabInactive = "#eee8d5";
        hover = "#eee8d5";
        selection = "#d7ecf8";
        accentText = "#ffffff";
        popup = "#fffdf4";
    } else if (themeName == "High Contrast") {
        accent = "#00a2ff";
        titleBar = "#000000";
        activity = "#000000";
        side = "#0a0a0a";
        editor = "#000000";
        text = "#ffffff";
        muted = "#d7d7d7";
        border = "#5f5f5f";
        tabInactive = "#151515";
        hover = "#151515";
        selection = "#003f66";
        accentText = "#000000";
        popup = "#000000";
    }

    m_currentAccent = accent;
    m_currentText = text;
    m_currentMuted = muted;
    m_currentBorder = border;
    m_currentEditor = editor;
    m_currentTabInactive = tabInactive;

    qApp->setStyleSheet(QString(R"(
        QWidget {
            color: %2;
            font-family: "Microsoft YaHei";
            font-size: 13px;
        }
        QMainWindow, QDialog {
            background: %5;
            color: %2;
            font-family: "Microsoft YaHei";
            font-size: 13px;
        }
        QLabel, QCheckBox, QRadioButton {
            background: transparent;
        }
        QMenuBar, QMenu {
            background: %1;
            color: %2;
            border: none;
        }
        QMenu::item:selected {
            background: %7;
            color: %12;
        }
        QToolBar, QStatusBar {
            background: %1;
            color: %2;
            border: none;
        }
        QToolBar {
            spacing: 3px;
            padding: 2px 8px;
            border-bottom: 1px solid %6;
        }
        QStatusBar {
            border-top: 1px solid %6;
        }
        QListWidget#activityBar {
            background: %3;
            border: none;
            outline: none;
        }
        QListWidget#activityBar::item {
            padding: 12px 8px;
            color: %8;
            border-left: 3px solid transparent;
            border-radius: 0;
        }
        QListWidget#activityBar::item:hover {
            background: %10;
        }
        QListWidget#activityBar::item:selected {
            color: %2;
            border-left: 3px solid %7;
            background: %11;
        }
        QFrame#sidePanel {
            background: %4;
            border-right: 1px solid %6;
        }
        QFrame#mcpOutputBar {
            background: %1;
            border-bottom: 1px solid %6;
        }
        QPlainTextEdit#mcpOutput {
            background: rgba(0,0,0,0.10);
            color: %2;
            border: none;
            border-top: 1px solid %6;
            border-radius: 0;
            padding: 8px 10px;
        }
        QWidget#workspaceRoot, QWidget#tabCorner {
            background: transparent;
        }
        QLabel#panelTitle {
            background: transparent;
            color: %2;
            font-size: 15px;
            font-weight: 600;
        }
        QLabel#panelText {
            background: transparent;
            color: %8;
        }
        QLabel#subtleLabel {
            background: transparent;
            color: %8;
            font-size: 12px;
            font-weight: 500;
            letter-spacing: 0.5px;
        }
        QTextEdit, QPlainTextEdit, QTextBrowser, QComboBox, QSpinBox, QTreeWidget, QLineEdit {
            background: %5;
            color: %2;
            border: 1px solid %6;
            border-radius: 4px;
            padding: 6px;
        }
        QComboBox QAbstractItemView {
            background: %13;
            color: %2;
            selection-background-color: %11;
            selection-color: %2;
            border: 1px solid %6;
            outline: none;
        }
        QComboBox QAbstractItemView::item {
            min-height: 24px;
            padding: 5px 8px;
            color: %2;
            background: transparent;
        }
        QComboBox QAbstractItemView::item:selected {
            background: %11;
            color: %2;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus {
            border: 1px solid %7;
        }
        QTreeWidget::item {
            padding: 8px 6px;
            border-radius: 3px;
        }
        QTreeWidget::item:hover {
            background: %10;
        }
        QTreeWidget::item:selected {
            background: %11;
            color: %2;
        }
        QSplitter::handle {
            background: %6;
        }
        QSplitter::handle:hover {
            background: %7;
        }
        QPushButton, QToolButton {
            background: %7;
            color: %12;
            border-radius: 4px;
            padding: 7px 12px;
            font-weight: 500;
            border: none;
        }
        QPushButton:hover, QToolButton:hover {
            background: %7;
            color: %12;
        }
        QToolButton#explorerCommand {
            background: transparent;
            color: %8;
            border: 1px solid transparent;
            border-radius: 3px;
            padding: 2px;
            min-width: 28px;
            min-height: 28px;
        }
        QToolButton#explorerCommand:hover {
            background: %10;
            color: %2;
            border: 1px solid %6;
        }
        QTabWidget::pane {
            border: none;
            background: %5;
        }
        QTabBar::tab {
            background: %9;
            color: %8;
            padding: 11px 18px;
            border: none;
            min-width: 130px;
        }
        QTabBar::tab:hover:!selected {
            background: %10;
            color: %2;
        }
        QTabBar::tab:selected {
            background: %5;
            color: %2;
            border-top: 1px solid %7;
        }
        QTabWidget::right-corner {
            background: %1;
        }
        QToolButton#modeButton {
            background: %9;
            color: %8;
            border: 1px solid %6;
            border-right: none;
            padding: 4px 12px;
            min-height: 26px;
        }
        QToolButton#modeButton:first-of-type {
            border-top-left-radius: 4px;
            border-bottom-left-radius: 4px;
        }
        QToolButton#modeButton:last-of-type {
            border-right: 1px solid %6;
            border-top-right-radius: 4px;
            border-bottom-right-radius: 4px;
        }
        QToolButton#modeButton:checked {
            background: %7;
            color: %12;
            border-color: %7;
        }
        QToolButton#modeButton:hover:!checked {
            color: %2;
            background: %10;
        }
        QToolButton#tabCloseButton {
            background: transparent;
            color: %8;
            border: none;
            border-radius: 3px;
            padding: 0px;
            min-width: 16px;
            min-height: 16px;
        }
        QToolButton#tabCloseButton:hover {
            background: %10;
            color: %2;
        }
    )").arg(titleBar,
            text,
            activity,
            side,
            editor,
            border,
            accent,
            muted,
            tabInactive,
            hover,
            selection,
            accentText,
            popup));

    if (m_activityBar && m_activityBar->count() >= 5) {
        m_activityBar->item(0)->setIcon(createActivityIcon("files", QColor(m_currentMuted), QColor(m_currentAccent)));
        m_activityBar->item(1)->setIcon(createActivityIcon("search", QColor(m_currentMuted), QColor(m_currentAccent)));
        m_activityBar->item(2)->setIcon(createActivityIcon("lock", QColor(m_currentMuted), QColor(m_currentAccent)));
        m_activityBar->item(3)->setIcon(createActivityIcon("nodes", QColor(m_currentMuted), QColor(m_currentAccent)));
        m_activityBar->item(4)->setIcon(createActivityIcon("gear", QColor(m_currentMuted), QColor(m_currentAccent)));
    }

    if (m_tabWidget) {
        for (int i = 0; i < m_tabWidget->count(); ++i) {
            updateTabVisual(i);
        }
    }
    refreshExplorer();
}

void MainWindow::buildVsCodeShell()
{
    auto *central = new QWidget(this);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_activityBar = new QListWidget();
    m_activityBar->setObjectName("activityBar");
    m_activityBar->setFixedWidth(72);
    m_activityBar->setIconSize(QSize(22, 22));
    m_activityBar->setSpacing(4);
    m_activityBar->setUniformItemSizes(true);
    m_activityBar->setMouseTracking(true);

    auto *docsItem = new QListWidgetItem(createActivityIcon("files", QColor(m_currentMuted), QColor(m_currentAccent)), QString());
    docsItem->setToolTip("文档");
    auto *searchItem = new QListWidgetItem(createActivityIcon("search", QColor(m_currentMuted), QColor(m_currentAccent)), QString());
    searchItem->setToolTip("搜索");
    auto *cryptoItem = new QListWidgetItem(createActivityIcon("lock", QColor(m_currentMuted), QColor(m_currentAccent)), QString());
    cryptoItem->setToolTip("加密");
    auto *mcpItem = new QListWidgetItem(createActivityIcon("nodes", QColor(m_currentMuted), QColor(m_currentAccent)), QString());
    mcpItem->setToolTip("MCP");
    auto *settingsItem = new QListWidgetItem(createActivityIcon("gear", QColor(m_currentMuted), QColor(m_currentAccent)), QString());
    settingsItem->setToolTip("设置");
    m_activityBar->addItem(docsItem);
    m_activityBar->addItem(searchItem);
    m_activityBar->addItem(cryptoItem);
    m_activityBar->addItem(mcpItem);
    m_activityBar->addItem(settingsItem);
    root->addWidget(m_activityBar);

    m_mainSplitter = new QSplitter(Qt::Horizontal);
    m_mainSplitter->setChildrenCollapsible(true);
    m_mainSplitter->setHandleWidth(1);

    m_sidePanelStack = new QStackedWidget();
    m_sidePanelStack->addWidget(buildOverviewPanel());
    m_sidePanelStack->addWidget(buildSearchPanel());
    m_sidePanelStack->addWidget(buildCryptoPanel());
    m_sidePanelStack->addWidget(buildMcpPanel());
    m_sidePanelStack->addWidget(buildSettingsPanel());
    m_sidePanelStack->setMinimumWidth(180);
    m_sidePanelStack->setMaximumWidth(520);

    auto *workspace = new QWidget();
    workspace->setObjectName("workspaceRoot");
    auto *workspaceLayout = new QVBoxLayout(workspace);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(0);

    auto *outputBar = new QFrame();
    outputBar->setObjectName("mcpOutputBar");
    auto *outputLayout = new QVBoxLayout(outputBar);
    outputLayout->setContentsMargins(12, 8, 12, 8);
    outputLayout->setSpacing(6);
    auto *outputTitle = new QLabel("输出结果");
    outputTitle->setObjectName("subtleLabel");
    m_mcpOutput = new QPlainTextEdit();
    m_mcpOutput->setObjectName("mcpOutput");
    m_mcpOutput->setReadOnly(true);
    m_mcpOutput->setFixedHeight(88);
    m_mcpOutput->setPlaceholderText("MCP 本地调试输出会显示在这里。");
    outputLayout->addWidget(outputTitle);
    outputLayout->addWidget(m_mcpOutput);
    m_tabWidget = new QTabWidget();
    m_tabWidget->setDocumentMode(true);
    m_tabWidget->setTabsClosable(true);
    m_tabWidget->setMovable(true);
    m_tabWidget->tabBar()->setExpanding(false);
    m_tabWidget->tabBar()->setUsesScrollButtons(true);
    m_tabWidget->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tabWidget->tabBar()->setMouseTracking(true);

    auto *corner = new QWidget();
    corner->setObjectName("tabCorner");
    auto *cornerLayout = new QHBoxLayout(corner);
    cornerLayout->setContentsMargins(0, 4, 10, 4);
    cornerLayout->setSpacing(0);
    auto *modeLabel = new QLabel("模式");
    modeLabel->setObjectName("subtleLabel");
    m_plainModeButton = new QToolButton();
    m_richModeButton = new QToolButton();
    m_markdownModeButton = new QToolButton();
    for (auto *button : {m_plainModeButton, m_richModeButton, m_markdownModeButton}) {
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setObjectName("modeButton");
    }
    m_plainModeButton->setText("普通");
    m_richModeButton->setText("富文");
    m_markdownModeButton->setText("MD");
    cornerLayout->addWidget(modeLabel);
    cornerLayout->addSpacing(8);
    cornerLayout->addWidget(m_plainModeButton);
    cornerLayout->addWidget(m_richModeButton);
    cornerLayout->addWidget(m_markdownModeButton);
    m_tabWidget->setCornerWidget(corner, Qt::TopRightCorner);
    workspaceLayout->addWidget(m_tabWidget, 1);
    workspaceLayout->addWidget(outputBar);

    m_mainSplitter->addWidget(m_sidePanelStack);
    m_mainSplitter->addWidget(workspace);
    m_mainSplitter->setStretchFactor(0, 0);
    m_mainSplitter->setStretchFactor(1, 1);
    m_mainSplitter->setSizes({280, 1100});

    root->addWidget(m_mainSplitter, 1);
    setCentralWidget(central);

    m_activityBar->setCurrentRow(0);

    connect(m_plainModeButton, &QToolButton::clicked, this, [this]() { setEditorKind(DocumentKind::PlainText); });
    connect(m_richModeButton, &QToolButton::clicked, this, [this]() { setEditorKind(DocumentKind::RichText); });
    connect(m_markdownModeButton, &QToolButton::clicked, this, [this]() { setEditorKind(DocumentKind::Markdown); });
}

QWidget *MainWindow::buildSettingsPanel()
{
    auto *panel = new QFrame();
    panel->setObjectName("sidePanel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(14);

    auto *title = new QLabel("设置");
    title->setObjectName("panelTitle");
    auto *tip = new QLabel("调整主题、默认密钥策略、Markdown 预览以及 MCP 行为。");
    tip->setObjectName("panelText");
    tip->setWordWrap(true);
    auto *settingsBtn = new QPushButton("打开首选项");
    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::showSettings);

    layout->addWidget(title);
    layout->addWidget(tip);
    layout->addWidget(settingsBtn);
    layout->addStretch();
    return panel;
}

QWidget *MainWindow::buildOverviewPanel()
{
    auto *panel = new QFrame();
    panel->setObjectName("sidePanel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(14);

    auto *title = new QLabel("资源管理器");
    title->setObjectName("panelTitle");
    title->setToolTip("管理当前打开的安全文档和工作流入口。");

    auto createExplorerButton = [this](QStyle::StandardPixmap icon, const QString &tooltip) {
        auto *button = new QToolButton();
        button->setObjectName("explorerCommand");
        button->setIcon(style()->standardIcon(icon));
        button->setIconSize(QSize(16, 16));
        button->setFixedSize(30, 30);
        button->setToolTip(tooltip);
        button->setAutoRaise(true);
        return button;
    };
    auto *newBtn = createExplorerButton(QStyle::SP_FileIcon, "新建文档");
    auto *openBtn = createExplorerButton(QStyle::SP_DialogOpenButton, "打开文档");
    auto *openFolderBtn = createExplorerButton(QStyle::SP_DirOpenIcon, "打开文件夹");
    auto *batchImportBtn = createExplorerButton(QStyle::SP_DriveHDIcon, "批量导入并加密");
    connect(newBtn, &QPushButton::clicked, this, &MainWindow::newDocument);
    connect(openBtn, &QPushButton::clicked, this, &MainWindow::openDocument);
    connect(openFolderBtn, &QPushButton::clicked, this, &MainWindow::openFolder);
    connect(batchImportBtn, &QPushButton::clicked, this, &MainWindow::batchImportAndEncrypt);

    m_explorerTree = new QTreeWidget();
    m_explorerTree->setHeaderHidden(true);
    m_explorerTree->setRootIsDecorated(false);
    m_explorerTree->setIndentation(12);
    m_explorerTree->setUniformRowHeights(true);
    m_explorerTree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_explorerTree->setMouseTracking(true);
    m_explorerTree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_explorerTree->setFocusPolicy(Qt::NoFocus);

    auto *sectionLabel = new QLabel("打开的标签");
    sectionLabel->setObjectName("subtleLabel");

    auto *buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(6);
    buttonRow->addWidget(newBtn);
    buttonRow->addWidget(openBtn);
    buttonRow->addWidget(openFolderBtn);
    buttonRow->addWidget(batchImportBtn);
    buttonRow->addStretch();

    layout->addWidget(title);
    layout->addLayout(buttonRow);
    layout->addWidget(sectionLabel);
    layout->addWidget(m_explorerTree, 1);
    return panel;
}

QWidget *MainWindow::buildSearchPanel()
{
    auto *panel = new QFrame();
    panel->setObjectName("sidePanel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(14);

    auto *title = new QLabel("搜索");
    title->setObjectName("panelTitle");
    auto *tip = new QLabel("在当前标签页中查找文本内容。");
    tip->setObjectName("panelText");
    tip->setWordWrap(true);
    m_searchInput = new QLineEdit();
    m_searchInput->setPlaceholderText("输入要查找的内容");
    m_searchInput->setClearButtonEnabled(true);
    auto *searchBtn = new QPushButton("在当前标签中查找");
    connect(searchBtn, &QPushButton::clicked, this, [this]() {
        if (!currentEditor()) {
            return;
        }
        if (!currentEditor()->findText(m_searchInput->text())) {
            QMessageBox::information(this, "搜索", "没有找到匹配内容。");
        }
    });

    layout->addWidget(title);
    layout->addWidget(tip);
    layout->addWidget(m_searchInput);
    layout->addWidget(searchBtn);
    layout->addStretch();
    return panel;
}

QWidget *MainWindow::buildCryptoPanel()
{
    auto *panel = new QFrame();
    panel->setObjectName("sidePanel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(14);

    auto *title = new QLabel("加密");
    title->setObjectName("panelTitle");
    auto *tip = new QLabel("支持内置密钥与自定义密钥。程序会优先尝试内置密钥，失败后再请求自定义密钥。");
    tip->setObjectName("panelText");
    tip->setWordWrap(true);
    auto *saveBtn = new QPushButton("保存当前标签");
    auto *saveAsBtn = new QPushButton("另存为加密文档");
    auto *toggleDefaultKeyButton = new QPushButton("调整默认密钥策略");
    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::saveDocument);
    connect(saveAsBtn, &QPushButton::clicked, this, &MainWindow::saveDocumentAs);
    connect(toggleDefaultKeyButton, &QPushButton::clicked, this, &MainWindow::showSettings);

    layout->addWidget(title);
    layout->addWidget(tip);
    layout->addWidget(saveBtn);
    layout->addWidget(saveAsBtn);
    layout->addWidget(toggleDefaultKeyButton);
    layout->addStretch();
    return panel;
}

QWidget *MainWindow::buildMcpPanel()
{
    auto *panel = new QFrame();
    panel->setObjectName("sidePanel");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(14);

    auto *title = new QLabel("MCP 控制台");
    title->setObjectName("panelTitle");
    auto *tip = new QLabel("这里仅保留 MCP 服务状态和配置入口。新建文件、读取、保存、搜索、替换和格式化等动作由外部 AI 客户端通过 MCP 工具接口调用。");
    tip->setObjectName("panelText");
    tip->setWordWrap(true);
    auto *testBtn = new QPushButton("测试 MCP 连接");
    auto *settingsBtn = new QPushButton("打开 MCP 设置");
    auto *hint = new QLabel("本地调试输出会显示在编辑区顶部的输出结果栏。");
    hint->setObjectName("subtleLabel");
    hint->setWordWrap(true);
    connect(testBtn, &QPushButton::clicked, this, &MainWindow::testMcpConnection);
    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::showSettings);

    layout->addWidget(title);
    layout->addWidget(tip);
    layout->addWidget(hint);
    layout->addWidget(testBtn);
    layout->addWidget(settingsBtn);
    layout->addStretch();
    return panel;
}

EditorPage *MainWindow::currentEditor() const
{
    return qobject_cast<EditorPage *>(m_tabWidget->currentWidget());
}

int MainWindow::currentTabIndex() const
{
    return m_tabWidget->currentIndex();
}

EditorPage *MainWindow::createEditorTab(const QString &title, DocumentKind kind)
{
    auto *editor = new EditorPage();
    editor->setEditorFont(QFont(m_uiConfig.editorFontFamily, m_uiConfig.editorFontSize));
    editor->setMarkdownPreviewVisible(m_uiConfig.markdownPreviewVisible);
    DocumentData document;
    document.title = title;
    document.kind = kind;
    editor->setDocumentData(document);

    const int index = m_tabWidget->addTab(editor, title);
    m_tabWidget->setCurrentIndex(index);

    DocumentTabState state;
    state.displayName = title;
    state.algorithmName = m_uiConfig.defaultAlgorithm;
    state.kind = kind;
    m_documents.insert(editor, state);

    connect(editor, &EditorPage::documentModified, this, [this, editor]() {
        if (!m_documents.contains(editor)) {
            return;
        }
        DocumentTabState &state = m_documents[editor];
        if (state.modified) {
            return;
        }
        state.modified = true;
        m_statusLabel->setText("已修改");

        // Avoid rebuilding tab/explorer widgets while an IME composition is active.
        QTimer::singleShot(250, this, [this, editor]() {
            if (!m_documents.contains(editor)) {
                return;
            }
            updateTabVisual(m_tabWidget->indexOf(editor));
            updateWindowTitle();
            refreshExplorer();
        });
    });
    connect(editor, &EditorPage::kindChanged, this, [this, editor](DocumentKind kindValue) {
        if (m_documents.contains(editor)) {
            m_documents[editor].kind = kindValue;
            updateTabVisual(m_tabWidget->indexOf(editor));
            refreshExplorer();
        }
        if (editor == currentEditor()) {
            updateFormattingState(kindValue);
        }
    });
    connect(editor, &EditorPage::caretPositionChanged, this, [this, editor](int, int) {
        if (editor == currentEditor()) {
            refreshEditorStatus();
        }
    });
    connect(editor, &EditorPage::zoomChanged, this, [this, editor](int) {
        if (editor == currentEditor()) {
            refreshEditorStatus();
        }
    });
    connect(editor, &EditorPage::fileDropRequested, this, [this](const QString &filePath) {
        openDocumentFromPath(filePath);
    });

    updateTabVisual(index);
    syncModeSelector();
    refreshExplorer();
    refreshEditorStatus();
    return editor;
}

void MainWindow::renameCurrentTab(const QString &title)
{
    if (!currentEditor()) {
        return;
    }
    DocumentTabState &state = m_documents[currentEditor()];
    state.displayName = title;
    updateTabVisual(currentTabIndex());
    updateWindowTitle();
    refreshExplorer();
}

void MainWindow::refreshExplorer()
{
    if (!m_explorerTree) {
        return;
    }

    m_explorerTree->clear();
    if (!m_workspaceRootPath.isEmpty()) {
        auto *workspaceRoot = new QTreeWidgetItem(QStringList() << QFileInfo(m_workspaceRootPath).fileName());
        workspaceRoot->setData(0, Qt::UserRole + 1, m_workspaceRootPath);
        workspaceRoot->setData(0, Qt::UserRole + 2, "workspace-root");
        workspaceRoot->setToolTip(0, m_workspaceRootPath);
        workspaceRoot->setExpanded(true);
        m_explorerTree->addTopLevelItem(workspaceRoot);
        appendFolderToTree(workspaceRoot, m_workspaceRootPath);
    }

    auto *tabsRoot = new QTreeWidgetItem(QStringList() << "打开的标签");
    tabsRoot->setData(0, Qt::UserRole + 2, "tabs-root");
    tabsRoot->setExpanded(true);
    m_explorerTree->addTopLevelItem(tabsRoot);

    for (int i = 0; i < m_tabWidget->count(); ++i) {
        auto *editor = qobject_cast<EditorPage *>(m_tabWidget->widget(i));
        if (!editor || !m_documents.contains(editor)) {
            continue;
        }
        const DocumentTabState &state = m_documents[editor];
        auto *item = new QTreeWidgetItem(QStringList() << QString("%1%2").arg(state.displayName, state.modified ? " *" : ""));
        item->setData(0, Qt::UserRole, i);
        item->setData(0, Qt::UserRole + 2, "tab");
        const QString tooltipPath = !state.filePath.isEmpty()
                                        ? state.filePath
                                        : (!state.sourcePath.isEmpty() ? QString("源文件：%1").arg(state.sourcePath) : "未保存文档");
        item->setToolTip(0, tooltipPath);
        item->setIcon(0, createFileIcon(state.kind, i == currentTabIndex()));
        QFont font = item->font(0);
        font.setBold(i == currentTabIndex());
        item->setFont(0, font);
        if (i == currentTabIndex()) {
            item->setSelected(true);
        }
        tabsRoot->addChild(item);
    }
}

void MainWindow::appendFolderToTree(QTreeWidgetItem *parent, const QString &folderPath)
{
    QDir dir(folderPath);
    const QFileInfoList entries = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                                                    QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo &entry : entries) {
        auto *item = new QTreeWidgetItem(QStringList() << entry.fileName());
        item->setData(0, Qt::UserRole + 1, entry.absoluteFilePath());
        item->setToolTip(0, entry.absoluteFilePath());
        if (entry.isDir()) {
            item->setData(0, Qt::UserRole + 2, "folder");
            parent->addChild(item);
            appendFolderToTree(item, entry.absoluteFilePath());
        } else {
            item->setData(0, Qt::UserRole + 2, "workspace-file");
            const QString suffix = entry.suffix().toLower();
            const DocumentKind kind = (suffix == "md" || suffix == "markdown" || suffix == "demd")
                                          ? DocumentKind::Markdown
                                          : ((suffix == "html" || suffix == "htm") ? DocumentKind::RichText
                                                                                   : DocumentKind::PlainText);
            item->setIcon(0, createFileIcon(kind, false));
            parent->addChild(item);
        }
    }
}

void MainWindow::updateTabVisual(int index)
{
    if (index < 0 || index >= m_tabWidget->count()) {
        return;
    }
    auto *editor = qobject_cast<EditorPage *>(m_tabWidget->widget(index));
    if (!editor || !m_documents.contains(editor)) {
        return;
    }
    const DocumentTabState &state = m_documents[editor];
    m_tabWidget->setTabText(index, QString("%1%2").arg(state.modified ? QString::fromUtf8("• ") : QString(), state.displayName));
    const QString tooltipPath = !state.filePath.isEmpty()
                                    ? state.filePath
                                    : (!state.sourcePath.isEmpty() ? QString("源文件：%1").arg(state.sourcePath) : state.displayName);
    m_tabWidget->setTabToolTip(index, tooltipPath);
    m_tabWidget->setTabIcon(index, createFileIcon(state.kind, index == currentTabIndex()));
    QWidget *oldButton = m_tabWidget->tabBar()->tabButton(index, QTabBar::RightSide);
    if (oldButton) {
        oldButton->deleteLater();
    }
    m_tabWidget->tabBar()->setTabButton(index, QTabBar::RightSide, createTabCloseButton(index));
}

void MainWindow::syncModeSelector()
{
    if (!m_plainModeButton) {
        return;
    }

    if (!currentEditor()) {
        const QSignalBlocker blockerA(m_plainModeButton);
        const QSignalBlocker blockerB(m_richModeButton);
        const QSignalBlocker blockerC(m_markdownModeButton);
        m_plainModeButton->setChecked(true);
        m_richModeButton->setChecked(false);
        m_markdownModeButton->setChecked(false);
        return;
    }

    const DocumentKind kind = currentEditor()->currentKind();
    const QSignalBlocker blockerA(m_plainModeButton);
    const QSignalBlocker blockerB(m_richModeButton);
    const QSignalBlocker blockerC(m_markdownModeButton);
    m_plainModeButton->setChecked(kind == DocumentKind::PlainText);
    m_richModeButton->setChecked(kind == DocumentKind::RichText);
    m_markdownModeButton->setChecked(kind == DocumentKind::Markdown);
}

void MainWindow::setEditorKind(DocumentKind kind)
{
    if (!currentEditor()) {
        return;
    }
    currentEditor()->setCurrentKind(kind);
    m_documents[currentEditor()].modified = true;
    m_documents[currentEditor()].kind = kind;
    updateTabVisual(currentTabIndex());
    updateFormattingState(kind);
    refreshExplorer();
    updateWindowTitle();
}

void MainWindow::refreshFindPreview()
{
    if (!m_findReplaceDialog || !currentEditor()) {
        return;
    }

    for (auto it = m_documents.begin(); it != m_documents.end(); ++it) {
        it.key()->clearSearchHighlights();
    }

    const auto options = EditorPage::SearchOptions{
        m_findReplaceDialog->options().caseSensitive,
        m_findReplaceDialog->options().wholeWord,
        m_findReplaceDialog->options().useRegex
    };
    const QString needle = m_findReplaceDialog->findText();
    if (needle.isEmpty()) {
        currentEditor()->clearSearchHighlights();
        m_findReplaceDialog->setPreviewText("共 0 个匹配");
        return;
    }

    const int total = currentEditor()->matchCount(needle, options);
    currentEditor()->highlightMatches(needle, options);
    m_findReplaceDialog->setPreviewText(QString("共 %1 个匹配").arg(total));
}

void MainWindow::clearFindPreview()
{
    for (auto it = m_documents.begin(); it != m_documents.end(); ++it) {
        it.key()->clearSearchHighlights();
    }
}

QIcon MainWindow::createActivityIcon(const QString &name, const QColor &stroke, const QColor &accent) const
{
    QPixmap pixmap(22, 22);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(stroke, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    if (name == "files") {
        painter.drawRoundedRect(QRectF(4.5, 3.5, 9.5, 14.5), 1.5, 1.5);
        painter.drawRoundedRect(QRectF(8.5, 6.5, 9.0, 12.0), 1.5, 1.5);
    } else if (name == "search") {
        painter.drawEllipse(QRectF(4.5, 4.5, 9.0, 9.0));
        painter.drawLine(QPointF(12.5, 12.5), QPointF(17.0, 17.0));
    } else if (name == "lock") {
        painter.drawRoundedRect(QRectF(5.0, 9.0, 12.0, 9.0), 1.5, 1.5);
        painter.drawArc(QRectF(7.0, 4.0, 8.0, 9.0), 0, 180 * 16);
        if (accent.isValid()) {
            painter.setBrush(accent);
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(QRectF(10.0, 12.0, 2.0, 2.0));
            painter.drawRoundedRect(QRectF(10.7, 13.5, 0.8, 2.7), 0.4, 0.4);
        }
    } else if (name == "nodes") {
        painter.drawEllipse(QRectF(3.5, 4.0, 4.0, 4.0));
        painter.drawEllipse(QRectF(14.5, 4.0, 4.0, 4.0));
        painter.drawEllipse(QRectF(9.0, 14.0, 4.0, 4.0));
        painter.drawLine(QPointF(7.5, 6.0), QPointF(14.5, 6.0));
        painter.drawLine(QPointF(6.0, 8.0), QPointF(10.5, 14.0));
        painter.drawLine(QPointF(16.0, 8.0), QPointF(11.5, 14.0));
    } else if (name == "gear") {
        painter.drawEllipse(QRectF(7.0, 7.0, 8.0, 8.0));
        painter.drawLine(QPointF(11.0, 2.5), QPointF(11.0, 5.0));
        painter.drawLine(QPointF(11.0, 17.0), QPointF(11.0, 19.5));
        painter.drawLine(QPointF(2.5, 11.0), QPointF(5.0, 11.0));
        painter.drawLine(QPointF(17.0, 11.0), QPointF(19.5, 11.0));
        painter.drawLine(QPointF(4.5, 4.5), QPointF(6.2, 6.2));
        painter.drawLine(QPointF(15.8, 15.8), QPointF(17.5, 17.5));
        painter.drawLine(QPointF(17.5, 4.5), QPointF(15.8, 6.2));
        painter.drawLine(QPointF(6.2, 15.8), QPointF(4.5, 17.5));
    }

    return QIcon(pixmap);
}

QIcon MainWindow::createFileIcon(DocumentKind kind, bool active) const
{
    const QColor stroke = active ? QColor(m_currentAccent) : QColor(m_currentMuted);
    const QColor fill = active ? QColor(m_currentAccent).lighter(135) : QColor(m_currentMuted);
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath path;
    path.moveTo(3.0, 1.5);
    path.lineTo(9.5, 1.5);
    path.lineTo(13.0, 5.0);
    path.lineTo(13.0, 14.0);
    path.lineTo(3.0, 14.0);
    path.closeSubpath();
    painter.setPen(QPen(stroke, 1.1));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(path);
    painter.drawLine(QPointF(9.5, 1.5), QPointF(9.5, 5.0));
    painter.drawLine(QPointF(9.5, 5.0), QPointF(13.0, 5.0));
    painter.setPen(QPen(fill, 1.4, Qt::SolidLine, Qt::RoundCap));
    if (kind == DocumentKind::Markdown) {
        painter.drawLine(QPointF(5.0, 11.5), QPointF(5.0, 7.5));
        painter.drawLine(QPointF(5.0, 7.5), QPointF(7.0, 9.5));
        painter.drawLine(QPointF(7.0, 9.5), QPointF(9.0, 7.5));
        painter.drawLine(QPointF(9.0, 7.5), QPointF(9.0, 11.5));
        painter.drawLine(QPointF(10.3, 11.0), QPointF(11.7, 8.0));
    } else if (kind == DocumentKind::RichText) {
        painter.drawLine(QPointF(5.0, 7.0), QPointF(10.0, 7.0));
        painter.drawLine(QPointF(5.0, 9.5), QPointF(10.5, 9.5));
        painter.drawLine(QPointF(5.0, 12.0), QPointF(8.2, 12.0));
    } else {
        painter.drawLine(QPointF(5.0, 7.0), QPointF(11.0, 7.0));
        painter.drawLine(QPointF(5.0, 9.5), QPointF(11.0, 9.5));
        painter.drawLine(QPointF(5.0, 12.0), QPointF(9.0, 12.0));
    }

    return QIcon(pixmap);
}

QWidget *MainWindow::createTabCloseButton(int index)
{
    QWidget *page = m_tabWidget->widget(index);
    auto *button = new QToolButton(m_tabWidget->tabBar());
    button->setObjectName("tabCloseButton");
    button->setText(QString::fromUtf8("×"));
    button->setCursor(Qt::ArrowCursor);
    connect(button, &QToolButton::clicked, this, [this, page]() {
        const int liveIndex = m_tabWidget->indexOf(page);
        if (liveIndex >= 0) {
            onTabCloseRequested(liveIndex);
        }
    });
    return button;
}

void MainWindow::showExplorerContextMenu(const QPoint &pos)
{
    auto *item = m_explorerTree->itemAt(pos);
    if (!item) {
        return;
    }

    const QString itemType = item->data(0, Qt::UserRole + 2).toString();
    QMenu menu(this);
    if (itemType == "tab") {
        const int index = item->data(0, Qt::UserRole).toInt();
        menu.addAction("切换到此标签", this, [this, index]() { m_tabWidget->setCurrentIndex(index); });
        menu.addAction("重命名标签", this, [this, index]() { renameTabAt(index); });
        menu.addAction("复制路径", this, [this, index]() { copyPathForTab(index); });
        menu.addSeparator();
        menu.addAction("关闭标签", this, [this, index]() { onTabCloseRequested(index); });
        menu.addAction("关闭其他标签", this, [this, index]() { closeOtherTabs(index); });
    } else if (itemType == "workspace-file") {
        const QString path = item->data(0, Qt::UserRole + 1).toString();
        menu.addAction("打开文件", this, [this, path]() { openDocumentFromPath(path); });
        menu.addAction("复制路径", this, [path]() { qApp->clipboard()->setText(path); });
    } else if (itemType == "folder" || itemType == "workspace-root") {
        const QString path = item->data(0, Qt::UserRole + 1).toString();
        menu.addAction("复制路径", this, [path]() { qApp->clipboard()->setText(path); });
        menu.addAction("重新打开此文件夹", this, [this, path]() { openFolderPath(path); });
    } else {
        return;
    }
    menu.exec(m_explorerTree->viewport()->mapToGlobal(pos));
}

void MainWindow::showTabContextMenu(const QPoint &pos)
{
    const int index = m_tabWidget->tabBar()->tabAt(pos);
    if (index < 0) {
        return;
    }

    QMenu menu(this);
    menu.addAction("重命名标签", this, [this, index]() { renameTabAt(index); });
    menu.addAction("复制路径", this, [this, index]() { copyPathForTab(index); });
    menu.addSeparator();
    menu.addAction("关闭标签", this, [this, index]() { onTabCloseRequested(index); });
    menu.addAction("关闭其他标签", this, [this, index]() { closeOtherTabs(index); });
    menu.exec(m_tabWidget->tabBar()->mapToGlobal(pos));
}

void MainWindow::activateExplorerItem(QTreeWidgetItem *item)
{
    if (!item) {
        return;
    }
    const QString itemType = item->data(0, Qt::UserRole + 2).toString();
    if (itemType == "tab") {
        const int index = item->data(0, Qt::UserRole).toInt();
        if (index >= 0 && index < m_tabWidget->count()) {
            m_tabWidget->setCurrentIndex(index);
        }
    } else if (itemType == "workspace-file") {
        openDocumentFromPath(item->data(0, Qt::UserRole + 1).toString());
    } else if (itemType == "folder" || itemType == "workspace-root") {
        item->setExpanded(!item->isExpanded());
    }
}

void MainWindow::renameTabAt(int index)
{
    if (index < 0 || index >= m_tabWidget->count()) {
        return;
    }

    auto *editor = qobject_cast<EditorPage *>(m_tabWidget->widget(index));
    if (!editor || !m_documents.contains(editor)) {
        return;
    }

    bool ok = false;
    const QString title = QInputDialog::getText(this,
                                                "重命名标签",
                                                "请输入新的标签名称：",
                                                QLineEdit::Normal,
                                                m_documents[editor].displayName,
                                                &ok).trimmed();
    if (!ok || title.isEmpty()) {
        return;
    }

    m_tabWidget->setCurrentIndex(index);
    renameCurrentTab(title);
}

void MainWindow::closeOtherTabs(int index)
{
    for (int i = m_tabWidget->count() - 1; i >= 0; --i) {
        if (i != index) {
            onTabCloseRequested(i);
        }
    }
}

void MainWindow::copyPathForTab(int index)
{
    if (index < 0 || index >= m_tabWidget->count()) {
        return;
    }

    auto *editor = qobject_cast<EditorPage *>(m_tabWidget->widget(index));
    if (!editor || !m_documents.contains(editor)) {
        return;
    }

    const QString path = !m_documents[editor].filePath.isEmpty()
                             ? m_documents[editor].filePath
                             : m_documents[editor].sourcePath;
    if (path.isEmpty()) {
        QMessageBox::information(this, "复制路径", "当前标签尚未保存到本地文件。");
        return;
    }

    qApp->clipboard()->setText(path);
    m_statusLabel->setText("文件路径已复制");
}

void MainWindow::refreshEditorStatus()
{
    if (!currentEditor()) {
        m_fontLabel->setText("--");
        m_zoomLabel->setText("100%");
        m_positionLabel->setText("Ln -, Col -");
        return;
    }

    const QFont font = currentEditor()->editorFont();
    m_fontLabel->setText(QString("%1 %2pt").arg(font.family()).arg(font.pointSize()));
    m_zoomLabel->setText(QString("%1%").arg(currentEditor()->zoomPercent()));
    m_positionLabel->setText(QString("Ln %1, Col %2").arg(currentEditor()->currentLine()).arg(currentEditor()->currentColumn()));
}

void MainWindow::mcpCreateDocument()
{
    const DocumentKind kind = m_mcpTypeCombo
                                  ? static_cast<DocumentKind>(m_mcpTypeCombo->currentData().toInt())
                                  : (currentEditor() ? currentEditor()->currentKind() : DocumentKind::PlainText);
    const QString title = m_mcpTitleInput && !m_mcpTitleInput->text().trimmed().isEmpty()
                              ? m_mcpTitleInput->text().trimmed()
                              : "mcp-template";
    const DocumentData doc = m_mcpController.createDocumentTemplate(title, kind);
    createEditorTab(title, kind);
    if (m_mcpTypeCombo) {
        m_mcpTypeCombo->setCurrentIndex(m_mcpTypeCombo->findData(static_cast<int>(kind)));
    }
    m_statusLabel->setText("MCP 已新建文档模板");
    if (m_mcpOutput) {
        m_mcpOutput->setPlainText(QString("MCP 新建文档模板\n标题: %1\n类型: %2")
                                      .arg(doc.title,
                                           kind == DocumentKind::Markdown ? "markdown" :
                                           kind == DocumentKind::RichText ? "rich" : "text"));
    }
}

void MainWindow::mcpReadFile()
{
    if (!m_mcpPathInput || !m_mcpOutput) {
        return;
    }

    const QString filePath = m_mcpPathInput->text().trimmed();
    if (filePath.isEmpty()) {
        m_mcpOutput->setPlainText("请先输入要读取的文件路径。");
        return;
    }

    DocumentData document;
    QString algorithm;
    QString error;
    const QString inlinePassword = m_mcpPasswordInput ? m_mcpPasswordInput->text() : QString();
    QString password = inlinePassword.trimmed();
    if (password.isEmpty()) {
        password = PasswordDialog::defaultPassword();
    }

    if (!m_mcpController.decryptFile(filePath, password, m_documentService, document, algorithm, error)) {
        if (password == PasswordDialog::defaultPassword()) {
            m_statusLabel->setText("默认密钥失败，正在请求自定义密钥");
            const QString customPassword = promptForCustomPassword("MCP 读取文件", "默认密钥失败，正在请求自定义密钥。请输入文档密钥。");
            if (customPassword.isEmpty()) {
                m_mcpOutput->setPlainText("读取已取消。");
                return;
            }
            password = customPassword;
            if (!m_mcpController.decryptFile(filePath, password, m_documentService, document, algorithm, error)) {
                m_mcpOutput->setPlainText(error);
                return;
            }
        } else {
            m_mcpOutput->setPlainText(error);
            return;
        }
    }

    EditorPage *editor = createEditorTab(QFileInfo(filePath).fileName(), document.kind);
    editor->setDocumentData(document);
    DocumentTabState &state = m_documents[editor];
    state.filePath = filePath;
    state.displayName = QFileInfo(filePath).fileName();
    state.modified = false;
    state.kind = document.kind;
    state.algorithmName = algorithm;
    state.cryptoMode = password == PasswordDialog::defaultPassword() ? "内置密钥" : "自定义密钥";
    if (m_mcpTypeCombo) {
        m_mcpTypeCombo->setCurrentIndex(m_mcpTypeCombo->findData(static_cast<int>(document.kind)));
    }
    if (m_mcpAlgorithmCombo) {
        m_mcpAlgorithmCombo->setCurrentText(algorithm);
    }
    if (m_mcpTitleInput && m_mcpTitleInput->text().trimmed().isEmpty()) {
        m_mcpTitleInput->setText(document.title.isEmpty() ? QFileInfo(filePath).completeBaseName() : document.title);
    }
    updateTabVisual(currentTabIndex());
    updateWindowTitle();
    refreshExplorer();
    refreshEditorStatus();
    m_statusLabel->setText(QString("MCP 已解密读取：%1").arg(QFileInfo(filePath).fileName()));
    if (m_mcpOutput) {
        m_mcpOutput->setPlainText(QString("已通过 MCP 读取文件\n路径: %1\n文件类型: %2\n算法: %3\n内容行数: %4")
                                      .arg(filePath,
                                           m_mcpController.detectFileType(filePath),
                                           algorithm)
                                      .arg(m_mcpController.readContentLines(document).size()));
    }
}

void MainWindow::mcpSaveFile()
{
    if (!currentEditor() || !m_mcpPathInput || !m_mcpAlgorithmCombo || !m_mcpOutput) {
        return;
    }

    const QString filePath = m_mcpPathInput->text().trimmed();
    if (filePath.isEmpty()) {
        m_mcpOutput->setPlainText("请先输入要保存的文件路径。");
        return;
    }

    QString password = m_mcpPasswordInput ? m_mcpPasswordInput->text().trimmed() : QString();
    if (password.isEmpty()) {
        password = PasswordDialog::defaultPassword();
    }

    DocumentData document = currentEditor()->documentData();
    document.title = QFileInfo(filePath).completeBaseName();
    const QString algorithm = m_mcpAlgorithmCombo->currentText();
    QString error;
    if (!m_mcpController.encryptFile(filePath, document, password, algorithm, m_documentService, error)) {
        m_mcpOutput->setPlainText(error);
        return;
    }

    DocumentTabState &state = m_documents[currentEditor()];
    state.filePath = filePath;
    state.sourcePath.clear();
    state.displayName = QFileInfo(filePath).fileName();
    state.modified = false;
    state.algorithmName = algorithm;
    state.cryptoMode = password == PasswordDialog::defaultPassword() ? "内置密钥" : "自定义密钥";
    refreshEditorStatus();
    m_statusLabel->setText(QString("MCP 已加密保存：%1").arg(state.displayName));
    updateTabVisual(currentTabIndex());
    updateWindowTitle();
    refreshExplorer();
    m_mcpOutput->setPlainText(QString("已通过 MCP 保存文件\n路径: %1\n文件类型: %2\n算法: %3")
                                  .arg(filePath,
                                       m_mcpController.detectFileType(filePath),
                                       algorithm));
}

void MainWindow::mcpReadDocument()
{
    if (!currentEditor() || !m_mcpOutput) {
        return;
    }
    m_statusLabel->setText("MCP 已读取当前文档内容");
    m_mcpOutput->setPlainText(m_mcpController.readContent(currentEditor()->documentData()));
}

void MainWindow::mcpReadDocumentLines()
{
    if (!currentEditor() || !m_mcpOutput) {
        return;
    }

    const QStringList lines = m_mcpController.readContentLines(currentEditor()->documentData());
    QStringList numbered;
    for (int i = 0; i < lines.size(); ++i) {
        numbered << QString("%1: %2").arg(i + 1).arg(lines.at(i));
    }
    m_statusLabel->setText(QString("MCP 已按行读取，共 %1 行").arg(lines.size()));
    m_mcpOutput->setPlainText(numbered.join('\n'));
}

void MainWindow::mcpSearchDocument()
{
    if (!currentEditor() || !m_mcpOutput || !m_mcpSearchInput) {
        return;
    }

    const QStringList matches = m_mcpController.searchInContent(currentEditor()->documentData(),
                                                                m_mcpSearchInput->text().trimmed());
    m_statusLabel->setText(matches.isEmpty() ? "MCP 搜索无结果" : QString("MCP 搜索命中 %1 行").arg(matches.size()));
    m_mcpOutput->setPlainText(matches.isEmpty() ? "未找到匹配内容。" : matches.join('\n'));
}

void MainWindow::mcpReplaceDocument()
{
    if (!currentEditor() || !m_mcpOutput || !m_mcpSearchInput || !m_mcpReplaceInput) {
        return;
    }

    const QString replaced = m_mcpController.replaceInContent(currentEditor()->documentData(),
                                                              m_mcpSearchInput->text().trimmed(),
                                                              m_mcpReplaceInput->text());
    m_statusLabel->setText("MCP 已生成替换预演");
    m_mcpOutput->setPlainText(replaced);
}

void MainWindow::mcpApplyReplaceToCurrent()
{
    if (!currentEditor() || !m_mcpSearchInput || !m_mcpReplaceInput || !m_mcpOutput) {
        return;
    }

    const QString findText = m_mcpSearchInput->text().trimmed();
    if (findText.isEmpty()) {
        m_mcpOutput->setPlainText("请先输入要替换的搜索关键字。");
        return;
    }

    const int count = currentEditor()->replaceAll(findText, m_mcpReplaceInput->text());
    if (count > 0 && m_documents.contains(currentEditor())) {
        m_documents[currentEditor()].modified = true;
        updateTabVisual(currentTabIndex());
        updateWindowTitle();
        refreshExplorer();
        refreshEditorStatus();
    }
    m_statusLabel->setText(QString("MCP 已回写替换 %1 处").arg(count));
    m_mcpOutput->setPlainText(QString("已回写替换 %1 处。").arg(count));
}

void MainWindow::mcpApplyFormat()
{
    if (!m_mcpFormatCombo || !currentEditor() || !m_mcpOutput) {
        return;
    }

    const QString action = m_mcpFormatCombo->currentText();
    if (action == "加粗") {
        applyBoldOrMarkdown();
    } else if (action == "斜体") {
        applyItalicOrMarkdown();
    } else if (action == "下划线") {
        applyUnderlineOrMarkdown();
    } else if (action == "标题 1") {
        applyMarkdownHeading1();
    } else if (action == "标题 2") {
        applyMarkdownHeading2();
    } else if (action == "标题 3") {
        applyMarkdownHeading3();
    } else if (action == "标题 4") {
        applyMarkdownHeading4();
    } else if (action == "标题 5") {
        applyMarkdownHeading5();
    } else if (action == "标题 6") {
        applyMarkdownHeading6();
    } else if (action == "段落") {
        applyMarkdownParagraph();
    } else if (action == "引用") {
        applyMarkdownQuote();
    } else if (action == "无序列表") {
        applyMarkdownBulletList();
    } else if (action == "有序列表") {
        applyMarkdownOrderedList();
    } else if (action == "任务列表") {
        applyMarkdownTaskList();
    } else if (action == "链接") {
        applyMarkdownLink();
    } else if (action == "代码块") {
        applyMarkdownCodeBlock();
    } else if (action == "行内代码") {
        applyMarkdownInlineCode();
    } else if (action == "高亮") {
        applyMarkdownHighlight();
    } else if (action == "上标") {
        applyMarkdownSuperscript();
    } else if (action == "下标") {
        applyMarkdownSubscript();
    } else if (action == "注释") {
        applyMarkdownComment();
    } else if (action == "公式块") {
        applyMarkdownFormulaBlock();
    } else if (action == "删除线") {
        applyMarkdownStrikethrough();
    } else if (action == "分割线") {
        applyMarkdownHorizontalRule();
    } else if (action == "表格") {
        applyMarkdownTable();
    } else if (action == "脚注") {
        applyMarkdownFootnote();
    } else if (action == "内容目录") {
        applyMarkdownToc();
    } else if (action == "YAML Front Matter") {
        applyMarkdownFrontMatter();
    }

    if (m_documents.contains(currentEditor())) {
        m_documents[currentEditor()].modified = true;
        updateTabVisual(currentTabIndex());
        updateWindowTitle();
        refreshExplorer();
        refreshEditorStatus();
    }
    m_statusLabel->setText(QString("MCP 已应用格式：%1").arg(action));
    m_mcpOutput->setPlainText(QString("已应用格式动作：%1").arg(action));
}
