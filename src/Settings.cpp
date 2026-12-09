#include "Settings.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QSettings>
#include <QStandardPaths>

Settings::Settings(QObject* parent) : QObject(parent) {
}

QString Settings::notePath() {
    return notesDir() + "/nanonote.txt";
}

QString Settings::notesDir() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString Settings::newNotePath(const QStringList& takenPaths) {
    QString stem =
        notesDir() + "/notes/note-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
    QString path = stem + ".txt";
    for (int idx = 2; QFileInfo::exists(path) || takenPaths.contains(path); ++idx) {
        path = QString("%1-%2.txt").arg(stem).arg(idx);
    }
    return path;
}

bool Settings::isInternalPath(const QString& path) {
    QString dir = QDir::cleanPath(QFileInfo(notesDir()).absoluteFilePath()) + '/';
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath()).startsWith(dir);
}

void Settings::load() {
    QSettings settings;
    QRect geometry = settings.value("geometry").toRect();
    if (geometry.isValid()) {
        setGeometry(geometry);
    }

    QVariant fontVariant = settings.value("font");
    if (fontVariant.canConvert<QFont>()) {
        setFont(fontVariant.value<QFont>());
    } else {
        setFont(defaultFont());
    }

    setAlwaysOnTop(settings.value("alwaysOnTop").toBool());

    if (settings.contains("openTabs")) {
        mOpenTabs = settings.value("openTabs").toStringList();
    }
    mCurrentTabIndex = settings.value("currentTabIndex", 0).toInt();
}

void Settings::save() {
    QSettings settings;
    settings.setValue("geometry", geometry());
    settings.setValue("font", font());
    settings.setValue("alwaysOnTop", alwaysOnTop());
    if (mOpenTabs.has_value()) {
        settings.setValue("openTabs", mOpenTabs.value());
    }
    settings.setValue("currentTabIndex", mCurrentTabIndex);
}

QFont Settings::defaultFont() const {
    return QFontDatabase::systemFont(QFontDatabase::FixedFont);
}

bool Settings::alwaysOnTop() const {
    return mAlwaysOnTop;
}

void Settings::setAlwaysOnTop(bool value) {
    if (mAlwaysOnTop == value) {
        return;
    }
    mAlwaysOnTop = value;
    alwaysOnTopChanged(value);
}

QFont Settings::font() const {
    return mFont;
}

void Settings::setFont(const QFont& value) {
    if (mFont == value) {
        return;
    }
    mFont = value;
    fontChanged(value);
}

QRect Settings::geometry() const {
    return mGeometry;
}

void Settings::setGeometry(const QRect& value) {
    if (mGeometry == value) {
        return;
    }
    mGeometry = value;
    geometryChanged(value);
}

std::optional<QStringList> Settings::openTabs() const {
    return mOpenTabs;
}

void Settings::setOpenTabs(const QStringList& paths) {
    mOpenTabs = paths;
}

int Settings::currentTabIndex() const {
    return mCurrentTabIndex;
}

void Settings::setCurrentTabIndex(int index) {
    mCurrentTabIndex = index;
}
