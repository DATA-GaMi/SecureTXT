#include "Services/EncryptedDocumentService.h"

#include <QCryptographicHash>
#include <QDataStream>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>

namespace {
const QByteArray kMagic("STXT1", 5);
constexpr quint8 kFormatVersion = 2;
constexpr quint8 kAlgorithmAes256Cbc = 1;
constexpr quint8 kAlgorithmChaCha20 = 2;
constexpr quint8 kAlgorithmAes256Ctr = 3;
constexpr quint8 kAlgorithmChaCha20Poly1305 = 4;

struct FileHeader {
    quint8 version = kFormatVersion;
    quint8 algorithmId = kAlgorithmAes256Cbc;
    quint32 kdfIterations = 120000;
    QByteArray salt;
    QByteArray iv;
};

QString kindToString(DocumentKind kind)
{
    switch (kind) {
    case DocumentKind::PlainText:
        return "plain";
    case DocumentKind::RichText:
        return "rich";
    case DocumentKind::Markdown:
        return "markdown";
    }
    return "plain";
}

DocumentKind stringToKind(const QString &value)
{
    if (value == "rich") {
        return DocumentKind::RichText;
    }
    if (value == "markdown") {
        return DocumentKind::Markdown;
    }
    return DocumentKind::PlainText;
}

QByteArray randomBytes(int size)
{
    QByteArray bytes(size, Qt::Uninitialized);
    for (int i = 0; i < size; ++i) {
        bytes[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    }
    return bytes;
}

quint8 algorithmIdFromName(const QString &name)
{
    if (name == "AES-256-CBC") {
        return kAlgorithmAes256Cbc;
    }
    if (name == "ChaCha20") {
        return kAlgorithmChaCha20;
    }
    if (name == "AES-256-CTR") {
        return kAlgorithmAes256Ctr;
    }
    if (name == "ChaCha20-Poly1305") {
        return kAlgorithmChaCha20Poly1305;
    }
    return 0;
}

QString algorithmNameFromId(quint8 algorithmId)
{
    if (algorithmId == kAlgorithmAes256Cbc) {
        return "AES-256-CBC";
    }
    if (algorithmId == kAlgorithmChaCha20) {
        return "ChaCha20";
    }
    if (algorithmId == kAlgorithmAes256Ctr) {
        return "AES-256-CTR";
    }
    if (algorithmId == kAlgorithmChaCha20Poly1305) {
        return "ChaCha20-Poly1305";
    }
    return QString();
}

int ivSizeForAlgorithm(const QString &algorithm)
{
    if (algorithm == "ChaCha20-Poly1305") {
        return 12;
    }
    if (algorithm == "ChaCha20") {
        return 16;
    }
    return 16;
}

QByteArray buildEncryptedPayload(const DocumentData &document)
{
    QJsonObject payload;
    payload.insert("kind", kindToString(document.kind));
    payload.insert("title", document.title);
    payload.insert("content", document.content);
    payload.insert("hash", QString::fromLatin1(QCryptographicHash::hash(document.content.toUtf8(), QCryptographicHash::Sha256).toHex()));
    return QJsonDocument(payload).toJson(QJsonDocument::Compact);
}

bool parseEncryptedPayload(const QByteArray &payloadBytes, DocumentData &document, QString &error)
{
    const auto doc = QJsonDocument::fromJson(payloadBytes);
    if (!doc.isObject()) {
        error = "解密后的文档负载格式无效。";
        return false;
    }

    const QJsonObject payload = doc.object();
    document.title = payload.value("title").toString();
    document.kind = stringToKind(payload.value("kind").toString());
    document.content = payload.value("content").toString();
    return true;
}

bool readBinaryHeader(QDataStream &stream, FileHeader &header, QString &error)
{
    quint8 saltSize = 0;
    quint8 ivSize = 0;

    stream >> header.version;
    stream >> header.algorithmId;
    stream >> header.kdfIterations;
    stream >> saltSize;
    if (saltSize == 0) {
        error = "文件盐值无效。";
        return false;
    }
    header.salt.resize(saltSize);
    if (stream.readRawData(header.salt.data(), saltSize) != saltSize) {
        error = "读取盐值失败。";
        return false;
    }

    stream >> ivSize;
    if (ivSize == 0) {
        error = "文件 IV 无效。";
        return false;
    }
    header.iv.resize(ivSize);
    if (stream.readRawData(header.iv.data(), ivSize) != ivSize) {
        error = "读取 IV 失败。";
        return false;
    }

    if (header.version != kFormatVersion) {
        error = QString("不支持的加密文档版本：%1").arg(header.version);
        return false;
    }
    return true;
}
}

EncryptedDocumentService::EncryptedDocumentService() = default;

QStringList EncryptedDocumentService::supportedAlgorithms() const
{
    return m_registry.algorithms();
}

QString EncryptedDocumentService::suggestedExtension(DocumentKind kind) const
{
    return kind == DocumentKind::Markdown ? "demd" : "detxt";
}

bool EncryptedDocumentService::saveDocument(const QString &filePath,
                                            const DocumentData &document,
                                            const QString &password,
                                            const QString &algorithm,
                                            QString &error) const
{
    const ICryptoProvider *provider = m_registry.provider(algorithm);
    if (!provider) {
        error = "未找到指定加密算法提供器。";
        return false;
    }

    CryptoParams params;
    params.salt = randomBytes(16);
    params.iv = randomBytes(ivSizeForAlgorithm(algorithm));
    params.kdfIterations = 120000;

    const QByteArray payloadBytes = buildEncryptedPayload(document);
    QByteArray cipherText;
    if (!provider->encrypt(payloadBytes, password, params, cipherText, error)) {
        return false;
    }

    const quint8 algorithmId = algorithmIdFromName(algorithm);
    if (algorithmId == 0) {
        error = "未注册的算法标识。";
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        error = QString("无法写入文件：%1").arg(file.errorString());
        return false;
    }

    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_5_12);
    stream.writeRawData(kMagic.constData(), kMagic.size());
    stream << static_cast<quint8>(kFormatVersion);
    stream << algorithmId;
    stream << static_cast<quint32>(params.kdfIterations);
    stream << static_cast<quint8>(params.salt.size());
    stream.writeRawData(params.salt.constData(), params.salt.size());
    stream << static_cast<quint8>(params.iv.size());
    stream.writeRawData(params.iv.constData(), params.iv.size());
    stream.writeRawData(cipherText.constData(), cipherText.size());
    return file.error() == QFile::NoError;
}

