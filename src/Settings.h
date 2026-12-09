#ifndef SETTINGS_H
#define SETTINGS_H

#include <QFont>
#include <QObject>
#include <QRect>
#include <QStringList>

#include <optional>

class Settings : public QObject {
    Q_OBJECT
public:
    explicit Settings(QObject* parent = nullptr);
    /// The original single-note file, used as the first tab on first run
    static QString notePath();
    /// Folder holding the notes that live inside Nanonote (not saved anywhere else)
    static QString notesDir();
    /// Returns a path for a new note in notesDir(), which does not exist yet and
    /// is not one of takenPaths (notes which are open but not saved yet)
    static QString newNotePath(const QStringList& takenPaths = {});
    /// True if path is inside notesDir()
    static bool isInternalPath(const QString& path);
    void load();
    void save();
    QFont defaultFont() const;

    // User-modifiable settings
    bool alwaysOnTop() const;
    void setAlwaysOnTop(bool value);

    QFont font() const;
    void setFont(const QFont& value);

    QRect geometry() const;
    void setGeometry(const QRect& value);

    // Session state
    /// Paths of the tabs open last time, or nullopt if tabs were never saved
    std::optional<QStringList> openTabs() const;
    void setOpenTabs(const QStringList& paths);

    int currentTabIndex() const;
    void setCurrentTabIndex(int index);

signals:
    void alwaysOnTopChanged(bool alwaysOnTop);
    void fontChanged(const QFont& font);
    void geometryChanged(const QRect& geometry);

private:
    bool mAlwaysOnTop = false;
    QFont mFont;
    QRect mGeometry;
    std::optional<QStringList> mOpenTabs;
    int mCurrentTabIndex = 0;
};

#endif // SETTINGS_H
