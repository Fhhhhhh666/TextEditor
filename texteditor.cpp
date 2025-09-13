#include "texteditor.h"
#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QKeyEvent>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QString>
#include <QStyle>
#include <QTextBlock>
#include <QTextStream>
#include <QFontDialog>

#include "linenumberarea.h"

TextEditor::TextEditor(QWidget *parent)
    : QPlainTextEdit(parent),
    currentSearchPosition(-1)
{

    QFont defaultFont("Monospace", 13);
    setFont(defaultFont);
    // 行号区域初始化
    lineNumberArea = new LineNumberArea(this);

    connect(this, &TextEditor::blockCountChanged, this, &TextEditor::updateLineNumberAreaWidth);
    connect(this, &TextEditor::updateRequest, this, &TextEditor::updateLineNumberArea);
    updateLineNumberAreaWidth(0);

    lineNumberArea->resize(0, 0);
}

bool TextEditor::maybeSave()
{
    if (!QPlainTextEdit::document()->isModified()) return true;
    const QMessageBox::StandardButton ret = QMessageBox::warning(
        this, tr("Application"),
        tr("The document has been modified.\n"
           "Do you want to save your changes?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    switch (ret) {
    case QMessageBox::Save:
        save();
        return true;
    case QMessageBox::Cancel:
        return false;
    default:
        break;
    }
    return true;
}

void TextEditor::save()
{
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    QString fileName;
    if (currentFile.isEmpty())
        fileName = QFileDialog::getSaveFileName(this, tr("Save"));
    else
        fileName = currentFile;

    QSaveFile file(fileName);

    if (file.open(QFile::WriteOnly | QFile::Text)) {
        QTextStream out(&file);
        out << toPlainText();
        // 添加commit调用
        if (!file.commit()) {
        } else {
            currentFile = fileName; // 更新当前文件路径
            document()->setModified(false); // 标记文档为未修改
        }
    }
    QGuiApplication::restoreOverrideCursor();
}

void TextEditor::saveAs()
{
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save as"));
    if (fileName.isEmpty()) {
        QGuiApplication::restoreOverrideCursor();
        return;
    }

    QSaveFile file(fileName);

    if (!file.open(QFile::WriteOnly | QFile::Text)) {
        QMessageBox::warning(this, tr("Warning"),
                             tr("Cannot save file: ") + file.errorString());
        QGuiApplication::restoreOverrideCursor();
        return;
    }

    QTextStream out(&file);
    out << toPlainText();

    // 添加commit调用
    if (file.commit()) {
        currentFile = fileName; // 更新当前文件路径
        document()->setModified(false); // 标记文档为未修改
    } else {
    }
    QGuiApplication::restoreOverrideCursor();
}


void TextEditor::undo() { QPlainTextEdit::undo(); }

void TextEditor::redo() { QPlainTextEdit::redo(); }

void TextEditor::copy()
{
#if QT_CONFIG(clipboard)
    QPlainTextEdit::copy();
#endif
}

void TextEditor::paste()
{
#if QT_CONFIG(clipboard)
    QPlainTextEdit::paste();
#endif
}

void TextEditor::cut()
{
#if QT_CONFIG(clipboard)
    QPlainTextEdit::cut();
#endif
}



void TextEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);

    QRect cr = contentsRect();
    lineNumberArea->setGeometry(QRect(cr.left(), cr.top(),
                                      lineNumberAreaWidth(), cr.height()));
}

void TextEditor::dropEvent(QDropEvent *e)
{
    QList<QUrl> urls = e->mimeData()->urls();

    for (auto iUrl : urls) {
        QString filename = iUrl.toLocalFile();
        qDebug() << filename;

    }

    e->accept();
}


void TextEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(lineNumberArea);

    painter.fillRect(event->rect(), QColor(240, 240, 240));

    auto block = firstVisibleBlock();
    auto blockNumber = block.blockNumber();
    int top = blockBoundingGeometry(block).translated(contentOffset()).top();
    int bottom = top + blockBoundingRect(block).height();
    const int currentBlockNumber = textCursor().blockNumber();

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const auto number = QString::number(blockNumber + 1);
            if (blockNumber == currentBlockNumber) {
                painter.setPen(QColor(0, 0, 139)); // 深蓝色 - 当前行
            } else {
                painter.setPen(Qt::black); // 黑色 - 其他行
            }


            painter.drawText(0, top,
                             lineNumberArea->width()-7, // 简单调整右边距
                             fontMetrics().height(),
                             Qt::AlignRight, number);
        }


        block = block.next();
        top = bottom;
        bottom = top + blockBoundingRect(block).height();
        ++blockNumber;
    }
}

int TextEditor::lineNumberAreaWidth()
{
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }

    return fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits +
           fontMetrics().lineSpacing();
}

void TextEditor::updateLineNumberAreaWidth(int /* newBlockCount */)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void TextEditor::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy) {
        lineNumberArea->scroll(0, dy);
    } else {
        lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());
    }
    if (rect.contains(viewport()->rect())) updateLineNumberAreaWidth(0);
}


