#include "graphwidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QFontMetrics>
#include <cmath>
#include <algorithm>

/* Fixed margins (pixels) */
static const int ML = 90;  /* left   */
static const int MR = 20;  /* right  */
static const int MT = 35;  /* top    */
static const int MB = 55;  /* bottom */

/* ------------------------------------------------------------------ */
GraphWidget::GraphWidget(QWidget *parent)
    : QWidget(parent),
      m_hasData(false),
      m_viewXMin(0), m_viewXMax(1),
      m_viewYMin(0), m_viewYMax(1),
      m_dataXMin(0), m_dataXMax(1),
      m_dataYMin(0), m_dataYMax(1),
      m_panning(false),
      m_selecting(false),
      m_draggingCursor(-1)
{
    setMinimumSize(480, 320);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
}

/* ------------------------------------------------------------------ */
int GraphWidget::textWidth(const QFontMetrics &fm, const QString &text)
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 11, 0)
    return fm.horizontalAdvance(text);
#else
    return fm.width(text);
#endif
}

/* ------------------------------------------------------------------ */
bool GraphWidget::loadFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream in(&file);

    /* Read header line */
    QString headerLine = in.readLine();
    if (headerLine.isEmpty())
        return false;

    QStringList headers = headerLine.simplified().split(' ');
    int numCols = headers.size();
    if (numCols < 2)
        return false;

    QVector<double> xData;
    QVector<QVector<double>> yData(numCols - 1);

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;

        QStringList fields = line.simplified().split(' ');
        if (fields.size() < numCols)
            continue;

        bool ok;
        double x = fields[0].toDouble(&ok);
        if (!ok) continue;

        xData.append(x);
        for (int i = 1; i < numCols; i++) {
            double y = fields[i].toDouble(&ok);
            if (!ok) y = 0.0;
            yData[i - 1].append(y);
        }
    }
    file.close();

    if (xData.isEmpty())
        return false;

    m_headers = headers;
    m_xData   = xData;
    m_yData   = yData;
    m_fileName = QFileInfo(filePath).fileName();
    m_hasData  = true;

    /* All series visible by default */
    m_seriesVisible.fill(true, m_yData.size());

    /* Clear cursors on new file */
    m_cursors[0].active = false;
    m_cursors[1].active = false;

    computeDataBounds();
    autoFit();
    emit cursorsChanged();
    update();
    return true;
}

/* ------------------------------------------------------------------ */
void GraphWidget::clearData()
{
    m_hasData = false;
    m_headers.clear();
    m_xData.clear();
    m_yData.clear();
    m_seriesVisible.clear();
    m_fileName.clear();
    m_cursors[0].active = false;
    m_cursors[1].active = false;
    emit cursorsChanged();
    update();
}

/* ------------------------------------------------------------------ */
void GraphWidget::resetZoom()
{
    if (m_hasData) {
        autoFit();
        update();
    }
}

/* ------------------------------------------------------------------ */
void GraphWidget::fitToVisible()
{
    if (!m_hasData) return;

    /* Find bounds only among visible series */
    bool found = false;
    double yMin = 0, yMax = 0;

    for (int s = 0; s < m_yData.size(); s++) {
        if (s < m_seriesVisible.size() && !m_seriesVisible[s])
            continue;
        for (int i = 0; i < m_yData[s].size(); i++) {
            double v = m_yData[s][i];
            if (!found) {
                yMin = yMax = v;
                found = true;
            } else {
                if (v < yMin) yMin = v;
                if (v > yMax) yMax = v;
            }
        }
    }

    if (!found) return;  /* no visible series */

    /* X range: always full */
    double xRange = m_dataXMax - m_dataXMin;
    if (xRange <= 0.0)
        xRange = (m_dataXMax != 0.0) ? fabs(m_dataXMax) : 1.0;

    double yRange = yMax - yMin;
    if (yRange <= 0.0)
        yRange = (yMax != 0.0) ? fabs(yMax) : 1.0;

    m_viewXMin = m_dataXMin - xRange * 0.02;
    m_viewXMax = m_dataXMax + xRange * 0.02;
    m_viewYMin = yMin - yRange * 0.05;
    m_viewYMax = yMax + yRange * 0.05;

    update();
}

