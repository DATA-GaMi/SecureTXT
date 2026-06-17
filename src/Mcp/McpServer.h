#pragma once

#include "Services/EncryptedDocumentService.h"

#include <QJsonObject>

class McpServer {
public:
    McpServer();

    QJsonObject initializeResponse() const;
    QJsonObject toolsListResponse() const;
    QJsonObject callTool(const QString &name, const QJsonObject &arguments) const;

private:
    static QString defaultPassword();
    static DocumentKind parseKind(const QString &value);
    static QString kindToString(DocumentKind kind);
    static QString makeTextResponse(const QString &text);
    static QJsonObject makeContentResult(const QJsonObject &payload);
    static QJsonObject makeErrorResult(const QString &message);
    static QString formatContent(const QString &content, const QString &action);

    EncryptedDocumentService m_documentService;
};
