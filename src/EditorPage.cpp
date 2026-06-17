#include "EditorPage.h"

#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFontDatabase>
#include <QPlainTextEdit>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QSplitter>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTextEdit>
#include <QMimeData>
#include <QVBoxLayout>
#include <QWheelEvent>

EditorPage::EditorPage(QWidget *parent)
    : QWidget(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    m_editorStack = new QStackedWidget();

    m_plainEditor = new QPlainTextEdit();
    m_plainEditor->setPlaceholderText("在这里编写普通文本内容...");
    m_plainEditor->setAcceptDrops(false);
    m_plainEditor->setAttribute(Qt::WA_InputMethodEnabled, true);
    m_plainEditor->setInputMethodHints(Qt::ImhNone);
    m_plainEditor->setFocusPolicy(Qt::StrongFocus);
    m_plainEditor->installEventFilter(this);
    m_editorStack->addWidget(m_plainEditor);

    m_textEditor = new QTextEdit();
    m_textEditor->setAcceptRichText(true);
    m_textEditor->setPlaceholderText("在这里编写富文本内容...");
    m_textEditor->setAcceptDrops(false);
    m_textEditor->setAttribute(Qt::WA_InputMethodEnabled, true);
    m_textEditor->setInputMethodHints(Qt::ImhNone);
    m_textEditor->setFocusPolicy(Qt::StrongFocus);
    m_textEditor->installEventFilter(this);
    m_editorStack->addWidget(m_textEditor);

    auto *markdownSplitter = new QSplitter();
    m_markdownEditor = new QPlainTextEdit();
    m_markdownEditor->setPlaceholderText("# 在这里编写 Markdown");
    m_markdownEditor->setAcceptDrops(false);
    m_markdownEditor->setAttribute(Qt::WA_InputMethodEnabled, true);
    m_markdownEditor->setInputMethodHints(Qt::ImhNone);
    m_markdownEditor->setFocusPolicy(Qt::StrongFocus);
    m_markdownEditor->installEventFilter(this);
    m_markdownPreview = new QTextBrowser();
    m_markdownPreview->setOpenExternalLinks(true);
    m_markdownPreview->setAcceptDrops(false);
    m_markdownPreview->installEventFilter(this);
    markdownSplitter->addWidget(m_markdownEditor);
    markdownSplitter->addWidget(m_markdownPreview);
    markdownSplitter->setStretchFactor(0, 3);
    markdownSplitter->setStretchFactor(1, 2);
    m_markdownContainer = markdownSplitter;
    m_editorStack->addWidget(m_markdownContainer);
    rootLayout->addWidget(m_editorStack, 1);

    connect(m_plainEditor, &QPlainTextEdit::textChanged, this, &EditorPage::documentModified);
    connect(m_textEditor, &QTextEdit::textChanged, this, &EditorPage::documentModified);
    connect(m_markdownEditor, &QPlainTextEdit::textChanged, this, &EditorPage::documentModified);
    connect(m_markdownEditor, &QPlainTextEdit::textChanged, this, &EditorPage::refreshMarkdownPreview);
    connect(m_plainEditor, &QPlainTextEdit::cursorPositionChanged, this, &EditorPage::emitCaretPosition);
    connect(m_textEditor, &QTextEdit::cursorPositionChanged, this, &EditorPage::emitCaretPosition);
    connect(m_markdownEditor, &QPlainTextEdit::cursorPositionChanged, this, &EditorPage::emitCaretPosition);

    const QStringList preferredFonts = {
        "Microsoft YaHei UI",
        "Microsoft YaHei",
        "Cascadia Mono",
        "Consolas"
    };
    const QStringList families = QFontDatabase().families();
    QString editorFamily = "Consolas";
    for (const QString &family : preferredFonts) {
        if (families.contains(family, Qt::CaseInsensitive)) {
            editorFamily = family;
            break;
        }
    }
    m_editorFont = QFont(editorFamily, 12);
    m_editorFont.setStyleStrategy(QFont::PreferDefault);
    applyEditorFont();
    refreshMarkdownPreview();
    emitCaretPosition();
}