/* ------------------------------------------------------------------ */
void GraphWidget::computeDataBounds()
{
    m_dataXMin = m_dataXMax = m_xData[0];
    for (int i = 1; i < m_xData.size(); i++) {
        if (m_xData[i] < m_dataXMin) m_dataXMin = m_xData[i];
        if (m_xData[i] > m_dataXMax) m_dataXMax = m_xData[i];
    }

    m_dataYMin = m_dataYMax = m_yData[0][0];
    for (int s = 0; s < m_yData.size(); s++) {
        for (int i = 0; i < m_yData[s].size(); i++) {
            double v = m_yData[s][i];
            if (v < m_dataYMin) m_dataYMin = v;
            if (v > m_dataYMax) m_dataYMax = v;
        }
    }
}

/* ------------------------------------------------------------------ */
void GraphWidget::autoFit()
{
    double xRange = m_dataXMax - m_dataXMin;
    double yRange = m_dataYMax - m_dataYMin;

    if (xRange <= 0.0)
        xRange = (m_dataXMax != 0.0) ? fabs(m_dataXMax) : 1.0;
    if (yRange <= 0.0)
        yRange = (m_dataYMax != 0.0) ? fabs(m_dataYMax) : 1.0;

    m_viewXMin = m_dataXMin - xRange * 0.02;
    m_viewXMax = m_dataXMax + xRange * 0.02;
    m_viewYMin = m_dataYMin - yRange * 0.05;
    m_viewYMax = m_dataYMax + yRange * 0.05;
}

/* ------------------------------------------------------------------ */
QRect GraphWidget::plotArea() const
{
    return QRect(ML, MT, width() - ML - MR, height() - MT - MB);
}

double GraphWidget::mapX(double x, const QRect &a) const
{
    return a.left() + (x - m_viewXMin) / (m_viewXMax - m_viewXMin) * a.width();
}

double GraphWidget::mapY(double y, const QRect &a) const
{
    return a.bottom() - (y - m_viewYMin) / (m_viewYMax - m_viewYMin) * a.height();
}

double GraphWidget::unmapX(double sx, const QRect &a) const
{
    return m_viewXMin + (sx - a.left()) / a.width() * (m_viewXMax - m_viewXMin);
}

double GraphWidget::unmapY(double sy, const QRect &a) const
{
    return m_viewYMin + (a.bottom() - sy) / a.height() * (m_viewYMax - m_viewYMin);
}

/* ------------------------------------------------------------------ */
QColor GraphWidget::seriesColor(int index) const
{
    static const QColor palette[] = {
        QColor( 31, 119, 180),  /* blue   */
        QColor(214,  39,  40),  /* red    */
        QColor( 44, 160,  44),  /* green  */
        QColor(255, 127,  14),  /* orange */
        QColor(148, 103, 189),  /* purple */
        QColor(140,  86,  75),  /* brown  */
    };
    return palette[index % 6];
}

/* ------------------------------------------------------------------ */
double GraphWidget::niceNum(double range, bool round)
{
    if (range <= 0.0) return 1.0;

    double exponent = floor(log10(range));
    double fraction = range / pow(10.0, exponent);
    double nice;

    if (round) {
        if      (fraction < 1.5) nice = 1.0;
        else if (fraction < 3.0) nice = 2.0;
        else if (fraction < 7.0) nice = 5.0;
        else                     nice = 10.0;
    } else {
        if      (fraction <= 1.0) nice = 1.0;
        else if (fraction <= 2.0) nice = 2.0;
        else if (fraction <= 5.0) nice = 5.0;
        else                      nice = 10.0;
    }
    return nice * pow(10.0, exponent);
}

/* ------------------------------------------------------------------ */
QString GraphWidget::formatTickLabel(double value, double tickInterval) const
{
    if (value == 0.0) return QString("0");

    double absTick = fabs(tickInterval);

    /* Scientific notation for very small / very large intervals */
    if (absTick != 0.0 && (absTick < 0.001 || absTick >= 100000.0))
        return QString::number(value, 'g', 3);

    /* Fixed notation */
    int decimals = 0;
    if (absTick > 0.0 && absTick < 1.0)
        decimals = qMax(0, (int)ceil(-log10(absTick)));

    return QString::number(value, 'f', decimals);
}

