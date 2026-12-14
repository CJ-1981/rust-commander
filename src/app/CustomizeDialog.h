#pragma once

#include <QDialog>
#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>

class QListWidget;
class QPushButton;

// Modal dialog for choosing which toolbar buttons or context-menu items are
// shown and in what order.
class CustomizeDialog : public QDialog {
    Q_OBJECT
public:
    struct Entry {
        QString id;
        QString label;
        QIcon icon;
        bool isSeparator = false;
    };

    explicit CustomizeDialog(QWidget *parent = nullptr);

    void setEntries(const QList<Entry> &defaults,
                    const QStringList &shownIds,
                    const QString &title);

    QListWidget *shownList() const { return m_shown; }
    QListWidget *hiddenList() const { return m_hidden; }
    QPushButton *takeOutButton() const { return m_takeOut; }
    QPushButton *putBackButton() const { return m_putBack; }
    QPushButton *upButton() const { return m_up; }
    QPushButton *downButton() const { return m_down; }
    QPushButton *restoreButton() const { return m_restore; }

signals:
    void applied(const QStringList &shownIds);
    void restoreDefaultsRequested();

private:
    void moveSelectedOut();
    void moveSelectedBack();
    void moveSelectedUp();
    void moveSelectedDown();
    void updateButtons();
    void populateItem(QListWidget *list, const Entry &entry);

    QListWidget *m_shown = nullptr;
    QListWidget *m_hidden = nullptr;
    QPushButton *m_takeOut = nullptr;
    QPushButton *m_putBack = nullptr;
    QPushButton *m_up = nullptr;
    QPushButton *m_down = nullptr;
    QPushButton *m_restore = nullptr;
};
