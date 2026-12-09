#include "NoteTab.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringDecoder>
#include <QTextBlock>
#include <QTimer>

#include <chrono>

#include "Settings.h"

using namespace std::chrono_literals;

static constexpr auto AUTOSAVE_INTERVAL = 1s;
static constexpr int MAX_TITLE_LENGTH = 30;

/// Removes indentation and list, task or heading markers from a line
static QString cleanLine(const QString& line) {
    static const QRegularExpression prefixRx(R"(^\s*(?:[-*]\s+(?:\[[ xX]\]\s*)?|#+\s*)?)");
    return QString(line).remove(prefixRx).trimmed();
}

static QString elide(const QString& text) {
    if (text.length() <= MAX_TITLE_LENGTH) {
        return text;
    }
    return text.left(MAX_TITLE_LENGTH - 1).trimmed() + QChar(0x2026);
}

NoteTab::NoteTab(const QString& path, QWidget* parent)
        : TextEdit(parent), mPath(path), mAutoSaveTimer(new QTimer(this)) {
    mAutoSaveTimer->setInterval(AUTOSAVE_INTERVAL);
    mAutoSaveTimer->setSingleShot(true);
    connect(mAutoSaveTimer, &QTimer::timeout, this, &NoteTab::saveIfModified);
    connect(this, &QPlainTextEdit::textChanged, this, &NoteTab::onTextChanged);
    updateTitle();
}

QString NoteTab::path() const {
    return mPath;
}

bool NoteTab::isInternal() const {
    return Settings::isInternalPath(mPath);
}

QString NoteTab::title() const {
    return mTitle;
}

QString NoteTab::errorString() const {
    return mErrorString;
}

bool NoteTab::hasUnsavedChanges() const {
    return document()->isModified();
}

void NoteTab::discardChanges() {
    mAutoSaveTimer->stop();
    document()->setModified(false);
}

QString NoteTab::titleFromText(const QString& text) {
    for (const auto& line : text.split('\n')) {
        QString cleaned = cleanLine(line);
        if (!cleaned.isEmpty()) {
            return elide(cleaned);
        }
    }
    return tr("New Note");
}

bool NoteTab::load() {
    QFile file(mPath);
    if (!file.exists()) {
        if (isInternal()) {
            // A new note which has not been saved yet
            setPlainText({});
            document()->setModified(false);
            return true;
        }
        mErrorString = tr("The file does not exist.");
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        mErrorString = file.errorString();
        return false;
    }
    QByteArray data = file.readAll();

    // Refuse anything which is not UTF-8 text: since notes are saved
    // automatically, opening a binary file could otherwise corrupt it.
    if (data.contains('\0')) {
        mErrorString = tr("This does not look like a text file.");
        return false;
    }
    // Stateless, so that a truncated sequence at the end counts as an error
    QStringDecoder decoder(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    QString text = decoder(data);
    if (decoder.hasError()) {
        mErrorString = tr("This file is not UTF-8 text.");
        return false;
    }

    mUseCrLf = text.contains(QStringLiteral("\r\n"));
    setPlainText(text);
    document()->setModified(false);
    mAutoSaveTimer->stop();
    setErrorString({});
    return true;
}

bool NoteTab::save() {
    mAutoSaveTimer->stop();
    if (!writeTo(mPath)) {
        return false;
    }
    document()->setModified(false);
    return true;
}

bool NoteTab::saveIfModified() {
    if (!hasUnsavedChanges()) {
        return true;
    }
    return save();
}

bool NoteTab::saveAs(const QString& newPath) {
    if (QFileInfo(newPath).absoluteFilePath() == QFileInfo(mPath).absoluteFilePath()) {
        return save();
    }
    mAutoSaveTimer->stop();
    if (!writeTo(newPath)) {
        return false;
    }
    QString oldPath = mPath;
    bool wasInternal = isInternal();
    mPath = newPath;
    document()->setModified(false);
    if (wasInternal && QFile::exists(oldPath)) {
        // The note now lives in newPath, do not leave a copy behind
        QFile::remove(oldPath);
    }
    updateTitle();
    return true;
}

void NoteTab::onTextChanged() {
    if (hasUnsavedChanges()) {
        mAutoSaveTimer->start();
    }
    updateTitle();
}

void NoteTab::updateTitle() {
    QString title;
    if (isInternal()) {
        for (auto block = document()->firstBlock(); block.isValid(); block = block.next()) {
            QString cleaned = cleanLine(block.text());
            if (!cleaned.isEmpty()) {
                title = elide(cleaned);
                break;
            }
        }
        if (title.isEmpty()) {
            title = tr("New Note");
        }
    } else {
        title = QFileInfo(mPath).fileName();
    }
    if (title != mTitle) {
        mTitle = title;
        emit titleChanged();
    }
}

bool NoteTab::writeTo(const QString& path) {
    QString dirPath = QFileInfo(path).absolutePath();
    if (!QDir(dirPath).mkpath(".")) {
        setErrorString(tr("Could not create the folder %1.").arg(dirPath));
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setErrorString(file.errorString());
        return false;
    }
    QString text = toPlainText();
    if (mUseCrLf) {
        text.replace('\n', QStringLiteral("\r\n"));
    }
    file.write(text.toUtf8());
    if (!file.commit()) {
        setErrorString(file.errorString());
        return false;
    }
    setErrorString({});
    return true;
}

void NoteTab::setErrorString(const QString& error) {
    if (error == mErrorString) {
        return;
    }
    mErrorString = error;
    emit saveStateChanged();
}
