/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "src/platform/androidintents.h"
#include "src/platform/androidnotifier.h"
#include "src/qml/avatarprovider.h"
#include "src/qml/backend.h"
#include "src/qml/callvideoprovider.h"
#include "src/qml/platformhost.h"
#include "src/qml/previewprovider.h"
#include "src/qml/qmlapp.h"
#include "src/qml/qrprovider.h"
#include "src/qml/systeminsetsforeign.h"
#include "src/qml/toxservice.h"

#include <QDebug>
#include <QGuiApplication>
#include <QOpenGLContext>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRemoteObjectNode>
#include <QStandardPaths>

#ifdef Q_OS_ANDROID
#include <QDir>
#include <QFileInfo>
#include <QJniObject>
#include <QLocalServer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRemoteObjectHost>

#include <QtCore/private/qandroidextras_p.h>
#include <QtCore/qcoreapplication_platform.h>
#include <cstring>
#include <span>
#endif

namespace {
/**
 * @brief Return the private local socket URL for the service.
 *
 * Avoid abstract sockets on Android because any app could connect to them.
 */
QUrl serviceUrl(const QString& name)
{
    return QUrl{QStringLiteral("local:%1/%2")
                    .arg(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation), name)};
}

/**
 * @brief Draw with the CPU where Qt Quick would use OpenGL but there is no driver for it.
 *
 * Qt Quick picks a graphics API when it creates the first window. If that API fails, Qt Quick
 * aborts. This happens e.g. for a Nix build on another Linux system or under Xvfb.
 */
void fallBackToSoftwareRendering()
{
    if (QQuickWindow::graphicsApi() != QSGRendererInterface::OpenGL) {
        return;
    }
    QOpenGLContext context;
    if (!context.create()) {
        qWarning() << "No OpenGL, drawing with the CPU";
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    }
}

#ifdef Q_OS_ANDROID

// Match android.app.arguments for the service in AndroidManifest.xml.
bool isService(int argc, char* argv[])
{
    const std::span args(argv, argc);
    return std::ranges::any_of(args.subspan(1),
                               [](const char* arg) { return std::strcmp(arg, "--service") == 0; });
}

void startService()
{
    QJniObject::callStaticMethod<void>("io/github/qtox/qtox/QtoxService", "start",
                                       "(Landroid/app/Activity;)V",
                                       QNativeInterface::QAndroidApplication::context().object());
}

QString externalServiceBinary()
{
    const QJniObject context = QNativeInterface::QAndroidApplication::context();
    const QJniObject appInfo =
        context.callObjectMethod("getApplicationInfo", "()Landroid/content/pm/ApplicationInfo;");
    if (!appInfo.isValid()) {
        return {};
    }
    const QString libDir = appInfo.getObjectField<jstring>("nativeLibraryDir").toString();
    if (libDir.isEmpty()) {
        return {};
    }
    const QString path = QDir{libDir}.filePath(QStringLiteral("libtoxservice.so"));
    return QFileInfo::exists(path) ? path : QString{};
}

int runExternalService(const QString& binary, const QUrl& serviceSocket)
{
    const QUrl hostSocket = serviceUrl(QStringLiteral("qtox-host"));
    if (hostSocket.scheme() == QStringLiteral("local") && !hostSocket.path().isEmpty()) {
        QLocalServer::removeServer(hostSocket.path());
    }

    AndroidNotifier notifier;
    QRemoteObjectHost host{hostSocket};
    if (host.lastError() != QRemoteObjectNode::NoError) {
        qCritical() << "The platform host can't listen at" << hostSocket;
        return EXIT_FAILURE;
    }
    const PlatformHost platformHost{notifier, host};

    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("HOME"), QStandardPaths::writableLocation(QStandardPaths::HomeLocation));
    env.insert(QStringLiteral("XDG_CONFIG_HOME"),
               QStandardPaths::writableLocation(QStandardPaths::ConfigLocation));
    env.insert(QStringLiteral("XDG_DATA_HOME"),
               QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    env.insert(QStringLiteral("XDG_CACHE_HOME"),
               QStandardPaths::writableLocation(QStandardPaths::CacheLocation));
    env.insert(QStringLiteral("XDG_RUNTIME_DIR"),
               QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation));
    env.insert(QStringLiteral("SSL_CERT_DIR"), QStringLiteral("/system/etc/security/cacerts"));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::MergedChannels);

    QObject::connect(&child, &QProcess::readyReadStandardOutput, qApp, [&child] {
        while (child.canReadLine()) {
            qInfo().noquote() << "[toxservice]" << QString::fromUtf8(child.readLine()).trimmed();
        }
    });
    QObject::connect(&child, &QProcess::errorOccurred, qApp, [&child](QProcess::ProcessError err) {
        qCritical() << "toxservice process error:" << err << child.errorString();
    });
    QObject::connect(&child, &QProcess::finished, qApp, [&child](int code, QProcess::ExitStatus status) {
        const QByteArray tail = child.readAllStandardOutput();
        if (!tail.isEmpty()) {
            qInfo().noquote() << "[toxservice]" << QString::fromUtf8(tail).trimmed();
        }
        qWarning() << "toxservice exited:" << code << status;
        QCoreApplication::exit(code == 0 && status == QProcess::NormalExit ? EXIT_SUCCESS
                                                                           : EXIT_FAILURE);
    });
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, qApp, [&child] {
        if (child.state() != QProcess::NotRunning) {
            child.terminate();
            if (!child.waitForFinished(3000)) {
                child.kill();
                child.waitForFinished(1000);
            }
        }
    });

    qInfo() << "Starting external Tox service:" << binary;
    child.start(binary, {QStringLiteral("--socket"), serviceSocket.toString(),
                         QStringLiteral("--host"), hostSocket.toString()});
    if (!child.waitForStarted(10000)) {
        qCritical() << "Couldn't start" << binary << ":" << child.errorString();
        return EXIT_FAILURE;
    }
    return QCoreApplication::exec();
}
#endif
} // namespace

