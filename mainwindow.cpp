#include "mainwindow.h"
#include <QDebug>
#include <QPainter>
#include <QSize>
#include <QSizePolicy>
#include <QStyle>
#include <QStyleFactory>
#include <QTabBar>
#include <QTextStream>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ToolBar(new QToolBar),
    m_permanentStatusLabel(nullptr)
{
    resize(800, 600);
    setBaseSize(size());
    setupUi();
    setWindowTitle("TextEditor-FHH");
    connect(actionCopy, &QAction::triggered, plainTextEdit, &TextEditor::copy);
    connect(actionPaste, &QAction::triggered, plainTextEdit,
            &TextEditor::paste);
    connect(actionCut, &QAction::triggered, plainTextEdit, &TextEditor::cut);
    connect(plainTextEdit, &TextEditor::copyAvailable,
            [&](bool isCopyAvailable) {
                actionCopy->setDisabled(!isCopyAvailable);
            });
    connect(
        plainTextEdit, &TextEditor::copyAvailable,
        [&](bool isCutAvailable) { actionCut->setDisabled(!isCutAvailable); });
    connect(actionSave, &QAction::triggered, plainTextEdit, &TextEditor::save);
    connect(actionSave_As, &QAction::triggered, plainTextEdit,
            &TextEditor::saveAs);
    connect(actionRedo, &QAction::triggered, plainTextEdit, &TextEditor::redo);
    connect(actionUndo, &QAction::triggered, plainTextEdit, &TextEditor::undo);

    connect(actionSearch, &QAction::triggered, this, &MainWindow::showSearchDialog);
    connect(searchButton, &QPushButton::clicked, this, &MainWindow::performSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &MainWindow::performSearch);
    connect(replaceButton, &QPushButton::clicked, this, &MainWindow::replaceCurrent);
    connect(replaceAllButton, &QPushButton::clicked, this, &MainWindow::replaceAll);
    connect(findNextButton, &QPushButton::clicked, this, &MainWindow::findNext);
    connect(findPrevButton, &QPushButton::clicked, this, &MainWindow::findPrevious);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteaction);
    connect(deleteAllButton, &QPushButton::clicked, this, &MainWindow::deleteallaction);

    connect(plainTextEdit, &TextEditor::undoAvailable,
            [=](bool undoIsAvailable) {
                actionUndo->setDisabled(!undoIsAvailable);
            });
    connect(plainTextEdit, &TextEditor::redoAvailable,
            [=](bool redoIsAvailable) {
                actionRedo->setDisabled(!redoIsAvailable);
            });
    connect(plainTextEdit, &TextEditor::textChanged, this,
            &MainWindow::updateStatusBar);
    connect(searchDialog, &QDialog::finished, plainTextEdit, &TextEditor::clearHighlights);
    updateStatusBar();

    actionUndo->setDisabled(1);
    actionRedo->setDisabled(1);
}

MainWindow::~MainWindow() { delete plainTextEdit; }