DocumentData EditorPage::documentData() const
{
    DocumentData document;
    document.kind = currentKind();
    switch (document.kind) {
    case DocumentKind::PlainText:
        document.content = m_plainEditor->toPlainText();
        break;
    case DocumentKind::RichText:
        document.content = m_textEditor->toHtml();
        break;
    case DocumentKind::Markdown:
        document.content = m_markdownEditor->toPlainText();
        break;
    }
    return document;
}

void EditorPage::setDocumentData(const DocumentData &document)
{
    setCurrentKind(document.kind);
    switch (document.kind) {
    case DocumentKind::PlainText:
        m_plainEditor->setPlainText(document.content);
        break;
    case DocumentKind::RichText:
        m_textEditor->setHtml(document.content);
        break;
    case DocumentKind::Markdown:
        m_markdownEditor->setPlainText(document.content);
        refreshMarkdownPreview();
        break;
    }
}

DocumentKind EditorPage::currentKind() const
{
    if (m_editorStack->currentIndex() == 2) {
        return DocumentKind::Markdown;
    }
    if (m_editorStack->currentIndex() == 1) {
        return DocumentKind::RichText;
    }
    return DocumentKind::PlainText;
}

void EditorPage::setCurrentKind(DocumentKind kind)
{
    const DocumentKind previous = currentKind();
    if (previous != kind) {
        if (kind == DocumentKind::PlainText) {
            if (previous == DocumentKind::RichText) {
                m_plainEditor->setPlainText(m_textEditor->toPlainText());
            } else if (previous == DocumentKind::Markdown) {
                m_plainEditor->setPlainText(m_markdownEditor->toPlainText());
            }
        } else if (kind == DocumentKind::RichText) {
            if (previous == DocumentKind::PlainText) {
                m_textEditor->setPlainText(m_plainEditor->toPlainText());
            } else if (previous == DocumentKind::Markdown) {
                m_textEditor->setPlainText(m_markdownEditor->toPlainText());
            }
        } else if (kind == DocumentKind::Markdown) {
            if (previous == DocumentKind::PlainText) {
                m_markdownEditor->setPlainText(m_plainEditor->toPlainText());
            } else if (previous == DocumentKind::RichText) {
                m_markdownEditor->setPlainText(m_textEditor->toPlainText());
            }
        }
    }

    m_textEditor->setAcceptRichText(true);
    if (kind == DocumentKind::PlainText) {
        m_editorStack->setCurrentIndex(0);
    } else if (kind == DocumentKind::RichText) {
        m_editorStack->setCurrentIndex(1);
    } else {
        m_editorStack->setCurrentIndex(2);
    }
    emit kindChanged(kind);
}

void EditorPage::setMarkdownPreviewVisible(bool visible)
{
    m_markdownPreview->setVisible(visible);
}

QTextEdit *EditorPage::richEditor() const
{
    return m_textEditor;
}

bool EditorPage::findText(const QString &text, const SearchOptions &options)
{
    if (text.isEmpty()) {
        return false;
    }

    QTextCursor found;
    if (options.useRegex) {
        found = activeDocument()->find(buildPattern(text, options), activeCursor(), buildFindFlags(options));
    } else {
        found = activeDocument()->find(text, activeCursor(), buildFindFlags(options));
    }
    if (found.isNull()) {
        return false;
    }
    setActiveCursor(found);
    return true;
}

bool EditorPage::replaceNext(const QString &findTextValue, const QString &replaceText, const SearchOptions &options)
{
    if (findTextValue.isEmpty()) {
        return false;
    }

    QTextCursor cursor = activeCursor();
    if (!cursor.hasSelection() || !selectionMatches(cursor.selectedText(), findTextValue, options)) {
        if (!findText(findTextValue, options)) {
            return false;
        }
        cursor = activeCursor();
    }
    cursor.insertText(replaceText);
    setActiveCursor(cursor);
    return true;
}

