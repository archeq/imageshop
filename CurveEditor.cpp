#include "CurveEditor.h"
#include <QPainter>
#include <QMouseEvent>
#include <algorithm>

CurveEditor::CurveEditor(QWidget *parent) : QWidget(parent) {
    // default identity curve
    m_points.emplace_back(0, 0);
    m_points.emplace_back(255, 255);

    setCursor(Qt::CrossCursor);
    setFocusPolicy(Qt::StrongFocus); // handles ctrl+Z
}

// saves history
void CurveEditor::saveState() {
    if (m_history.empty() || m_history.back() != m_points) {
        m_history.push_back(m_points);
    }
}

// undoes previous action
void CurveEditor::undo() {
    if (!m_history.empty()) {
        m_points = m_history.back();
        m_history.pop_back();
        update();
        emit curveChanged();
    }
}

void CurveEditor::keyPressEvent(QKeyEvent *event) {
    if (event->modifiers() & Qt::ControlModifier && event->key() == Qt::Key_Z) {
        undo();
    } else {
        QWidget::keyPressEvent(event);
    }
}

// Generates a LUT based on the current curve points
std::vector<int> CurveEditor::getLut() const {
    std::vector<int> lut(256);
    int currentSegment = 0;

    for (int x = 0; x < 256; ++x) {
        if (currentSegment < static_cast<int>(m_points.size()) - 1 && x > m_points[currentSegment + 1].x()) {
            currentSegment++;
        }

        QPoint p1 = m_points[currentSegment];

        if (QPoint p2 = m_points[currentSegment + 1]; p2.x() == p1.x()) {
            lut[x] = p1.y();
        } else {
            // linear interpolation between p1 and p2
            const double t = static_cast<double>(x - p1.x()) / (p2.x() - p1.x());
            lut[x] = p1.y() + t * (p2.y() - p1.y());
        }
        lut[x] = std::clamp(lut[x], 0, 255);
    }
    return lut;
}

QPoint CurveEditor::mapToWidget(const QPoint &p) const {
    const int x = p.x() * (width() - 1) / 255.0;
    const int y = height() - 1 - (p.y() * (height() - 1) / 255.0);
    return {x, y};
}

QPoint CurveEditor::mapFromWidget(const QPoint &p) const {
    int x = std::clamp(static_cast<int>(p.x() * 255.0 / (width() - 1)), 0, 255);
    int y = std::clamp(static_cast<int>((height() - 1 - p.y()) * 255.0 / (height() - 1)), 0, 255);
    return {x, y};
}

void CurveEditor::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(rect(), Qt::white);

    // grid
    painter.setPen(QPen(Qt::lightGray, 1, Qt::DashLine));
    for (int i = 1; i < 4; ++i) {
        const int x = i * width() / 4;
        const int y = i * height() / 4;
        painter.drawLine(x, 0, x, height());
        painter.drawLine(0, y, width(), y);
    }

    // curve
    painter.setPen(QPen(Qt::black, 2));
    for (size_t i = 0; i < m_points.size() - 1; ++i) {
        painter.drawLine(mapToWidget(m_points[i]), mapToWidget(m_points[i + 1]));
    }

    // control points
    painter.setBrush(Qt::red);
    painter.setPen(Qt::black);
    for (const auto &p: m_points) {
        painter.drawEllipse(mapToWidget(p), 4, 4);
    }
}

void CurveEditor::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) return;

    saveState(); // save history

    const QPoint clickPos = event->pos();

    for (size_t i = 0; i < m_points.size(); ++i) {
        if (QPoint pt = mapToWidget(m_points[i]); (pt - clickPos).manhattanLength() < 10) {
            m_dragIndex = i;
            return;
        }
    }

    const QPoint mathPos = mapFromWidget(clickPos);
    auto it = m_points.begin();
    while (it != m_points.end() && it->x() < mathPos.x()) {
        ++it;
    }
    m_dragIndex = std::distance(m_points.begin(), m_points.insert(it, mathPos));

    update();
    emit curveChanged();
}

void CurveEditor::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragIndex < 0) return;

    QPoint p = mapFromWidget(event->pos());

    if (m_dragIndex == 0) {
        p.setX(0);
    } else if (m_dragIndex == static_cast<int>(m_points.size()) - 1) {
        p.setX(255);
    } else {
        const int minX = m_points[m_dragIndex - 1].x() + 1;
        const int maxX = m_points[m_dragIndex + 1].x() - 1;
        p.setX(std::clamp(p.x(), minX, maxX));
    }

    m_points[m_dragIndex] = p;

    update();
    emit curveChanged();
}

void CurveEditor::mouseReleaseEvent(QMouseEvent *event) {
    m_dragIndex = -1;
}
