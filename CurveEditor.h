//
// Created by arche on 22.03.2026.
//

#ifndef IMAGESHOP_CURVEEDITOR_H
#define IMAGESHOP_CURVEEDITOR_H


#include <QWidget>
#include <vector>
#include <QPoint>
#include <QKeyEvent>

class CurveEditor : public QWidget {
    Q_OBJECT

public:
    explicit CurveEditor(QWidget *parent = nullptr);

    [[nodiscard]] std::vector<int> getLut() const;

public slots:
    void undo(); // undo func

signals:
    void curveChanged();

protected:
    void paintEvent(QPaintEvent *event) override;

    void mousePressEvent(QMouseEvent *event) override;

    void mouseMoveEvent(QMouseEvent *event) override;

    void mouseReleaseEvent(QMouseEvent *event) override;

    void keyPressEvent(QKeyEvent *event) override; // Ctrl+Z

private:
    std::vector<QPoint> m_points;
    std::vector<std::vector<QPoint> > m_history; // history stack
    int m_dragIndex = -1;

    [[nodiscard]] QPoint mapToWidget(const QPoint &p) const;

    [[nodiscard]] QPoint mapFromWidget(const QPoint &p) const;

    void saveState(); // saves image state
};


#endif //IMAGESHOP_CURVEEDITOR_H