/* ------------------------------------------------------------------ */
QRect GraphWidget::legendRect(const QRect &area) const
{
    int numSeries = m_yData.size();
    if (numSeries <= 0 || m_headers.size() < 2)
        return QRect();

    QFont font("Sans", 9);
    QFontMetrics fm(font);

    int lineH = fm.height() + 4;
    int cbSize = 10;
    int sampleW = 25;
    int pad = 8;

    int maxTW = 0;
    for (int i = 1; i < m_headers.size(); i++) {
        int tw = textWidth(fm, m_headers[i]);
        if (tw > maxTW) maxTW = tw;
    }

    int legendW = pad + cbSize + 4 + sampleW + 6 + maxTW + pad;
    int legendH = pad + numSeries * lineH;
    int legendX = area.right() - legendW - 10;
    int legendY = area.top() + 10;

    return QRect(legendX, legendY, legendW, legendH);
}

/* ------------------------------------------------------------------ */
int GraphWidget::legendHitTest(const QPoint &pos, const QRect &area) const
{
    QRect lr = legendRect(area);
    if (lr.isNull() || !lr.contains(pos))
        return -1;

    QFont font("Sans", 9);
    QFontMetrics fm(font);
    int lineH = fm.height() + 4;
    int pad = 8;

    int numSeries = m_yData.size();
    for (int i = 0; i < numSeries && (i + 1) < m_headers.size(); i++) {
        int rowTop = lr.top() + pad + i * lineH;
        int rowBot = rowTop + lineH;
        if (pos.y() >= rowTop && pos.y() < rowBot)
            return i;
    }
    return -1;
}

/* ------------------------------------------------------------------ */
void GraphWidget::drawLegend(QPainter &p, const QRect &area)
{
    int numSeries = m_yData.size();
    if (numSeries <= 0 || m_headers.size() < 2) return;

    QFont font("Sans", 9);
    p.setFont(font);
    QFontMetrics fm(font);

    int lineH = fm.height() + 4;
    int cbSize = 10;
    int sampleW = 25;
    int pad = 8;

    QRect lr = legendRect(area);
    int legendX = lr.x();
    int legendY = lr.y();

    /* Background */
    p.setPen(QPen(QColor(160, 160, 160), 1));
    p.setBrush(QColor(255, 255, 255, 220));
    p.drawRoundedRect(lr, 4, 4);
    p.setBrush(Qt::NoBrush);

    /* Entries */
    for (int i = 0; i < numSeries && (i + 1) < m_headers.size(); i++) {
        int y = legendY + pad + i * lineH;
        int cy = y + fm.ascent() / 2;
        bool visible = (i < m_seriesVisible.size()) && m_seriesVisible[i];

        /* Checkbox */
        int cbX = legendX + pad;
        int cbY = cy - cbSize / 2;
        p.setPen(QPen(QColor(100, 100, 100), 1));
        p.setBrush(visible ? seriesColor(i) : QColor(255, 255, 255));
        p.drawRect(cbX, cbY, cbSize, cbSize);
        if (visible) {
            /* Draw checkmark */
            p.setPen(QPen(Qt::white, 2));
            p.drawLine(cbX + 2, cbY + cbSize / 2,
                       cbX + cbSize / 2 - 1, cbY + cbSize - 2);
            p.drawLine(cbX + cbSize / 2 - 1, cbY + cbSize - 2,
                       cbX + cbSize - 2, cbY + 2);
        }
        p.setBrush(Qt::NoBrush);

        /* Color sample line */
        QColor col = visible ? seriesColor(i) : QColor(180, 180, 180);
        p.setPen(QPen(col, 2));
        int lineStartX = cbX + cbSize + 4;
        p.drawLine(lineStartX, cy, lineStartX + sampleW, cy);

        /* Label */
        p.setPen(visible ? Qt::black : QColor(160, 160, 160));
        p.drawText(lineStartX + sampleW + 6, y + fm.ascent(), m_headers[i + 1]);
    }
}