int EditorPage::replaceAll(const QString &findTextValue, const QString &replaceText, const SearchOptions &options)
{
    if (findTextValue.isEmpty()) {
        return 0;
    }

    int count = 0;
    QTextCursor cursor(activeDocument());
    cursor.beginEditBlock();
    while (true) {
        QTextCursor found;
        if (options.useRegex) {
            found = activeDocument()->find(buildPattern(findTextValue, options), cursor, buildFindFlags(options));
        } else {
            found = activeDocument()->find(findTextValue, cursor, buildFindFlags(options));
        }
        if (found.isNull()) {
            break;
        }
        found.insertText(replaceText);
        cursor = found;
        ++count;
    }
    cursor.endEditBlock();
    return count;
}

int EditorPage::matchCount(const QString &findTextValue, const SearchOptions &options) const
{
    if (findTextValue.isEmpty()) {
        return 0;
    }

    int count = 0;
    QTextCursor cursor(activeDocument());
    while (true) {
        QTextCursor found;
        if (options.useRegex) {
            found = activeDocument()->find(buildPattern(findTextValue, options), cursor, buildFindFlags(options));
        } else {
            found = activeDocument()->find(findTextValue, cursor, buildFindFlags(options));
        }
        if (found.isNull()) {
            break;
        }
        cursor = found;
        ++count;
    }
    return count;
}

void EditorPage::highlightMatches(const QString &findTextValue, const SearchOptions &options)
{
    const auto selections = buildMatchSelections(findTextValue, options);
    if (isMarkdownMode()) {
        m_markdownEditor->setExtraSelections(selections);
    } else if (currentKind() == DocumentKind::PlainText) {
        m_plainEditor->setExtraSelections(selections);
    } else {
        m_textEditor->setExtraSelections(selections);
    }
}

void EditorPage::clearSearchHighlights()
{
    if (isMarkdownMode()) {
        m_markdownEditor->setExtraSelections({});
    } else if (currentKind() == DocumentKind::PlainText) {
        m_plainEditor->setExtraSelections({});
    } else {
        m_textEditor->setExtraSelections({});
    }
}

void EditorPage::setEditorFont(const QFont &font)
{
    m_editorFont = font;
    applyEditorFont();
    refreshMarkdownPreview();
}

QFont EditorPage::editorFont() const
{
    QFont font = m_editorFont;
    font.setPointSize(qMax(8, m_editorFont.pointSize() + m_zoomOffset));
    return font;
}

int EditorPage::zoomPercent() const
{
    return qRound(static_cast<double>(editorFont().pointSize()) / qMax(1, m_editorFont.pointSize()) * 100.0);
}

int EditorPage::currentLine() const
{
    return activeCursor().blockNumber() + 1;
}

int EditorPage::currentColumn() const
{
    return activeCursor().positionInBlock() + 1;
}

void EditorPage::zoomIn()
{
    m_zoomOffset = qMin(m_zoomOffset + 1, 20);
    applyEditorFont();
    refreshMarkdownPreview();
    emit zoomChanged(zoomPercent());
}

void EditorPage::zoomOut()
{
    m_zoomOffset = qMax(m_zoomOffset - 1, -6);
    applyEditorFont();
    refreshMarkdownPreview();
    emit zoomChanged(zoomPercent());
}

void EditorPage::resetZoom()
{
    m_zoomOffset = 0;
    applyEditorFont();
    refreshMarkdownPreview();
    emit zoomChanged(zoomPercent());
}

void EditorPage::applyMarkdownWrap(const QString &prefix, const QString &suffix)
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    const QString selected = cursor.selectedText();
    const QString content = selected.isEmpty() ? "文本" : selected;
    cursor.insertText(prefix + content + suffix);
    if (selected.isEmpty()) {
        cursor.movePosition(QTextCursor::Left, QTextCursor::MoveAnchor, suffix.size());
        cursor.movePosition(QTextCursor::Left, QTextCursor::KeepAnchor, content.size());
        m_markdownEditor->setTextCursor(cursor);
    }
}

