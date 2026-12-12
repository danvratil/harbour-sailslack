#include "notificationlistener.h"
#include "sailslack_adaptor.h"

#include <QDebug>

NotificationListener::NotificationListener(QObject *root, QObject *parent)
    : QObject(parent)
    , root(root) {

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
}

void NotificationListener::activate(const QString &teamId, const QString &channelId) {
    qDebug() << "Activate notification received" << teamId << channelId;

    QMetaObject::invokeMethod(root, "activateChannel",
                              Q_ARG(QVariant, QVariant(teamId)),
                              Q_ARG(QVariant, QVariant(channelId)));
}