/* ================================================================== */
/*                           PAINT EVENT                              */
/* ================================================================== */
void GraphWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), Qt::white);

    if (!m_hasData) {
        p.setPen(QColor(120, 120, 120));
        p.setFont(QFont("Sans", 14));
        p.drawText(rect(), Qt::AlignCenter,
                   QString::fromUtf8("Open a file to display graphs\n"
                                     "(File \342\206\222 Open  or  Ctrl+O)"));
        return;
    }

    QRect area = plotArea();
    if (area.width() < 50 || area.height() < 50) return;

    /* ---- Tick intervals ---- */
    double xRange = m_viewXMax - m_viewXMin;
    double yRange = m_viewYMax - m_viewYMin;
    if (xRange <= 0.0) xRange = 1.0;
    if (yRange <= 0.0) yRange = 1.0;

    int nxTicks = qMax(2, area.width()  / 110);
    int nyTicks = qMax(2, area.height() / 65);

    double xTI = niceNum(xRange / nxTicks, true);
    double yTI = niceNum(yRange / nyTicks, true);
    if (xTI <= 0.0) xTI = xRange / 5.0;
    if (yTI <= 0.0) yTI = yRange / 5.0;

    double xTickMin = ceil(m_viewXMin / xTI) * xTI;
    double yTickMin = ceil(m_viewYMin / yTI) * yTI;

    /* ---- Grid lines ---- */
    p.setPen(QPen(QColor(225, 225, 225), 1, Qt::DashLine));
    {
        int safety = 0;
        for (double x = xTickMin; x <= m_viewXMax + xTI * 0.001 && safety < 200; x += xTI, safety++) {
            int sx = (int)mapX(x, area);
            if (sx >= area.left() && sx <= area.right())
                p.drawLine(sx, area.top(), sx, area.bottom());
        }
        safety = 0;
        for (double y = yTickMin; y <= m_viewYMax + yTI * 0.001 && safety < 200; y += yTI, safety++) {
            int sy = (int)mapY(y, area);
            if (sy >= area.top() && sy <= area.bottom())
                p.drawLine(area.left(), sy, area.right(), sy);
        }
    }

    /* ---- Axes border ---- */
    p.setPen(QPen(Qt::black, 1));
    p.drawRect(area);

    /* ---- Tick labels ---- */
    QFont tickFont("Sans", 8);
    p.setFont(tickFont);
    QFontMetrics fm(tickFont);

    /* X ticks */
    {
        int safety = 0;
        for (double x = xTickMin; x <= m_viewXMax + xTI * 0.001 && safety < 200; x += xTI, safety++) {
            if (x < m_viewXMin - xTI * 0.001) continue;
            int sx = (int)mapX(x, area);
            if (sx < area.left() - 5 || sx > area.right() + 5) continue;

            p.setPen(QPen(Qt::black, 1));
            p.drawLine(sx, area.bottom(), sx, area.bottom() + 5);

            double dv = (fabs(x) < xTI * 1e-10) ? 0.0 : x;
            QString label = formatTickLabel(dv, xTI);
            int tw = textWidth(fm, label);
            p.drawText(sx - tw / 2, area.bottom() + 6 + fm.ascent(), label);
        }
    }

    /* Y ticks */
    {
        int safety = 0;
        for (double y = yTickMin; y <= m_viewYMax + yTI * 0.001 && safety < 200; y += yTI, safety++) {
            if (y < m_viewYMin - yTI * 0.001) continue;
            int sy = (int)mapY(y, area);
            if (sy < area.top() - 5 || sy > area.bottom() + 5) continue;

            p.setPen(QPen(Qt::black, 1));
            p.drawLine(area.left() - 5, sy, area.left(), sy);

            double dv = (fabs(y) < yTI * 1e-10) ? 0.0 : y;
            QString label = formatTickLabel(dv, yTI);
            int tw = textWidth(fm, label);
            p.drawText(area.left() - tw - 8, sy + fm.ascent() / 2 - 1, label);
        }
    }

    /* ---- X axis label ---- */
    {
        QFont axisFont("Sans", 10);
        p.setFont(axisFont);
        QFontMetrics afm(axisFont);
        p.setPen(Qt::black);
        int tw = textWidth(afm, m_headers[0]);
        p.drawText(area.center().x() - tw / 2, height() - 5, m_headers[0]);
    }

    /* ---- Data series ---- */
    p.save();
    p.setClipRect(area);
    for (int s = 0; s < m_yData.size(); s++) {
        if (s < m_seriesVisible.size() && !m_seriesVisible[s])
            continue;

        const QVector<double> &yd = m_yData[s];
        int n = qMin(m_xData.size(), yd.size());
        if (n == 0) continue;

        p.setPen(QPen(seriesColor(s), 2));

        QVector<QPointF> pts(n);
        for (int i = 0; i < n; i++)
            pts[i] = QPointF(mapX(m_xData[i], area), mapY(yd[i], area));

        p.drawPolyline(pts.constData(), n);
    }
    p.restore();

    /* ---- Legend ---- */
    drawLegend(p, area);

    /* ---- Title (filename) ---- */
    {
        QFont titleFont("Sans", 11, QFont::Bold);
        p.setFont(titleFont);
        QFontMetrics tfm(titleFont);
        p.setPen(Qt::black);
        int tw = textWidth(tfm, m_fileName);
        p.drawText(area.center().x() - tw / 2, area.top() - 10, m_fileName);
    }

    /* ---- Cursors ---- */
    {
        static const QColor cursorColor[2] = {
            QColor(255, 50, 150),   /* C1: hot pink  */
            QColor(  0, 200, 200)   /* C2: cyan      */
        };

        p.save();
        p.setClipRect(area);
        for (int c = 0; c < 2; c++) {
            if (!m_cursors[c].active) continue;

            int di = m_cursors[c].dataIndex;
            int si = m_cursors[c].seriesIndex;
            if (di >= m_xData.size() || si >= m_yData.size()
                || di >= m_yData[si].size())
                continue;

            double sx = mapX(m_xData[di], area);
            double sy = mapY(m_yData[si][di], area);
            QColor col = cursorColor[c];

            /* Vertical dashed line */
            p.setPen(QPen(col, 1, Qt::DashLine));
            p.drawLine(QPointF(sx, area.top()),
                       QPointF(sx, area.bottom()));

            /* Marker: white outline + filled circle */
            p.setPen(QPen(Qt::white, 3));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(sx, sy), 6, 6);

            p.setPen(QPen(col.darker(120), 2));
            p.setBrush(col);
            p.drawEllipse(QPointF(sx, sy), 5, 5);
            p.setBrush(Qt::NoBrush);

            /* Label */
            QFont cf("Sans", 8, QFont::Bold);
            p.setFont(cf);
            p.setPen(col.darker(150));
            p.drawText(QPointF(sx + 8, sy - 8),
                       QString("C%1").arg(c + 1));
        }
        p.restore();
    }

    /* ---- Rubber-band selection rectangle ---- */
    if (m_selecting) {
        QRect sel = QRect(m_selectionStart, m_selectionEnd).normalized();
        p.setPen(QPen(QColor(0, 120, 215), 1, Qt::DashLine));
        p.setBrush(QColor(0, 120, 215, 40));
        p.drawRect(sel);
        p.setBrush(Qt::NoBrush);
    }
}

