#pragma once

#include "EditorPage.h"
#include "Mcp/McpController.h"
#include "Services/AppSettings.h"
#include "Services/EncryptedDocumentService.h"

#include <QMainWindow>
#include <QHash>

class QLabel;
class QAction;
class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QListWidget;
class QListWidgetItem;
class QFrame;
class QSplitter;
class QStackedWidget;
class QTabWidget;
class QTabBar;
class QTreeWidget;
class QTreeWidgetItem;
class QPushButton;
class QToolButton;
class QCloseEvent;
class QContextMenuEvent;
class FindReplaceDialog;

struct DocumentTabState {
    QString filePath;
    QString sourcePath;
    QString displayName = "untitled.detxt";
    QString cryptoMode = "内置密钥";
    QString algorithmName = "AES-256-CBC";
    DocumentKind kind = DocumentKind::PlainText;
    bool modified = false;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void newDocument();
    void openDocument();
    void openFolder();
    void batchImportAndEncrypt();
    void saveDocument();
    void saveDocumentAs();
    void showSettings();
    void showImeDiagnostics();
    void testMcpConnection();
    void updateWindowTitle();
    void updateFormattingState(DocumentKind kind);
    void onSidebarChanged(int index);
    void onTabChanged(int index);
    void onTabCloseRequested(int index);
    void findInCurrentDocument();
    void replaceInCurrentDocument();
    void zoomInCurrentDocument();
    void zoomOutCurrentDocument();
    void resetCurrentZoom();
    void applyBoldOrMarkdown();
    void applyItalicOrMarkdown();
    void applyUnderlineOrMarkdown();
    void applyMarkdownHeading1();
    void applyMarkdownHeading2();
    void applyMarkdownHeading3();
    void applyMarkdownHeading4();
    void applyMarkdownHeading5();
    void applyMarkdownHeading6();
    void applyMarkdownParagraph();
    void promoteMarkdownHeading();
    void demoteMarkdownHeading();
    void applyMarkdownQuote();
    void applyMarkdownBulletList();
    void applyMarkdownOrderedList();
    void applyMarkdownTaskList();
    void applyMarkdownLink();
    void applyMarkdownCodeBlock();
    void applyMarkdownInlineCode();
    void applyMarkdownHighlight();
    void applyMarkdownSuperscript();
    void applyMarkdownSubscript();
    void applyMarkdownComment();
    void applyMarkdownFormulaBlock();
    void applyMarkdownFootnote();
    void applyMarkdownToc();
    void applyMarkdownFrontMatter();
    void clearMarkdownStyle();
    void applyMarkdownStrikethrough();
    void applyMarkdownHorizontalRule();
    void applyMarkdownTable();
    void applyMarkdownImage();

private:
    bool saveToPath(const QString &filePath);
    bool maybeSaveCurrent();
    bool maybeSaveTab(int index);
    bool maybeSaveAll();
    QString resolvePassword(const QString &title, const QString &label);
    QString resolveSavePassword() const;
    QString promptForCustomPassword(const QString &title, const QString &label) const;
    bool openDocumentFromPath(const QString &filePath);
    bool importPlainDocumentFromPath(const QString &filePath);
    bool loadPlainDocumentData(const QString &filePath, DocumentData &document, QString &error) const;
    void openFolderPath(const QString &folderPath);
    QStringList collectSupportedFilesRecursively(const QString &folderPath) const;
    void loadSettings();
    void wireFormattingActions();
    void wireMarkdownActions();
    void applyTheme(const QString &themeName);
    void applyEditorPreferences();
    void applyShortcutConfig();
    void buildVsCodeShell();
    QWidget *buildSettingsPanel();
    QWidget *buildOverviewPanel();
    QWidget *buildSearchPanel();
    QWidget *buildCryptoPanel();
    QWidget *buildMcpPanel();
    EditorPage *currentEditor() const;
    int currentTabIndex() const;
    EditorPage *createEditorTab(const QString &title, DocumentKind kind = DocumentKind::PlainText);
    void renameCurrentTab(const QString &title);
    void refreshExplorer();
    void updateTabVisual(int index);
    void syncModeSelector();
    void setEditorKind(DocumentKind kind);
    void refreshFindPreview();
    void clearFindPreview();
    QIcon createActivityIcon(const QString &name, const QColor &stroke, const QColor &accent = QColor()) const;
    QIcon createFileIcon(DocumentKind kind, bool active) const;
    QWidget *createTabCloseButton(int index);
    void showExplorerContextMenu(const QPoint &pos);
    void showTabContextMenu(const QPoint &pos);
    void activateExplorerItem(QTreeWidgetItem *item);
    void renameTabAt(int index);
    void closeOtherTabs(int index);
    void copyPathForTab(int index);
    void refreshEditorStatus();
    void appendFolderToTree(QTreeWidgetItem *parent, const QString &folderPath);
    void mcpCreateDocument();
    void mcpReadFile();
    void mcpSaveFile();
    void mcpReadDocument();
    void mcpReadDocumentLines();
    void mcpSearchDocument();
    void mcpReplaceDocument();
    void mcpApplyReplaceToCurrent();
    void mcpApplyFormat();

