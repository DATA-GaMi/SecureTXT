#include "Mcp/McpServer.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>

namespace {
QJsonObject makeTool(const QString &name,
                     const QString &description,
                     const QJsonObject &properties,
                     const QJsonArray &required = {})
{
    QJsonObject schema;
    schema.insert("type", "object");
    schema.insert("properties", properties);
    if (!required.isEmpty()) {
        schema.insert("required", required);
    }

    QJsonObject tool;
    tool.insert("name", name);
    tool.insert("description", description);
    tool.insert("inputSchema", schema);
    return tool;
}

QJsonObject stringProperty(const QString &description)
{
    return QJsonObject{{"type", "string"}, {"description", description}};
}

QJsonObject boolProperty(const QString &description)
{
    return QJsonObject{{"type", "boolean"}, {"description", description}};
}
}

McpServer::McpServer() = default;

QJsonObject McpServer::initializeResponse() const
{
    return QJsonObject{
        {"protocolVersion", "2024-11-05"},
        {"capabilities", QJsonObject{
             {"tools", QJsonObject{{"listChanged", false}}}
         }},
        {"serverInfo", QJsonObject{
             {"name", "SecureTXT MCP"},
             {"version", "0.1.0"}
         }}
    };
}

QJsonObject McpServer::toolsListResponse() const
{
    QJsonArray tools;
    tools.append(makeTool(
        "securetxt_new_file",
        "Create a new SecureTXT document template.",
        QJsonObject{
            {"title", stringProperty("Document title.")},
            {"kind", stringProperty("Document type: plain, rich, or markdown.")}
        }));
    tools.append(makeTool(
        "securetxt_detect_file_type",
        "Detect SecureTXT file type from path or extension.",
        QJsonObject{{"filePath", stringProperty("Path to the file.")}},
        QJsonArray{"filePath"}));
    tools.append(makeTool(
        "securetxt_decrypt_read",
        "Decrypt and read an encrypted SecureTXT file.",
        QJsonObject{
            {"filePath", stringProperty("Path to the encrypted file.")},
            {"password", stringProperty("Optional custom password. If omitted, the built-in key is tried first.")}
        },
        QJsonArray{"filePath"}));
    tools.append(makeTool(
        "securetxt_encrypt_save",
        "Encrypt and save content as a SecureTXT file.",
        QJsonObject{
            {"filePath", stringProperty("Output file path.")},
            {"title", stringProperty("Document title.")},
            {"kind", stringProperty("Document type: plain, rich, or markdown.")},
            {"content", stringProperty("Document content.")},
            {"password", stringProperty("Optional custom password. If omitted, the built-in key is used.")},
            {"algorithm", stringProperty("Encryption algorithm to use.")}
        },
        QJsonArray{"filePath", "content"}));
    tools.append(makeTool(
        "securetxt_read_content",
        "Read the decrypted content of a SecureTXT file.",
        QJsonObject{
            {"filePath", stringProperty("Path to the encrypted file.")},
            {"password", stringProperty("Optional custom password.")}
        },
        QJsonArray{"filePath"}));
    tools.append(makeTool(
        "securetxt_read_lines",
        "Read decrypted content line by line.",
        QJsonObject{
            {"filePath", stringProperty("Path to the encrypted file.")},
            {"password", stringProperty("Optional custom password.")}
        },
        QJsonArray{"filePath"}));
    tools.append(makeTool(
        "securetxt_search",
        "Search decrypted content in an encrypted file.",
        QJsonObject{
            {"filePath", stringProperty("Path to the encrypted file.")},
            {"query", stringProperty("Search text.")},
            {"password", stringProperty("Optional custom password.")},
            {"caseSensitive", boolProperty("Whether matching is case-sensitive.")}
        },
        QJsonArray{"filePath", "query"}));
    tools.append(makeTool(
        "securetxt_replace",
        "Replace text inside an encrypted file. Can preview or write back.",
        QJsonObject{
            {"filePath", stringProperty("Path to the encrypted file.")},
            {"find", stringProperty("Text to find.")},
            {"replacement", stringProperty("Replacement text.")},
            {"password", stringProperty("Optional custom password.")},
            {"caseSensitive", boolProperty("Whether matching is case-sensitive.")},
            {"writeBack", boolProperty("Persist the replaced content back to the encrypted file.")},
            {"algorithm", stringProperty("Optional algorithm for rewrite; defaults to the original file algorithm.")}
        },
        QJsonArray{"filePath", "find", "replacement"}));
    tools.append(makeTool(
        "securetxt_format",
        "Apply a formatting action to provided content or an encrypted file.",
        QJsonObject{
            {"action", stringProperty("Format action such as bold, italic, heading1, quote, table, toc.")},
            {"content", stringProperty("Optional content to transform directly.")},
            {"filePath", stringProperty("Optional encrypted file path to load and format.")},
            {"password", stringProperty("Optional custom password.")},
            {"writeBack", boolProperty("Persist formatted content when filePath is used.")},
            {"algorithm", stringProperty("Optional algorithm for rewrite; defaults to the original file algorithm.")}
        },
        QJsonArray{"action"}));

    return QJsonObject{{"tools", tools}};
}