TextEditor::CharCountResult TextEditor::countCharacters() const
{
    CharCountResult result = {0, 0, 0};
    QString text = toPlainText();

    for (const QChar &c : text) {
        if (c.isLetter()) {
            result.letters++;
        } else if (c.isDigit()) {
            result.digits++;
        } else if (c.isSpace()) {
            result.spaces++;
        }
    }

    return result;
}

// 统计字符串出现次数
int TextEditor::countStringOccurrences(const QString &searchString, bool caseSensitive)
{
    if (searchString.isEmpty()) {
        return 0;
    }

    QString text = toPlainText();
    Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
    int count = 0;
    int pos = 0;

    while ((pos = text.indexOf(searchString, pos, sensitivity)) != -1) {
        count++;
        pos += searchString.length();
    }

    return count;
}

// 清除所有高亮
void TextEditor::clearHighlights()
{
    searchSelections.clear();
    selectedSelections.clear();
    setExtraSelections(searchSelections);
}

// 高亮所有匹配的字符串
void TextEditor::highlightAllOccurrences(const QString &searchString, bool caseSensitive)
{
    clearHighlights();

    if (searchString.isEmpty()) {
        return;
    }

    QTextCharFormat highlightFormat;
    highlightFormat.setBackground(Qt::yellow);
    highlightFormat.setForeground(Qt::black);

    QString text = toPlainText();
    Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
    int pos = 0;

    while ((pos = text.indexOf(searchString, pos, sensitivity)) != -1) {
        QTextCursor cursor(document());
        cursor.setPosition(pos);
        cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, searchString.length());

        QTextEdit::ExtraSelection extra;
        extra.cursor = cursor;
        extra.format = highlightFormat;
        searchSelections.append(extra);

        pos += searchString.length();
    }

    setExtraSelections(searchSelections);
}

void TextEditor::highlightSelectedOccurrence(int position, int length)
{
    // 清除之前的选择高亮
    selectedSelections.clear();

    if (position == -1 || length == 0) {
        setExtraSelections(searchSelections);
        return;
    }

    QTextCharFormat selectedFormat;
    selectedFormat.setBackground(Qt::red); // 红色背景
    selectedFormat.setForeground(Qt::white); // 白色文字

    QTextCursor cursor(document());
    cursor.setPosition(position);
    cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, length);

    QTextEdit::ExtraSelection extra;
    extra.cursor = cursor;
    extra.format = selectedFormat;
    selectedSelections.append(extra);

    // 合并搜索高亮和选择高亮
    QList<QTextEdit::ExtraSelection> allSelections = searchSelections + selectedSelections;
    setExtraSelections(allSelections);
}

// 实现查找下一个匹配项
int TextEditor::findNextOccurrence(const QString& searchString, bool caseSensitive, int fromPos)
{
    if (searchString.isEmpty()) return -1;

    QString text = toPlainText();
    Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;

    int pos = (fromPos == -1) ? textCursor().position() : fromPos;
    int foundPos = text.indexOf(searchString, pos+1, sensitivity);

    if (foundPos == -1 && pos > 0) {
        // 从开头重新搜索
        foundPos = text.indexOf(searchString, 0, sensitivity);
    }
    if (foundPos != -1) {
        highlightSelectedOccurrence(foundPos, searchString.length());
    } else {
        highlightSelectedOccurrence(-1, 0);
    }
    return foundPos;
}

// 实现查找上一个匹配项
int TextEditor::findPreviousOccurrence(const QString& searchString, bool caseSensitive, int fromPos)
{
    if (searchString.isEmpty()) return -1;

    QString text = toPlainText();
    Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;

    int pos = (fromPos == -1) ? textCursor().position() : fromPos;
    int foundPos = text.lastIndexOf(searchString, pos - 2, sensitivity);

    if (foundPos == -1) {
        // 从末尾重新搜索
        foundPos = text.lastIndexOf(searchString, text.length(), sensitivity);
    }
    if (foundPos != -1) {
        highlightSelectedOccurrence(foundPos, searchString.length());
    } else {
        highlightSelectedOccurrence(-1, 0);
    }
    return foundPos;
}

// 实现替换当前匹配项
void TextEditor::replaceCurrentOccurrence(const QString& searchString,QTextCursor cursor,const QString& replaceText, bool caseSensitive)
{
    if (searchSelections.isEmpty()) return;

    cursor.setPosition(cursor.selectionStart());
    cursor.setPosition(cursor.selectionEnd()+searchString.length(), QTextCursor::KeepAnchor);
    QString selectedText = cursor.selectedText();
    bool isMatch = caseSensitive ? (selectedText == searchString)
                                 : (selectedText.compare(searchString, Qt::CaseInsensitive) == 0);
    if (isMatch) {
        cursor.insertText(replaceText);
    }
    // 重新高亮
    highlightAllOccurrences(currentSearchString, caseSensitive);
}

// 实现替换所有匹配项
void TextEditor::replaceAllOccurrences(const QString& searchString, const QString& replaceText, bool caseSensitive)
{
    if (searchString.isEmpty()) return;

    QString text = toPlainText();
    Qt::CaseSensitivity sensitivity = caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;

    // 一次性替换所有匹配项
    text.replace(searchString, replaceText, sensitivity);

    // 更新编辑器内容
    setPlainText(text);

    // 清除高亮
    clearHighlights();
}