void EditorPage::applyMarkdownLinePrefix(const QString &prefix)
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    int start = cursor.selectionStart();
    int end = cursor.selectionEnd();
    cursor.beginEditBlock();
    cursor.setPosition(start);
    cursor.movePosition(QTextCursor::StartOfLine);
    const int firstPos = cursor.position();

    while (cursor.position() <= end) {
        cursor.insertText(prefix);
        end += prefix.size();
        if (!cursor.movePosition(QTextCursor::NextBlock)) {
            break;
        }
    }
    cursor.endEditBlock();
    cursor.setPosition(firstPos);
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::applyMarkdownHeading(int level)
{
    if (!isMarkdownMode()) {
        return;
    }
    applyMarkdownLinePrefix(QString(level, '#') + " ");
}

void EditorPage::applyMarkdownParagraph()
{
    if (!isMarkdownMode()) {
        return;
    }

    transformSelectedMarkdownLines([](const QString &line) {
        QString updated = line;
        updated.remove(QRegularExpression(R"(^\s{0,3}(#{1,6}\s+|>\s+|- \[ \]\s+|- \s+|\d+\.\s+))"));
        return updated;
    });
}

void EditorPage::promoteMarkdownHeading()
{
    if (!isMarkdownMode()) {
        return;
    }

    transformSelectedMarkdownLines([](const QString &line) {
        const QRegularExpression rx(R"(^(\s{0,3})(#{1,6})(\s+)(.*)$)");
        const auto match = rx.match(line);
        if (!match.hasMatch()) {
            return QString("# %1").arg(line.trimmed());
        }
        const QString hashes = match.captured(2);
        const int level = qMax(1, hashes.size() - 1);
        return QString("%1%2 %3").arg(match.captured(1), QString(level, '#'), match.captured(4));
    });
}

void EditorPage::demoteMarkdownHeading()
{
    if (!isMarkdownMode()) {
        return;
    }

    transformSelectedMarkdownLines([](const QString &line) {
        const QRegularExpression rx(R"(^(\s{0,3})(#{1,6})(\s+)(.*)$)");
        const auto match = rx.match(line);
        if (!match.hasMatch()) {
            return QString("## %1").arg(line.trimmed());
        }
        const QString hashes = match.captured(2);
        const int level = qMin(6, hashes.size() + 1);
        return QString("%1%2 %3").arg(match.captured(1), QString(level, '#'), match.captured(4));
    });
}

void EditorPage::insertMarkdownLink()
{
    applyMarkdownWrap("[", "](https://)");
}

void EditorPage::insertMarkdownCodeBlock()
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    const QString selected = cursor.selectedText();
    cursor.insertText(QString("```\n%1\n```").arg(selected.isEmpty() ? QString() : selected));
}

void EditorPage::insertMarkdownInlineCode()
{
    applyMarkdownWrap("`", "`");
}

void EditorPage::insertMarkdownHighlight()
{
    applyMarkdownWrap("==", "==");
}

void EditorPage::insertMarkdownSuperscript()
{
    applyMarkdownWrap("<sup>", "</sup>");
}

void EditorPage::insertMarkdownSubscript()
{
    applyMarkdownWrap("<sub>", "</sub>");
}

void EditorPage::insertMarkdownComment()
{
    applyMarkdownWrap("<!-- ", " -->");
}

void EditorPage::insertMarkdownFormulaBlock()
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    const QString selected = cursor.selectedText();
    cursor.insertText(QString("$$\n%1\n$$").arg(selected));
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::insertMarkdownTaskItem()
{
    applyMarkdownLinePrefix("- [ ] ");
}

void EditorPage::insertMarkdownOrderedList()
{
    if (!isMarkdownMode()) {
        return;
    }

    int index = 1;
    transformSelectedMarkdownLines([&index](const QString &line) {
        return QString("%1. %2").arg(index++).arg(line.trimmed());
    });
}

void EditorPage::insertMarkdownStrikethrough()
{
    applyMarkdownWrap("~~", "~~");
}

