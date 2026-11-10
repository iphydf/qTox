/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "src/qml/backend.h"
#include "src/qml/remotehost.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDebug>
#include <QLocalServer>
#include <QUrl>

#include <cstdlib>

namespace {
void removeStaleLocalSocket(const QUrl& url)
{
    if (url.scheme() == QStringLiteral("local") && !url.path().isEmpty()) {
        QLocalServer::removeServer(url.path());
    }
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("qTox"));

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption socketOpt{
        QStringLiteral("socket"),
        QStringLiteral("Qt Remote Objects URL on which to expose ToxService."),
        QStringLiteral("url"),
    };
    const QCommandLineOption hostOpt{
        QStringLiteral("host"),
        QStringLiteral("Qt Remote Objects URL of the PlatformHost."),
        QStringLiteral("url"),
    };
    const QCommandLineOption settingsOpt{
        QStringLiteral("settings-dir"),
        QStringLiteral("Optional settings directory (portable mode)."),
        QStringLiteral("dir"),
    };
    parser.addOption(socketOpt);
    parser.addOption(hostOpt);
    parser.addOption(settingsOpt);
    parser.process(app);

    const QUrl serviceUrl{parser.value(socketOpt)};
    const QUrl hostUrl{parser.value(hostOpt)};
    if (!serviceUrl.isValid() || !hostUrl.isValid()) {
        qCritical() << "Both --socket and --host URLs are required.";
        return EXIT_FAILURE;
    }

    Q_INIT_RESOURCE(translations);

    RemoteHost remoteHost{hostUrl};
    if (!remoteHost.waitForReady(10000)) {
        qCritical() << "Couldn't connect to PlatformHost at" << hostUrl;
        return EXIT_FAILURE;
    }
    QObject::connect(&remoteHost, &RemoteHost::disconnected, &app, [] {
        qWarning() << "PlatformHost disconnected, exiting.";
        QCoreApplication::quit();
    });

    removeStaleLocalSocket(serviceUrl);
    const Backend backend{serviceUrl, remoteHost.notifier(), parser.value(settingsOpt)};
    if (!backend.isListening()) {
        return EXIT_FAILURE;
    }

    qInfo() << "Tox service listening at" << serviceUrl;
    return QCoreApplication::exec();
}
