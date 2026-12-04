#include "SplashyNotesStore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>

SplashyNotesStore::SplashyNotesStore(QObject *parent)
    : QObject(parent) {
    m_filePath = defaultNotesPath();
    reload();
    setupWatch();

    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this]() {
        QTimer::singleShot(40, this, [this]() {
            setupWatch();
            reload();
        });
    });
}

QString SplashyNotesStore::defaultNotesPath() {
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/splashy/notes.json");
}

void SplashyNotesStore::setFilePath(const QString &path) {
    const QString p = path.trimmed().isEmpty() ? defaultNotesPath() : path.trimmed();
    if (m_filePath == p) return;
    m_filePath = p;
    reload();
    setupWatch();
}

void SplashyNotesStore::setupWatch() {
    if (!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
    if (QFileInfo::exists(m_filePath)) m_watcher.addPath(m_filePath);
}

void SplashyNotesStore::reload() {
    QVariantList parsed;
    QFile f(m_filePath);
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (doc.isArray()) {
            for (const QJsonValue &v : doc.array()) {
                if (v.isObject()) parsed.append(v.toObject().toVariantMap());
            }
        }
    }
    m_notes = parsed;
    emit notesChanged();
}

void SplashyNotesStore::save() {
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    QJsonArray arr;
    for (const QVariant &v : m_notes) {
        arr.append(QJsonObject::fromVariantMap(v.toMap()));
    }
    QSaveFile f(m_filePath);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        f.commit();
    }
    setupWatch();
    emit notesChanged();
}

void SplashyNotesStore::addNote(const QString &text) {
    const QString t = text.trimmed();
    if (t.isEmpty()) return;
    QVariantMap item;
    item[QStringLiteral("text")] = t;
    item[QStringLiteral("done")] = false;
    item[QStringLiteral("created")] = QDateTime::currentSecsSinceEpoch();
    m_notes.append(item);
    save();
}

void SplashyNotesStore::toggleNote(int index) {
    if (index < 0 || index >= m_notes.size()) return;
    QVariantMap item = m_notes[index].toMap();
    item[QStringLiteral("done")] = !item.value(QStringLiteral("done")).toBool();
    m_notes[index] = item;
    save();
}

void SplashyNotesStore::removeNote(int index) {
    if (index < 0 || index >= m_notes.size()) return;
    m_notes.removeAt(index);
    save();
}

void SplashyNotesStore::clearDone() {
    QVariantList kept;
    for (const QVariant &v : m_notes) {
        if (!v.toMap().value(QStringLiteral("done")).toBool()) kept.append(v);
    }
    m_notes = kept;
    save();
}
