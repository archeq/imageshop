#pragma once

#include <QCheckBox>
#include <QColor>
#include <QDialog>
#include <QWidget>
#include <vector>
#include "PnmImage.h"

class HistogramCanvas : public QWidget {
    Q_OBJECT

public:
    explicit HistogramCanvas(QWidget *parent = nullptr);

    void setData(const std::vector<int> &data, QColor color);

    void setOverlayData(const std::vector<int> &gray, const std::vector<int> &red,
                        const std::vector<int> &green, const std::vector<int> &blue,
                        bool showGray, bool showRed, bool showGreen, bool showBlue);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::vector<int> m_data;
    std::vector<int> m_gray;
    std::vector<int> m_red;
    std::vector<int> m_green;
    std::vector<int> m_blue;
    int m_maxFreq = 1;
    QColor m_color = Qt::black;
    bool m_overlayMode = false;
    bool m_showGray = true;
    bool m_showRed = true;
    bool m_showGreen = true;
    bool m_showBlue = true;
};

class HistogramViewer : public QDialog {
    Q_OBJECT

public:
    explicit HistogramViewer(QWidget *parent = nullptr);

    void updateImage(const PnmImage &image);

private
    slots:
    

    void onSelectionChanged() const;

private:
    QCheckBox *m_grayCheck = nullptr;
    QCheckBox *m_redCheck = nullptr;
    QCheckBox *m_greenCheck = nullptr;
    QCheckBox *m_blueCheck = nullptr;
    HistogramCanvas *m_canvas = nullptr;

    std::vector<int> histR;
    std::vector<int> histG;
    std::vector<int> histB;
    std::vector<int> histGray;
};