/* ================================================================== */
/*                       MOUSE / WHEEL EVENTS                         */
/* ================================================================== */
void GraphWidget::wheelEvent(QWheelEvent *event)
{
    if (!m_hasData) return;

    QRect area = plotArea();

#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QPointF pos = event->position();
#else
    QPointF pos = QPointF(event->pos());
#endif

    if (!area.contains(pos.toPoint())) return;

    double mx = unmapX(pos.x(), area);
    double my = unmapY(pos.y(), area);

    int delta = event->angleDelta().y();
    double factor = (delta > 0) ? 1.25 : 1.0 / 1.25;

    double xRange = m_viewXMax - m_viewXMin;
    double yRange = m_viewYMax - m_viewYMin;
    double newXR  = xRange / factor;
    double newYR  = yRange / factor;

    double xRatio = (mx - m_viewXMin) / xRange;
    double yRatio = (my - m_viewYMin) / yRange;

    m_viewXMin = mx - xRatio * newXR;
    m_viewXMax = mx + (1.0 - xRatio) * newXR;
    m_viewYMin = my - yRatio * newYR;
    m_viewYMax = my + (1.0 - yRatio) * newYR;

    update();
    event->accept();
}

void GraphWidget::mousePressEvent(QMouseEvent *event)
{
    if (!m_hasData) return;

    QRect area = plotArea();

    if (event->button() == Qt::LeftButton) {
        /* 1. Check cursor drag */
        int cHit = cursorHitTest(event->pos(), area);
        if (cHit >= 0) {
            m_draggingCursor = cHit;
            setCursor(Qt::SizeHorCursor);
            return;
        }

        /* 2. Check legend click for toggling series visibility */
        int hit = legendHitTest(event->pos(), area);
        if (hit >= 0 && hit < m_seriesVisible.size()) {
            m_seriesVisible[hit] = !m_seriesVisible[hit];
            update();
            return;
        }

        /* 3. Ctrl+Click: add cursor at nearest point on nearest curve */
        if ((event->modifiers() & Qt::ControlModifier)
            && area.contains(event->pos())) {
            int slot = -1;
            if (!m_cursors[0].active) slot = 0;
            else if (!m_cursors[1].active) slot = 1;

            if (slot >= 0) {
                int si = findNearestVisibleSeries(event->pos(), area);
                if (si >= 0) {
                    double mx = unmapX(event->pos().x(), area);
                    int di = findNearestDataIndex(mx);
                    m_cursors[slot].active = true;
                    m_cursors[slot].seriesIndex = si;
                    m_cursors[slot].dataIndex = di;
                    emit cursorsChanged();
                    update();
                }
            }
            return;
        }

        /* 4. Start panning */
        m_panning = true;
        m_lastMousePos = event->pos();
        setCursor(Qt::ClosedHandCursor);
    } else if (event->button() == Qt::RightButton) {
        /* Start rubber-band selection zoom */
        if (area.contains(event->pos())) {
            m_selecting = true;
            m_selectionStart = event->pos();
            m_selectionEnd = event->pos();
            setCursor(Qt::CrossCursor);
        }
    }
}

void GraphWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_draggingCursor >= 0) {
        QRect area = plotArea();
        double mx = unmapX(event->pos().x(), area);
        int di = findNearestDataIndex(mx);
        if (di >= 0 && di < m_xData.size()) {
            m_cursors[m_draggingCursor].dataIndex = di;
            emit cursorsChanged();
            update();
        }
    } else if (m_panning) {
        QRect area = plotArea();
        double dx = (event->pos().x() - m_lastMousePos.x())
                    * (m_viewXMax - m_viewXMin) / area.width();
        double dy = (event->pos().y() - m_lastMousePos.y())
                    * (m_viewYMax - m_viewYMin) / area.height();

        m_viewXMin -= dx;
        m_viewXMax -= dx;
        m_viewYMin += dy;   /* screen Y is inverted */
        m_viewYMax += dy;

        m_lastMousePos = event->pos();
        update();
    } else if (m_selecting) {
        m_selectionEnd = event->pos();
        update();
    }
}

void GraphWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        if (m_draggingCursor >= 0) {
            m_draggingCursor = -1;
            setCursor(Qt::ArrowCursor);
        } else if (m_panning) {
            m_panning = false;
            setCursor(Qt::ArrowCursor);
        }
    } else if (event->button() == Qt::RightButton && m_selecting) {
        m_selecting = false;
        setCursor(Qt::ArrowCursor);

        QRect area = plotArea();
        QRect sel = QRect(m_selectionStart, m_selectionEnd).normalized();

        /* Only zoom if the selection is large enough (>5px in each direction) */
        if (sel.width() > 5 && sel.height() > 5) {
            double newXMin = unmapX(sel.left(), area);
            double newXMax = unmapX(sel.right(), area);
            double newYMin = unmapY(sel.bottom(), area);
            double newYMax = unmapY(sel.top(), area);

            m_viewXMin = newXMin;
            m_viewXMax = newXMax;
            m_viewYMin = newYMin;
            m_viewYMax = newYMax;
        }
        update();
    }
}

void GraphWidget::mouseDoubleClickEvent(QMouseEvent *)
{
    if (m_hasData) {
        autoFit();
        update();
    }
}

/* ================================================================== */
/*                           CURSOR METHODS                            */
/* ================================================================== */
QStringList GraphWidget::seriesNames() const
{
    QStringList names;
    for (int i = 1; i < m_headers.size(); i++)
        names << m_headers[i];
    return names;
}

bool GraphWidget::isCursorActive(int index) const
{
    if (index < 0 || index > 1) return false;
    return m_cursors[index].active;
}

