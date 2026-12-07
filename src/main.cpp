#include "code_editor.hpp"
#include "highlighter.hpp"

#include <QApplication>
#include <QCloseEvent>
#include <QDialog>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

// Main window shell. Kept dead simple because bloated IDE docks and telemetry
// are the exact rubbish we are trying to avoid.
class ShardWindow : public QMainWindow {
public:
    ShardWindow() {
        setWindowTitle(QStringLiteral("ShardEdit"));
        resize(1180, 760);
        setAcceptDrops(true);

        tabs_ = new QTabWidget(this);
        tabs_->setTabsClosable(true);
        tabs_->setMovable(true);
        tabs_->setDocumentMode(true);
        setCentralWidget(tabs_);

        status_label_ = new QLabel(QStringLiteral(" Ready"));
        statusBar()->addPermanentWidget(status_label_);

        connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int idx) {
            closeTabAt(idx);
        });

        connect(tabs_, &QTabWidget::currentChanged, this, [this](int) {
            updateStatus();
        });

        setupMenus();
        createNewTab();
    }

    void openFile(const QString& path) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, QStringLiteral("Error"),
                                 QStringLiteral("Failed to open file: ") + path);
            return;
        }

        // Map the file straight into memory instead of doing sluggish buffered QTextStream reads
        QString text;
        qint64 sz = file.size();
        if (sz > 0) {
            uchar* mapped = file.map(0, sz);
            if (mapped) {
                text = QString::fromUtf8(reinterpret_cast<const char*>(mapped), static_cast<int>(sz));
                file.unmap(mapped);
            } else {
                text = QString::fromUtf8(file.readAll());
            }
        }
        file.close();

        CodeEditor* ed = createNewTab(QFileInfo(path).fileName());
        ed->filePath = path;
        ed->setPlainText(text);
        ed->document()->setModified(false);
        updateStatus();
    }

protected:
    void closeEvent(QCloseEvent* event) override {
        for (int i = tabs_->count() - 1; i >= 0; --i) {
            tabs_->setCurrentIndex(i);
            if (!maybeSaveEditor(qobject_cast<CodeEditor*>(tabs_->widget(i)))) {
                event->ignore();
                return;
            }
        }
        event->accept();
    }

    void dragEnterEvent(QDragEnterEvent* event) override {
        if (event->mimeData()->hasUrls()) {
            event->acceptProposedAction();
        }
    }

    void dropEvent(QDropEvent* event) override {
        for (const QUrl& url : event->mimeData()->urls()) {
            if (url.isLocalFile()) {
                openFile(url.toLocalFile());
            }
        }
    }

