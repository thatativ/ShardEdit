#include "highlighter.hpp"

CodeHighlighter::CodeHighlighter(QTextDocument* parent)
    : QSyntaxHighlighter(parent) {
    QTextCharFormat kwFmt;
    kwFmt.setForeground(QColor(255, 130, 67));
    kwFmt.setFontWeight(QFont::Bold);

    const QStringList keywords = {
        QStringLiteral("\\balignas\\b"), QStringLiteral("\\balignof\\b"), QStringLiteral("\\bauto\\b"),
        QStringLiteral("\\bbool\\b"), QStringLiteral("\\bbreak\\b"), QStringLiteral("\\bcase\\b"),
        QStringLiteral("\\bcatch\\b"), QStringLiteral("\\bchar\\b"), QStringLiteral("\\bclass\\b"),
        QStringLiteral("\\bconst\\b"), QStringLiteral("\\bconstexpr\\b"), QStringLiteral("\\bcontinue\\b"),
        QStringLiteral("\\bdefault\\b"), QStringLiteral("\\bdelete\\b"), QStringLiteral("\\bdo\\b"),
        QStringLiteral("\\bdouble\\b"), QStringLiteral("\\belse\\b"), QStringLiteral("\\benum\\b"),
        QStringLiteral("\\bexplicit\\b"), QStringLiteral("\\bextern\\b"), QStringLiteral("\\bfalse\\b"),
        QStringLiteral("\\bfloat\\b"), QStringLiteral("\\bfor\\b"), QStringLiteral("\\bfriend\\b"),
        QStringLiteral("\\bgoto\\b"), QStringLiteral("\\bif\\b"), QStringLiteral("\\binline\\b"),
        QStringLiteral("\\bint\\b"), QStringLiteral("\\blong\\b"), QStringLiteral("\\bnamespace\\b"),
        QStringLiteral("\\bnew\\b"), QStringLiteral("\\bnoexcept\\b"), QStringLiteral("\\bnullptr\\b"),
        QStringLiteral("\\boperator\\b"), QStringLiteral("\\boverride\\b"), QStringLiteral("\\bprivate\\b"),
        QStringLiteral("\\bprotected\\b"), QStringLiteral("\\bpublic\\b"), QStringLiteral("\\breturn\\b"),
        QStringLiteral("\\bshort\\b"), QStringLiteral("\\bsigned\\b"), QStringLiteral("\\bsizeof\\b"),
        QStringLiteral("\\bstatic\\b"), QStringLiteral("\\bstruct\\b"), QStringLiteral("\\bswitch\\b"),
        QStringLiteral("\\btemplate\\b"), QStringLiteral("\\bthis\\b"), QStringLiteral("\\bthrow\\b"),
        QStringLiteral("\\btrue\\b"), QStringLiteral("\\btry\\b"), QStringLiteral("\\btypedef\\b"),
        QStringLiteral("\\btypename\\b"), QStringLiteral("\\bunion\\b"), QStringLiteral("\\bunsigned\\b"),
        QStringLiteral("\\busing\\b"), QStringLiteral("\\bvirtual\\b"), QStringLiteral("\\bvoid\\b"),
        QStringLiteral("\\bvolatile\\b"), QStringLiteral("\\bwhile\\b"),
        QStringLiteral("\\bdef\\b"), QStringLiteral("\\bimport\\b"), QStringLiteral("\\bfrom\\b"),
        QStringLiteral("\\bself\\b"), QStringLiteral("\\bNone\\b"), QStringLiteral("\\bTrue\\b"),
        QStringLiteral("\\bFalse\\b"), QStringLiteral("\\belif\\b"), QStringLiteral("\\byield\\b")
    };

    for (const QString& kw : keywords) {
        rules_.append({QRegularExpression(kw), kwFmt});
    }

    QTextCharFormat preprocFmt;
    preprocFmt.setForeground(QColor(185, 130, 245));
    rules_.append({QRegularExpression(QStringLiteral("^\\s*#[a-zA-Z_]+.*")), preprocFmt});

    QTextCharFormat numFmt;
    numFmt.setForeground(QColor(115, 210, 222));
    rules_.append({QRegularExpression(QStringLiteral("\\b(0[xX][0-9a-fA-F]+|[0-9]+(\\.[0-9]+)?)\\b")), numFmt});

    QTextCharFormat strFmt;
    strFmt.setForeground(QColor(152, 215, 115));
    rules_.append({QRegularExpression(QStringLiteral("\"([^\"\\\\]|\\\\.)*\"")), strFmt});
    rules_.append({QRegularExpression(QStringLiteral("'([^'\\\\]|\\\\.)*'")), strFmt});

    QTextCharFormat commentFmt;
    commentFmt.setForeground(QColor(108, 118, 134));
    commentFmt.setFontItalic(true);
    rules_.append({QRegularExpression(QStringLiteral("//[^\n]*")), commentFmt});

    multiline_comment_fmt_ = commentFmt;
    comment_start_ = QRegularExpression(QStringLiteral("/\\*"));
    comment_end_ = QRegularExpression(QStringLiteral("\\*/"));
}

void CodeHighlighter::highlightBlock(const QString& text) {
    // HACK: Bail out if someone drops a 2MB single-line minified blob.
    // QRegularExpression will hang the UI thread until the heat death of the universe otherwise.
    if (text.size() > 8192) {
        return;
    }

    for (const Rule& r : rules_) {
        QRegularExpressionMatchIterator it = r.pattern.globalMatch(text);
        while (it.hasNext()) {
            QRegularExpressionMatch m = it.next();
            setFormat(m.capturedStart(), m.capturedLength(), r.format);
        }
    }

    setCurrentBlockState(0);
    int startIdx = 0;
    if (previousBlockState() != 1) {
        startIdx = text.indexOf(comment_start_);
    }

    while (startIdx >= 0) {
        QRegularExpressionMatch endMatch = comment_end_.match(text, startIdx);
        int endIdx = endMatch.hasMatch() ? endMatch.capturedStart() : -1;
        int commentLen = 0;

        if (endIdx == -1) {
            setCurrentBlockState(1);
            commentLen = text.length() - startIdx;
        } else {
            commentLen = endIdx - startIdx + endMatch.capturedLength();
        }
        setFormat(startIdx, commentLen, multiline_comment_fmt_);
        startIdx = text.indexOf(comment_start_, startIdx + commentLen);
    }
}

#include "moc_highlighter.cpp"