    QLabel *m_statusLabel = nullptr;
    QLabel *m_modeLabel = nullptr;
    QLabel *m_cryptoLabel = nullptr;
    QLabel *m_fileLabel = nullptr;
    QLabel *m_fontLabel = nullptr;
    QLabel *m_zoomLabel = nullptr;
    QLabel *m_positionLabel = nullptr;
    QToolButton *m_plainModeButton = nullptr;
    QToolButton *m_richModeButton = nullptr;
    QToolButton *m_markdownModeButton = nullptr;
    QListWidget *m_activityBar = nullptr;
    QStackedWidget *m_sidePanelStack = nullptr;
    QSplitter *m_mainSplitter = nullptr;
    QTabWidget *m_tabWidget = nullptr;
    QTreeWidget *m_explorerTree = nullptr;
    QLineEdit *m_searchInput = nullptr;
    QLineEdit *m_mcpTitleInput = nullptr;
    QLineEdit *m_mcpPathInput = nullptr;
    QLineEdit *m_mcpPasswordInput = nullptr;
    QLineEdit *m_mcpSearchInput = nullptr;
    QLineEdit *m_mcpReplaceInput = nullptr;
    QComboBox *m_mcpTypeCombo = nullptr;
    QComboBox *m_mcpAlgorithmCombo = nullptr;
    QComboBox *m_mcpFormatCombo = nullptr;
    QPlainTextEdit *m_mcpOutput = nullptr;
    QHash<EditorPage *, DocumentTabState> m_documents;
    QString m_currentAccent = "#007acc";
    QString m_currentText = "#d4d4d4";
    QString m_currentMuted = "#c5c5c5";
    QString m_currentBorder = "#2d2d30";
    QString m_currentEditor = "#1e1e1e";
    QString m_currentTabInactive = "#2d2d2d";
    QString m_workspaceRootPath;

    EncryptedDocumentService m_documentService;
    AppSettings m_settings;
    AppSettings::UiConfig m_uiConfig;
    McpController m_mcpController;

    QAction *m_boldAction = nullptr;
    QAction *m_italicAction = nullptr;
    QAction *m_underlineAction = nullptr;
    QAction *m_zoomInAction = nullptr;
    QAction *m_zoomOutAction = nullptr;
    QAction *m_zoomResetAction = nullptr;
    QAction *m_findAction = nullptr;
    QAction *m_replaceAction = nullptr;
    QAction *m_markdownHeading1Action = nullptr;
    QAction *m_markdownHeading2Action = nullptr;
    QAction *m_markdownHeading3Action = nullptr;
    QAction *m_markdownHeading4Action = nullptr;
    QAction *m_markdownHeading5Action = nullptr;
    QAction *m_markdownHeading6Action = nullptr;
    QAction *m_markdownParagraphAction = nullptr;
    QAction *m_markdownPromoteHeadingAction = nullptr;
    QAction *m_markdownDemoteHeadingAction = nullptr;
    QAction *m_markdownQuoteAction = nullptr;
    QAction *m_markdownBulletListAction = nullptr;
    QAction *m_markdownOrderedListAction = nullptr;
    QAction *m_markdownTaskListAction = nullptr;
    QAction *m_markdownLinkAction = nullptr;
    QAction *m_markdownCodeBlockAction = nullptr;
    QAction *m_markdownInlineCodeAction = nullptr;
    QAction *m_markdownHighlightAction = nullptr;
    QAction *m_markdownSuperscriptAction = nullptr;
    QAction *m_markdownSubscriptAction = nullptr;
    QAction *m_markdownCommentAction = nullptr;
    QAction *m_markdownFormulaBlockAction = nullptr;
    QAction *m_markdownFootnoteAction = nullptr;
    QAction *m_markdownTocAction = nullptr;
    QAction *m_markdownFrontMatterAction = nullptr;
    QAction *m_markdownClearStyleAction = nullptr;
    QAction *m_markdownStrikethroughAction = nullptr;
    QAction *m_markdownHorizontalRuleAction = nullptr;
    QAction *m_markdownTableAction = nullptr;
    QAction *m_markdownImageAction = nullptr;
    FindReplaceDialog *m_findReplaceDialog = nullptr;
};
