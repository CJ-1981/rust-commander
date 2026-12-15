#include "Updater.h"

#include "app/Theme.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QTemporaryDir>
#include <QDesktopServices>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

namespace {

constexpr const char *kReleasesUrl =
        "https://api.github.com/repos/CJ-1981/rust-commander/releases/latest";

QString currentPlatformToken()
{
#ifdef Q_OS_WIN
    return QStringLiteral("-windows");
#else
    return QStringLiteral("-macos");
#endif
}

// Where this build lives: the bundle on macOS, the folder on Windows.
QString currentInstallDir()
{
    QDir dir(QCoreApplication::applicationDirPath());
#ifdef Q_OS_MACOS
    dir.cdUp();  // Contents
    dir.cdUp();  // the bundle
    dir.cdUp();  // the folder that holds the bundle
    return dir.absolutePath();
#else
    return dir.absolutePath();
#endif
}

}  // namespace

Updater::Updater(QObject *parent)
    : QObject(parent)
{
}

QString Updater::currentVersion()
{
    return QLatin1String(APP_VERSION);
}

bool Updater::isNewer(const QString &candidate, const QString &current)
{
    const QStringList a = candidate.split(QLatin1Char('.'));
    const QStringList b = current.split(QLatin1Char('.'));
    for (int i = 0; i < qMax(a.size(), b.size()); ++i) {
        const int left = i < a.size() ? a.at(i).toInt() : 0;
        const int right = i < b.size() ? b.at(i).toInt() : 0;
        if (left != right) {
            return left > right;
        }
    }
    return false;
}

void Updater::check(QWidget *parent)
{
    report(parent, QString(), QString(), QString(), QString(), QString(), false);
}

void Updater::checkQuietly()
{
    report(nullptr, QString(), QString(), QString(), QString(), QString(), true);
}

void Updater::report(QWidget *parent, const QString &version, const QString &notes,
                     const QString &assetName, const QString &assetUrl, const QString &digest,
                     bool quiet)
{
    auto *manager = new QNetworkAccessManager(this);
    QNetworkRequest request{QUrl(QLatin1String(kReleasesUrl))};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Rust Commander"));
    request.setRawHeader("Accept", "application/vnd.github+json");
    auto *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, parent, version, notes, assetName,
                                                    assetUrl, digest, quiet, reply, manager] {
        reply->deleteLater();
        manager->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            if (!quiet) {
                QMessageBox::warning(parent, tr("Check for updates"),
                                     tr("The update check could not reach GitHub: %1")
                                         .arg(reply->errorString()));
            }
            return;
        }
        const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
        const QJsonObject release = document.object();
        const QString tag = release.value("tag_name").toString();
        const QString latest = tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag;
        const QString notes_ = release.value("body").toString();
        QString assetName_ = assetName;
        QString assetUrl_ = assetUrl;
        QString digest_ = digest;
        const QJsonArray assets = release.value("assets").toArray();
        const QString token = currentPlatformToken();
        for (const QJsonValue &value : assets) {
            const QJsonObject asset = value.toObject();
            const QString name = asset.value("name").toString();
            if (name.contains(token) && name.endsWith(QStringLiteral(".zip"))) {
                assetName_ = name;
                assetUrl_ = asset.value("browser_download_url").toString();
                digest_ = asset.value("digest").toString();
                break;
            }
        }

        if (!Updater::isNewer(latest, Updater::currentVersion())) {
            if (!quiet) {
                QMessageBox::information(parent, tr("Check for updates"),
                                         tr("This is the newest version (v%1).")
                                             .arg(Updater::currentVersion()));
            }
            return;
        }

        // A newer release: the quiet check asks, the loud one offers the
        // download directly.
        auto *dialog = new QDialog(parent);
        dialog->setWindowTitle(tr("Check for updates"));
        auto *layout = new QVBoxLayout(dialog);
        auto *headline = new QLabel(tr("<b>Rust Commander %1 is available</b> (this is v%2).")
                                        .arg(latest, Updater::currentVersion()));
        headline->setTextFormat(Qt::RichText);
        layout->addWidget(headline);
        if (!notes_.isEmpty()) {
            auto *releaseNotes = new QLabel(notes_.left(600).toHtmlEscaped());
            releaseNotes->setWordWrap(true);
            layout->addWidget(releaseNotes);
        }
        auto *buttons = new QDialogButtonBox;
        const QPushButton *install = buttons->addButton(tr("&Install now"), QDialogButtonBox::AcceptRole);
        const QPushButton *page = buttons->addButton(tr("Open the &releases page"), QDialogButtonBox::ActionRole);
        buttons->addButton(tr("&Later"), QDialogButtonBox::RejectRole);
        layout->addWidget(buttons);
        connect(install, &QPushButton::clicked, dialog, [ = ] { dialog->accept(); });
        connect(page, &QPushButton::clicked, dialog, [ = ] {
            QDesktopServices::openUrl(QUrl(QStringLiteral(
                    "https://github.com/CJ-1981/rust-commander/releases/tag/%1").arg(tag)));
            dialog->reject();
        });
        connect(dialog, &QDialog::finished, dialog, [this, parent, dialog, latest, assetName_,
                                                       assetUrl_, digest_](int result) {
            if (result != QDialog::Accepted || assetUrl_.isEmpty()) {
                return;
            }
            this->install(parent, latest, assetName_, assetUrl_, digest_);
        });
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->show();
    });
}