QJsonObject McpServer::callTool(const QString &name, const QJsonObject &arguments) const
{
    if (name == "securetxt_new_file") {
        const DocumentKind kind = parseKind(arguments.value("kind").toString());
        const QString title = arguments.value("title").toString("untitled");
        return makeContentResult(QJsonObject{
            {"title", title},
            {"kind", kindToString(kind)},
            {"content", ""}
        });
    }

    if (name == "securetxt_detect_file_type") {
        const QString filePath = arguments.value("filePath").toString().trimmed();
        if (filePath.isEmpty()) {
            return makeErrorResult("filePath is required.");
        }
        const QString suffix = QFileInfo(filePath).suffix().toLower();
        QString detected = "unknown";
        if (suffix == "demd" || suffix == "md") {
            detected = "markdown";
        } else if (suffix == "detxt" || suffix == "txt") {
            detected = "plain";
        } else if (suffix == "html" || suffix == "htm") {
            detected = "rich";
        }
        return makeContentResult(QJsonObject{{"filePath", filePath}, {"kind", detected}});
    }

    auto loadDocument = [this, &arguments](DocumentData &document, QString &algorithm, QString &error) -> bool {
        const QString filePath = arguments.value("filePath").toString().trimmed();
        if (filePath.isEmpty()) {
            error = "filePath is required.";
            return false;
        }

        QString password = arguments.value("password").toString().trimmed();
        if (password.isEmpty()) {
            password = defaultPassword();
            if (m_documentService.loadDocument(filePath, password, document, algorithm, error)) {
                return true;
            }
            error = QString("Built-in key failed. %1").arg(error);
            return false;
        }

        return m_documentService.loadDocument(filePath, password, document, algorithm, error);
    };

    if (name == "securetxt_decrypt_read" || name == "securetxt_read_content" || name == "securetxt_read_lines") {
        DocumentData document;
        QString algorithm;
        QString error;
        if (!loadDocument(document, algorithm, error)) {
            return makeErrorResult(error);
        }

        if (name == "securetxt_read_content") {
            return makeContentResult(QJsonObject{
                {"title", document.title},
                {"kind", kindToString(document.kind)},
                {"algorithm", algorithm},
                {"content", document.content}
            });
        }

        if (name == "securetxt_read_lines") {
            const QStringList lines = document.content.split('\n');
            QJsonArray items;
            for (int i = 0; i < lines.size(); ++i) {
                items.append(QJsonObject{{"line", i + 1}, {"text", lines.at(i)}});
            }
            return makeContentResult(QJsonObject{
                {"title", document.title},
                {"kind", kindToString(document.kind)},
                {"algorithm", algorithm},
                {"lines", items}
            });
        }

        return makeContentResult(QJsonObject{
            {"title", document.title},
            {"kind", kindToString(document.kind)},
            {"algorithm", algorithm},
            {"content", document.content}
        });
    }

    if (name == "securetxt_encrypt_save") {
        const QString filePath = arguments.value("filePath").toString().trimmed();
        if (filePath.isEmpty()) {
            return makeErrorResult("filePath is required.");
        }

        DocumentData document;
        document.title = arguments.value("title").toString(QFileInfo(filePath).completeBaseName());
        document.kind = parseKind(arguments.value("kind").toString());
        document.content = arguments.value("content").toString();

        const QString password = arguments.value("password").toString().trimmed().isEmpty()
                                     ? defaultPassword()
                                     : arguments.value("password").toString().trimmed();
        const QString algorithm = arguments.value("algorithm").toString().trimmed().isEmpty()
                                      ? QStringLiteral("AES-256-CBC")
                                      : arguments.value("algorithm").toString().trimmed();

        QString error;
        if (!m_documentService.saveDocument(filePath, document, password, algorithm, error)) {
            return makeErrorResult(error);
        }

        return makeContentResult(QJsonObject{
            {"filePath", filePath},
            {"title", document.title},
            {"kind", kindToString(document.kind)},
            {"algorithm", algorithm}
        });
    }

    if (name == "securetxt_search") {
        DocumentData document;
        QString algorithm;
        QString error;
        if (!loadDocument(document, algorithm, error)) {
            return makeErrorResult(error);
        }

        const QString query = arguments.value("query").toString();
        if (query.isEmpty()) {
            return makeErrorResult("query is required.");
        }

        const Qt::CaseSensitivity cs = arguments.value("caseSensitive").toBool(false) ? Qt::CaseSensitive
                                                                                       : Qt::CaseInsensitive;
        const QStringList lines = document.content.split('\n');
        QJsonArray matches;
        for (int i = 0; i < lines.size(); ++i) {
            if (lines.at(i).contains(query, cs)) {
                matches.append(QJsonObject{{"line", i + 1}, {"text", lines.at(i)}});
            }
        }

        return makeContentResult(QJsonObject{
            {"algorithm", algorithm},
            {"matchCount", matches.size()},
            {"matches", matches}
        });
    }

    if (name == "securetxt_replace") {
        DocumentData document;
        QString originalAlgorithm;
        QString error;
        if (!loadDocument(document, originalAlgorithm, error)) {
            return makeErrorResult(error);
        }

        const QString filePath = arguments.value("filePath").toString().trimmed();
        const QString find = arguments.value("find").toString();
        const QString replacement = arguments.value("replacement").toString();
        if (find.isEmpty()) {
            return makeErrorResult("find is required.");
        }

        QString updated = document.content;
        const Qt::CaseSensitivity cs = arguments.value("caseSensitive").toBool(false) ? Qt::CaseSensitive
                                                                                       : Qt::CaseInsensitive;
        const int count = updated.count(find, cs);
        updated.replace(find, replacement, cs);

        if (arguments.value("writeBack").toBool(false)) {
            document.content = updated;
            const QString password = arguments.value("password").toString().trimmed().isEmpty()
                                         ? defaultPassword()
                                         : arguments.value("password").toString().trimmed();
            const QString algorithm = arguments.value("algorithm").toString().trimmed().isEmpty()
                                          ? originalAlgorithm
                                          : arguments.value("algorithm").toString().trimmed();
            if (!m_documentService.saveDocument(filePath, document, password, algorithm, error)) {
                return makeErrorResult(error);
            }
            return makeContentResult(QJsonObject{
                {"filePath", filePath},
                {"replacedCount", count},
                {"algorithm", algorithm},
                {"written", true}
            });
        }

        return makeContentResult(QJsonObject{
            {"replacedCount", count},
            {"algorithm", originalAlgorithm},
            {"written", false},
            {"content", updated}
        });
    }

    if (name == "securetxt_format") {
        QString content = arguments.value("content").toString();
        QString originalAlgorithm = arguments.value("algorithm").toString();
        DocumentData document;
        QString error;

        const QString filePath = arguments.value("filePath").toString().trimmed();
        if (content.isEmpty() && !filePath.isEmpty()) {
            if (!loadDocument(document, originalAlgorithm, error)) {
                return makeErrorResult(error);
            }
            content = document.content;
        }

        if (content.isEmpty()) {
            return makeErrorResult("content or filePath is required.");
        }

        const QString action = arguments.value("action").toString().trimmed();
        if (action.isEmpty()) {
            return makeErrorResult("action is required.");
        }

        const QString formatted = formatContent(content, action);
        if (formatted == content) {
            return makeContentResult(QJsonObject{
                {"action", action},
                {"changed", false},
                {"content", formatted}
            });
        }

        if (!filePath.isEmpty() && arguments.value("writeBack").toBool(false)) {
            if (document.title.isEmpty()) {
                document.title = QFileInfo(filePath).completeBaseName();
            }
            document.content = formatted;
            const QString password = arguments.value("password").toString().trimmed().isEmpty()
                                         ? defaultPassword()
                                         : arguments.value("password").toString().trimmed();
            const QString algorithm = arguments.value("algorithm").toString().trimmed().isEmpty()
                                          ? originalAlgorithm
                                          : arguments.value("algorithm").toString().trimmed();
            if (!m_documentService.saveDocument(filePath, document, password, algorithm, error)) {
                return makeErrorResult(error);
            }

            return makeContentResult(QJsonObject{
                {"action", action},
                {"changed", true},
                {"written", true},
                {"filePath", filePath},
                {"algorithm", algorithm},
                {"content", formatted}
            });
        }

        return makeContentResult(QJsonObject{
            {"action", action},
            {"changed", true},
            {"written", false},
            {"content", formatted}
        });
    }

    return makeErrorResult(QString("Unknown tool: %1").arg(name));
}

