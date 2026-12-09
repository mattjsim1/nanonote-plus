#include "MainWindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QStandardPaths>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <QWindow>

#include <algorithm>

#include "BuildConfig.h"
#include "IndentExtension.h"
#include "LinkExtension.h"
#include "MoveLinesExtension.h"
#include "NoteTab.h"
#include "SearchWidget.h"
#include "Settings.h"
#include "SettingsDialog.h"
#include "TaskExtension.h"
#include "TextEdit.h"
#include "WheelZoomExtension.h"

#include <QLayout>
#include <QToolBar>

#include <QApplication>
#include <QClipboard>

static const char* TEXT_FILES_FILTER = QT_TRANSLATE_NOOP("MainWindow", "Text files (*.txt *.md)");
static const char* ALL_FILES_FILTER = QT_TRANSLATE_NOOP("MainWindow", "All files (*)");

/// Path used to compare files, so that the same file is never open in two tabs
static QString normalizedPath(const QString& path) {
    QFileInfo info(path);
    QString canonical = info.canonicalFilePath();
    return canonical.isEmpty() ? QDir::cleanPath(info.absoluteFilePath()) : canonical;
}

/// Turns a note title into something usable as a file name
static QString fileNameFromTitle(QString title) {
    static const QString forbidden = R"(/\:*?"<>|)";
    for (auto& ch : title) {
        if (forbidden.contains(ch) || ch.category() == QChar::Other_Control) {
            ch = '-';
        }
    }
    title.remove(QChar(0x2026)); // ellipsis added by NoteTab::titleFromText()
    title = title.trimmed();
    return title.isEmpty() ? QStringLiteral("note") : title;
}

//- MainWindowExtension --------------------------------
MainWindowExtension::MainWindowExtension(MainWindow* window, TextEdit* textEdit)
        : TextEditExtension(textEdit), mWindow(window) {
}

void MainWindowExtension::aboutToShowContextMenu(QMenu* menu, const QPoint&) {
    menu->addAction(mWindow->mSearchAction);
    menu->addSeparator();
    menu->addAction(mWindow->mNewTabAction);
    menu->addAction(mWindow->mOpenAction);
    menu->addAction(mWindow->mSaveAction);
    menu->addAction(mWindow->mSaveAsAction);
    menu->addAction(mWindow->mCloseTabAction);
    menu->addSeparator();
    menu->addAction(mWindow->mSettingsAction);
}

void MainWindowExtension::aboutToShowViewContextMenu(QMenu* menu, const QPoint&) {
    menu->addAction(mWindow->mIncreaseFontAction);
    menu->addAction(mWindow->mDecreaseFontAction);
    menu->addAction(mWindow->mResetFontAction);
    menu->addSeparator();
    menu->addAction(mWindow->mAlwaysOnTopAction);
}

//- MainWindow -----------------------------------------
MainWindow::MainWindow(QWidget* parent)
        : QMainWindow(parent)
        , mSettings(new Settings(this))
        , mTabWidget(new QTabWidget(this))
        , mNewTabButton(new QToolButton(this))
        , mSearchWidget(new SearchWidget(nullptr, this))
        , mSearchToolBar(new QToolBar(this))
        , mNewTabAction(new QAction(this))
        , mOpenAction(new QAction(this))
        , mSaveAction(new QAction(this))
        , mSaveAsAction(new QAction(this))
        , mCloseTabAction(new QAction(this))
        , mNextTabAction(new QAction(this))
        , mPreviousTabAction(new QAction(this))
        , mIncreaseFontAction(new QAction(this))
        , mDecreaseFontAction(new QAction(this))
        , mResetFontAction(new QAction(this))
        , mAlwaysOnTopAction(new QAction(this))
        , mSettingsAction(new QAction(this))
        , mSearchAction(new QAction(this))
        , mCloseSearchAction(new QAction(this)) {
    setWindowTitle(APP_HUMAN_NAME);

    setCentralWidget(mTabWidget);

    setupActions();
    setupTabWidget();
    setupSearchBar();
    loadSettings();
    restoreTabs();
}

