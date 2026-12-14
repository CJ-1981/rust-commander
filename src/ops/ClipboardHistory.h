#pragma once

#include <QDateTime>
#include <QImage>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

class QMimeData;
class QTimer;

struct ClipboardItem {
    enum class Kind { Files, Picture, Text };

    Kind kind = Kind::Text;
    QStringList paths;
    QImage image;
    QString text;
    QDateTime when;

    QString searchableText() const;
    bool sameContent(const ClipboardItem &other) const;
};

// In-memory clipboard history of at most 50 items (newest first).
// Never persists item content to disk or settings; only the three
// switches (on, paused, onlyThisApp) are stored in Settings.
class ClipboardHistory : public QObject {
    Q_OBJECT
public:
    static constexpr int kMaxItems = 50;
    static constexpr qsizetype kMaxTextBytes = 1024 * 1024;
    static constexpr qsizetype kMaxPictureBytes = 16 * 1024 * 1024;
    static constexpr int kMaxPaths = 100;

    explicit ClipboardHistory(QObject *parent = nullptr);

    const QVector<ClipboardItem> &items() const { return m_items; }
    int count() const { return m_items.size(); }

    bool isOn() const { return m_on; }
    void setOn(bool on);

    bool isPaused() const { return m_paused; }
    void setPaused(bool paused);

    bool onlyThisApp() const { return m_onlyThisApp; }
    void setOnlyThisApp(bool only);

    // @MX:WARN: [SPEC-CLIPHIST-001]
    // @MX:REASON: The pipeline order (on -> paused -> only-this-app ->
    // formats -> secret mark -> caps -> fingerprint -> read) is the privacy
    // contract. A marked copy is dropped from its format list alone without
    // reading its content; an oversize copy is dropped after a transient
    // read up to the cap and never reaches the store. Do not reorder.
    void inspect(const QMimeData *mime);

    void recordFileCopy(const QStringList &paths);
    void recordTextCopy(const QString &text);

    void removeAt(int index);
    void clear();
    void copyItemAgain(int index);

    static bool matches(const ClipboardItem &item, const QString &query);

signals:
    void changed();

private:
    void inspectCurrentClipboard();
    void updateTimer();
    void recordItem(ClipboardItem item);

    QVector<ClipboardItem> m_items;
    bool m_on = true;
    bool m_paused = false;
    bool m_onlyThisApp = false;
    QString m_lastFingerprint;
    QTimer *m_pollTimer = nullptr;
};