QString McpServer::defaultPassword()
{
    return QStringLiteral("Secure@_TXT");
}

DocumentKind McpServer::parseKind(const QString &value)
{
    const QString normalized = value.trimmed().toLower();
    if (normalized == "markdown" || normalized == "md" || normalized == "demd") {
        return DocumentKind::Markdown;
    }
    if (normalized == "rich" || normalized == "html") {
        return DocumentKind::RichText;
    }
    return DocumentKind::PlainText;
}

QString McpServer::kindToString(DocumentKind kind)
{
    switch (kind) {
    case DocumentKind::Markdown:
        return "markdown";
    case DocumentKind::RichText:
        return "rich";
    case DocumentKind::PlainText:
    default:
        return "plain";
    }
}

QString McpServer::makeTextResponse(const QString &text)
{
    return text;
}

QJsonObject McpServer::makeContentResult(const QJsonObject &payload)
{
    return QJsonObject{
        {"content", QJsonArray{
             QJsonObject{{"type", "text"}, {"text", makeTextResponse(QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Indented)))}
             }
         }},
        {"structuredContent", payload},
        {"isError", false}
    };
}

QJsonObject McpServer::makeErrorResult(const QString &message)
{
    return QJsonObject{
        {"content", QJsonArray{
             QJsonObject{{"type", "text"}, {"text", message}}
         }},
        {"isError", true}
    };
}

