#ifndef NOTIFICATIONLISTENER_H
#define NOTIFICATIONLISTENER_H

#include <QObject>

class NotificationListener : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "harbour.sailslack")
public:
     explicit NotificationListener(QObject *root, QObject *parent = 0);

public slots:
     void activate(const QString &teamId, const QString &channelId);

private:
     QObject *root;
};

#endif // NOTIFICATIONLISTENER_H
