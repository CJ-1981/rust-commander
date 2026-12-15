#include "Settings.h"

#include "panels/FileModel.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMainWindow>
#include <QMetaType>

namespace {

// The counted list of one pane inside a workspace entry: <side>/count, then
// <side>/1/path, <side>/1/title, <side>/2/path, ... counted from 1.
QVector<Settings::WorkspaceTab> readWorkspaceTabs(QSettings &s, const char *side)
{
    const QString prefix = QString::fromLatin1(side) + QLatin1Char('/');
    QVector<Settings::WorkspaceTab> tabs;
    const int count = s.value(prefix + "count").toInt();
    tabs.reserve(count);
    for (int j = 1; j <= count; ++j) {
        const QString key = prefix + QString::number(j);
        Settings::WorkspaceTab tab;
        tab.path = s.value(key + "/path").toString();
        tab.title = s.value(key + "/title").toString();
        tabs.append(tab);
    }
    return tabs;
}

void writeWorkspaceTabs(QSettings &s, const char *side, const QVector<Settings::WorkspaceTab> &tabs)
{
    const QString prefix = QString::fromLatin1(side) + QLatin1Char('/');
    s.setValue(prefix + "count", tabs.size());
    for (int j = 0; j < tabs.size(); ++j) {
        const QString key = prefix + QString::number(j + 1);
        s.setValue(key + "/path", tabs.at(j).path);
        s.setValue(key + "/title", tabs.at(j).title);
    }
}

}  // namespace

void Settings::storeIn(const QString &folder)
{
    QDir().mkpath(folder);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, folder);
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, folder);
}

QSettings &Settings::values()
{
    static QSettings settings;
    return settings;
}

Theme::Mode Settings::themeMode()
{
    return Theme::modeFromName(values().value("appearance/theme").toString(),
                               Theme::Mode::System);
}

void Settings::setThemeMode(Theme::Mode mode)
{
    values().setValue("appearance/theme", Theme::modeName(mode));
}

bool Settings::showHidden()
{
    return values().value("files/showHidden", false).toBool();
}

void Settings::setShowHidden(bool show)
{
    values().setValue("files/showHidden", show);
}

QStringList Settings::commandHistory()
{
    return values().value("cmdline/history").toStringList();
}

void Settings::setCommandHistory(const QStringList &history)
{
    values().setValue("cmdline/history", history);
}

bool Settings::clipboardHistoryOn()
{
    return values().value("clipboardHistory/on", true).toBool();
}

void Settings::setClipboardHistoryOn(bool on)
{
    values().setValue("clipboardHistory/on", on);
}

bool Settings::clipboardHistoryOnlyThisApp()
{
    return values().value("clipboardHistory/onlyThisApp", false).toBool();
}

void Settings::setClipboardHistoryOnlyThisApp(bool only)
{
    values().setValue("clipboardHistory/onlyThisApp", only);
}

bool Settings::clipboardHistoryPaused()
{
    return values().value("clipboardHistory/paused", false).toBool();
}

void Settings::setClipboardHistoryPaused(bool paused)
{
    values().setValue("clipboardHistory/paused", paused);
}

double Settings::textScale()
{
    return values().value("appearance/textScale", 1.0).toDouble();
}

void Settings::setTextScale(double scale)
{
    values().setValue("appearance/textScale", scale);
}

int Settings::thumbnailEdge()
{
    return qBound(48, values().value("files/thumbnailEdge", 128).toInt(), 256);
}

void Settings::setThumbnailEdge(int edge)
{
    values().setValue("files/thumbnailEdge", edge);
}

bool Settings::folderTree()
{
    return values().value("files/folderTree", false).toBool();
}

void Settings::setFolderTree(bool show)
{
    values().setValue("files/folderTree", show);
}

bool Settings::naturalOrder()
{
    return values().value("files/naturalOrder", true).toBool();
}

void Settings::setNaturalOrder(bool natural)
{
    values().setValue("files/naturalOrder", natural);
}

bool Settings::foldersFirst()
{
    return values().value("files/foldersFirst", true).toBool();
}

void Settings::setFoldersFirst(bool foldersFirst)
{
    values().setValue("files/foldersFirst", foldersFirst);
}

bool Settings::quickPreview()
{
    return values().value("files/quickPreview", false).toBool();
}

void Settings::setQuickPreview(bool show)
{
    values().setValue("files/quickPreview", show);
}

bool Settings::quickSearchAltOnly()
{
    return values().value("files/quickSearchAltOnly", false).toBool();
}

