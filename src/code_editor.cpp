#include "code_editor.hpp"
#include <QPainter>
#include <QTextBlock>

CodeEditor::CodeEditor(QWidget* parent) : QPlainTextEdit(parent) {
    line_number_area_ = new LineNumberArea(this);

    QFont font(QStringLiteral("Consolas"), kDefaultFontSize);
    font.setStyleHint(QFont::Monospace);
    setFont(font);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabStopDistance(fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);

    connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest, this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::onCursorMoved);

    updateLineNumberAreaWidth(0);
    onCursorMoved();
}

int CodeEditor::zoomPercent() const {
    int pt = font().pointSize();
    return (pt > 0) ? qRound((pt * 100.0) / kDefaultFontSize) : 100;
}

void CodeEditor::resetZoom() {
    QFont f = font();
    f.setPointSize(kDefaultFontSize);
    setFont(f);
    setTabStopDistance(fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);
    updateLineNumberAreaWidth(0);
    emit zoomChanged(zoomPercent());
}

void CodeEditor::wheelEvent(QWheelEvent* event) {
    // Ctrl + Mouse Wheel zooms text like a proper modern editor instead of scrolling at snail speed
    if (event->modifiers() & Qt::ControlModifier) {
        int delta = event->angleDelta().y();
        if (delta > 0) {
            zoomIn(1);
        } else if (delta < 0 && font().pointSize() > 6) {
            zoomOut(1);
        }
        setTabStopDistance(fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);
        updateLineNumberAreaWidth(0);
        emit zoomChanged(zoomPercent());
        event->accept();
        return;
    }
    QPlainTextEdit::wheelEvent(event);
}

int CodeEditor::lineNumberAreaWidth() const {
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }
    return 16 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * qMax(3, digits);
}

void CodeEditor::updateLineNumberAreaWidth(int) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect& rect, int dy) {
    if (dy) {
        line_number_area_->scroll(0, dy);
    } else {
        line_number_area_->update(0, rect.y(), line_number_area_->width(), rect.height());
    }
    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth(0);
    }
}

void CodeEditor::resizeEvent(QResizeEvent* event) {
    QPlainTextEdit::resizeEvent(event);
    QRect cr = contentsRect();
    line_number_area_->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::keyPressEvent(QKeyEvent* event) {
    // Sod inserting literal '\t' tabs into C++ files. Four spaces or nothing.
    if (event->key() == Qt::Key_Tab) {
        insertPlainText(QStringLiteral("    "));
        return;
    }

    // Basic auto-indent so hitting Enter doesn't dump you back at column 1 like Windows Notepad
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        QTextCursor cursor = textCursor();
        QString line = cursor.block().text().left(cursor.positionInBlock());

        QString indent;
        for (QChar ch : line) {
            if (ch == QLatin1Char(' ') || ch == QLatin1Char('\t')) {
                indent.append(ch);
            } else {
                break;
            }
        }

        QString trimmed = line.trimmed();
        if (trimmed.endsWith(QLatin1Char('{')) || trimmed.endsWith(QLatin1Char(':'))) {
            indent.append(QStringLiteral("    "));
        }

        QPlainTextEdit::keyPressEvent(event);
        insertPlainText(indent);
        return;
    }

    QPlainTextEdit::keyPressEvent(event);
}

void CodeEditor::highlightMatchingBrackets(QList<QTextEdit::ExtraSelection>& selections) {
    QTextDocument* doc = document();
    int pos = textCursor().position();
    int len = doc->characterCount();

    auto isOpen = [](QChar c) { return c == '(' || c == '{' || c == '['; };
    auto isClose = [](QChar c) { return c == ')' || c == '}' || c == ']'; };
    auto matchOf = [](QChar c) -> QChar {
        switch (c.unicode()) {
            case '(': return ')'; case ')': return '(';
            case '{': return '}'; case '}': return '{';
            case '[': return ']'; case ']': return '[';
            default: return QChar();
        }
    };

    int targetPos = -1;
    if (pos < len && (isOpen(doc->characterAt(pos)) || isClose(doc->characterAt(pos)))) {
        targetPos = pos;
    } else if (pos > 0 && (isOpen(doc->characterAt(pos - 1)) || isClose(doc->characterAt(pos - 1)))) {
        targetPos = pos - 1;
    }
    if (targetPos < 0) return;

    QChar ch = doc->characterAt(targetPos);
    QChar target = matchOf(ch);
    int dir = isOpen(ch) ? 1 : -1;
    int depth = 0;

    // Cap scan distance at 16KB so huge files don't stall cursor movement
    int limit = (dir > 0) ? qMin(len - 1, targetPos + 16384) : qMax(0, targetPos - 16384);
    for (int i = targetPos; i != limit + dir; i += dir) {
        QChar cur = doc->characterAt(i);
        if (cur == ch) ++depth;
        else if (cur == target) --depth;

        if (depth == 0) {
            QTextEdit::ExtraSelection s1, s2;
            s1.format.setBackground(QColor(65, 75, 95));
            s1.format.setForeground(QColor(255, 200, 90));
            s2.format = s1.format;

            QTextCursor c1(doc); c1.setPosition(targetPos); c1.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
            QTextCursor c2(doc); c2.setPosition(i); c2.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
            s1.cursor = c1;
            s2.cursor = c2;
            selections.append(s1);
            selections.append(s2);
            return;
        }
    }
}

void CodeEditor::onCursorMoved() {
    QList<QTextEdit::ExtraSelection> extraSelections;
    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        selection.format.setBackground(QColor(30, 33, 40));
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }
    highlightMatchingBrackets(extraSelections);
    setExtraSelections(extraSelections);
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent* event) {
    QPainter painter(line_number_area_);
    painter.fillRect(event->rect(), QColor(20, 22, 26));

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString number = QString::number(blockNumber + 1);
            bool isCurrent = (blockNumber == textCursor().blockNumber());
            painter.setPen(isCurrent ? QColor(255, 165, 50) : QColor(85, 92, 106));
            painter.drawText(0, top, line_number_area_->width() - 8, fontMetrics().height(),
                             Qt::AlignRight, number);
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

#include "moc_code_editor.cpp"
