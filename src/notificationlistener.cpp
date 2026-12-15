#include "notificationlistener.h"
#include "sailslack_adaptor.h"

#include <QDebug>
#include <QRegularExpression>

NotificationListener::NotificationListener(QObject *root, QObject *parent)
    : QObject(parent)
    , root(root) {

#ifndef UUITK_EDITION // a confined app can't own this name, it gets the URL of the notification
    new SailslackAdaptor(this);
    QDBusConnection connection = QDBusConnection::sessionBus();
    if (!connection.registerObject("/", this)) {
        qWarning() << "Failed to register on DBus:" << connection.lastError().message();
        return;
    }
    if (!connection.registerService("harbour.sailslack")) {
        qWarning() << "Failed to register DBus service:" << connection.lastError().message();
        return;
    }
    qDebug() << "NotificationListener set up";
#endif
}

QString NotificationListener::channelUrl(const QString& teamId, const QString& channelId)
{
    return QString("sailslack://channel/%1/%2").arg(teamId, channelId);
}

void NotificationListener::openUrl(const QString& url)
{
    // Any app can open a URL, so accept nothing but the two ids
    static const QRegularExpression expression("^sailslack://channel/([A-Za-z0-9-]+)/([A-Za-z0-9]+)$");
    const QRegularExpressionMatch match = expression.match(url);
    if (!match.hasMatch()) {
        qWarning() << "Unknown URL:" << url;
        return;
    }
    activate(match.captured(1), match.captured(2));
}

void NotificationListener::activate(const QString &teamId, const QString &channelId) {
    qDebug() << "Activate notification received" << teamId << channelId;

    QMetaObject::invokeMethod(root, "activateChannel",
                              Q_ARG(QVariant, QVariant(teamId)),
                              Q_ARG(QVariant, QVariant(channelId)));
}
