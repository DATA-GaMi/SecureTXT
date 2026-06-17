#include "Mcp/McpController.h"

#include <QTcpSocket>
#include <QFileInfo>

McpController::McpController(QObject *parent)
    : QObject(parent)
{
}

void McpController::setConfig(const Config &config)
{
    m_config = config;
    emit configChanged();
}

McpController::Config McpController::config() const
{
    return m_config;
}

bool McpController::testConnection(QString &message) const
{
    if (!m_config.enabled) {
        message = "MCP 当前未启用。";
        return false;
    }

    const QStringList hostPort = m_config.endpoint.split(':');
    if (hostPort.size() != 2) {
        message = "MCP 地址格式应为 host:port。";
        return false;
    }

    bool ok = false;
    const int port = hostPort.at(1).toInt(&ok);
    if (!ok) {
        message = "MCP 端口无效。";
        return false;
    }

    QTcpSocket socket;
    socket.connectToHost(hostPort.at(0), static_cast<quint16>(port));
    const bool connected = socket.waitForConnected(m_config.connectTimeoutMs);
    if (!connected) {
        message = QString("MCP 连接失败：%1").arg(socket.errorString());
        return false;
    }

    socket.disconnectFromHost();
    message = "MCP 连接成功，接口预留已就绪。";
    return true;
}

QStringList McpController::supportedOperations() const
{
    return {
        "新建文件",
        "文件类型识别",
        "文件解密读取",
        "文件加密保存",
        "读取文件内容",
        "按行读取文件内容",
        "文档搜索",
        "文档替换",
        "文档格式操作"
    };
}

DocumentData McpController::createDocumentTemplate(const QString &title, DocumentKind kind) const
{
    DocumentData document;
    document.title = title;
    document.kind = kind;
    return document;
}

QString McpController::detectFileType(const QString &filePath) const
{
    const QString suffix = QFileInfo(filePath).suffix().toLower();
    if (suffix == "demd" || suffix == "md") {
        return "markdown";
    }
    if (suffix == "detxt" || suffix == "txt") {
        return "text";
    }
    if (suffix == "html" || suffix == "htm") {
        return "rich";
    }
    return "unknown";
}

QString McpController::readContent(const DocumentData &document) const
{
    return document.content;
}

QStringList McpController::readContentLines(const DocumentData &document) const
{
    return document.content.split('\n');
}

QStringList McpController::searchInContent(const DocumentData &document,
                                           const QString &needle,
                                           Qt::CaseSensitivity caseSensitivity) const
{
    QStringList matches;
    if (needle.isEmpty()) {
        return matches;
    }

    const QStringList lines = document.content.split('\n');
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).contains(needle, caseSensitivity)) {
            matches.append(QString("%1: %2").arg(i + 1).arg(lines.at(i)));
        }
    }
    return matches;
}

QString McpController::replaceInContent(const DocumentData &document,
                                        const QString &needle,
                                        const QString &replacement,
                                        Qt::CaseSensitivity caseSensitivity) const
{
    if (needle.isEmpty()) {
        return document.content;
    }

    QString result = document.content;
    result.replace(needle, replacement, caseSensitivity);
    return result;
}

bool McpController::decryptFile(const QString &filePath,
                                const QString &password,
                                const EncryptedDocumentService &service,
                                DocumentData &document,
                                QString &algorithm,
                                QString &error) const
{
    return service.loadDocument(filePath, password, document, algorithm, error);
}

bool McpController::encryptFile(const QString &filePath,
                                const DocumentData &document,
                                const QString &password,
                                const QString &algorithm,
                                const EncryptedDocumentService &service,
                                QString &error) const
{
    return service.saveDocument(filePath, document, password, algorithm, error);
}