void EditorPage::insertMarkdownHorizontalRule()
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    if (!cursor.atBlockStart()) {
        cursor.insertText("\n");
    }
    cursor.insertText("---\n");
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::insertMarkdownTable()
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    cursor.insertText("| 列 1 | 列 2 | 列 3 |\n| --- | --- | --- |\n| 内容 | 内容 | 内容 |\n");
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::insertMarkdownImage(const QString &imagePath)
{
    if (!isMarkdownMode() || imagePath.trimmed().isEmpty()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    cursor.insertText(QString("![image](%1)").arg(imagePath));
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::insertMarkdownFootnote()
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    const QString selected = cursor.selectedText();
    const QString label = selected.isEmpty() ? "note" : selected;
    cursor.insertText(QString("[^%1]").arg(label));
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(QString("\n\n[^%1]: ").arg(label));
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::insertMarkdownToc()
{
    if (!isMarkdownMode()) {
        return;
    }
    QTextCursor cursor = m_markdownEditor->textCursor();
    cursor.insertText("[TOC]\n");
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::insertMarkdownFrontMatter()
{
    if (!isMarkdownMode()) {
        return;
    }
    QTextCursor cursor = m_markdownEditor->textCursor();
    cursor.movePosition(QTextCursor::Start);
    cursor.insertText("---\ntitle: \ndate: \ntags: []\n---\n\n");
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::clearMarkdownStyle()
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    if (!cursor.hasSelection()) {
        cursor.select(QTextCursor::LineUnderCursor);
    }

    QString text = cursor.selectedText();
    text.replace(QRegularExpression(R"(\*\*(.*?)\*\*)"), "\\1");
    text.replace(QRegularExpression(R"(\*(.*?)\*)"), "\\1");
    text.replace(QRegularExpression(R"(~~(.*?)~~)"), "\\1");
    text.replace(QRegularExpression(R"(`(.*?)`)"), "\\1");
    text.replace(QRegularExpression(R"(<u>(.*?)</u>)"), "\\1");
    text.remove(QRegularExpression(R"(^\s{0,3}(#{1,6}\s+|>\s+|- \[ \]\s+|- \s+|\d+\.\s+))"));
    cursor.insertText(text);
    m_markdownEditor->setTextCursor(cursor);
}

void EditorPage::undo()
{
    if (auto *plain = qobject_cast<QPlainTextEdit *>(activeEditorWidget())) {
        plain->undo();
    } else if (auto *rich = qobject_cast<QTextEdit *>(activeEditorWidget())) {
        rich->undo();
    }
}

void EditorPage::redo()
{
    if (auto *plain = qobject_cast<QPlainTextEdit *>(activeEditorWidget())) {
        plain->redo();
    } else if (auto *rich = qobject_cast<QTextEdit *>(activeEditorWidget())) {
        rich->redo();
    }
}

void EditorPage::cut()
{
    if (auto *plain = qobject_cast<QPlainTextEdit *>(activeEditorWidget())) {
        plain->cut();
    } else if (auto *rich = qobject_cast<QTextEdit *>(activeEditorWidget())) {
        rich->cut();
    }
}

void EditorPage::copy()
{
    if (auto *plain = qobject_cast<QPlainTextEdit *>(activeEditorWidget())) {
        plain->copy();
    } else if (auto *rich = qobject_cast<QTextEdit *>(activeEditorWidget())) {
        rich->copy();
    }
}

void EditorPage::paste()
{
    if (auto *plain = qobject_cast<QPlainTextEdit *>(activeEditorWidget())) {
        plain->paste();
    } else if (auto *rich = qobject_cast<QTextEdit *>(activeEditorWidget())) {
        rich->paste();
    }
}

void EditorPage::selectAll()
{
    if (auto *plain = qobject_cast<QPlainTextEdit *>(activeEditorWidget())) {
        plain->selectAll();
    } else if (auto *rich = qobject_cast<QTextEdit *>(activeEditorWidget())) {
        rich->selectAll();
    }
}

void EditorPage::refreshMarkdownPreview()
{
    m_markdownPreview->setHtml(renderMarkdown(m_markdownEditor->toPlainText()));
}

bool EditorPage::eventFilter(QObject *watched, QEvent *event)
{
    const bool isEditorSurface = watched == m_plainEditor || watched == m_textEditor || watched == m_markdownEditor || watched == m_markdownPreview;
    if (isEditorSurface && (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove)) {
        auto *dragEvent = static_cast<QDragMoveEvent *>(event);
        if (dragEvent->mimeData()->hasUrls() && !dragEvent->mimeData()->urls().isEmpty()
            && dragEvent->mimeData()->urls().first().isLocalFile()) {
            dragEvent->acceptProposedAction();
            return true;
        }
    }

    if (isEditorSurface && event->type() == QEvent::Drop) {
        auto *dropEvent = static_cast<QDropEvent *>(event);
        if (dropEvent->mimeData()->hasUrls() && !dropEvent->mimeData()->urls().isEmpty()
            && dropEvent->mimeData()->urls().first().isLocalFile()) {
            emit fileDropRequested(dropEvent->mimeData()->urls().first().toLocalFile());
            dropEvent->acceptProposedAction();
            return true;
        }
    }

    if ((watched == m_plainEditor || watched == m_textEditor || watched == m_markdownEditor || watched == m_markdownPreview)
        && event->type() == QEvent::Wheel) {
        auto *wheelEvent = static_cast<QWheelEvent *>(event);
        if (wheelEvent->modifiers().testFlag(Qt::ControlModifier)) {
            if (wheelEvent->angleDelta().y() > 0) {
                zoomIn();
            } else if (wheelEvent->angleDelta().y() < 0) {
                zoomOut();
            }
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

void EditorPage::emitCaretPosition()
{
    emit caretPositionChanged(currentLine(), currentColumn());
}

void EditorPage::transformSelectedMarkdownLines(const std::function<QString(const QString &)> &transform)
{
    if (!isMarkdownMode()) {
        return;
    }

    QTextCursor cursor = m_markdownEditor->textCursor();
    int start = cursor.selectionStart();
    int end = cursor.selectionEnd();
    cursor.beginEditBlock();
    cursor.setPosition(start);
    cursor.movePosition(QTextCursor::StartOfLine);
    const int anchor = cursor.position();

    while (cursor.position() <= end) {
        cursor.movePosition(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
        const QString updated = transform(cursor.selectedText());
        cursor.insertText(updated);
        end += updated.size();
        if (!cursor.movePosition(QTextCursor::NextBlock)) {
            break;
        }
    }

    cursor.endEditBlock();
    cursor.setPosition(anchor);
    m_markdownEditor->setTextCursor(cursor);
}

QString EditorPage::renderMarkdown(const QString &markdown) const
{
    QTextDocument document;
    document.setDefaultFont(editorFont());
    document.setDefaultStyleSheet(QString(R"(
        body { color:#d4d4d4; background:#1e1e1e; }
        h1, h2, h3, h4, h5, h6 { color:#ffffff; font-weight:600; margin:16px 0 8px 0; }
        p, li { line-height:1.6; }
        code { background:#252526; color:#ffd866; padding:2px 4px; border-radius:3px; }
        pre { background:#252526; color:#d4d4d4; padding:12px; border-radius:6px; }
        blockquote { color:#9cdcfe; border-left:3px solid #007acc; margin:12px 0; padding:4px 0 4px 12px; }
        table { border-collapse:collapse; margin:14px 0; width:100%%; }
        th, td { border:1px solid #3a3d41; padding:8px 10px; }
        th { background:#252526; color:#ffffff; }
        a { color:#4fc1ff; text-decoration:none; }
        hr { border:none; border-top:1px solid #3a3d41; margin:20px 0; }
        img { max-width:100%%; }
    )"));
    document.setMarkdown(markdown);

    return QString(R"(
        <html>
        <body style="font-family:'%1'; font-size:%2pt; color:#d4d4d4; background:#1e1e1e; padding:18px;">
            %3
        </body>
        </html>)").arg(editorFont().family()).arg(editorFont().pointSize()).arg(document.toHtml());
}

QWidget *EditorPage::activeEditorWidget() const
{
    if (currentKind() == DocumentKind::Markdown) {
        return m_markdownEditor;
    }
    if (currentKind() == DocumentKind::RichText) {
        return m_textEditor;
    }
    return m_plainEditor;
}

bool EditorPage::isMarkdownMode() const
{
    return currentKind() == DocumentKind::Markdown;
}

QTextDocument *EditorPage::activeDocument() const
{
    if (isMarkdownMode()) {
        return m_markdownEditor->document();
    }
    if (currentKind() == DocumentKind::RichText) {
        return m_textEditor->document();
    }
    return m_plainEditor->document();
}

QTextCursor EditorPage::activeCursor() const
{
    if (isMarkdownMode()) {
        return m_markdownEditor->textCursor();
    }
    if (currentKind() == DocumentKind::RichText) {
        return m_textEditor->textCursor();
    }
    return m_plainEditor->textCursor();
}

void EditorPage::setActiveCursor(const QTextCursor &cursor)
{
    if (isMarkdownMode()) {
        m_markdownEditor->setTextCursor(cursor);
    } else if (currentKind() == DocumentKind::RichText) {
        m_textEditor->setTextCursor(cursor);
    } else {
        m_plainEditor->setTextCursor(cursor);
    }
}

QTextDocument::FindFlags EditorPage::buildFindFlags(const SearchOptions &options) const
{
    QTextDocument::FindFlags flags;
    if (options.caseSensitive) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    if (options.wholeWord) {
        flags |= QTextDocument::FindWholeWords;
    }
    return flags;
}

QRegularExpression EditorPage::buildPattern(const QString &text, const SearchOptions &options) const
{
    QRegularExpression::PatternOptions patternOptions = QRegularExpression::NoPatternOption;
    if (!options.caseSensitive) {
        patternOptions |= QRegularExpression::CaseInsensitiveOption;
    }
    return QRegularExpression(text, patternOptions);
}

bool EditorPage::selectionMatches(const QString &selectedText, const QString &findTextValue, const SearchOptions &options) const
{
    if (options.useRegex) {
        const auto pattern = buildPattern(QString("^%1$").arg(findTextValue), options);
        return pattern.match(selectedText).hasMatch();
    }

    if (options.caseSensitive) {
        return selectedText == findTextValue;
    }
    return selectedText.compare(findTextValue, Qt::CaseInsensitive) == 0;
}

QList<QTextEdit::ExtraSelection> EditorPage::buildMatchSelections(const QString &findTextValue,
                                                                  const SearchOptions &options) const
{
    QList<QTextEdit::ExtraSelection> selections;
    if (findTextValue.isEmpty()) {
        return selections;
    }

    QTextCursor cursor(activeDocument());
    QTextCharFormat matchFormat;
    matchFormat.setBackground(QColor("#473800"));
    matchFormat.setForeground(QColor("#ffd866"));

    QTextCharFormat activeFormat;
    activeFormat.setBackground(QColor("#264f78"));
    activeFormat.setForeground(QColor("#ffffff"));

    const int activeStart = activeCursor().selectionStart();
    const int activeEnd = activeCursor().selectionEnd();

    while (true) {
        QTextCursor found;
        if (options.useRegex) {
            found = activeDocument()->find(buildPattern(findTextValue, options), cursor, buildFindFlags(options));
        } else {
            found = activeDocument()->find(findTextValue, cursor, buildFindFlags(options));
        }
        if (found.isNull()) {
            break;
        }

        QTextEdit::ExtraSelection selection;
        selection.cursor = found;
        selection.format = (found.selectionStart() == activeStart && found.selectionEnd() == activeEnd)
                               ? activeFormat
                               : matchFormat;
        selections.append(selection);
        cursor = found;
    }

    return selections;
}

void EditorPage::applyEditorFont()
{
    const QFont font = editorFont();
    m_plainEditor->setFont(font);
    m_textEditor->setFont(font);
    m_markdownEditor->setFont(font);
    m_markdownPreview->setFont(font);
}

void EditorPage::replaceSelectionText(const QString &text)
{
    if (!isMarkdownMode()) {
        return;
    }
    QTextCursor cursor = m_markdownEditor->textCursor();
    cursor.insertText(text);
    m_markdownEditor->setTextCursor(cursor);
}
