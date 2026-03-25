#include "HistogramViewer.h"

#include <algorithm>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

HistogramCanvas::HistogramCanvas(QWidget *parent) : QWidget(parent) {
}

void HistogramCanvas::setData(const std::vector<int> &data, QColor color) {
    m_overlayMode = false;
    m_data = data;
    m_color = color;
    m_maxFreq = 1;

    for (const int value: m_data) {
        if (value > m_maxFreq) {
            m_maxFreq = value;
        }
    }

    update();
}

void HistogramCanvas::setOverlayData(const std::vector<int> &gray, const std::vector<int> &red,
                                     const std::vector<int> &green, const std::vector<int> &blue) {
    m_overlayMode = true;
    m_gray = gray;
    m_red = red;
    m_green = green;
    m_blue = blue;

    m_maxFreq = 1;
    for (int i = 0; i < 256; ++i) {
        m_maxFreq = std::max(m_maxFreq, m_gray[i]);
        m_maxFreq = std::max(m_maxFreq, m_red[i]);
        m_maxFreq = std::max(m_maxFreq, m_green[i]);
        m_maxFreq = std::max(m_maxFreq, m_blue[i]);
    }

    update();
}

void HistogramCanvas::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), Qt::white);

    constexpr int pad = 10;
    const int w = width() - 2 * pad;
    const int h = height() - 2 * pad;

    painter.setPen(QPen(Qt::lightGray, 1, Qt::DotLine));
    for (int i = 1; i <= 4; ++i) {
        const int y = pad + h - (i * h / 4);
        painter.drawLine(pad, y, pad + w, y);
    }

    if (m_overlayMode) {
        if (m_gray.size() != 256 || m_red.size() != 256 || m_green.size() != 256 || m_blue.size() != 256) {
            return;
        }

        const auto drawChannel = [&](const std::vector<int> &hist, const QColor &color) {
            painter.setPen(QPen(color, 1));
            QPainterPath path;

            const double x0 = pad;
            const double y0 = pad + h - (static_cast<double>(hist[0]) / m_maxFreq) * h;
            path.moveTo(x0, y0);

            for (int i = 1; i < 256; ++i) {
                const double x = pad + (static_cast<double>(i) / 255.0) * w;
                const double y = pad + h - (static_cast<double>(hist[i]) / m_maxFreq) * h;
                path.lineTo(x, y);
            }

            painter.drawPath(path);
        };

        drawChannel(m_gray, QColor(60, 60, 60, 220));
        drawChannel(m_red, QColor(255, 0, 0, 170));
        drawChannel(m_green, QColor(0, 170, 0, 170));
        drawChannel(m_blue, QColor(0, 90, 255, 170));
        return;
    }

    if (m_data.size() != 256) {
        return;
    }

    painter.setPen(m_color);
    painter.setBrush(m_color);

    const double barWidth = static_cast<double>(w) / 256.0;
    for (int i = 0; i < 256; ++i) {
        const int barHeight = static_cast<int>((static_cast<double>(m_data[i]) / m_maxFreq) * h);
        const QRectF bar(pad + i * barWidth, pad + h - barHeight, barWidth, barHeight);
        painter.drawRect(bar);
    }
}

HistogramViewer::HistogramViewer(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Histogram");
    resize(400, 300);

    auto *layout = new QVBoxLayout(this);

    m_channelSelector = new QComboBox(this);
    m_channelSelector->addItems({"RGB Average (Gray)", "Red", "Green", "Blue", "Overlay (Gray+R+G+B)"});

    m_canvas = new HistogramCanvas(this);

    layout->addWidget(m_channelSelector);
    layout->addWidget(m_canvas, 1);

    connect(m_channelSelector, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &HistogramViewer::onChannelChanged);
}

void HistogramViewer::updateImage(const PnmImage &image) {
    histR.assign(256, 0);
    histG.assign(256, 0);
    histB.assign(256, 0);
    histGray.assign(256, 0);

    if (image.pixels.empty()) {
        isColor = false;
        m_channelSelector->setCurrentIndex(0);
        m_channelSelector->setEnabled(false);
        m_canvas->setData(histGray, Qt::black);
        return;
    }

    isColor = (image.magicNumber == "P3" || image.magicNumber == "P6");
    m_channelSelector->setEnabled(true);

    if (isColor) {
        for (size_t i = 0; i < image.pixels.size(); i += 3) {
            const uint8_t r = image.pixels[i];
            const uint8_t g = image.pixels[i + 1];
            const uint8_t b = image.pixels[i + 2];

            histR[r]++;
            histG[g]++;
            histB[b]++;

            const int sum = static_cast<int>(r) + static_cast<int>(g) + static_cast<int>(b);
            const int avg = (sum + 1) / 3;
            histGray[avg]++;
        }
    } else {
        for (const uint8_t p: image.pixels) {
            histGray[p]++;
            histR[p]++;
            histG[p]++;
            histB[p]++;
        }
    }

    onChannelChanged();
}

void HistogramViewer::onChannelChanged() const {
    const int idx = m_channelSelector->currentIndex();

    if (idx == 0) {
        m_canvas->setData(histGray, Qt::black);
    } else if (idx == 1) {
        m_canvas->setData(histR, Qt::red);
    } else if (idx == 2) {
        m_canvas->setData(histG, Qt::green);
    } else if (idx == 3) {
        m_canvas->setData(histB, Qt::blue);
    } else {
        m_canvas->setOverlayData(histGray, histR, histG, histB);
    }
}