private:
    QTabWidget* tabs_ = nullptr;
    QLabel* status_label_ = nullptr;

    CodeEditor* currentEditor() const {
        return qobject_cast<CodeEditor*>(tabs_->currentWidget());
    }

    CodeEditor* createNewTab(const QString& title = QStringLiteral("untitled")) {
        auto* editor = new CodeEditor(this);
        new CodeHighlighter(editor->document());

        connect(editor, &QPlainTextEdit::cursorPositionChanged, this, &ShardWindow::updateStatus);
        connect(editor->document(), &QTextDocument::modificationChanged, this, [this, editor](bool mod) {
            int idx = tabs_->indexOf(editor);
            if (idx != -1) {
                QString name = editor->filePath.isEmpty()
                    ? QStringLiteral("untitled")
                    : QFileInfo(editor->filePath).fileName();
                tabs_->setTabText(idx, mod ? (name + QStringLiteral("*")) : name);
            }
        });

        int idx = tabs_->addTab(editor, title);
        tabs_->setCurrentIndex(idx);
        editor->setFocus();
        return editor;
    }

    bool maybeSaveEditor(CodeEditor* ed) {
        if (!ed || !ed->document()->isModified()) {
            return true;
        }

        // B*gger, user tried to bin unsaved work. Ask before throwing it in the skip.
        QString name = ed->filePath.isEmpty()
            ? QStringLiteral("untitled")
            : QFileInfo(ed->filePath).fileName();

        QMessageBox::StandardButton ret = QMessageBox::warning(
            this,
            QStringLiteral("Unsaved Changes"),
            QStringLiteral("'%1' has unsaved changes.\nDo you want to save them before closing?").arg(name),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
            QMessageBox::Save
        );

        if (ret == QMessageBox::Save) {
            return saveEditor(ed, false);
        }
        if (ret == QMessageBox::Cancel) {
            return false;
        }
        return true;
    }

    void closeTabAt(int idx) {
        CodeEditor* ed = qobject_cast<CodeEditor*>(tabs_->widget(idx));
        if (!maybeSaveEditor(ed)) {
            return;
        }
        tabs_->removeTab(idx);
        delete ed;
        if (tabs_->count() == 0) {
            createNewTab();
        }
    }

    bool saveEditor(CodeEditor* ed, bool forceSaveAs) {
        if (!ed) return false;

        QString target = ed->filePath;
        if (target.isEmpty() || forceSaveAs) {
            target = QFileDialog::getSaveFileName(this, QStringLiteral("Save File"));
            if (target.isEmpty()) return false;
        }

        QFile out(target);
        if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            QMessageBox::critical(this, QStringLiteral("Save Error"),
                                  QStringLiteral("Cannot write to disk. Check permissions or file locks."));
            return false;
        }

        QByteArray utf8 = ed->toPlainText().toUtf8();
        out.write(utf8);
        out.close();

        ed->filePath = target;
        ed->document()->setModified(false);
        int idx = tabs_->indexOf(ed);
        if (idx != -1) {
            tabs_->setTabText(idx, QFileInfo(target).fileName());
        }
        updateStatus();
        return true;
    }
    void findText() {
        CodeEditor* ed = currentEditor();
        if (!ed) return;

        bool ok = false;
        QString query = QInputDialog::getText(this, QStringLiteral("Find"),
                                              QStringLiteral("Search string:"), QLineEdit::Normal,
                                              ed->textCursor().selectedText(), &ok);
        if (ok && !query.isEmpty()) {
            if (!ed->find(query)) {
                QTextCursor c = ed->textCursor();
                c.movePosition(QTextCursor::Start);
                ed->setTextCursor(c);
                ed->find(query);
            }
        }
    }

    void replaceTextDialog() {
        CodeEditor* ed = currentEditor();
        if (!ed) return;

        QDialog dlg(this);
        dlg.setWindowTitle(QStringLiteral("Find & Replace"));
        dlg.resize(400, 140);

        auto* layout = new QVBoxLayout(&dlg);
        auto* form = new QFormLayout();
        auto* findInput = new QLineEdit(ed->textCursor().selectedText(), &dlg);
        auto* replaceInput = new QLineEdit(&dlg);
        form->addRow(QStringLiteral("Find:"), findInput);
        form->addRow(QStringLiteral("Replace with:"), replaceInput);
        layout->addLayout(form);

        auto* btnRow = new QHBoxLayout();
        auto* btnFind = new QPushButton(QStringLiteral("Find Next"), &dlg);
        auto* btnReplace = new QPushButton(QStringLiteral("Replace"), &dlg);
        auto* btnReplaceAll = new QPushButton(QStringLiteral("Replace All"), &dlg);
        btnRow->addWidget(btnFind);
        btnRow->addWidget(btnReplace);
        btnRow->addWidget(btnReplaceAll);
        layout->addLayout(btnRow);

        auto findNext = [ed, findInput]() -> bool {
            QString q = findInput->text();
            if (q.isEmpty()) return false;
            if (!ed->find(q)) {
                QTextCursor c = ed->textCursor();
                c.movePosition(QTextCursor::Start);
                ed->setTextCursor(c);
                return ed->find(q);
            }
            return true;
        };

        connect(btnFind, &QPushButton::clicked, &dlg, findNext);

        connect(btnReplace, &QPushButton::clicked, &dlg, [ed, findInput, replaceInput, findNext]() {
            QString q = findInput->text();
            if (q.isEmpty()) return;
            QTextCursor c = ed->textCursor();
            if (c.hasSelection() && c.selectedText() == q) {
                c.insertText(replaceInput->text());
            }
            findNext();
        });

        connect(btnReplaceAll, &QPushButton::clicked, &dlg, [this, ed, findInput, replaceInput]() {
            QString q = findInput->text();
            if (q.isEmpty()) return;
            QString rep = replaceInput->text();

            // Wrap everything in a single undo block so Ctrl+Z reverts the whole mess at once
            QTextCursor c = ed->textCursor();
            c.beginEditBlock();
            c.movePosition(QTextCursor::Start);
            ed->setTextCursor(c);

            int count = 0;
            while (ed->find(q)) {
                ed->textCursor().insertText(rep);
                ++count;
            }
            c.endEditBlock();
            status_label_->setText(QStringLiteral(" Replaced %1 occurrence(s)").arg(count));
        });

        dlg.exec();
    }

    void updateStatus() {
        CodeEditor* ed = currentEditor();
        if (!ed) return;
        QTextCursor c = ed->textCursor();
        QString path = ed->filePath.isEmpty() ? QStringLiteral("scratchpad") : ed->filePath;
        status_label_->setText(
            QStringLiteral(" %1  |  Ln %2, Col %3  |  Lines: %4 ")
                .arg(path)
                .arg(c.blockNumber() + 1)
                .arg(c.positionInBlock() + 1)
                .arg(ed->blockCount()));
    }

    void setupMenus() {
        QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("&File"));
        fileMenu->addAction(QStringLiteral("&New Tab"), this, [this]() { createNewTab(); }, QKeySequence::New);
        fileMenu->addAction(QStringLiteral("&Open..."), this, [this]() {
            QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Open File"));
            if (!path.isEmpty()) openFile(path);
        }, QKeySequence::Open);
        fileMenu->addAction(QStringLiteral("&Save"), this, [this]() { saveEditor(currentEditor(), false); }, QKeySequence::Save);
        fileMenu->addAction(QStringLiteral("Save &As..."), this, [this]() { saveEditor(currentEditor(), true); }, QKeySequence::SaveAs);
        fileMenu->addSeparator();
        fileMenu->addAction(QStringLiteral("E&xit"), this, &QWidget::close, QKeySequence::Quit);

        QMenu* editMenu = menuBar()->addMenu(QStringLiteral("&Edit"));
        editMenu->addAction(QStringLiteral("&Find..."), this, &ShardWindow::findText, QKeySequence::Find);
        editMenu->addAction(QStringLiteral("&Replace..."), this, &ShardWindow::replaceTextDialog, QKeySequence(Qt::CTRL + Qt::Key_H));
    }
};

static void ApplyDarkTheme(QApplication& app) {
    // Fusion style + dark palette so Windows doesn't blind you with 1998 white dialog boxes
    app.setStyle(QStringLiteral("Fusion"));
    QPalette p;
    p.setColor(QPalette::Window, QColor(24, 26, 31));
    p.setColor(QPalette::WindowText, QColor(220, 224, 232));
    p.setColor(QPalette::Base, QColor(17, 19, 23));
    p.setColor(QPalette::AlternateBase, QColor(28, 31, 37));
    p.setColor(QPalette::Text, QColor(222, 226, 234));
    p.setColor(QPalette::Button, QColor(33, 36, 43));
    p.setColor(QPalette::ButtonText, QColor(220, 224, 232));
    p.setColor(QPalette::Highlight, QColor(235, 135, 45));
    p.setColor(QPalette::HighlightedText, QColor(15, 15, 15));
    app.setPalette(p);
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ApplyDarkTheme(app);

    ShardWindow win;
    if (argc > 1) {
        win.openFile(QString::fromLocal8Bit(argv[1]));
    }
    win.show();
    return app.exec();
}
