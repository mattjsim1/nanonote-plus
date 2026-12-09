#include "MainWindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

#include <singleapplication.h>

#include "BuildConfig.h"
#include "Resources.h"

static void loadTranslations(QObject* parent) {
    QLocale locale;

    auto qtTranslator = new QTranslator(parent);
    auto qtTranslationsDir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (qtTranslator->load(locale, "qtbase", "_", qtTranslationsDir)) {
        QCoreApplication::installTranslator(qtTranslator);
    }

    std::optional<QString> translationsDir = Resources::findDir("translations");
    if (!translationsDir.has_value()) {
        return;
    }
    auto translator = new QTranslator(parent);
    if (translator->load(locale, APP_NAME, "_", translationsDir.value())) {
        QCoreApplication::installTranslator(translator);
    }
}

int main(int argc, char* argv[]) {
    SingleApplication app(argc, argv);
    Q_INIT_RESOURCE(app);
    app.setOrganizationName(ORGANIZATION_NAME);
    app.setApplicationName(APP_NAME);
    app.setApplicationVersion(APP_VERSION);
    app.setApplicationDisplayName(APP_HUMAN_NAME);
    // Lets the desktop match the window with its menu entry and icon
    app.setDesktopFileName(APP_ID);

    QIcon icon;
    icon.addPixmap(QString(":/appicon/sc-apps-%1.svg").arg(APP_NAME));
    // Use pixel-based images to get a sharp icon in Plasma task switcher
    for (int size : {256, 512, 1024}) {
        icon.addPixmap(QString(":/appicon/%1-apps-%2.png").arg(size).arg(APP_NAME));
    }
    app.setWindowIcon(icon);

    loadTranslations(&app);

    MainWindow window;

    QObject::connect(&app, &SingleApplication::instanceStarted, [&window] {
        window.raise();
        window.activateWindow();
    });

    window.show();

    return app.exec();
}
