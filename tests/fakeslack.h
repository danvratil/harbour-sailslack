#ifndef FAKESLACK_H
#define FAKESLACK_H

#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

// A local HTTP server with fixed answers in place of slack.com
class FakeSlack : public QTcpServer {
    Q_OBJECT

public:
    struct Request {
        QString path;
        QByteArray headers;
        QByteArray body;
    };

    // The answer for each path; other paths get status 404
    QHash<QString, QJsonObject> answers;
    QList<Request> requests;

    explicit FakeSlack(QObject* parent = nullptr)
        : QTcpServer(parent)
    {
        connect(this, &QTcpServer::newConnection, this, &FakeSlack::acceptConnection);
        listen(QHostAddress::LocalHost);
    }

    QString url() const { return QString("http://127.0.0.1:%1/").arg(serverPort()); }

private:
    void acceptConnection()
    {
        QTcpSocket* socket = nextPendingConnection();
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { readRequest(socket); });
    }

    void readRequest(QTcpSocket* socket)
    {
        const QByteArray data = socket->peek(socket->bytesAvailable());
        const int headersEnd = data.indexOf("\r\n\r\n");
        if (headersEnd < 0)
            return;

        int length = 0;
        const QByteArray headers = data.left(headersEnd);
        for (const QByteArray& line : headers.split('\n')) {
            if (line.toLower().startsWith("content-length:"))
                length = line.mid(line.indexOf(':') + 1).trimmed().toInt();
        }
        if (data.size() < headersEnd + 4 + length)
            return;
        socket->readAll();

        const QString path = QUrl(QString::fromUtf8(headers.split(' ').value(1))).path();
        requests.append({ path, headers, data.mid(headersEnd + 4, length) });

        const QByteArray answer = QJsonDocument(answers.value(path)).toJson(QJsonDocument::Compact);
        socket->write(answers.contains(path) ? "HTTP/1.1 200 OK\r\n" : "HTTP/1.1 404 Not Found\r\n");
        socket->write("Connection: close\r\nContent-Length: " + QByteArray::number(answer.size()) + "\r\n\r\n" + answer);
        socket->disconnectFromHost();
    }
};

#endif
