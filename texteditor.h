#ifndef TEXTEDITOR_H
#define TEXTEDITOR_H
#include <QPlainTextEdit>
#include <QFont>

QT_BEGIN_NAMESPACE
class QPaintEvent;
class QResizeEvent;
class QSize;
class QWidget;
class QFileDialog;
QT_END_NAMESPACE


class TextEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    TextEditor(QWidget *parent = nullptr);
    QString currentFile, currentFileName;
    int lineNumberAreaWidth();
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    struct CharCountResult {
        int letters;
        int digits;
        int spaces;
    };
    CharCountResult countCharacters() const;

    int countStringOccurrences(const QString &searchString, bool caseSensitive = true);
    void clearHighlights();
    void highlightAllOccurrences(const QString &searchString, bool caseSensitive = true);
    void replaceCurrentOccurrence(const QString& searchString,QTextCursor cursor,const QString& replaceText, bool caseSensitive);
    void replaceAllOccurrences(const QString& searchString, const QString& replaceText, bool caseSensitive);
    int findNextOccurrence(const QString& searchString, bool caseSensitive, int fromPos = -1);
    int findPreviousOccurrence(const QString& searchString, bool caseSensitive, int fromPos = -1);
    void highlightSelectedOccurrence(int position, int length);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void dropEvent(QDropEvent *e) override;

public slots:
    bool maybeSave();

    void save();
    void saveAs();
    void undo();
    void redo();
    void copy();
    void paste();
    void cut();
    void updateLineNumberAreaWidth(int newBlockCount);
    void updateLineNumberArea(const QRect &rect, int dy);

private:
    QWidget *lineNumberArea;
    QList<QTextEdit::ExtraSelection> searchSelections; // 用于存储高亮搜索结果
    QList<QTextEdit::ExtraSelection> selectedSelections;
    int currentSearchPosition;
    QString currentSearchString;
};

#endif // TEXTEDITOR_H

