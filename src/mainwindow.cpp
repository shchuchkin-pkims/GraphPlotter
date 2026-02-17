#include "mainwindow.h"
#include "graphwidget.h"
#include "cursorpanel.h"

#include <QMenuBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QFileInfo>
#include <QDockWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("AshtpGraphPlot");

    m_graph = new GraphWidget(this);
    setCentralWidget(m_graph);

    /* ---- Cursor dock panel ---- */
    m_cursorDock = new QDockWidget(QString::fromUtf8("Cursors"), this);
    m_cursorDock->setAllowedAreas(Qt::LeftDockWidgetArea
                                 | Qt::RightDockWidgetArea);
    m_cursorPanel = new CursorPanel(m_cursorDock);
    m_cursorDock->setWidget(m_cursorPanel);
    addDockWidget(Qt::RightDockWidgetArea, m_cursorDock);
    m_cursorDock->hide();

    /* Panel -> GraphWidget */
    connect(m_cursorPanel, &CursorPanel::addRequested,
            m_graph, &GraphWidget::addCursor);
    connect(m_cursorPanel, &CursorPanel::removeRequested,
            m_graph, &GraphWidget::removeCursor);
    connect(m_cursorPanel, &CursorPanel::seriesChanged,
            m_graph, &GraphWidget::setCursorSeries);

    /* GraphWidget -> update panel */
    connect(m_graph, &GraphWidget::cursorsChanged,
            this, &MainWindow::onCursorsChanged);

    /* ---- Menus ---- */
    QMenu *fileMenu = menuBar()->addMenu(QString::fromUtf8("&File"));

    QAction *openAction = fileMenu->addAction(
        QString::fromUtf8("&Open..."), this, SLOT(onOpen()));
    openAction->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_O));

    fileMenu->addSeparator();
    fileMenu->addAction(QString::fromUtf8("E&xit"), this, SLOT(close()));

    QMenu *viewMenu = menuBar()->addMenu(QString::fromUtf8("&View"));
    QAction *resetZoomAction = viewMenu->addAction(
        QString::fromUtf8("&Reset Zoom"), m_graph, SLOT(resetZoom()));
    resetZoomAction->setShortcut(QKeySequence(Qt::Key_Home));

    QAction *fitAction = viewMenu->addAction(
        QString::fromUtf8("&Fit to Visible"), m_graph, SLOT(fitToVisible()));
    fitAction->setShortcut(QKeySequence(Qt::Key_F));

    viewMenu->addSeparator();
    viewMenu->addAction(m_cursorDock->toggleViewAction());

    QAction *addCursorAction = viewMenu->addAction(
        QString::fromUtf8("&Add Cursor"), m_graph, SLOT(addCursor()));
    addCursorAction->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_K));

    QAction *clearCursorsAction = viewMenu->addAction(
        QString::fromUtf8("Remove All C&ursors"),
        m_graph, SLOT(removeAllCursors()));
    clearCursorsAction->setShortcut(
        QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_K));

    statusBar()->showMessage(QString::fromUtf8(
        "Open a txt file to plot graphs (Ctrl+O)"));
}

void MainWindow::onOpen()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        QString::fromUtf8("Open Data File"),
        QString(),
        QString::fromUtf8("Text files (*.txt);;All files (*)"));

    if (!filePath.isEmpty())
        openFile(filePath);
}

void MainWindow::openFile(const QString &filePath)
{
    if (m_graph->loadFile(filePath)) {
        QFileInfo fi(filePath);
        setWindowTitle(QString("AshtpGraphPlot - %1").arg(fi.fileName()));

        m_cursorPanel->setSeriesNames(m_graph->seriesNames());
        m_cursorPanel->clearAll();

        statusBar()->showMessage(
            QString::fromUtf8("Loaded: %1  |  Scroll = zoom, Drag = pan, "
                              "RMB drag = area zoom, Double-click/Home = reset, "
                              "F = fit to visible, Ctrl+Click = cursor, "
                              "Click legend = toggle").arg(filePath));
    } else {
        QMessageBox::warning(this,
                             QString::fromUtf8("Error"),
                             QString::fromUtf8("Failed to load file:\n%1")
                                 .arg(filePath));
    }
}

void MainWindow::onCursorsChanged()
{
    for (int i = 0; i < 2; i++) {
        if (m_graph->isCursorActive(i)) {
            m_cursorPanel->setCursorData(
                i, true,
                m_graph->cursorSeriesIndex(i),
                m_graph->cursorX(i),
                m_graph->cursorY(i));
        } else {
            m_cursorPanel->setCursorData(i, false, 0, 0, 0);
        }
    }

    /* Auto-show dock when a cursor is added */
    bool any = m_graph->isCursorActive(0) || m_graph->isCursorActive(1);
    if (any && !m_cursorDock->isVisible())
        m_cursorDock->show();
}
