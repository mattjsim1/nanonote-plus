#include "SettingsDialog.h"
#include "ui_SettingsDialog.h"

#include <QSpinBox>
#include <QUrl>

#include "Settings.h"

static constexpr char PROJECT_URL[] = "https://github.com/mattjsim1/nanonote-plus/";
static constexpr char ORIGINAL_PROJECT_URL[] = "https://github.com/agateau/nanonote/";
static constexpr char SUPPORT_URL[] = "https://agateau.com/support/";
static constexpr char TIPS_URL[] =
    "https://github.com/mattjsim1/nanonote-plus/blob/HEAD/docs/tips.md";

SettingsDialog::SettingsDialog(Settings* settings, QWidget* parent)
        : QDialog(parent), ui(new Ui::SettingsDialog), mSettings(settings) {
    ui->setupUi(this);
    setupConfigTab();
    setupAboutTab();
    ui->tabWidget->setCurrentIndex(0);

    updateFontFromSettings();

    connect(mSettings, &Settings::fontChanged, this, &SettingsDialog::updateFontFromSettings);

    connect(ui->fontComboBox, &QFontComboBox::currentFontChanged, mSettings, &Settings::setFont);
    connect(ui->fontSizeSpinBox, &QSpinBox::valueChanged, this, [this](int value) {
        auto font = mSettings->font();
        font.setPointSize(value);
        mSettings->setFont(font);
    });
}

SettingsDialog::~SettingsDialog() {
    delete ui;
}

void SettingsDialog::setupConfigTab() {
    auto url = QUrl::fromLocalFile(Settings::notesDir());
    auto encodedUrl = QString::fromUtf8(url.toEncoded());
    auto noteLink =
        QString("<html><a href='%1'>%2</a></html>").arg(encodedUrl, Settings::notesDir());
    ui->noteLocationLabel->setText(noteLink);
}

void SettingsDialog::setupAboutTab() {
    // Do not use C++ raw strings here, the lupdate shipped with Ubuntu 18.04 does not understand
    // them
    auto text = tr("<h2>Nanonote+ %1</h2>\n"
                   "<p>A minimalist note taking application, with tabs.</p>\n"
                   "<p>\n"
                   "&bull; Project page: <a href='%2'>%2</a><br>\n"
                   "&bull; Tips and tricks: <a href='%3'>%3</a>\n"
                   "</p>\n",
                   "%1: version, %2: project url, %3: tips and trick page url")
                    .arg(qApp->applicationVersion(), PROJECT_URL, TIPS_URL);
    ui->aboutLabel->setText(text);

    text = tr("<p>Nanonote+ is based on <a href='%1'>Nanonote</a> by Aurélien Gâteau, and is "
              "not affiliated with it.</p>\n"
              "<p>If you enjoy it, consider <a href='%2'>supporting his work</a> on free and "
              "open source software.</p>",
              "%1: original project url, %2: support url")
               .arg(ORIGINAL_PROJECT_URL, SUPPORT_URL);
    ui->supportLabel->setText(text);
}

void SettingsDialog::updateFontFromSettings() {
    ui->fontComboBox->setCurrentFont(mSettings->font());
    ui->fontSizeSpinBox->setValue(mSettings->font().pointSize());
}
