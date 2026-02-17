#include "cursorpanel.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QFrame>

static const char *kCursorHex[2] = { "#FF3296", "#00C8C8" };

CursorPanel::CursorPanel(QWidget *parent)
    : QWidget(parent), m_blockSignals(false)
{
    m_active[0] = m_active[1] = false;
    m_x[0] = m_x[1] = m_y[0] = m_y[1] = 0.0;

    QVBoxLayout *top = new QVBoxLayout(this);
    top->setContentsMargins(8, 8, 8, 8);
    top->setSpacing(6);

    /* Add button */
    m_addBtn = new QPushButton(QString::fromUtf8("+ Add Cursor"));
    connect(m_addBtn, &QPushButton::clicked,
            this, &CursorPanel::addRequested);
    top->addWidget(m_addBtn);

    /* Two cursor rows */
    for (int i = 0; i < 2; i++) {
        Row &r = m_rows[i];
        r.container = new QWidget;
        QVBoxLayout *vl = new QVBoxLayout(r.container);
        vl->setContentsMargins(0, 4, 0, 0);
        vl->setSpacing(2);

        QFrame *sep = new QFrame;
        sep->setFrameShape(QFrame::HLine);
        sep->setFrameShadow(QFrame::Sunken);
        vl->addWidget(sep);

        /* Header */
        QHBoxLayout *hl = new QHBoxLayout;
        QLabel *title = new QLabel(
            QString("<b><span style='color:%1;'>"
                    "\xe2\x97\x8f</span> Cursor %2</b>")
            .arg(kCursorHex[i]).arg(i + 1));
        r.removeBtn = new QPushButton(QString::fromUtf8("\xc3\x97"));
        r.removeBtn->setFixedSize(22, 22);
        r.removeBtn->setToolTip(QString::fromUtf8("Remove cursor"));
        int idx = i;
        connect(r.removeBtn, &QPushButton::clicked,
                [this, idx]() { emit removeRequested(idx); });
        hl->addWidget(title);
        hl->addStretch();
        hl->addWidget(r.removeBtn);
        vl->addLayout(hl);

        /* Curve combo */
        QHBoxLayout *cl = new QHBoxLayout;
        cl->addWidget(new QLabel(QString::fromUtf8("Curve:")));
        r.combo = new QComboBox;
        r.combo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        connect(r.combo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                [this, idx](int si) {
                    if (!m_blockSignals && si >= 0)
                        emit seriesChanged(idx, si);
                });
        cl->addWidget(r.combo);
        vl->addLayout(cl);

        /* X / Y labels */
        r.xLabel = new QLabel(QString::fromUtf8("X: \xe2\x80\x94"));
        r.yLabel = new QLabel(QString::fromUtf8("Y: \xe2\x80\x94"));
        vl->addWidget(r.xLabel);
        vl->addWidget(r.yLabel);

        r.container->setVisible(false);
        top->addWidget(r.container);
    }

    /* Delta section */
    m_deltaGroup = new QWidget;
    QVBoxLayout *dl = new QVBoxLayout(m_deltaGroup);
    dl->setContentsMargins(0, 4, 0, 0);
    dl->setSpacing(2);

    QFrame *sep2 = new QFrame;
    sep2->setFrameShape(QFrame::HLine);
    sep2->setFrameShadow(QFrame::Sunken);
    dl->addWidget(sep2);

    dl->addWidget(new QLabel(QString::fromUtf8("<b>Delta</b>")));
    m_dxLabel = new QLabel(QString::fromUtf8("\xce\x94X: \xe2\x80\x94"));
    m_dyLabel = new QLabel(QString::fromUtf8("\xce\x94Y: \xe2\x80\x94"));
    dl->addWidget(m_dxLabel);
    dl->addWidget(m_dyLabel);

    m_deltaGroup->setVisible(false);
    top->addWidget(m_deltaGroup);

    top->addStretch();
}

/* ------------------------------------------------------------------ */
void CursorPanel::setSeriesNames(const QStringList &names)
{
    m_blockSignals = true;
    for (int i = 0; i < 2; i++) {
        int prev = m_rows[i].combo->currentIndex();
        m_rows[i].combo->clear();
        m_rows[i].combo->addItems(names);
        if (prev >= 0 && prev < names.size())
            m_rows[i].combo->setCurrentIndex(prev);
    }
    m_blockSignals = false;
}

/* ------------------------------------------------------------------ */
void CursorPanel::setCursorData(int idx, bool active, int seriesIndex,
                                double x, double y)
{
    if (idx < 0 || idx > 1) return;

    m_active[idx] = active;
    m_x[idx] = x;
    m_y[idx] = y;

    Row &r = m_rows[idx];
    r.container->setVisible(active);

    if (active) {
        m_blockSignals = true;
        if (seriesIndex >= 0 && seriesIndex < r.combo->count())
            r.combo->setCurrentIndex(seriesIndex);
        m_blockSignals = false;

        r.xLabel->setText(QString("X: %1").arg(x, 0, 'g', 6));
        r.yLabel->setText(QString("Y: %1").arg(y, 0, 'g', 6));
    }

    int cnt = (m_active[0] ? 1 : 0) + (m_active[1] ? 1 : 0);
    m_addBtn->setEnabled(cnt < 2);
    updateDelta();
}

/* ------------------------------------------------------------------ */
void CursorPanel::clearAll()
{
    for (int i = 0; i < 2; i++) {
        m_active[i] = false;
        m_rows[i].container->setVisible(false);
    }
    m_addBtn->setEnabled(true);
    m_deltaGroup->setVisible(false);
}

/* ------------------------------------------------------------------ */
void CursorPanel::updateDelta()
{
    bool show = m_active[0] && m_active[1];
    m_deltaGroup->setVisible(show);
    if (show) {
        double dx = m_x[1] - m_x[0];
        double dy = m_y[1] - m_y[0];
        m_dxLabel->setText(
            QString::fromUtf8("\xce\x94X: %1").arg(dx, 0, 'g', 6));
        m_dyLabel->setText(
            QString::fromUtf8("\xce\x94Y: %1").arg(dy, 0, 'g', 6));
    }
}
