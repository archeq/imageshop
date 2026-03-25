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
                                     const std::vector<int> &green, const std::vector<int> &blue,
                                     const bool showGray, const bool showRed, const bool showGreen,
                                     const bool showBlue) {
    m_overlayMode = true;
    m_gray = gray;
    m_red = red;
    m_green = green;
    m_blue = blue;
    m_showGray = showGray;
    m_showRed = showRed;
    m_showGreen = showGreen;
    m_showBlue = showBlue;

    m_maxFreq = 1;
    for (int i = 0; i < 256; ++i) {
        if (m_showGray) m_maxFreq = std::max(m_maxFreq, m_gray[i]);
        if (m_showRed) m_maxFreq = std::max(m_maxFreq, m_red[i]);
        if (m_showGreen) m_maxFreq = std::max(m_maxFreq, m_green[i]);
        if (m_showBlue) m_maxFreq = std::max(m_maxFreq, m_blue[i]);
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
            QPainterPath linePath;

            const double x0 = pad;
            const double y0 = pad + h - (static_cast<double>(hist[0]) / m_maxFreq) * h;
            linePath.moveTo(x0, y0);

            for (int i = 1; i < 256; ++i) {
                const double x = pad + (static_cast<double>(i) / 255.0) * w;
                const double y = pad + h - (static_cast<double>(hist[i]) / m_maxFreq) * h;
                linePath.lineTo(x, y);
            }

            QPainterPath fillPath = linePath;
            fillPath.lineTo(pad + w, pad + h);
            fillPath.lineTo(pad, pad + h);
            fillPath.closeSubpath();

            QColor fillColor = color;
            fillColor.setAlpha(70);
            painter.fillPath(fillPath, fillColor);

            QColor strokeColor = color;
            strokeColor.setAlpha(std::max(140, color.alpha()));
            painter.setPen(QPen(strokeColor, 1.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(linePath);
        };

        if (m_showGray) drawChannel(m_gray, QColor(60, 60, 60, 220));
        if (m_showRed) drawChannel(m_red, QColor(255, 0, 0, 170));
        if (m_showGreen) drawChannel(m_green, QColor(0, 170, 0, 170));
        if (m_showBlue) drawChannel(m_blue, QColor(0, 90, 255, 170));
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
    resize(480, 340);

    auto *layout = new QVBoxLayout(this);
    auto *checksLayout = new QHBoxLayout();

    m_grayCheck = new QCheckBox("Gray", this);
    m_redCheck = new QCheckBox("Red", this);
    m_greenCheck = new QCheckBox("Green", this);
    m_blueCheck = new QCheckBox("Blue", this);

    m_grayCheck->setChecked(true);
    m_redCheck->setChecked(true);
    m_greenCheck->setChecked(true);
    m_blueCheck->setChecked(true);

    checksLayout->addWidget(m_grayCheck);
    checksLayout->addWidget(m_redCheck);
    checksLayout->addWidget(m_greenCheck);
    checksLayout->addWidget(m_blueCheck);
    checksLayout->addStretch(1);

    m_canvas = new HistogramCanvas(this);

    layout->addLayout(checksLayout);
    layout->addWidget(m_canvas, 1);

    connect(m_grayCheck, &QCheckBox::toggled, this, &HistogramViewer::onSelectionChanged);
    connect(m_redCheck, &QCheckBox::toggled, this, &HistogramViewer::onSelectionChanged);
    connect(m_greenCheck, &QCheckBox::toggled, this, &HistogramViewer::onSelectionChanged);
    connect(m_blueCheck, &QCheckBox::toggled, this, &HistogramViewer::onSelectionChanged);
}

void HistogramViewer::updateImage(const PnmImage &image) {
    histR.assign(256, 0);
    histG.assign(256, 0);
    histB.assign(256, 0);
    histGray.assign(256, 0);

    if (image.pixels.empty()) {
        m_grayCheck->setEnabled(false);
        m_redCheck->setEnabled(false);
        m_greenCheck->setEnabled(false);
        m_blueCheck->setEnabled(false);
        m_canvas->setOverlayData(histGray, histR, histG, histB, false, false, false, false);
        return;
    }

    const bool isColor = (image.magicNumber == "P3" || image.magicNumber == "P6");

    m_grayCheck->setEnabled(true);
    m_redCheck->setEnabled(isColor);
    m_greenCheck->setEnabled(isColor);
    m_blueCheck->setEnabled(isColor);

    if (!isColor) {
        m_grayCheck->setChecked(true);
        m_redCheck->setChecked(false);
        m_greenCheck->setChecked(false);
        m_blueCheck->setChecked(false);
    }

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
        }
    }

    onSelectionChanged();
}

void HistogramViewer::onSelectionChanged() const {
    m_canvas->setOverlayData(
        histGray,
        histR,
        histG,
        histB,
        m_grayCheck->isChecked(),
        m_redCheck->isChecked() && m_redCheck->isEnabled(),
        m_greenCheck->isChecked() && m_greenCheck->isEnabled(),
        m_blueCheck->isChecked() && m_blueCheck->isEnabled()
    );
}