// Import the static QML module plugin.
Q_IMPORT_QML_PLUGIN(qToxPlugin)

int main(int argc, char* argv[])
{
#ifdef Q_OS_ANDROID
    if (isService(argc, argv)) {
        // Without the GUI: Qt's Android GUI needs an activity, and services have none. Qt's
        // QtService waits in onCreate() until a QAndroidService exists.
        QAndroidService app(argc, argv);
        QCoreApplication::setApplicationName("qTox");
        Q_INIT_RESOURCE(translations);
        const QUrl url = serviceUrl(QStringLiteral("qtox"));
        const QString externalService = externalServiceBinary();
        if (!externalService.isEmpty()) {
            return runExternalService(externalService, url);
        }
        AndroidNotifier notifier;
        Backend backend{url, notifier};
        return backend.isListening() ? QCoreApplication::exec() : EXIT_FAILURE;
    }

    // Work around Qt 6 inflating line height for sbix emoji fonts (Android 17+).
    if (!qEnvironmentVariableIsSet("QT_USE_SYSTEM_LINE_METRICS")) {
        qputenv("QT_USE_SYSTEM_LINE_METRICS", "1");
    }
#endif

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("qTox");
    QGuiApplication::setDesktopFileName("io.github.qtox.qTox");
    QQuickStyle::setStyle("Material");
    fallBackToSoftwareRendering();

    // Initialise the translations resource explicitly because static libraries
    // drop unreferenced resources.
    Q_INIT_RESOURCE(translations);

#ifdef Q_OS_ANDROID
    // The service keeps running when the user interface closes.
    startService();
    const QUrl url = serviceUrl(QStringLiteral("qtox"));
#else
    const QUrl url = serviceUrl(QStringLiteral("qtox-%1").arg(QCoreApplication::applicationPid()));
    AndroidNotifier notifier;
    const Backend backend{url, notifier};
    if (!backend.isListening()) {
        return EXIT_FAILURE;
    }
#endif

    QRemoteObjectNode node;
    node.connectToNode(url);
    QmlApp qtox(node);
    QmlAppForeign::instance = &qtox;
    // Handle notification taps and incoming Android shares.
    const AndroidIntents intents;
    QObject::connect(&intents, &AndroidIntents::openRequested, &qtox, &QmlApp::open);
    QObject::connect(&intents, &AndroidIntents::shareReceived, &qtox, &QmlApp::receiveShare);

    const SystemInsets systemInsets;

    int result = 0;
    {
        QQmlApplicationEngine engine;
        engine.addImageProvider(QStringLiteral("avatar"), new AvatarProvider{qtox});
        engine.addImageProvider(QStringLiteral("qr"), new QrProvider);
        engine.addImageProvider(QStringLiteral("preview"), new PreviewProvider);
        engine.addImageProvider(QStringLiteral("callvideo"), new CallVideoProvider{qtox});
        QObject::connect(&qtox, &QmlApp::translationChanged, &engine, &QQmlEngine::retranslate);
        QObject::connect(
            &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
            [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
        engine.loadFromModule("qTox", "Main");

        result = QGuiApplication::exec();
    }
    QmlAppForeign::instance = nullptr;
    return result;
}
