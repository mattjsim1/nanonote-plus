#include "TempDataHome.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

TempDataHome::TempDataHome()
        : mOldDataHome(qgetenv("XDG_DATA_HOME"))
        , mOldOrganizationName(QCoreApplication::organizationName())
        , mOldApplicationName(QCoreApplication::applicationName()) {
    Q_ASSERT(mDir.isValid());
    QDir dir(mDir.path());
    dir.mkpath("data");
    dir.mkpath("config");
    dir.mkpath("external");
    qputenv("XDG_DATA_HOME", (mDir.path() + "/data").toLocal8Bit());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, mDir.path() + "/config");
    QCoreApplication::setOrganizationName("mattjsim1");
    QCoreApplication::setApplicationName("nanonote-tests");
}

TempDataHome::~TempDataHome() {
    if (mOldDataHome.isNull()) {
        qunsetenv("XDG_DATA_HOME");
    } else {
        qputenv("XDG_DATA_HOME", mOldDataHome);
    }
    QCoreApplication::setOrganizationName(mOldOrganizationName);
    QCoreApplication::setApplicationName(mOldApplicationName);
}

QString TempDataHome::externalDir() const {
    return mDir.path() + "/external";
}
