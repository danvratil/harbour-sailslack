#ifndef NOTIFICATIONLISTENER_H
#define NOTIFICATIONLISTENER_H

#include <QObject>

// The D-Bus service with the method "activate"; a Flatpak app may only own the name of its id
#ifdef APP_ID
#define ACTIVATE_SERVICE APP_ID
#else
#define ACTIVATE_SERVICE "harbour.sailslack"
#endif

class NotificationListener : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "harbour.sailslack")
public:
    // The URL of a notification on Ubuntu Touch, see click/harbour-sailslack.url-dispatcher
    static QString channelUrl(const QString& teamId, const QString& channelId);
    Q_INVOKABLE void openUrl(const QString& url);

    explicit NotificationListener(QObject* root, QObject* parent = 0);

public slots:
     void activate(const QString &teamId, const QString &channelId);

private:
     QObject *root;
};

#endif // NOTIFICATIONLISTENER_H