MainWindow::~MainWindow() {
    saveAllNotes();
    saveSession();
    // The tabs are deleted after this destructor: do not react to their signals anymore
    mTabWidget->disconnect(this);
    mTabWidget->tabBar()->disconnect(this);
    for (int idx = 0; idx < mTabWidget->count(); ++idx) {
        auto tab = tabAt(idx);
        tab->disconnect(this);
        for (auto extension : tab->findChildren<QObject*>()) {
            extension->disconnect(this);
        }
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    QStringList failures;
    for (int idx = 0; idx < mTabWidget->count(); ++idx) {
        auto tab = tabAt(idx);
        if (!tab->saveIfModified()) {
            failures << QString("%1: %2").arg(tab->title(), tab->errorString());
        }
    }
    if (!failures.isEmpty()) {
        auto answer = QMessageBox::warning(
            this,
            tr("Could not save"),
            tr("These notes could not be saved:\n\n%1\n\nQuit anyway? Their changes will be lost.")
                .arg(failures.join('\n')),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            event->ignore();
            return;
        }
        // Do not try to save them again in the destructor
        for (int idx = 0; idx < mTabWidget->count(); ++idx) {
            tabAt(idx)->discardChanges();
        }
    }
    saveSession();
    QMainWindow::closeEvent(event);
}

void MainWindow::setupTabWidget() {
    mTabWidget->setDocumentMode(true);
    mTabWidget->setTabsClosable(true);
    mTabWidget->setMovable(true);
    mTabWidget->setUsesScrollButtons(true);
    mTabWidget->setElideMode(Qt::ElideRight);
    // Clicking a tab should not take the focus away from the text
    mTabWidget->tabBar()->setFocusPolicy(Qt::NoFocus);

    auto newTabButton = mNewTabButton;
    newTabButton->setAutoRaise(true);
    newTabButton->setFocusPolicy(Qt::NoFocus);
    // A text "+" uses the theme's text color: some icon themes draw their
    // "tab-new" icon too dark to be seen on a dark tab bar
    newTabButton->setText("+");
    QFont buttonFont = newTabButton->font();
    buttonFont.setPointSizeF(buttonFont.pointSizeF() * 1.4);
    newTabButton->setFont(buttonFont);
    newTabButton->setToolTip(
        tr("New Tab (%1)").arg(mNewTabAction->shortcut().toString(QKeySequence::NativeText)));
    connect(newTabButton, &QToolButton::clicked, this, &MainWindow::newTab);
    mTabWidget->setCornerWidget(newTabButton, Qt::TopRightCorner);

    connect(mTabWidget, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);
    connect(mTabWidget, &QTabWidget::currentChanged, this, &MainWindow::onCurrentTabChanged);
    connect(mTabWidget->tabBar(), &QTabBar::tabMoved, this, &MainWindow::saveSession);
    mTabWidget->tabBar()->installEventFilter(this);
}

void MainWindow::setupActions() {
    mNewTabAction->setText(tr("New Tab"));
    mNewTabAction->setShortcut(QKeySequence::New);
    connect(mNewTabAction, &QAction::triggered, this, &MainWindow::newTab);
    addAction(mNewTabAction);

    mOpenAction->setText(tr("Open..."));
    mOpenAction->setShortcut(QKeySequence::Open);
    connect(mOpenAction, &QAction::triggered, this, &MainWindow::openFiles);
    addAction(mOpenAction);

    mSaveAction->setText(tr("Save"));
    mSaveAction->setShortcut(QKeySequence::Save);
    connect(mSaveAction, &QAction::triggered, this, [this] { saveTab(currentTab()); });
    addAction(mSaveAction);

    mSaveAsAction->setText(tr("Save As..."));
    mSaveAsAction->setShortcut(Qt::CTRL | Qt::SHIFT | Qt::Key_S);
    connect(mSaveAsAction, &QAction::triggered, this, [this] { saveTabAs(currentTab()); });
    addAction(mSaveAsAction);

    mCloseTabAction->setText(tr("Close Tab"));
    mCloseTabAction->setShortcut(Qt::CTRL | Qt::Key_W);
    connect(mCloseTabAction, &QAction::triggered, this, &MainWindow::closeCurrentTab);
    addAction(mCloseTabAction);

    mNextTabAction->setShortcuts({Qt::CTRL | Qt::Key_Tab, Qt::CTRL | Qt::Key_PageDown});
    connect(mNextTabAction, &QAction::triggered, this, [this] { selectTab(1); });
    addAction(mNextTabAction);

    mPreviousTabAction->setShortcuts({Qt::CTRL | Qt::SHIFT | Qt::Key_Tab,
                                      Qt::CTRL | Qt::SHIFT | Qt::Key_Backtab,
                                      Qt::CTRL | Qt::Key_PageUp});
    connect(mPreviousTabAction, &QAction::triggered, this, [this] { selectTab(-1); });
    addAction(mPreviousTabAction);

    // Alt+1 to Alt+9 select a tab
    for (int idx = 0; idx < 9; ++idx) {
        auto action = new QAction(this);
        action->setShortcut(Qt::ALT | Qt::Key(Qt::Key_1 + idx));
        connect(action, &QAction::triggered, this, [this, idx] {
            if (idx < mTabWidget->count()) {
                mTabWidget->setCurrentIndex(idx);
            }
        });
        addAction(action);
    }

    mAlwaysOnTopAction->setCheckable(true);

    mIncreaseFontAction->setText(tr("Increase Font Size"));
    mIncreaseFontAction->setShortcut(QKeySequence::ZoomIn);

    mDecreaseFontAction->setText(tr("Decrease Font Size"));
    mDecreaseFontAction->setShortcut(QKeySequence::ZoomOut);

    mResetFontAction->setText(tr("Reset Font Size"));
    mResetFontAction->setShortcut(Qt::CTRL | Qt::Key_0);

    connect(mIncreaseFontAction, &QAction::triggered, this, [this] { adjustFontSize(1); });
    connect(mDecreaseFontAction, &QAction::triggered, this, [this] { adjustFontSize(-1); });
    connect(mResetFontAction, &QAction::triggered, this, &MainWindow::resetFontSize);

    addAction(mIncreaseFontAction);
    addAction(mDecreaseFontAction);
    addAction(mResetFontAction);

    mAlwaysOnTopAction->setText(tr("Always on Top"));
    mAlwaysOnTopAction->setShortcut(Qt::CTRL | Qt::Key_T);
    connect(mAlwaysOnTopAction, &QAction::toggled, this, &MainWindow::setAlwaysOnTop);
    addAction(mAlwaysOnTopAction);

    mSettingsAction->setText(tr("Settings | About..."));
    connect(mSettingsAction, &QAction::triggered, this, &MainWindow::showSettingsDialog);
    addAction(mSettingsAction);

    // Add find shortcut
    mSearchAction->setText(tr("Find"));
    mSearchAction->setShortcut(QKeySequence::Find);
    connect(mSearchAction, &QAction::triggered, this, &MainWindow::showSearchBar);
    addAction(mSearchAction);

    mCloseSearchAction->setShortcut(Qt::Key_Escape);
    connect(mCloseSearchAction, &QAction::triggered, this, &MainWindow::hideSearchBar);
    addAction(mCloseSearchAction);

    // Add the standard "quit" shortcut. Go through close() so that closeEvent() can save notes.
    auto quitAction = new QAction(this);
    quitAction->setShortcut(QKeySequence::Quit);
    connect(quitAction, &QAction::triggered, this, &QWidget::close);
    addAction(quitAction);
}

//- Tabs -----------------------------------------------
NoteTab* MainWindow::createTab(const QString& path) {
    auto tab = new NoteTab(path);
    tab->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    tab->addExtension(new LinkExtension(tab));
    tab->addExtension(new TaskExtension(tab));
    tab->addExtension(new IndentExtension(tab));

    WheelZoomExtension* wheelZoomExtension = new WheelZoomExtension(tab);
    tab->addExtension(wheelZoomExtension);
    connect(
        wheelZoomExtension, &WheelZoomExtension::adjustFontSize, this, &MainWindow::adjustFontSize);

    tab->addExtension(new MainWindowExtension(this, tab));
    tab->addExtension(new MoveLinesExtension(tab));

    tab->setFont(mSettings->font());
    connect(mSettings, &Settings::fontChanged, tab, &QPlainTextEdit::setFont);

    connect(tab, &NoteTab::titleChanged, this, [this, tab] {
        updateTabLabel(tab);
        if (tab == currentTab()) {
            updateWindowTitle();
        }
    });
    connect(tab, &NoteTab::saveStateChanged, this, [this, tab] { updateTabLabel(tab); });
    return tab;
}

NoteTab* MainWindow::currentTab() const {
    return static_cast<NoteTab*>(mTabWidget->currentWidget());
}

NoteTab* MainWindow::tabAt(int index) const {
    return static_cast<NoteTab*>(mTabWidget->widget(index));
}

NoteTab* MainWindow::findTab(const QString& path) const {
    QString wanted = normalizedPath(path);
    for (int idx = 0; idx < mTabWidget->count(); ++idx) {
        auto tab = tabAt(idx);
        if (normalizedPath(tab->path()) == wanted) {
            return tab;
        }
    }
    return nullptr;
}

void MainWindow::restoreTabs() {
    mRestoringTabs = true;
    auto paths = mSettings->openTabs();
    if (!paths.has_value()) {
        // First start with tabs support: open the single note of older versions
        auto tab = createTab(Settings::notePath());
        if (QFile::exists(tab->path())) {
            if (!tab->load()) {
                // Do not show an empty tab: typing in it would overwrite the file
                qWarning() << "Could not open" << tab->path() << ":" << tab->errorString();
                delete tab;
                tab = nullptr;
            }
        } else {
            tab->setPlainText(tr(
                "Welcome to Nanonote+!\n"
                "\n"
                "Nanonote+ is a minimalist note taking application.\n"
                "\n"
                "Anything you type here is automatically saved on your disk.\n"
                "\n"
                "Each note gets its own tab: press Ctrl+N for a new one, Ctrl+W to close it. To "
                "keep a note as a file somewhere else, press Ctrl+S. Ctrl+O opens an existing "
                "text file.\n"
                "\n"
                "The only UI is the context menu, try it out!\n"
                "\n"
                "As you can see in the context menu, Nanonote+ has an \"Always on Top\" mode. This "
                "feature is handy to keep the window around.\n"
                "\n"
                "It also has a few handy editing features, like auto-bullet lists:\n"
                "\n"
                "- Try to move the cursor at the end of this line and press Enter\n"
                "- This works for\n"
                "    - nested lists\n"
                "* asterisks\n"
                "- [ ] checkable list entries (checkboxes can be toggled with Ctrl+Enter or "
                "Ctrl+click)\n"
                "\n"
                "You can open URLs using Ctrl+click or Ctrl+G while your cursor is inside an URL.\n"
                "Try clicking on this one for example, to learn more tricks:\n"
                "\n"
                "https://github.com/mattjsim1/nanonote-plus/blob/HEAD/docs/tips.md\n"
                "\n"
                "That's all there is to say, now you can erase this text and start taking "
                "notes!\n"));
            // Make sure the welcome text gets saved
            tab->document()->setModified(true);
        }
        if (tab) {
            mTabWidget->addTab(tab, {});
            updateTabLabel(tab);
        }
    } else {
        for (const auto& path : paths.value()) {
            if (path.isEmpty() || findTab(path)) {
                continue;
            }
            auto tab = createTab(path);
            if (!tab->load()) {
                qWarning() << "Could not reopen" << path << ":" << tab->errorString();
                delete tab;
                continue;
            }
            mTabWidget->addTab(tab, {});
            updateTabLabel(tab);
        }
    }
    mRestoringTabs = false;

    if (mTabWidget->count() == 0) {
        newTab();
    } else {
        mTabWidget->setCurrentIndex(
            std::clamp(mSettings->currentTabIndex(), 0, mTabWidget->count() - 1));
    }
    onCurrentTabChanged();
}

void MainWindow::newTab() {
    QStringList openPaths;
    for (int idx = 0; idx < mTabWidget->count(); ++idx) {
        openPaths << tabAt(idx)->path();
    }
    auto tab = createTab(Settings::newNotePath(openPaths));
    tab->load();
    int index = mTabWidget->addTab(tab, {});
    updateTabLabel(tab);
    mTabWidget->setCurrentIndex(index);
    tab->setFocus();
    saveSession();
}

void MainWindow::openFiles() {
    QString dir;
    auto tab = currentTab();
    if (tab && !tab->isInternal()) {
        dir = QFileInfo(tab->path()).absolutePath();
    } else {
        dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    QString filters = tr(TEXT_FILES_FILTER) + ";;" + tr(ALL_FILES_FILTER);
    QStringList paths = QFileDialog::getOpenFileNames(this, tr("Open"), dir, filters);

    NoteTab* lastTab = nullptr;
    for (const auto& path : paths) {
        if (auto existing = findTab(path)) {
            lastTab = existing;
            continue;
        }
        auto tab = createTab(path);
        if (!tab->load()) {
            QMessageBox::warning(this,
                                 tr("Could not open file"),
                                 tr("Could not open %1:\n%2")
                                     .arg(QDir::toNativeSeparators(path), tab->errorString()));
            delete tab;
            continue;
        }
        mTabWidget->addTab(tab, {});
        updateTabLabel(tab);
        lastTab = tab;
    }
    if (lastTab) {
        mTabWidget->setCurrentWidget(lastTab);
        lastTab->setFocus();
    }
    saveSession();
}

bool MainWindow::saveTab(NoteTab* tab) {
    if (!tab) {
        return false;
    }
    if (tab->isInternal()) {
        // The note only exists inside Nanonote+: ask where to put it
        return saveTabAs(tab);
    }
    if (!tab->save()) {
        QMessageBox::warning(this,
                             tr("Could not save"),
                             tr("Could not save %1:\n%2")
                                 .arg(QDir::toNativeSeparators(tab->path()), tab->errorString()));
        return false;
    }
    return true;
}

bool MainWindow::saveTabAs(NoteTab* tab) {
    if (!tab) {
        return false;
    }
    QFileDialog dialog(this, tr("Save Note As"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setNameFilters({tr(TEXT_FILES_FILTER), tr(ALL_FILES_FILTER)});
    dialog.setDefaultSuffix("txt");
    if (tab->isInternal()) {
        dialog.setDirectory(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
        dialog.selectFile(fileNameFromTitle(tab->title()) + ".txt");
    } else {
        dialog.setDirectory(QFileInfo(tab->path()).absolutePath());
        dialog.selectFile(QFileInfo(tab->path()).fileName());
    }
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) {
        return false;
    }
    QString path = dialog.selectedFiles().constFirst();

    auto other = findTab(path);
    if (other && other != tab) {
        QMessageBox::warning(
            this,
            tr("Could not save"),
            tr("%1 is already open in another tab.").arg(QDir::toNativeSeparators(path)));
        return false;
    }
    if (!tab->saveAs(path)) {
        QMessageBox::warning(
            this,
            tr("Could not save"),
            tr("Could not save %1:\n%2").arg(QDir::toNativeSeparators(path), tab->errorString()));
        return false;
    }
    updateTabLabel(tab);
    updateWindowTitle();
    saveSession();
    return true;
}

bool MainWindow::closeTab(int index) {
    auto tab = tabAt(index);
    if (!tab) {
        return false;
    }

    if (tab->isInternal() && !tab->toPlainText().trimmed().isEmpty()) {
        mTabWidget->setCurrentIndex(index);
        QMessageBox box(QMessageBox::Question,
                        tr("Close Tab"),
                        tr("\"%1\" is only stored inside %2. Do you want to save it to a file "
                           "before closing the tab?")
                            .arg(tab->title(), APP_HUMAN_NAME),
                        QMessageBox::NoButton,
                        this);
        box.setInformativeText(tr("If you don't, the note will be moved to the trash."));
        auto saveButton = box.addButton(QMessageBox::Save);
        auto trashButton = box.addButton(tr("Move to Trash"), QMessageBox::DestructiveRole);
        box.addButton(QMessageBox::Cancel);
        box.setDefaultButton(saveButton);
        box.exec();
        if (box.clickedButton() == saveButton) {
            if (!saveTabAs(tab)) {
                return false;
            }
        } else if (box.clickedButton() != trashButton) {
            return false;
        }
    }

    if (tab->isInternal()) {
        // Either empty, or the user chose to move it to the trash
        tab->discardChanges();
        QString path = tab->path();
        if (QFile::exists(path)) {
            bool isEmpty = QFileInfo(path).size() == 0 || tab->toPlainText().trimmed().isEmpty();
            bool removed = isEmpty ? QFile::remove(path) : QFile::moveToTrash(path);
            if (!removed && !isEmpty) {
                auto answer = QMessageBox::warning(
                    this,
                    tr("Close Tab"),
                    tr("The note could not be moved to the trash. Delete it permanently?"),
                    QMessageBox::Yes | QMessageBox::Cancel,
                    QMessageBox::Cancel);
                if (answer != QMessageBox::Yes) {
                    return false;
                }
                QFile::remove(path);
            }
        }
    } else if (!tab->saveIfModified()) {
        auto answer = QMessageBox::warning(
            this,
            tr("Close Tab"),
            tr("Could not save %1:\n%2\n\nClose the tab anyway? Its changes will be lost.")
                .arg(QDir::toNativeSeparators(tab->path()), tab->errorString()),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return false;
        }
        tab->discardChanges();
    }

    mTabWidget->removeTab(mTabWidget->indexOf(tab));
    tab->deleteLater();
    if (mTabWidget->count() == 0) {
        newTab();
    }
    saveSession();
    return true;
}

void MainWindow::closeCurrentTab() {
    closeTab(mTabWidget->currentIndex());
}

void MainWindow::selectTab(int delta) {
    int count = mTabWidget->count();
    if (count < 2) {
        return;
    }
    mTabWidget->setCurrentIndex((mTabWidget->currentIndex() + delta + count) % count);
}

void MainWindow::onCurrentTabChanged() {
    if (mRestoringTabs) {
        return;
    }
    updateNewTabButtonHeight();
    auto tab = currentTab();
    mSearchWidget->setTextEdit(tab);
    updateWindowTitle();
    if (tab && !mSearchWidget->isAncestorOf(QApplication::focusWidget())) {
        tab->setFocus();
    }
    saveSession();
}

void MainWindow::updateTabLabel(NoteTab* tab) {
    int index = mTabWidget->indexOf(tab);
    if (index == -1) {
        return;
    }
    // '&' would otherwise be turned into a keyboard accelerator
    mTabWidget->setTabText(index, QString(tab->title()).replace('&', "&&"));

    QString toolTip = tab->isInternal()
                          ? tr("Stored inside %1 (Ctrl+S to save it to a file)").arg(APP_HUMAN_NAME)
                          : QDir::toNativeSeparators(tab->path());
    if (tab->errorString().isEmpty()) {
        mTabWidget->setTabIcon(index, {});
    } else {
        mTabWidget->setTabIcon(index, style()->standardIcon(QStyle::SP_MessageBoxWarning));
        toolTip += '\n' + tr("Could not save: %1").arg(tab->errorString());
    }
    mTabWidget->setTabToolTip(index, toolTip);
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == mTabWidget->tabBar() && event->type() == QEvent::Resize) {
        updateNewTabButtonHeight();
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::updateNewTabButtonHeight() {
    // The tab widget draws the line under the tab bar below its corner widget
    // too, at the bottom of that widget: keep the button as tall as the tabs so
    // that the line stays straight
    auto tabBar = mTabWidget->tabBar();
    int height = tabBar->isVisible() ? tabBar->height() : tabBar->sizeHint().height();
    if (height > 0 && height != mNewTabButton->height()) {
        mNewTabButton->setFixedHeight(height);
    }
}

void MainWindow::updateWindowTitle() {
    auto tab = currentTab();
    setWindowTitle(tab ? QString("%1 - %2").arg(tab->title(), APP_HUMAN_NAME)
                       : QString(APP_HUMAN_NAME));
}

void MainWindow::saveAllNotes() {
    for (int idx = 0; idx < mTabWidget->count(); ++idx) {
        auto tab = tabAt(idx);
        if (!tab->saveIfModified()) {
            qWarning() << "Could not save" << tab->path() << ":" << tab->errorString();
        }
    }
}

void MainWindow::saveSession() {
    if (mRestoringTabs) {
        return;
    }
    QStringList paths;
    for (int idx = 0; idx < mTabWidget->count(); ++idx) {
        paths << tabAt(idx)->path();
    }
    mSettings->setOpenTabs(paths);
    mSettings->setCurrentTabIndex(mTabWidget->currentIndex());
    saveSettings();
}

//- Settings -------------------------------------------
static QRect clampRect(const QRect& rect_, const QRect& container) {
    QRect rect = rect_;
    if (rect.right() > container.right()) {
        rect.moveRight(container.right());
    }
    if (rect.bottom() > container.bottom()) {
        rect.moveBottom(container.bottom());
    }
    if (rect.left() < container.left()) {
        rect.moveLeft(container.left());
    }
    if (rect.top() < container.top()) {
        rect.moveTop(container.top());
    }
    return rect;
}

void MainWindow::loadSettings() {
    mSettings->load();

    QRect geometry = mSettings->geometry();
    if (geometry.isValid()) {
        QRect screenRect = QGuiApplication::primaryScreen()->availableGeometry();
        geometry = clampRect(geometry, screenRect);
        setGeometry(geometry);
    }

    mAlwaysOnTopAction->setChecked(mSettings->alwaysOnTop());
}

void MainWindow::saveSettings() {
    mSettings->setGeometry(geometry());
    mSettings->save();
}

void MainWindow::adjustFontSize(int delta) {
    QFont font = mSettings->font();
    font.setPointSize(font.pointSize() + delta);
    mSettings->setFont(font);
    saveSettings();
}

void MainWindow::resetFontSize() {
    QFont font = mSettings->font();
    QFont defaultFont = mSettings->defaultFont();
    font.setPointSize(defaultFont.pointSize());
    mSettings->setFont(font);
    saveSettings();
}

void MainWindow::setAlwaysOnTop(bool onTop) {
    Qt::WindowFlags flags = windowFlags();
    flags.setFlag(Qt::WindowStaysOnTopHint, onTop);
    setWindowFlags(flags);
    show();
    mSettings->setAlwaysOnTop(onTop);
    saveSettings();
}

void MainWindow::showSettingsDialog() {
    if (!mSettingsDialog) {
        mSettingsDialog = new SettingsDialog(mSettings, this);
    }
    mSettingsDialog->show();
}

void MainWindow::setupSearchBar() {
    connect(mSearchWidget, &SearchWidget::closeClicked, this, &MainWindow::hideSearchBar);

    mSearchToolBar->addWidget(mSearchWidget);
    mSearchToolBar->setVisible(false);
    mSearchToolBar->setMovable(false);
    addToolBar(Qt::BottomToolBarArea, mSearchToolBar);
}

void MainWindow::showSearchBar() {
    if (mSearchToolBar->isVisible()) {
        mSearchWidget->setFocus();
    } else {
        auto tab = currentTab();
        mSearchWidget->initialize(tab ? tab->textCursor().selectedText() : QString());
        mSearchToolBar->show();
    }
}

void MainWindow::hideSearchBar() {
    mSearchWidget->uninitialize();
    mSearchToolBar->hide();
}
