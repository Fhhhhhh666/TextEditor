#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QAction>
#include <QColorDialog>
#include <QDockWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTextBrowser>
#include <QToolBar>
#include <QVector>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include<QVBoxLayout>
#include<QHBoxLayout>
#include<QTextEdit>
#include "texteditor.h"

QT_BEGIN_NAMESPACE
class TextEditor;
QT_END_NAMESPACE

struct TabData
{
    QString plainText;
    QString fileName;
    bool isModified;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    TextEditor *plainTextEdit;

private slots:
    void updateStatusBar();
    void showSearchDialog();   // 新增：显示搜索对话框
    void performSearch();      // 新增：执行搜索
    void replaceCurrent();
    void replaceAll();
    void findNext();
    void findPrevious();
    void deleteaction();
    void deleteallaction();

private:
    void setupUi();



    QToolBar *ToolBar;

    QAction *actionSave;
    QAction *actionSave_As;
    QAction *actionUndo;
    QAction *actionRedo;
    QAction *actionCopy;
    QAction *actionPaste;
    QAction *actionCut;
    QAction *actionSearch;
    QMenu *menuFile;
    QMenu *menuEdit;
    QMenu *menuSearch;


    // 搜索对话框相关
    QDialog *searchDialog;
    QLineEdit *searchEdit;
    QCheckBox *caseSensitiveCheck;
    QLabel *resultLabel;
    QPushButton *searchButton;
    QLabel *m_permanentStatusLabel;
    QPushButton *replaceButton;
    QPushButton *replaceAllButton;
    QPushButton *findNextButton;
    QPushButton *findPrevButton;
    QLineEdit *replaceEdit;
    QPushButton *deleteAllButton;
    QPushButton *deleteButton;

};
#endif // MAINWINDOW_H
