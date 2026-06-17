#pragma once

#include "Services/EncryptedDocumentService.h"

#include <QRegularExpression>
#include <QFont>
#include <QTextEdit>
#include <QTextCursor>
#include <QTextDocument>
#include <QWidget>
#include <functional>

class QPlainTextEdit;
class QTextBrowser;
class QStackedWidget;
class QEvent;

class EditorPage : public QWidget {
    Q_OBJECT
public:
    struct SearchOptions {
        bool caseSensitive = false;
        bool wholeWord = false;
        bool useRegex = false;
    };

    explicit EditorPage(QWidget *parent = nullptr);

    DocumentData documentData() const;
    void setDocumentData(const DocumentData &document);
    DocumentKind currentKind() const;
    void setCurrentKind(DocumentKind kind);
    void setMarkdownPreviewVisible(bool visible);

    QTextEdit *richEditor() const;
    bool findText(const QString &text, const SearchOptions &options = {});
    bool replaceNext(const QString &findText, const QString &replaceText, const SearchOptions &options = {});
    int replaceAll(const QString &findText, const QString &replaceText, const SearchOptions &options = {});
    int matchCount(const QString &findText, const SearchOptions &options = {}) const;
    void highlightMatches(const QString &findText, const SearchOptions &options = {});
    void clearSearchHighlights();
    void setEditorFont(const QFont &font);
    QFont editorFont() const;
    int zoomPercent() const;
    int currentLine() const;
    int currentColumn() const;
    void zoomIn();
    void zoomOut();
    void resetZoom();
    void applyMarkdownWrap(const QString &prefix, const QString &suffix);
    void applyMarkdownLinePrefix(const QString &prefix);
    void applyMarkdownHeading(int level);
    void applyMarkdownParagraph();
    void promoteMarkdownHeading();
    void demoteMarkdownHeading();
    void insertMarkdownLink();
    void insertMarkdownCodeBlock();
    void insertMarkdownInlineCode();
    void insertMarkdownHighlight();
    void insertMarkdownSuperscript();
    void insertMarkdownSubscript();
    void insertMarkdownComment();
    void insertMarkdownFormulaBlock();
    void insertMarkdownTaskItem();
    void insertMarkdownOrderedList();
    void insertMarkdownStrikethrough();
    void insertMarkdownHorizontalRule();
    void insertMarkdownTable();
    void insertMarkdownImage(const QString &imagePath);
    void insertMarkdownFootnote();
    void insertMarkdownToc();
    void insertMarkdownFrontMatter();
    void clearMarkdownStyle();
    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void selectAll();

signals:
    void documentModified();
    void kindChanged(DocumentKind kind);
    void caretPositionChanged(int line, int column);
    void zoomChanged(int percent);
    void fileDropRequested(const QString &filePath);

private slots:
    void refreshMarkdownPreview();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void emitCaretPosition();
    QString renderMarkdown(const QString &markdown) const;
    void transformSelectedMarkdownLines(const std::function<QString(const QString &)> &transform);
    QWidget *activeEditorWidget() const;
    bool isMarkdownMode() const;
    QTextDocument *activeDocument() const;
    QTextCursor activeCursor() const;
    void setActiveCursor(const QTextCursor &cursor);
    QTextDocument::FindFlags buildFindFlags(const SearchOptions &options) const;
    QRegularExpression buildPattern(const QString &text, const SearchOptions &options) const;
    bool selectionMatches(const QString &selectedText, const QString &findText, const SearchOptions &options) const;
    QList<QTextEdit::ExtraSelection> buildMatchSelections(const QString &findText, const SearchOptions &options) const;
    void applyEditorFont();
    void replaceSelectionText(const QString &text);

    QStackedWidget *m_editorStack = nullptr;
    QPlainTextEdit *m_plainEditor = nullptr;
    QTextEdit *m_textEditor = nullptr;
    QPlainTextEdit *m_markdownEditor = nullptr;
    QTextBrowser *m_markdownPreview = nullptr;
    QWidget *m_markdownContainer = nullptr;
    QFont m_editorFont;
    int m_zoomOffset = 0;
};
