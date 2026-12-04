#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QVariantList>

class SplashyNotesStore : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString filePath READ filePath WRITE setFilePath NOTIFY notesChanged)
    Q_PROPERTY(QVariantList notes READ notes NOTIFY notesChanged)

public:
    explicit SplashyNotesStore(QObject *parent = nullptr);
    static QString defaultNotesPath();

    QString filePath() const { return m_filePath; }
    QVariantList notes() const { return m_notes; }

    void setFilePath(const QString &path);

    Q_INVOKABLE void reload();
    Q_INVOKABLE void addNote(const QString &text);
    Q_INVOKABLE void toggleNote(int index);
    Q_INVOKABLE void removeNote(int index);
    Q_INVOKABLE void clearDone();

signals:
    void notesChanged();

private:
    void save();
    void setupWatch();

    QFileSystemWatcher m_watcher;
    QString m_filePath;
    QVariantList m_notes;
};
