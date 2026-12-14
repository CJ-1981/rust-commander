#pragma once

#include <QFrame>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVector>

class QAction;
class QEvent;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

// Command palette overlay: a filter field and a list of the window's actions.
// Gathered fresh on every opening; never calls exec().
class CommandPalette : public QFrame {
    Q_OBJECT
public:
    struct Command {
        QAction *action = nullptr;
        QString text; // mnemonic ampersand stripped
        QString keys; // first shortcut's PortableText, or empty
    };

    explicit CommandPalette(QWidget *parent = nullptr);

    void setCommands(QVector<Command> commands);
    void setRecent(QStringList recent);
    QStringList recent() const { return m_recent; }

    void open(QWidget *over);
    void close();

    QLineEdit *field() const { return m_field; }
    QListWidget *list() const { return m_list; }

    // Filter by all whitespace-separated words (case-insensitive substring),
    // then order recently-run commands first (newest first), preserving menu order for ties.
    static QVector<Command> orderAndFilter(const QVector<Command> &all,
                                           const QStringList &recent,
                                           const QString &typed);

signals:
    void finished();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void rebuildList(const QString &typed);
    void triggerCurrent();
    void moveSelection(int delta);

    QLineEdit *m_field = nullptr;
    QListWidget *m_list = nullptr;
    QVector<Command> m_all;
    QVector<Command> m_shown;
    QStringList m_recent;
    bool m_closing = false;
};