void Settings::setQuickSearchAltOnly(bool altOnly)
{
    values().setValue("files/quickSearchAltOnly", altOnly);
}

QString Settings::scheme()
{
    return values().value("appearance/scheme", "default").toString();
}

void Settings::setScheme(const QString &scheme)
{
    values().setValue("appearance/scheme", scheme);
}

bool Settings::updatesAtStart()
{
    return values().value("updates/checkOnStart", true).toBool();
}

void Settings::setUpdatesAtStart(bool check)
{
    values().setValue("updates/checkOnStart", check);
}

QString Settings::terminalApp()
{
    return values().value("terminal/app").toString();
}

void Settings::setTerminalApp(const QString &id)
{
    if (id.isEmpty())
        values().remove("terminal/app");
    else
        values().setValue("terminal/app", id);
}

bool Settings::terminalPaneVisible()
{
    return values().value("terminal/paneVisible", false).toBool();
}

void Settings::setTerminalPaneVisible(bool visible)
{
    values().setValue("terminal/paneVisible", visible);
}

QString Settings::terminalPanePosition()
{
    return values().value("terminal/panePosition", QStringLiteral("Bottom")).toString();
}

void Settings::setTerminalPanePosition(const QString &position)
{
    values().setValue("terminal/panePosition", position == QLatin1String("Right") ? QStringLiteral("Right") : QStringLiteral("Bottom"));
}

bool Settings::terminalPaneSyncToPane()
{
    return values().value("terminal/paneSyncToPane", true).toBool();
}

void Settings::setTerminalPaneSyncToPane(bool sync)
{
    values().setValue("terminal/paneSyncToPane", sync);
}

int Settings::terminalPaneSize()
{
    return qMax(80, values().value("terminal/paneSize", 220).toInt());
}

void Settings::setTerminalPaneSize(int size)
{
    values().setValue("terminal/paneSize", qMax(80, size));
}

QKeySequence Settings::shortcutOverride(const QString &id)
{
    if (id.isEmpty())
        return {};
    const QString s = values().value(QStringLiteral("shortcuts/") + id).toString();
    return s.isEmpty() ? QKeySequence() : QKeySequence(s, QKeySequence::PortableText);
}

void Settings::setShortcutOverride(const QString &id, const QKeySequence &keys)
{
    if (id.isEmpty())
        return;
    const QString key = QStringLiteral("shortcuts/") + id;
    if (keys.isEmpty())
        values().remove(key);
    else
        values().setValue(key, keys.toString(QKeySequence::PortableText));
}

void Settings::clearShortcutOverrides()
{
    values().remove("shortcuts");
}

QStringList Settings::tabPaths(int pane)
{
    return values().value(QString("panes/%1/tabs").arg(pane)).toStringList();
}

void Settings::setTabPaths(int pane, const QStringList &paths)
{
    values().setValue(QString("panes/%1/tabs").arg(pane), paths);
}

// @MX:ANCHOR: [SPEC-SESS-001] the panes/<n>/tabNames layout written here is the SSOT of the restart state's
// names: a plain QStringList beside panes/<n>/tabs, index for index, written at quit together with the paths.
// A missing key is the store of the version before names were kept and reads as all empty; the reader zips,
// so names past the paths' end are ignored and paths past the names' end stay unnamed. TABS-001 grows the
// restart state on this layout the same way it grows workspaces/items.
QStringList Settings::tabNames(int pane)
{
    return values().value(QString("panes/%1/tabNames").arg(pane)).toStringList();
}

void Settings::setTabNames(int pane, const QStringList &names)
{
    values().setValue(QString("panes/%1/tabNames").arg(pane), names);
}

QStringList Settings::columns(int pane)
{
    const QStringList stored =
            values().value(QString("panes/%1/columns").arg(pane)).toStringList();
    const QStringList defaults = fileColumnIds().mid(0, 4);  // today's four, in today's order
    if (stored.isEmpty()) {
        return defaults;  // the store of a version before the choice was kept
    }
    QStringList chosen;
    for (const QString &id : stored) {
        if (fileColumnFromId(id) >= 0 && !chosen.contains(id)) {
            chosen.append(id);
        }
    }
    // The Name column cannot be hidden by anybody, and always keeps the
    // first place, whatever the stored list said about its position.
    chosen.removeAll(defaults.first());
    chosen.prepend(defaults.first());
    return chosen;
}

