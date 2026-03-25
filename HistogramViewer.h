#pragma once

#include <QColor>
#include <QComboBox>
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
                        const std::vector<int> &green, const std::vector<int> &blue);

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
};

class HistogramViewer : public QDialog {
    Q_OBJECT

public:
    explicit HistogramViewer(QWidget *parent = nullptr);

    void updateImage(const PnmImage &image);

private
    slots:
    

    void onChannelChanged() const;

private:
    QComboBox *m_channelSelector = nullptr;
    HistogramCanvas *m_canvas = nullptr;

    std::vector<int> histR;
    std::vector<int> histG;
    std::vector<int> histB;
    std::vector<int> histGray;
    bool isColor = false;
};