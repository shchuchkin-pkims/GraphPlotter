#ifndef CURSORPANEL_H
#define CURSORPANEL_H

#include <QWidget>
#include <QStringList>

class QLabel;
class QComboBox;
class QPushButton;

class CursorPanel : public QWidget
{
    Q_OBJECT

public:
    explicit CursorPanel(QWidget *parent = nullptr);

    void setSeriesNames(const QStringList &names);
    void setCursorData(int idx, bool active, int seriesIndex,
                       double x, double y);
    void clearAll();

signals:
    void addRequested();
    void removeRequested(int idx);
    void seriesChanged(int cursorIdx, int seriesIdx);

private:
    struct Row {
        QWidget   *container;
        QComboBox *combo;
        QLabel    *xLabel;
        QLabel    *yLabel;
        QPushButton *removeBtn;
    };

    Row m_rows[2];
    QLabel    *m_dxLabel;
    QLabel    *m_dyLabel;
    QWidget   *m_deltaGroup;
    QPushButton *m_addBtn;

    double m_x[2], m_y[2];
    bool   m_active[2];
    bool   m_blockSignals;

    void updateDelta();
};

#endif /* CURSORPANEL_H */