void MainWindow::setupUi()
{

    actionSave = new QAction(QIcon(":/save.svg"), tr("&保存"), this);
    actionSave->setShortcut(QKeySequence::Save);

    actionSave_As =
        new QAction(QIcon(":/save_as.svg"), tr("&另存为"), this);
    actionSave_As->setShortcut(QKeySequence::SaveAs);

    actionUndo = new QAction(QIcon(":/undo.svg"), tr("&撤销"), this);
    actionUndo->setShortcut(QKeySequence::Undo);

    actionRedo = new QAction(QIcon(":/redo.svg"), tr("&恢复"), this);
    actionRedo->setShortcut(QKeySequence::Redo);

    actionCopy = new QAction(QIcon(":/copy.svg"), tr("&复制"), this);
    actionCopy->setShortcut(QKeySequence::Copy);

    actionPaste =
        new QAction(QIcon(":/clipboard.svg"), tr("&粘贴"), this);
    actionPaste->setShortcut(QKeySequence::Paste);

    actionCut = new QAction(QIcon(":/cut.svg"), tr("&剪切"), this);
    actionCut->setShortcut(QKeySequence::Cut);

    actionSearch = new QAction(QIcon(":/svgviewer-output.svg"), tr("&搜索"), this);
    actionSearch->setShortcut(QKeySequence::Find);


    menuFile = menuBar()->addMenu(tr("&文件"));

    menuFile->addAction(actionSave);
    menuFile->addAction(actionSave_As);
    menuFile->addSeparator();


    menuEdit = menuBar()->addMenu(tr("&编辑"));
    menuEdit->addAction(actionUndo);
    menuEdit->addAction(actionRedo);
    menuEdit->addSeparator();
    menuEdit->addAction(actionCopy);
    menuEdit->addAction(actionPaste);
    menuEdit->addAction(actionCut);
    menuEdit->addSeparator();

    menuSearch = menuBar()->addMenu(tr("&工具"));
    menuSearch->addAction(actionSearch);

    menuBar()->addMenu(menuFile);
    menuBar()->addMenu(menuEdit);
    menuBar()->addMenu(menuSearch);

    ToolBar->setWindowTitle(tr("工具栏"));
    ToolBar->setIconSize(QSize(26, 26));
    this->addToolBar(Qt::LeftToolBarArea, ToolBar);

    ToolBar->addAction(actionCopy);
    ToolBar->addAction(actionPaste);
    ToolBar->addAction(actionCut);
    ToolBar->addAction(actionSave);
    ToolBar->addAction(actionSave_As);
    ToolBar->addAction(actionUndo);
    ToolBar->addAction(actionRedo);
    ToolBar->addAction(actionSearch);


    plainTextEdit = new  TextEditor;
    this->setCentralWidget(plainTextEdit);






    searchDialog = new QDialog(this);
    searchDialog->setWindowTitle(tr("搜索"));
    QVBoxLayout *layout = new QVBoxLayout(searchDialog);

    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchEdit = new QLineEdit(searchDialog);
    searchButton = new QPushButton(tr("确定"), searchDialog);
    searchLayout->addWidget(new QLabel(tr("搜索:"), searchDialog));
    searchLayout->addWidget(searchEdit);
    searchLayout->addWidget(searchButton);

    caseSensitiveCheck = new QCheckBox(tr("区分大小写"), searchDialog);
    resultLabel = new QLabel("", searchDialog);

    QHBoxLayout *replaceLayout = new QHBoxLayout();
    replaceEdit = new QLineEdit(searchDialog);
    replaceButton = new QPushButton(tr("替换"), searchDialog);
    replaceAllButton = new QPushButton(tr("全部替换"), searchDialog);
    findNextButton = new QPushButton(tr("下一个"), searchDialog);
    findPrevButton = new QPushButton(tr("上一个"), searchDialog);

    replaceLayout->addWidget(new QLabel(tr("替换:"), searchDialog));
    replaceLayout->addWidget(replaceEdit);
    replaceLayout->addWidget(replaceButton);
    replaceLayout->addWidget(replaceAllButton);
    replaceLayout->addWidget(findNextButton);
    replaceLayout->addWidget(findPrevButton);

    QHBoxLayout *deleteLayout = new QHBoxLayout();
    deleteButton = new QPushButton(tr("删除"),searchDialog);
    deleteAllButton = new QPushButton(tr("全部删除"),searchDialog);

    deleteLayout->addWidget(deleteButton);
    deleteLayout->addWidget(deleteAllButton);




    layout->addLayout(searchLayout);
    layout->addLayout(replaceLayout);
    layout->addLayout(deleteLayout);
    layout->addWidget(caseSensitiveCheck);
    layout->addWidget(resultLabel);


}

