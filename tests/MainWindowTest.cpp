#include "MainWindow.h"
#include "NoteTab.h"
#include "SearchWidget.h"
#include "Settings.h"

#include "TempDataHome.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTest>
#include <QTimer>

#include <catch2/catch_all.hpp>

#include <memory>

static QTabWidget* tabWidget(MainWindow* window) {
    return window->findChild<QTabWidget*>();
}

static NoteTab* tabAt(MainWindow* window, int index) {
    return static_cast<NoteTab*>(tabWidget(window)->widget(index));
}

static NoteTab* currentTab(MainWindow* window) {
    return static_cast<NoteTab*>(tabWidget(window)->currentWidget());
}

static QAction* findAction(MainWindow* window, const QString& text) {
    for (auto action : window->findChildren<QAction*>()) {
        if (action->text() == text) {
            return action;
        }
    }
    return nullptr;
}

/// Clicks the button labelled buttonText in the next message box which opens
static void clickInNextMessageBox(const QString& buttonText) {
    auto timer = new QTimer;
    timer->setInterval(10);
    QObject::connect(timer, &QTimer::timeout, timer, [timer, buttonText] {
        auto box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box) {
            return;
        }
        for (auto button : box->buttons()) {
            if (button->text().remove('&') == buttonText) {
                timer->deleteLater();
                button->click();
                return;
            }
        }
    });
    timer->start();
}

TEST_CASE("MainWindow tabs") {
    TempDataHome dataHome;
    auto window = std::make_unique<MainWindow>();
    window->show();
    REQUIRE(QTest::qWaitForWindowExposed(window.get()));

    SECTION("first start shows the welcome note") {
        REQUIRE(tabWidget(window.get())->count() == 1);
        auto tab = currentTab(window.get());
        CHECK(tab->path() == Settings::notePath());
        CHECK(tab->toPlainText().startsWith("Welcome to Nanonote+!"));
        CHECK(tabWidget(window.get())->tabText(0) == "Welcome to Nanonote+!");
        CHECK(window->windowTitle() == "Welcome to Nanonote+! - Nanonote+");
    }

    SECTION("new tabs, switching, and restoring them on next start") {
        findAction(window.get(), "New Tab")->trigger();
        REQUIRE(tabWidget(window.get())->count() == 2);
        CHECK(tabWidget(window.get())->currentIndex() == 1);
        auto tab = currentTab(window.get());
        CHECK(tab->isInternal());
        CHECK(tabWidget(window.get())->tabText(1) == "New Note");

        QTest::keyClicks(tab, "Second note");
        CHECK(tabWidget(window.get())->tabText(1) == "Second note");
        CHECK(window->windowTitle() == "Second note - Nanonote+");

        // Ctrl+Tab must reach the window even though the text edit has the focus
        if (QTest::qWaitForWindowActive(window.get())) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ControlModifier);
            CHECK(tabWidget(window.get())->currentIndex() == 0);
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ControlModifier);
            CHECK(tabWidget(window.get())->currentIndex() == 1);
        } else {
            WARN("Window could not be activated, Ctrl+Tab not tested");
        }

        QString secondPath = tab->path();
        window.reset();
        CHECK(QFile::exists(secondPath));

        window = std::make_unique<MainWindow>();
        REQUIRE(tabWidget(window.get())->count() == 2);
        CHECK(tabWidget(window.get())->currentIndex() == 1);
        CHECK(tabAt(window.get(), 0)->toPlainText().startsWith("Welcome to Nanonote+!"));
        CHECK(tabAt(window.get(), 1)->toPlainText() == "Second note");
        CHECK(tabAt(window.get(), 1)->path() == secondPath);
    }

    SECTION("closing an empty tab does not ask anything") {
        findAction(window.get(), "New Tab")->trigger();
        REQUIRE(tabWidget(window.get())->count() == 2);
        findAction(window.get(), "Close Tab")->trigger();
        CHECK(tabWidget(window.get())->count() == 1);
    }

    SECTION("closing a note moves it to the trash after confirmation") {
        auto tab = currentTab(window.get());
        REQUIRE(tab->save());
        QString path = tab->path();
        REQUIRE(QFile::exists(path));

        SECTION("cancel") {
            clickInNextMessageBox("Cancel");
            findAction(window.get(), "Close Tab")->trigger();
            CHECK(tabWidget(window.get())->count() == 1);
            CHECK(currentTab(window.get()) == tab);
            CHECK(QFile::exists(path));
        }

        SECTION("move to trash") {
            clickInNextMessageBox("Move to Trash");
            findAction(window.get(), "Close Tab")->trigger();
            CHECK(!QFile::exists(path));
            QString trashDir =
                QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                "/Trash/files";
            CHECK(QFile::exists(trashDir + "/nanonote.txt"));

            // Closing the last tab leaves an empty one
            REQUIRE(tabWidget(window.get())->count() == 1);
            CHECK(currentTab(window.get())->toPlainText().isEmpty());
            CHECK(currentTab(window.get())->path() != path);
        }
    }

    SECTION("the search bar follows the current tab") {
        auto first = currentTab(window.get());
        findAction(window.get(), "New Tab")->trigger();
        auto second = currentTab(window.get());
        second->setPlainText("needle in a haystack");

        findAction(window.get(), "Find")->trigger();
        auto searchWidget = window->findChild<SearchWidget*>();
        REQUIRE(searchWidget->isVisible());
        searchWidget->initialize("needle");
        CHECK(second->extraSelections().size() == 1);

        tabWidget(window.get())->setCurrentIndex(0);
        CHECK(second->extraSelections().isEmpty());
        CHECK(first->extraSelections().isEmpty());

        // Typing in the newly current tab searches in it, not in the old one
        first->setPlainText("needle needle");
        CHECK(first->extraSelections().size() == 2);
    }
}
