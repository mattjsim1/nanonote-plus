#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPointer>

#include "TextEdit.h"

class NoteTab;
class Settings;
class TextEdit;

class QAction;
class QTabWidget;
class QToolButton;

class MainWindowExtension;
class SettingsDialog;
class SearchWidget;

class MainWindow;

class MainWindowExtension : public TextEditExtension {
public:
    MainWindowExtension(MainWindow* window, TextEdit* textEdit);

    void aboutToShowContextMenu(QMenu* menu, const QPoint& /*pos*/) override;
    void aboutToShowViewContextMenu(QMenu* menu, const QPoint& /*pos*/) override;

private:
    MainWindow* mWindow;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = 0);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void setupTabWidget();
    void setupSearchBar();
    void setupActions();
    void restoreTabs();
    void loadSettings();
    void saveSettings();
    void saveSession();
    void saveAllNotes();
    void adjustFontSize(int delta);
    void resetFontSize();
    void setAlwaysOnTop(bool onTop);
    void showSettingsDialog();
    void showSearchBar();
    void hideSearchBar();

    // Tabs
    NoteTab* createTab(const QString& path);
    NoteTab* currentTab() const;
    NoteTab* tabAt(int index) const;
    NoteTab* findTab(const QString& path) const;
    void newTab();
    void openFiles();
    bool saveTab(NoteTab* tab);
    bool saveTabAs(NoteTab* tab);
    bool closeTab(int index);
    void closeCurrentTab();
    void selectTab(int delta);
    void onCurrentTabChanged();
    void updateTabLabel(NoteTab* tab);
    void updateWindowTitle();
    void updateNewTabButtonHeight();

    Settings* const mSettings;
    QTabWidget* const mTabWidget;
    QToolButton* const mNewTabButton;
    SearchWidget* const mSearchWidget;
    QToolBar* const mSearchToolBar;

    QAction* const mNewTabAction;
    QAction* const mOpenAction;
    QAction* const mSaveAction;
    QAction* const mSaveAsAction;
    QAction* const mCloseTabAction;
    QAction* const mNextTabAction;
    QAction* const mPreviousTabAction;
    QAction* const mIncreaseFontAction;
    QAction* const mDecreaseFontAction;
    QAction* const mResetFontAction;
    QAction* const mAlwaysOnTopAction;
    QAction* const mSettingsAction;
    QAction* const mSearchAction;
    QAction* const mCloseSearchAction;

    QPointer<SettingsDialog> mSettingsDialog;
    bool mRestoringTabs = false;

    friend class MainWindowExtension;
};

#endif // MAINWINDOW_H