void Updater::install(QWidget *parent, const QString &version, const QString &assetName,
                      const QString &assetUrl, const QString &digest)
{
    auto *progress = new QProgressDialog(tr("Downloading Rust Commander %1…").arg(version),
                                         tr("Cancel"), 0, 0, parent);
    progress->setWindowTitle(tr("Check for updates"));
    progress->setMinimumDuration(300);
    progress->setMinimumWidth(360);

    auto *manager = new QNetworkAccessManager(progress);
    QNetworkRequest request{QUrl(assetUrl)};
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Rust Commander"));
    auto *reply = manager->get(request);
    connect(reply, &QNetworkReply::downloadProgress, progress, [progress](qint64 done, qint64 total) {
        if (total > 0) {
            progress->setMaximum(int(total));
            progress->setValue(int(done));
        }
    });
    connect(progress, &QProgressDialog::canceled, progress, [reply] { reply->abort(); });
    connect(reply, &QNetworkReply::finished, progress, [this, progress, reply, manager, version,
                                                          assetName, digest] {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError
            && reply->error() != QNetworkReply::OperationCanceledError) {
            QMessageBox::warning(progress, tr("Check for updates"),
                                 tr("The download failed: %1").arg(reply->errorString()));
            progress->deleteLater();
            manager->deleteLater();
            return;
        }
        // What came down is checked against the release's own digest before
        // anything is replaced.
        const QByteArray got = QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex();
        const QString expected = digest.mid(digest.indexOf(QLatin1Char(':')) + 1);
        progress->deleteLater();
        manager->deleteLater();
        if (!expected.isEmpty() && got != expected.toUtf8()) {
            QMessageBox::warning(progress, tr("Check for updates"),
                                 tr("The download does not match the release's checksum and "
                                    "was thrown away."));
            return;
        }

        // The archive goes to its own folder, unpacked next to it, and a
        // detached helper swaps the app in after this one quits.
        const QString work = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                             + QStringLiteral("/rust-commander-update");
        QDir(work).removeRecursively();
        QDir().mkpath(work);
        const QString archive = work + QStringLiteral("/") + assetName;
        QFile file(archive);
        if (!file.open(QIODevice::WriteOnly) || file.write(payload) == -1) {
            QMessageBox::warning(progress, tr("Check for updates"),
                                 tr("The download could not be kept: %1").arg(file.errorString()));
            return;
        }
        file.close();

#ifdef Q_OS_MACOS
        const QString scriptName = work + QStringLiteral("/install.sh");
        QFile scriptFile(scriptName);
        scriptFile.open(QIODevice::WriteOnly | QIODevice::Text);
        const QString app = work + QStringLiteral("/rust-commander.app");
        const QString target = currentInstallDir() + QStringLiteral("/rust-commander.app");
        scriptFile.write(QStringLiteral(
                "#!/bin/bash\n"
                "set -e\n"
                "ditto -x -k \"%1\" \"%2\"\n"
                "sleep 1\n"
                "rm -rf \"%3\"\n"
                "ditto \"%4\" \"%3\"\n"
                "open \"%3\"\n")
                             .arg(archive, work, target, app)
                             .toUtf8());
        scriptFile.close();
        QFile::setPermissions(scriptName, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QProcess::startDetached(QStringLiteral("/bin/bash"), {scriptName});
#else
        const QString scriptName = work + QStringLiteral("/install.ps1");
        QFile scriptFile(scriptName);
        scriptFile.open(QIODevice::WriteOnly | QIODevice::Text);
        const QString stage = work + QStringLiteral("/stage");
        const QString target = currentInstallDir();
        scriptFile.write(QStringLiteral(
                "Expand-Archive -Force '%1' '%2'\n"
                "Start-Sleep -Seconds 2\n"
                "Get-Process rust-commander -ErrorAction SilentlyContinue | Stop-Process -Force\n"
                "Start-Sleep -Seconds 1\n"
                "$src = if (Test-Path '%2\\rust-commander\\rust-commander.exe') { '%2\\rust-commander\\*' } else { '%2\\*' }\n"
                "Copy-Item $src '%3' -Recurse -Force\n"
                "Start-Process '%3\\rust-commander.exe'\n")
                             .arg(archive, stage, target)
                             .toUtf8());
        scriptFile.close();
        QProcess::startDetached(QStringLiteral("powershell"),
                                {QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
                                 QStringLiteral("-File"), scriptName});
#endif
        QApplication::quit();
    });
}