QString McpServer::formatContent(const QString &content, const QString &action)
{
    const QString normalized = action.trimmed().toLower();
    if (normalized == "bold" || normalized == "加粗") {
        return QString("**%1**").arg(content);
    }
    if (normalized == "italic" || normalized == "斜体") {
        return QString("*%1*").arg(content);
    }
    if (normalized == "underline" || normalized == "下划线") {
        return QString("<u>%1</u>").arg(content);
    }
    if (normalized == "heading1" || normalized == "标题 1") {
        return "# " + content;
    }
    if (normalized == "heading2" || normalized == "标题 2") {
        return "## " + content;
    }
    if (normalized == "heading3" || normalized == "标题 3") {
        return "### " + content;
    }
    if (normalized == "heading4" || normalized == "标题 4") {
        return "#### " + content;
    }
    if (normalized == "heading5" || normalized == "标题 5") {
        return "##### " + content;
    }
    if (normalized == "heading6" || normalized == "标题 6") {
        return "###### " + content;
    }
    if (normalized == "quote" || normalized == "引用") {
        QString prefixed = content;
        prefixed.replace('\n', "\n> ");
        return "> " + prefixed;
    }
    if (normalized == "bullet" || normalized == "无序列表") {
        QString listed = content;
        listed.replace('\n', "\n- ");
        return "- " + listed;
    }
    if (normalized == "ordered" || normalized == "有序列表") {
        const QStringList lines = content.split('\n');
        QStringList numbered;
        for (int i = 0; i < lines.size(); ++i) {
            numbered << QString("%1. %2").arg(i + 1).arg(lines.at(i));
        }
        return numbered.join('\n');
    }
    if (normalized == "task" || normalized == "任务列表") {
        QString tasks = content;
        tasks.replace('\n', "\n- [ ] ");
        return "- [ ] " + tasks;
    }
    if (normalized == "link" || normalized == "链接") {
        return QString("[%1](https://)").arg(content);
    }
    if (normalized == "code" || normalized == "行内代码") {
        return QString("`%1`").arg(content);
    }
    if (normalized == "codeblock" || normalized == "代码块") {
        return QString("```\n%1\n```").arg(content);
    }
    if (normalized == "highlight" || normalized == "高亮") {
        return QString("==%1==").arg(content);
    }
    if (normalized == "superscript" || normalized == "上标") {
        return QString("<sup>%1</sup>").arg(content);
    }
    if (normalized == "subscript" || normalized == "下标") {
        return QString("<sub>%1</sub>").arg(content);
    }
    if (normalized == "comment" || normalized == "注释") {
        return QString("<!-- %1 -->").arg(content);
    }
    if (normalized == "formula" || normalized == "公式块") {
        return QString("$$\n%1\n$$").arg(content);
    }
    if (normalized == "strikethrough" || normalized == "删除线") {
        return QString("~~%1~~").arg(content);
    }
    if (normalized == "rule" || normalized == "分割线") {
        return content + "\n\n---\n";
    }
    if (normalized == "table" || normalized == "表格") {
        return "| 列 1 | 列 2 | 列 3 |\n| --- | --- | --- |\n| 内容 | 内容 | 内容 |\n";
    }
    if (normalized == "footnote" || normalized == "脚注") {
        return content + "[^note]\n\n[^note]: ";
    }
    if (normalized == "toc" || normalized == "内容目录") {
        return "[TOC]\n\n" + content;
    }
    if (normalized == "frontmatter" || normalized == "yaml front matter") {
        return QString("---\ntitle: document\n---\n\n%1").arg(content);
    }
    return content;
}