bool EncryptedDocumentService::loadDocument(const QString &filePath,
                                            const QString &password,
                                            DocumentData &document,
                                            QString &algorithm,
                                            QString &error) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        error = QString("无法读取文件：%1").arg(file.errorString());
        return false;
    }

    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_5_12);

    QByteArray magic(kMagic.size(), Qt::Uninitialized);
    if (stream.readRawData(magic.data(), magic.size()) != magic.size() || magic != kMagic) {
        error = "文件头无效，不是 SecureTXT 加密文档。";
        return false;
    }

    FileHeader header;
    if (!readBinaryHeader(stream, header, error)) {
        return false;
    }

    algorithm = algorithmNameFromId(header.algorithmId);
    if (algorithm.isEmpty()) {
        error = "文件使用了当前版本不支持的算法标识。";
        return false;
    }
    const ICryptoProvider *provider = m_registry.provider(algorithm);
    if (!provider) {
        error = QString("当前程序不支持算法：%1").arg(algorithm);
        return false;
    }

    CryptoParams params;
    params.kdfIterations = static_cast<int>(header.kdfIterations);
    params.salt = header.salt;
    params.iv = header.iv;

    const QByteArray cipherText = file.readAll();
    QByteArray plainText;
    if (!provider->decrypt(cipherText, password, params, plainText, error)) {
        return false;
    }

    return parseEncryptedPayload(plainText, document, error);
}