int GraphWidget::cursorSeriesIndex(int index) const
{
    if (index < 0 || index > 1) return 0;
    return m_cursors[index].seriesIndex;
}

double GraphWidget::cursorX(int index) const
{
    if (index < 0 || index > 1 || !m_cursors[index].active) return 0;
    return m_xData[m_cursors[index].dataIndex];
}

double GraphWidget::cursorY(int index) const
{
    if (index < 0 || index > 1 || !m_cursors[index].active) return 0;
    int si = m_cursors[index].seriesIndex;
    int di = m_cursors[index].dataIndex;
    return m_yData[si][di];
}

/* ------------------------------------------------------------------ */
void GraphWidget::addCursor()
{
    if (!m_hasData) return;

    int slot = -1;
    if (!m_cursors[0].active) slot = 0;
    else if (!m_cursors[1].active) slot = 1;
    if (slot < 0) return;

    /* Place at center of current view */
    double centerX = (m_viewXMin + m_viewXMax) / 2.0;

    /* Offset if the other cursor is already near the center */
    int other = (slot == 0) ? 1 : 0;
    if (m_cursors[other].active) {
        double otherX = m_xData[m_cursors[other].dataIndex];
        double range = m_viewXMax - m_viewXMin;
        if (fabs(centerX - otherX) < range * 0.02)
            centerX += range * 0.15;
    }

    int di = findNearestDataIndex(centerX);

    /* First visible series */
    int si = -1;
    for (int s = 0; s < m_yData.size(); s++) {
        if (s < m_seriesVisible.size() && !m_seriesVisible[s])
            continue;
        si = s;
        break;
    }
    if (si < 0) return;

    m_cursors[slot].active = true;
    m_cursors[slot].seriesIndex = si;
    m_cursors[slot].dataIndex = di;

    emit cursorsChanged();
    update();
}

void GraphWidget::removeCursor(int index)
{
    if (index < 0 || index > 1) return;
    m_cursors[index].active = false;
    emit cursorsChanged();
    update();
}

void GraphWidget::removeAllCursors()
{
    m_cursors[0].active = false;
    m_cursors[1].active = false;
    emit cursorsChanged();
    update();
}

void GraphWidget::setCursorSeries(int cursorIndex, int seriesIndex)
{
    if (cursorIndex < 0 || cursorIndex > 1) return;
    if (!m_cursors[cursorIndex].active) return;
    if (seriesIndex < 0 || seriesIndex >= m_yData.size()) return;

    m_cursors[cursorIndex].seriesIndex = seriesIndex;
    emit cursorsChanged();
    update();
}

/* ------------------------------------------------------------------ */
int GraphWidget::cursorHitTest(const QPoint &pos, const QRect &area) const
{
    for (int c = 0; c < 2; c++) {
        if (!m_cursors[c].active) continue;

        int di = m_cursors[c].dataIndex;
        int si = m_cursors[c].seriesIndex;
        if (di >= m_xData.size() || si >= m_yData.size()
            || di >= m_yData[si].size())
            continue;

        double sx = mapX(m_xData[di], area);
        double sy = mapY(m_yData[si][di], area);

        double dx = pos.x() - sx;
        double dy = pos.y() - sy;

        if (dx * dx + dy * dy <= 12.0 * 12.0)
            return c;
    }
    return -1;
}

int GraphWidget::findNearestDataIndex(double x) const
{
    if (m_xData.isEmpty()) return 0;

    int best = 0;
    double bestDist = fabs(m_xData[0] - x);

    for (int i = 1; i < m_xData.size(); i++) {
        double d = fabs(m_xData[i] - x);
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

int GraphWidget::findNearestVisibleSeries(const QPoint &pos,
                                          const QRect &area) const
{
    double mx = unmapX(pos.x(), area);
    int di = findNearestDataIndex(mx);
    double my = unmapY(pos.y(), area);

    int bestSeries = -1;
    double bestDist = 1e30;

    for (int s = 0; s < m_yData.size(); s++) {
        if (s < m_seriesVisible.size() && !m_seriesVisible[s])
            continue;
        if (di >= m_yData[s].size()) continue;

        double d = fabs(m_yData[s][di] - my);
        if (d < bestDist) {
            bestDist = d;
            bestSeries = s;
        }
    }
    return bestSeries;
}