qint64 Settings::bigFilesMinBytes()
{
    constexpr qint64 kDefaultBigFilesBytes = 100LL * 1024 * 1024;
    const QVariant v = values().value(QStringLiteral("files/bigFilesMinBytes"));
    if (!v.isValid()) {
        return kDefaultBigFilesBytes;
    }
    bool ok = false;
    const qint64 n = v.toLongLong(&ok);
    return ok && n >= 0 ? n : kDefaultBigFilesBytes;
}

void Settings::setBigFilesMinBytes(qint64 bytes)
{
    values().setValue(QStringLiteral("files/bigFilesMinBytes"), qMax<qint64>(0, bytes));
    values().sync();
}

void Settings::setColumns(int pane, const QStringList &ids)
{
    values().setValue(QString("panes/%1/columns").arg(pane), ids);
}

bool Settings::extensionsHidden(int pane)
{
    return values().value(QString("panes/%1/hideExtensions").arg(pane), false).toBool();
}

void Settings::setExtensionsHidden(int pane, bool hide)
{
    values().setValue(QString("panes/%1/hideExtensions").arg(pane), hide);
}

// The ticks sit beside the names in the same index-for-index list form: an
// entry is "1" where the tick is on, empty where it is off. A missing key —
// the store of the version before the ticks — reads as none.
QVector<Settings::TabFlags> Settings::tabFlags(int pane)
{
    const QStringList locked =
            values().value(QString("panes/%1/locked").arg(pane)).toStringList();
    const QStringList kept = values().value(QString("panes/%1/kept").arg(pane)).toStringList();
    QVector<TabFlags> flags(qMax(locked.size(), kept.size()));
    for (int i = 0; i < flags.size(); ++i) {
        flags[i].locked = i < locked.size() && locked.at(i) == QLatin1String("1");
        flags[i].kept = i < kept.size() && kept.at(i) == QLatin1String("1");
    }
    return flags;
}

void Settings::setTabFlags(int pane, const QVector<TabFlags> &flags)
{
    QStringList locked;
    QStringList kept;
    locked.reserve(flags.size());
    kept.reserve(flags.size());
    for (const TabFlags &flag : flags) {
        locked.append(flag.locked ? QStringLiteral("1") : QString());
        kept.append(flag.kept ? QStringLiteral("1") : QString());
    }
    values().setValue(QString("panes/%1/locked").arg(pane), locked);
    values().setValue(QString("panes/%1/kept").arg(pane), kept);
}

QVector<Settings::Bookmark> Settings::bookmarks()
{
    QSettings &s = values();
    s.beginGroup("bookmarks");
    QVector<Bookmark> result;
    const int count = s.beginReadArray("items");
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        result.append(Bookmark {s.value("name").toString(), s.value("path").toString()});
    }
    s.endArray();
    s.endGroup();
    return result;
}

void Settings::setBookmarks(const QVector<Bookmark> &bookmarks)
{
    QSettings &s = values();
    s.beginGroup("bookmarks");
    s.remove("items");
    s.beginWriteArray("items", bookmarks.size());
    for (int i = 0; i < bookmarks.size(); ++i) {
        s.setArrayIndex(i);
        s.setValue("name", bookmarks[i].name);
        s.setValue("path", bookmarks[i].path);
    }
    s.endArray();
    s.endGroup();
}

// @MX:ANCHOR: [SPEC-WORK-001] the workspaces/items key layout written here is the SSOT of the storage shape: a
// name, then left/count with left/<j>/path and left/<j>/title, and the same under right/ — the inner lists are
// counted scalar keys, not nested arrays, because QSettings arrays do not nest. TABS-001 grows the same entries
// (per-tab history and friends) and must read this shape first; missing sub-keys read as defaults, so entries
// written before stay valid.
QVector<Settings::Workspace> Settings::workspaces()
{
    QSettings &s = values();
    s.beginGroup("workspaces");
    QVector<Workspace> result;
    const int count = s.beginReadArray("items");
    result.reserve(count);
    for (int i = 0; i < count; ++i) {
        s.setArrayIndex(i);
        Workspace workspace;
        workspace.name = s.value("name").toString();
        workspace.left = readWorkspaceTabs(s, "left");
        workspace.right = readWorkspaceTabs(s, "right");
        result.append(workspace);
    }
    s.endArray();
    s.endGroup();
    return result;
}

