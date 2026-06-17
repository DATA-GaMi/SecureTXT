#pragma once

#include "Services/EncryptedDocumentService.h"

#include <QObject>

class McpController : public QObject {
    Q_OBJECT
public:
    struct Config {
        bool enabled = false;
        QString endpoint = "127.0.0.1:8080";
        QString launchCommand;
        int connectTimeoutMs = 1500;
    };

    explicit McpController(QObject *parent = nullptr);

    void setConfig(const Config &config);
    Config config() const;
    bool testConnection(QString &message) const;
    QStringList supportedOperations() const;
    DocumentData createDocumentTemplate(const QString &title, DocumentKind kind) const;
    QString detectFileType(const QString &filePath) const;
    QString readContent(const DocumentData &document) const;
    QStringList readContentLines(const DocumentData &document) const;
    QStringList searchInContent(const DocumentData &document, const QString &needle, Qt::CaseSensitivity caseSensitivity = Qt::CaseInsensitive) const;
    QString replaceInContent(const DocumentData &document,
                             const QString &needle,
                             const QString &replacement,
                             Qt::CaseSensitivity caseSensitivity = Qt::CaseInsensitive) const;
    bool decryptFile(const QString &filePath,
                     const QString &password,
                     const EncryptedDocumentService &service,
                     DocumentData &document,
                     QString &algorithm,
                     QString &error) const;
    bool encryptFile(const QString &filePath,
                     const DocumentData &document,
                     const QString &password,
                     const QString &algorithm,
                     const EncryptedDocumentService &service,
                     QString &error) const;

signals:
    void configChanged();

private:
    Config m_config;
};
