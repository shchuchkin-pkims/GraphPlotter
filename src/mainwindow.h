#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class GraphWidget;
class CursorPanel;
class QDockWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void openFile(const QString &filePath);

private slots:
    void onOpen();
    void onCursorsChanged();

private:
    GraphWidget *m_graph;
    QDockWidget *m_cursorDock;
    CursorPanel *m_cursorPanel;
};

#endif /* MAINWINDOW_H */