// @MX:NOTE: [SPEC-WORK-001] the whole array is rewritten on every save, as setBookmarks does: two app instances
// share the store and the last whole-list write wins, so a workspace saved in the other instance can be lost
// by a save here. No locking exists to reuse.
void Settings::setWorkspaces(const QVector<Workspace> &workspaces)
{
    QSettings &s = values();
    s.beginGroup("workspaces");
    s.remove("items");
    s.beginWriteArray("items", workspaces.size());
    for (int i = 0; i < workspaces.size(); ++i) {
        s.setArrayIndex(i);
        s.setValue("name", workspaces[i].name);
        writeWorkspaceTabs(s, "left", workspaces[i].left);
        writeWorkspaceTabs(s, "right", workspaces[i].right);
    }
    s.endArray();
    s.endGroup();
}

bool Settings::stackedLayout()
{
    return values().value("layout/stacked", false).toBool();
}

void Settings::setStackedLayout(bool stacked)
{
    values().setValue("layout/stacked", stacked);
}

int Settings::hiddenPane()
{
    return values().value("layout/hiddenPane", -1).toInt();
}

void Settings::setHiddenPane(int pane)
{
    values().setValue("layout/hiddenPane", pane);
}

void Settings::saveLayout(QMainWindow *window, const QByteArray &splitterState)
{
    QSettings &s = values();
    s.setValue("layout/window", window->saveGeometry());
    s.setValue("layout/divider", splitterState);
}

QByteArray Settings::restoreLayout(QMainWindow *window)
{
    QSettings &s = values();
    window->restoreGeometry(s.value("layout/window").toByteArray());
    return s.value("layout/divider").toByteArray();
}

RenameRules::Settings Settings::multiRename()
{
    QSettings &s = values();
    RenameRules::Settings defaults;
    RenameRules::Settings r;
    s.beginGroup("multiRename");
    r.mask = s.value("mask", defaults.mask).toString();
    r.find = s.value("find", defaults.find).toString();
    r.replace = s.value("replace", defaults.replace).toString();
    r.regularExpression = s.value("regularExpression", defaults.regularExpression).toBool();
    const int caseVal = qBound(0, s.value("caseMode", int(defaults.caseMode)).toInt(), int(RenameRules::Case::Title));
    r.caseMode = RenameRules::Case(caseVal);
    r.counterStart = s.value("counterStart", defaults.counterStart).toInt();
    r.counterStep = s.value("counterStep", defaults.counterStep).toInt();
    r.counterWidth = qMax(1, s.value("counterWidth", defaults.counterWidth).toInt());
    r.underscoresToSpaces = s.value("underscoresToSpaces", defaults.underscoresToSpaces).toBool();
    s.endGroup();
    return r;
}

void Settings::setMultiRename(const RenameRules::Settings &settings)
{
    QSettings &s = values();
    s.beginGroup("multiRename");
    s.setValue("mask", settings.mask);
    s.setValue("find", settings.find);
    s.setValue("replace", settings.replace);
    s.setValue("regularExpression", settings.regularExpression);
    s.setValue("caseMode", int(settings.caseMode));
    s.setValue("counterStart", settings.counterStart);
    s.setValue("counterStep", settings.counterStep);
    s.setValue("counterWidth", settings.counterWidth);
    s.setValue("underscoresToSpaces", settings.underscoresToSpaces);
    s.endGroup();
    s.sync();
}

bool Settings::hasToolBarButtons()
{
    return values().contains(QStringLiteral("toolbar/buttons"));
}

QStringList Settings::toolBarButtons()
{
    return values().value(QStringLiteral("toolbar/buttons")).toStringList();
}

void Settings::setToolBarButtons(const QStringList &ids)
{
    values().setValue(QStringLiteral("toolbar/buttons"), ids);
    values().sync();
}

void Settings::clearToolBarButtons()
{
    values().remove(QStringLiteral("toolbar/buttons"));
    values().sync();
}

bool Settings::hasContextMenuItems()
{
    return values().contains(QStringLiteral("contextmenu/items"));
}

QStringList Settings::contextMenuItems()
{
    return values().value(QStringLiteral("contextmenu/items")).toStringList();
}

void Settings::setContextMenuItems(const QStringList &ids)
{
    values().setValue(QStringLiteral("contextmenu/items"), ids);
    values().sync();
}

void Settings::clearContextMenuItems()
{
    values().remove(QStringLiteral("contextmenu/items"));
    values().sync();
}

bool Settings::keyRowVisible()
{
    return values().value(QStringLiteral("keyrow/visible"), true).toBool();
}

void Settings::setKeyRowVisible(bool visible)
{
    values().setValue(QStringLiteral("keyrow/visible"), visible);
    values().sync();
}

