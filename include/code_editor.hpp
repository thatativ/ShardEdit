#pragma once
#include <QPlainTextEdit>
#include <QWidget>

class LineNumberArea;

// QPlainTextEdit uses a proper block-based layout internally, unlike QTextEdit which
// shits itself and eats 2GB of RAM the moment you load a 50MB crash log.
class CodeEditor : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit CodeEditor(QWidget* parent = nullptr);

    void lineNumberAreaPaintEvent(QPaintEvent* event);
    int lineNumberAreaWidth() const;
    void resetZoom();
    int zoomPercent() const;

    QString filePath;
    QByteArray encodingName = "UTF-8";

signals:
    void zoomChanged(int percent);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void onCursorMoved();
    void updateLineNumberArea(const QRect& rect, int dy);

private:
    QWidget* line_number_area_;
    static constexpr int kDefaultFontSize = 11;

    void highlightMatchingBrackets(QList<QTextEdit::ExtraSelection>& selections);
};

class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(CodeEditor* editor) : QWidget(editor), editor_(editor) {}
    QSize sizeHint() const override { return QSize(editor_->lineNumberAreaWidth(), 0); }

protected:
    void paintEvent(QPaintEvent* event) override { editor_->lineNumberAreaPaintEvent(event); }

private:
    CodeEditor* editor_;
};
