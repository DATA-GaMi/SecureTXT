#include "Mcp/McpServer.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>

#include <iostream>
#include <string>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {
std::string readHeaderLine(std::istream &input)
{
    std::string line;
    std::getline(input, line);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

bool readMessage(std::istream &input, QByteArray &payload)
{
    std::string line;
    int contentLength = -1;
    while (input.good()) {
        line = readHeaderLine(input);
        if (line.empty()) {
            break;
        }
        const std::string prefix = "Content-Length:";
        if (line.rfind(prefix, 0) == 0) {
            contentLength = std::stoi(line.substr(prefix.size()));
        }
    }

    if (contentLength <= 0) {
        return false;
    }

    payload.resize(contentLength);
    input.read(payload.data(), contentLength);
    return input.good() || input.gcount() == contentLength;
}

void writeMessage(const QJsonObject &object)
{
    const QByteArray payload = QJsonDocument(object).toJson(QJsonDocument::Compact);
    std::cout << "Content-Length: " << payload.size() << "\r\n\r\n";
    std::cout.write(payload.constData(), payload.size());
    std::cout.flush();
}

QJsonObject makeResponse(const QJsonValue &id, const QJsonObject &result)
{
    return QJsonObject{
        {"jsonrpc", "2.0"},
        {"id", id},
        {"result", result}
    };
}

QJsonObject makeError(const QJsonValue &id, int code, const QString &message)
{
    return QJsonObject{
        {"jsonrpc", "2.0"},
        {"id", id},
        {"error", QJsonObject{
             {"code", code},
             {"message", message}
         }}
    };
}

QJsonObject handleRequest(const QJsonObject &request, McpServer &server)
{
    const QString method = request.value("method").toString();
    const QJsonObject params = request.value("params").toObject();
    const QJsonValue id = request.value("id");
    const bool expectsResponse = !id.isUndefined();

    if (method == "notifications/initialized") {
        return QJsonObject{};
    }

    if (method == "initialize") {
        return expectsResponse ? makeResponse(id, server.initializeResponse()) : QJsonObject{};
    }

    if (method == "tools/list") {
        return expectsResponse ? makeResponse(id, server.toolsListResponse()) : QJsonObject{};
    }

    if (method == "tools/call") {
        const QString name = params.value("name").toString();
        const QJsonObject arguments = params.value("arguments").toObject();
        const QJsonObject result = server.callTool(name, arguments);
        return expectsResponse ? makeResponse(id, result) : QJsonObject{};
    }

    if (method == "ping") {
        return expectsResponse ? makeResponse(id, QJsonObject{}) : QJsonObject{};
    }

    return expectsResponse ? makeError(id, -32601, QString("Method not found: %1").arg(method)) : QJsonObject{};
}

QByteArray makeHttpResponse(const QByteArray &body,
                            const QByteArray &contentType = "application/json; charset=utf-8",
                            int statusCode = 200,
                            const QByteArray &statusText = "OK")
{
    QByteArray response;
    response += "HTTP/1.1 " + QByteArray::number(statusCode) + " " + statusText + "\r\n";
    response += "Content-Type: " + contentType + "\r\n";
    response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    response += "Connection: close\r\n\r\n";
    response += body;
    return response;
}

QByteArray jsonHttpResponse(const QJsonObject &object, int statusCode = 200, const QByteArray &statusText = "OK")
{
    return makeHttpResponse(QJsonDocument(object).toJson(QJsonDocument::Compact),
                            "application/json; charset=utf-8",
                            statusCode,
                            statusText);
}
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("SecureTxtMcpServer");
    QCoreApplication::setApplicationVersion("0.1.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("SecureTXT MCP Server");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption stdioOption(QStringList() << "stdio", "Run MCP over stdio.");
    QCommandLineOption httpOption(QStringList() << "http", "Run MCP over HTTP.");
    QCommandLineOption hostOption(QStringList() << "host", "HTTP bind address.", "host", "127.0.0.1");
    QCommandLineOption portOption(QStringList() << "port", "HTTP bind port.", "port", "8765");

    parser.addOption(stdioOption);
    parser.addOption(httpOption);
    parser.addOption(hostOption);
    parser.addOption(portOption);
    parser.process(app);

#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    McpServer server;

    const bool useHttp = parser.isSet(httpOption);
    if (!useHttp) {
        while (true) {
            QByteArray payload;
            if (!readMessage(std::cin, payload)) {
                break;
            }

            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                writeMessage(makeError(QJsonValue(), -32700, "Parse error"));
                continue;
            }

            const QJsonObject response = handleRequest(document.object(), server);
            if (!response.isEmpty()) {
                writeMessage(response);
            }
        }
        return 0;
    }

    bool ok = false;
    const quint16 port = static_cast<quint16>(parser.value(portOption).toUShort(&ok));
    if (!ok || port == 0) {
        std::cerr << "Invalid port" << std::endl;
        return 1;
    }

    QHostAddress address(parser.value(hostOption));
    if (address.isNull()) {
        std::cerr << "Invalid host" << std::endl;
        return 1;
    }

    QTcpServer httpServer;
    QObject::connect(&httpServer, &QTcpServer::newConnection, [&httpServer, &server]() {
        while (QTcpSocket *socket = httpServer.nextPendingConnection()) {
            QObject::connect(socket, &QTcpSocket::readyRead, [socket, &server]() {
                const QByteArray requestData = socket->readAll();
                const int headerEnd = requestData.indexOf("\r\n\r\n");
                if (headerEnd < 0) {
                    return;
                }

                const QByteArray headerBytes = requestData.left(headerEnd);
                const QList<QByteArray> headerLines = headerBytes.split('\n');
                if (headerLines.isEmpty()) {
                    socket->write(makeHttpResponse("Bad Request", "text/plain; charset=utf-8", 400, "Bad Request"));
                    socket->disconnectFromHost();
                    return;
                }

                const QByteArray requestLine = headerLines.first().trimmed();
                const QList<QByteArray> requestParts = requestLine.split(' ');
                if (requestParts.size() < 2) {
                    socket->write(makeHttpResponse("Bad Request", "text/plain; charset=utf-8", 400, "Bad Request"));
                    socket->disconnectFromHost();
                    return;
                }

                const QByteArray method = requestParts.at(0);
                const QByteArray path = requestParts.at(1);

                if (method == "GET" && path == "/health") {
                    socket->write(jsonHttpResponse(QJsonObject{
                        {"ok", true},
                        {"server", "SecureTXT MCP"},
                        {"transport", "http"}
                    }));
                    socket->disconnectFromHost();
                    return;
                }

                if (method == "GET" && path == "/tools") {
                    socket->write(jsonHttpResponse(server.toolsListResponse()));
                    socket->disconnectFromHost();
                    return;
                }

                if (method != "POST" || (path != "/mcp" && path != "/")) {
                    socket->write(makeHttpResponse("Not Found", "text/plain; charset=utf-8", 404, "Not Found"));
                    socket->disconnectFromHost();
                    return;
                }

                const QByteArray body = requestData.mid(headerEnd + 4);
                QJsonParseError parseError;
                const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
                if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                    socket->write(jsonHttpResponse(makeError(QJsonValue(), -32700, "Parse error"), 400, "Bad Request"));
                    socket->disconnectFromHost();
                    return;
                }

                const QJsonObject response = handleRequest(document.object(), server);
                if (response.isEmpty()) {
                    socket->write(makeHttpResponse(QByteArray(), "application/json; charset=utf-8", 202, "Accepted"));
                } else {
                    socket->write(jsonHttpResponse(response));
                }
                socket->disconnectFromHost();
            });

            QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        }
    });

    if (!httpServer.listen(address, port)) {
        std::cerr << "Failed to start HTTP server: "
                  << httpServer.errorString().toStdString() << std::endl;
        return 1;
    }

    std::cout << "SecureTXT MCP HTTP server listening on "
              << address.toString().toStdString() << ":" << port << std::endl;
    return app.exec();
}
