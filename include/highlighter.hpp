#pragma once
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QVector>

// Bog-standard regex highlighter. Yes, QRegularExpression is a bit of a pig on massive
// single-line minified JSON files, so we bail out early if a line looks mental.
class CodeHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit CodeHighlighter(QTextDocument* parent = nullptr);

protected:
    void highlightBlock(const QString& text) override;

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };
    QVector<Rule> rules_;
    QRegularExpression comment_start_;
    QRegularExpression comment_end_;
    QTextCharFormat multiline_comment_fmt_;
};
