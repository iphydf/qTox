/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTest>

#include <algorithm>

class TestLint : public QObject
{
    Q_OBJECT

private slots:
    void untrustedText();
};

/** Verify qmllint with the tools/qmllint plugin warns on marked test lines and nowhere else. */
void TestLint::untrustedText()
{
    QList<int> unsafe;
    QFile cases{QStringLiteral(LINT_CASES)};
    QVERIFY(cases.open(QIODevice::ReadOnly));
    for (int line = 1; !cases.atEnd(); ++line) {
        if (cases.readLine().trimmed().endsWith("// HTML")) {
            unsafe += line;
        }
    }
    QVERIFY(!unsafe.isEmpty());

    // Include QML_IMPORT_PATH modules because Qt modules may span multiple
    // directories. Resolve relative paths (e.g. Bazel runfiles) because qmllint
    // expects absolute paths for --plugin-paths and QML_IMPORT_PATH.
    QProcess lint;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString importPath = env.value(QStringLiteral("QML_IMPORT_PATH"));
    if (!importPath.isEmpty()) {
        env.insert(QStringLiteral("QML_IMPORT_PATH"), QFileInfo{importPath}.absoluteFilePath());
        lint.setProcessEnvironment(env);
    }
    const QString pluginDir = QFileInfo{QStringLiteral(LINT_PLUGINS)}.absoluteFilePath();
    lint.start(QStringLiteral(LINT_QMLLINT),
               {QStringLiteral("-E"), QStringLiteral("--plugin-paths"), pluginDir,
                QStringLiteral("--json"), QStringLiteral("-"), cases.fileName()});
    QVERIFY(lint.waitForFinished());
    const QJsonDocument found = QJsonDocument::fromJson(lint.readAllStandardOutput());
    QList<int> warned;
    for (const QJsonValue warning : found["files"][0]["warnings"].toArray()) {
        if (warning["id"].toString() == QStringLiteral("Plugin.qTox.untrusted-text")) {
            warned += warning["line"].toInt();
        }
    }
    std::sort(warned.begin(), warned.end());
    QCOMPARE(warned, unsafe);
}

QTEST_GUILESS_MAIN(TestLint)
#include "lint_test.moc"
