#ifndef QMLSETUP_H
#define QMLSETUP_H

class QQmlEngine;

// Registers the harbour.sailslack QML types and sets the context properties the pages use.
// The app and the page tests call it.
void setupQml(QQmlEngine* engine);

#endif // QMLSETUP_H