namespace {

constexpr int kPortableSettingsVersion = 1;

QJsonValue encodeVariant(const QVariant &v)
{
    switch (v.typeId()) {
    case QMetaType::Bool:
        return QJsonValue(v.toBool());
    case QMetaType::Int:
    case QMetaType::LongLong:
    case QMetaType::UInt:
    case QMetaType::ULongLong:
        return QJsonValue(v.toLongLong());
    case QMetaType::Double:
        return QJsonValue(v.toDouble());
    case QMetaType::QStringList:
        return QJsonArray::fromStringList(v.toStringList());
    case QMetaType::QByteArray: {
        QJsonObject obj;
        obj.insert(QStringLiteral("__type"), QStringLiteral("QByteArray"));
        obj.insert(QStringLiteral("data"), QString::fromLatin1(v.toByteArray().toBase64()));
        return obj;
    }
    default:
        return QJsonValue(v.toString());
    }
}

bool decodeVariant(const QJsonValue &val, QVariant &out, QString *errorOut)
{
    switch (val.type()) {
    case QJsonValue::Bool:
        out = val.toBool();
        return true;
    case QJsonValue::Double: {
        const double d = val.toDouble();
        const qint64 i = val.toInteger();
        if (static_cast<double>(i) == d)
            out = i;
        else
            out = d;
        return true;
    }
    case QJsonValue::String:
        out = val.toString();
        return true;
    case QJsonValue::Array: {
        QStringList list;
        const QJsonArray arr = val.toArray();
        list.reserve(arr.size());
        for (const QJsonValue &elem : arr)
            list.append(elem.toString());
        out = list;
        return true;
    }
    case QJsonValue::Object: {
        const QJsonObject obj = val.toObject();
        if (obj.value(QStringLiteral("__type")).toString() == QStringLiteral("QByteArray")) {
            out = QByteArray::fromBase64(obj.value(QStringLiteral("data")).toString().toLatin1());
            return true;
        }
        if (errorOut)
            *errorOut = QStringLiteral("Unsupported object value in settings.");
        return false;
    }
    default:
        if (errorOut)
            *errorOut = QStringLiteral("Unsupported JSON value type in settings.");
        return false;
    }
}

}  // namespace

QJsonDocument Settings::toJsonDocument()
{
    QSettings &s = values();
    QJsonObject settingsObj;
    const QStringList keys = s.allKeys();
    for (const QString &key : keys)
        settingsObj.insert(key, encodeVariant(s.value(key)));

    QJsonObject root;
    root.insert(QStringLiteral("version"), kPortableSettingsVersion);
    root.insert(QStringLiteral("settings"), settingsObj);
    return QJsonDocument(root);
}

bool Settings::fromJsonDocument(const QJsonDocument &doc, QString *errorOut)
{
    if (!doc.isObject()) {
        if (errorOut)
            *errorOut = QStringLiteral("Settings JSON root must be an object.");
        return false;
    }

    const QJsonObject root = doc.object();
    const QJsonValue versionVal = root.value(QStringLiteral("version"));
    if (!versionVal.isDouble() || versionVal.toInt() != kPortableSettingsVersion) {
        if (errorOut)
            *errorOut = QStringLiteral("Unsupported or missing settings version.");
        return false;
    }

    const QJsonValue settingsVal = root.value(QStringLiteral("settings"));
    if (!settingsVal.isObject()) {
        if (errorOut)
            *errorOut = QStringLiteral("Missing 'settings' object.");
        return false;
    }

    const QJsonObject settingsObj = settingsVal.toObject();
    QVector<QPair<QString, QVariant>> entries;
    entries.reserve(settingsObj.size());
    for (auto it = settingsObj.constBegin(); it != settingsObj.constEnd(); ++it) {
        QVariant decoded;
        if (!decodeVariant(it.value(), decoded, errorOut))
            return false;
        entries.append({it.key(), decoded});
    }

    QSettings &s = values();
    s.clear();
    for (const auto &entry : entries)
        s.setValue(entry.first, entry.second);
    s.sync();
    return true;
}

bool Settings::exportToJson(const QString &filePath, QString *errorOut)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut)
            *errorOut = file.errorString();
        return false;
    }

    const QByteArray json = toJsonDocument().toJson(QJsonDocument::Indented);
    if (file.write(json) != json.size() || !file.flush()) {
        if (errorOut)
            *errorOut = file.errorString();
        return false;
    }
    return true;
}

bool Settings::importFromJson(const QString &filePath, QString *errorOut)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorOut)
            *errorOut = file.errorString();
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (errorOut)
            *errorOut = parseError.errorString();
        return false;
    }

    return fromJsonDocument(doc, errorOut);
}
