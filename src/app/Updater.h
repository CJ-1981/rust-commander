#pragma once

#include <QObject>
#include <QString>

class QWidget;

// Checks GitHub releases for a newer Rust Commander and installs it: the
// archive of the release is downloaded, verified against the release's own
// SHA-256 digest, unpacked, and swapped in after the app quits. The check
// asks https://api.github.com — the same place the releases page reads.
class Updater : public QObject {
    Q_OBJECT

public:
    explicit Updater(QObject *parent = nullptr);

    // This build's version, without the leading v.
    static QString currentVersion();
    // True when `candidate` is a version newer than this build's.
    static bool isNewer(const QString &candidate, const QString &current);

    // Asks GitHub and reports, even when this build is the newest.
    void check(QWidget *parent);
    // The same check, silent while this build is the newest.
    void checkQuietly();

private:
    // Downloads `assetUrl`, checks it against `digest`, unpacks it and
    // swaps the app in after this one quits.
    void install(QWidget *parent, const QString &version, const QString &assetName,
                 const QString &assetUrl, const QString &digest);

private:
    // Both checks land here once the release is known.
    void report(QWidget *parent, const QString &version, const QString &notes,
                const QString &assetName, const QString &assetUrl, const QString &digest,
                bool quiet);
};
