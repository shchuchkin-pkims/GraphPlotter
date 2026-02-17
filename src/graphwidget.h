#ifndef GRAPHWIDGET_H
#define GRAPHWIDGET_H

#include <QWidget>
#include <QVector>
#include <QString>
#include <QStringList>
#include <QPointF>
#include <QRect>

class GraphWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GraphWidget(QWidget *parent = nullptr);
    bool loadFile(const QString &filePath);
    void clearData();

    /* Cursor accessors */
    bool isCursorActive(int index) const;
    int cursorSeriesIndex(int index) const;
    double cursorX(int index) const;
    double cursorY(int index) const;
    QStringList seriesNames() const;

public slots:
    void resetZoom();
    void fitToVisible();
    void addCursor();
    void removeCursor(int index);
    void removeAllCursors();
    void setCursorSeries(int cursorIndex, int seriesIndex);

signals:
    void cursorsChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    /* Data */
    QStringList m_headers;
    QVector<double> m_xData;
    QVector<QVector<double>> m_yData;
    QString m_fileName;
    bool m_hasData;

    /* Series visibility */
    QVector<bool> m_seriesVisible;

    /* View bounds */
    double m_viewXMin, m_viewXMax;
    double m_viewYMin, m_viewYMax;
    double m_dataXMin, m_dataXMax;
    double m_dataYMin, m_dataYMax;

    /* Pan state */
    bool m_panning;
    QPoint m_lastMousePos;

    /* Rubber-band selection zoom */
    bool m_selecting;
    QPoint m_selectionStart;
    QPoint m_selectionEnd;

    /* Cursors */
    struct CursorData {
        bool active;
        int seriesIndex;
        int dataIndex;
        CursorData() : active(false), seriesIndex(0), dataIndex(0) {}
    };
    CursorData m_cursors[2];
    int m_draggingCursor;

    /* Helpers */
    void computeDataBounds();
    void autoFit();
    QRect plotArea() const;
    double mapX(double x, const QRect &area) const;
    double mapY(double y, const QRect &area) const;
    double unmapX(double sx, const QRect &area) const;
    double unmapY(double sy, const QRect &area) const;
    void drawLegend(QPainter &p, const QRect &area);
    QColor seriesColor(int index) const;
    QString formatTickLabel(double value, double tickInterval) const;
    QRect legendRect(const QRect &area) const;
    int legendHitTest(const QPoint &pos, const QRect &area) const;

    /* Cursor helpers */
    int cursorHitTest(const QPoint &pos, const QRect &area) const;
    int findNearestDataIndex(double x) const;
    int findNearestVisibleSeries(const QPoint &pos, const QRect &area) const;

    static double niceNum(double range, bool round);
    static int textWidth(const QFontMetrics &fm, const QString &text);
};

#endif /* GRAPHWIDGET_H */
