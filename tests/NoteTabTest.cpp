#include "NoteTab.h"
#include "Settings.h"

#include "TempDataHome.h"

#include <QFile>
#include <QTest>

#include <catch2/catch_all.hpp>

static QByteArray readFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

static void writeFile(const QString& path, const QByteArray& data) {
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly));
    file.write(data);
}

TEST_CASE("NoteTab::titleFromText") {
    CHECK(NoteTab::titleFromText("") == "New Note");
    CHECK(NoteTab::titleFromText("\n  \n") == "New Note");
    CHECK(NoteTab::titleFromText("\n\n  Groceries\nmilk") == "Groceries");
    CHECK(NoteTab::titleFromText("- [ ] buy milk") == "buy milk");
    CHECK(NoteTab::titleFromText("- [x] done") == "done");
    CHECK(NoteTab::titleFromText("* item") == "item");
    CHECK(NoteTab::titleFromText("## Heading") == "Heading");
    CHECK(NoteTab::titleFromText("- \nsecond") == "second");

    QString title = NoteTab::titleFromText(QString(50, 'a'));
    CHECK(title.length() == 30);
    CHECK(title.endsWith(QChar(0x2026)));
}

TEST_CASE("NoteTab") {
    TempDataHome dataHome;

    SECTION("internal note: save and load") {
        QString path = Settings::newNotePath();
        NoteTab tab(path);
        CHECK(tab.isInternal());
        REQUIRE(tab.load()); // Does not exist yet, but that's fine for an internal note
        CHECK(tab.title() == "New Note");

        tab.insertPlainText("Shopping\nmilk");
        CHECK(tab.hasUnsavedChanges());
        CHECK(tab.title() == "Shopping");
        REQUIRE(tab.save());
        CHECK(!tab.hasUnsavedChanges());
        CHECK(readFile(path) == "Shopping\nmilk");

        NoteTab tab2(path);
        REQUIRE(tab2.load());
        CHECK(tab2.toPlainText() == "Shopping\nmilk");
        CHECK(!tab2.hasUnsavedChanges());
    }

    SECTION("changes are saved automatically") {
        QString path = Settings::newNotePath();
        NoteTab tab(path);
        REQUIRE(tab.load());
        tab.insertPlainText("autosaved");
        CHECK(QTest::qWaitFor([&path] { return readFile(path) == "autosaved"; }, 3000));
        CHECK(!tab.hasUnsavedChanges());
    }

    SECTION("save as moves an internal note") {
        QString oldPath = Settings::newNotePath();
        NoteTab tab(oldPath);
        REQUIRE(tab.load());
        tab.insertPlainText("hello");
        REQUIRE(tab.save());
        REQUIRE(QFile::exists(oldPath));

        QString newPath = dataHome.externalDir() + "/hello.txt";
        REQUIRE(tab.saveAs(newPath));
        CHECK(tab.path() == newPath);
        CHECK(!tab.isInternal());
        CHECK(tab.title() == "hello.txt");
        CHECK(readFile(newPath) == "hello");
        CHECK(!QFile::exists(oldPath));
    }

    SECTION("save as keeps the original of an external file") {
        QString oldPath = dataHome.externalDir() + "/a.txt";
        writeFile(oldPath, "content");
        NoteTab tab(oldPath);
        REQUIRE(tab.load());
        CHECK(!tab.isInternal());

        QString newPath = dataHome.externalDir() + "/b.txt";
        REQUIRE(tab.saveAs(newPath));
        CHECK(readFile(oldPath) == "content");
        CHECK(readFile(newPath) == "content");
    }

    SECTION("Windows line endings are kept") {
        QString path = dataHome.externalDir() + "/windows.txt";
        writeFile(path, "one\r\ntwo\r\n");
        NoteTab tab(path);
        REQUIRE(tab.load());
        CHECK(tab.toPlainText() == "one\ntwo\n");
        tab.moveCursor(QTextCursor::End);
        tab.insertPlainText("three");
        REQUIRE(tab.save());
        CHECK(readFile(path) == "one\r\ntwo\r\nthree");
    }

    SECTION("a missing external file cannot be loaded") {
        NoteTab tab(dataHome.externalDir() + "/missing.txt");
        CHECK(!tab.load());
        CHECK(!tab.errorString().isEmpty());
    }

    SECTION("binary files are refused") {
        QString path = dataHome.externalDir() + "/image.png";
        writeFile(path, QByteArray("\x89PNG\r\n\x1a\n\0\0\0", 11));
        NoteTab tab(path);
        CHECK(!tab.load());
    }

    SECTION("non-UTF-8 files are refused") {
        QString path = dataHome.externalDir() + "/latin1.txt";
        writeFile(path, "caf\xe9");
        NoteTab tab(path);
        CHECK(!tab.load());
    }

    SECTION("save failures are reported") {
        QString path = dataHome.externalDir() + "/no-such-dir-and-not-creatable";
        writeFile(path, "a file, not a folder");
        NoteTab tab(path + "/note.txt");
        tab.insertPlainText("x");
        CHECK(!tab.save());
        CHECK(!tab.errorString().isEmpty());
        CHECK(tab.hasUnsavedChanges());
    }
}

TEST_CASE("Settings::newNotePath") {
    TempDataHome dataHome;
    QString first = Settings::newNotePath();
    CHECK(Settings::isInternalPath(first));
    QString second = Settings::newNotePath({first});
    CHECK(second != first);
    CHECK(Settings::isInternalPath(second));
    CHECK(!Settings::isInternalPath(dataHome.externalDir() + "/x.txt"));
}
