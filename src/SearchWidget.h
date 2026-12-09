#pragma once

#include <QPointer>
#include <QTextCursor>
#include <QTextDocument>
#include <QWidget>

#include <memory>
#include <optional>
#include <vector>

class TextEdit;

namespace Ui {
class SearchWidget;
}

class SearchWidget : public QWidget {
    Q_OBJECT

public:
    explicit SearchWidget(TextEdit* textEdit, QWidget* parent = nullptr);
    ~SearchWidget();

    void initialize(const QString& text);
    void uninitialize();

    /// Makes the widget search in another TextEdit (used when switching tabs)
    void setTextEdit(TextEdit* textEdit);

signals:
    void closeClicked();

private:
    void selectNextMatch();
    void selectPreviousMatch();
    void onDocumentChanged();
    void selectCurrentMatch();
    void updateCountLabel();
    void highlightMatches();
    void removeHighlights();
    void onLineEditChanged();
    void search();
    void updateMatchPositions();
    void updateLineEdit();

    const std::unique_ptr<Ui::SearchWidget> mUi;
    QPointer<TextEdit> mTextEdit;
    QMetaObject::Connection mTextChangedConnection;

    std::vector<int> mMatchPositions;
    // The content of the TextEdit last time we did a search
    QString mPreviousText;
    std::optional<std::size_t> mCurrentMatch;
};