void MainWindow::updateStatusBar()
{
    TextEditor::CharCountResult result = plainTextEdit->countCharacters();

    int totalChars = plainTextEdit->document()->characterCount() - 1;
    int lineCount = plainTextEdit->document()->lineCount();


    statusBar()->showMessage(
        tr("字符: %1 | 行: %2").arg(totalChars).arg(lineCount)
        );


    if (m_permanentStatusLabel == nullptr) {
        m_permanentStatusLabel = new QLabel(this);
        m_permanentStatusLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter); // 设置右对齐

        m_permanentStatusLabel->setStyleSheet("QLabel { color: #555; padding: 0 5px; }");
        statusBar()->addPermanentWidget(m_permanentStatusLabel); // 添加到状态栏右侧
    }

    m_permanentStatusLabel->setText(
        tr("文字: <b>%1</b> | 数字: <b>%2</b> | 空格: <b>%3</b> | 总计: <b>%4</b>")
            .arg(result.letters)
            .arg(result.digits)
            .arg(result.spaces)
            .arg(result.letters + result.digits + result.spaces)
        );
}

void MainWindow::showSearchDialog()
{
    searchEdit->clear();
    resultLabel->clear();
    searchDialog->show();
    searchEdit->setFocus();
}

void MainWindow::performSearch()
{
    QString searchText = searchEdit->text();
    if (searchText.isEmpty()) {
        resultLabel->setText(tr("请输入文本"));
        return;
    }

    bool caseSensitive = caseSensitiveCheck->isChecked();
    int count = plainTextEdit->countStringOccurrences(searchText, caseSensitive);
    plainTextEdit->highlightAllOccurrences(searchText, caseSensitive);

    resultLabel->setText(tr("发现 %1 处").arg(count));
}


// 实现替换当前匹配项
void MainWindow::replaceCurrent()
{
    QString searchText = searchEdit->text();
    QString replaceText = replaceEdit->text();
    bool caseSensitive = caseSensitiveCheck->isChecked();

    QTextCursor cursor = plainTextEdit->textCursor();
    plainTextEdit->replaceCurrentOccurrence(searchText,cursor,replaceText, caseSensitive);

    // 更新搜索结果计数
    performSearch();
}

// 实现替换所有匹配项
void MainWindow::replaceAll()
{
    QString searchText = searchEdit->text();
    QString replaceText = replaceEdit->text();
    bool caseSensitive = caseSensitiveCheck->isChecked();

    plainTextEdit->replaceAllOccurrences(searchText, replaceText, caseSensitive);

    // 更新搜索结果计数
    performSearch();
}

// 实现查找下一个
void MainWindow::findNext()
{
    QString searchText = searchEdit->text();
    bool caseSensitive = caseSensitiveCheck->isChecked();

    int pos = plainTextEdit->findNextOccurrence(searchText, caseSensitive);
    if (pos != -1) {
        QTextCursor cursor = plainTextEdit->textCursor();
        cursor.setPosition(pos);

        plainTextEdit->setTextCursor(cursor);
    }
}

// 实现查找上一个
void MainWindow::findPrevious()
{
    QString searchText = searchEdit->text();
    bool caseSensitive = caseSensitiveCheck->isChecked();

    int pos = plainTextEdit->findPreviousOccurrence(searchText, caseSensitive);
    if (pos != -1) {
        QTextCursor cursor = plainTextEdit->textCursor();
        cursor.setPosition(pos);

        plainTextEdit->setTextCursor(cursor);
    }
}


void MainWindow::deleteaction() {
    QString searchText = searchEdit->text();
    QString replaceText = "";
    bool caseSensitive = caseSensitiveCheck->isChecked();

    QTextCursor cursor = plainTextEdit->textCursor();
    plainTextEdit->replaceCurrentOccurrence(searchText,cursor,replaceText, caseSensitive);

    // 更新搜索结果计数
    performSearch();
}

void MainWindow::deleteallaction() {
    QString searchText = searchEdit->text();
    QString replaceText = "";
    bool caseSensitive = caseSensitiveCheck->isChecked();

    plainTextEdit->replaceAllOccurrences(searchText, replaceText, caseSensitive);

    // 更新搜索结果计数
    performSearch();


}
