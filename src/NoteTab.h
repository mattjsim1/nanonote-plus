#ifndef NOTETAB_H
#define NOTETAB_H

#include "TextEdit.h"

class QTimer;

/**
 * A TextEdit backed by a file. Each tab of the main window is a NoteTab.
 *
 * Changes are saved automatically shortly after the user stops typing.
 *
 * A note is "internal" when its file lives in Nanonote's own data folder (see
 * Settings::notesDir()), and "external" when the user saved it or opened it from
 * somewhere else.
 */
class NoteTab : public TextEdit {
    Q_OBJECT
public:
    explicit NoteTab(const QString& path, QWidget* parent = nullptr);

    QString path() const;
    bool isInternal() const;

    /// Text shown on the tab: the file name for external notes, the first line otherwise
    QString title() const;

    /// Last save error, empty if the last save succeeded
    QString errorString() const;

    /// Loads the file. Returns false, and sets errorString(), if it cannot be read
    bool load();

    /// Writes the text to path() now. Returns false, and sets errorString(), on failure
    bool save();

    /// Saves pending changes, if any
    bool saveIfModified();

    /**
     * Writes the text to newPath and makes it the note's file. If the note was
     * internal, its old file is removed once the new one is written.
     */
    bool saveAs(const QString& newPath);

    bool hasUnsavedChanges() const;

    /// Drops pending changes so that nothing gets written anymore (used before deleting a note)
    void discardChanges();

    /// Title for a note, made from the first non-empty line of its text
    static QString titleFromText(const QString& text);

signals:
    void titleChanged();
    void saveStateChanged();

private:
    void onTextChanged();
    void updateTitle();
    bool writeTo(const QString& path);
    void setErrorString(const QString& error);

    QString mPath;
    QString mTitle;
    QString mErrorString;
    QTimer* const mAutoSaveTimer;
    // Keep Windows line endings in files which use them
    bool mUseCrLf = false;
};

#endif // NOTETAB_H
