#pragma once

#include "Crypto/CryptoProviderRegistry.h"

#include <QString>

enum class DocumentKind {
    PlainText,
    RichText,
    Markdown
};

struct DocumentData {
    QString title;
    DocumentKind kind = DocumentKind::PlainText;
    QString content;
};

class EncryptedDocumentService {
public:
    EncryptedDocumentService();

    QStringList supportedAlgorithms() const;
    QString suggestedExtension(DocumentKind kind) const;
    bool saveDocument(const QString &filePath,
                      const DocumentData &document,
                      const QString &password,
                      const QString &algorithm,
                      QString &error) const;
    bool loadDocument(const QString &filePath,
                      const QString &password,
                      DocumentData &document,
                      QString &algorithm,
                      QString &error) const;

private:
    CryptoProviderRegistry m_registry;
};
