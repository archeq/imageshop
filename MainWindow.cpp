//
// Created by arche on 8.03.2026.
//

#include "CurveEditor.h"
#include "MainWindow.h"
#include <QWidget>
#include <QDebug>
#include <QFileDialog>
#include <QMenuBar>
#include <QInputDialog>
#include <QDialog>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QStatusBar>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QPushButton>
#include <QFormLayout>
#include <QComboBox>
#include <QHeaderView>
#include <cmath>


namespace {
    bool showMorphologyDialog(QWidget *parent, const QString &title, int &radius, MorphologyShape &shape) {
        QDialog dialog(parent);
        dialog.setWindowTitle(title);

        auto *layout = new QFormLayout(&dialog);

        auto *sizeSpin = new QSpinBox(&dialog);
        sizeSpin->setRange(3, 31);
        sizeSpin->setSingleStep(2);
        sizeSpin->setValue(std::max(3, 2 * radius + 1));

        auto *shapeCombo = new QComboBox(&dialog);
        shapeCombo->addItems({"Square", "Cross"});

        layout->addRow("Structuring element size (odd):", sizeSpin);
        layout->addRow("Shape:", shapeCombo);

        auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        layout->addWidget(buttonBox);

        QObject::connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        QObject::connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog.exec() != QDialog::Accepted) {
            return false;
        }

        int size = sizeSpin->value();
        if (size % 2 == 0) {
            size += (size >= sizeSpin->maximum()) ? -1 : 1;
        }

        radius = std::max(1, size / 2);
        shape = (shapeCombo->currentIndex() == 0) ? MorphologyShape::Square : MorphologyShape::Cross;
        return true;
    }
}


MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // Window setup
    this->setWindowTitle("ImageShop");
    this->resize(800, 600);

    // Actions
    openAction = new QAction("Open...", this);
    openAction->setShortcut(QKeySequence::Open); // set standard shortcut for opening files (Ctrl+O)
    saveAction = new QAction("Save as...", this);
    saveAction->setShortcut(QKeySequence::Save);

    zoomInAction = new QAction("Zoom In", this);
    zoomInAction->setShortcut(QKeySequence::ZoomIn);

    zoomOutAction = new QAction("Zoom Out", this);
    zoomOutAction->setShortcut(QKeySequence::ZoomOut);

    zoomNormalAction = new QAction("Reset zoom", this);
    zoomNormalAction->setShortcut(tr("Ctrl+0"));

    undoAction = new QAction("Undo", this);
    undoAction->setShortcut(QKeySequence::Undo);

    redoAction = new QAction("Redo", this);
    redoAction->setShortcuts({QKeySequence("Ctrl+Y"), QKeySequence("Ctrl+Shift+Z")});

    negativeAction = new QAction("Negative", this);
    desaturateAction = new QAction("Convert to Grayscale", this);

    brightnessAction = new QAction("Adjust Brightness...", this);
    saturationAction = new QAction("Adjust Saturation...", this);

    contrastAction = new QAction("Adjust Contrast...", this);

    addAction = new QAction("Add Image...", this);
    subtractAction = new QAction("Subtract Image...", this);
    multiplyAction = new QAction("Multiply Image...", this);

    curvesAction = new QAction("Curves...", this);

    showHistogramAction = new QAction("Show Histogram...", this);
    stretchHistAction = new QAction("Stretch Histogram", this);
    equalizeHistAction = new QAction("Equalize Histogram", this);

    blurUniformAction = new QAction("Uniform Blur...", this);
    blurGaussianAction = new QAction("Gaussian Blur...", this);
    customFilterAction = new QAction("Custom Filter...", this);
    sharpenAction = new QAction("Sharpen", this);
    edgeDetectionAction = new QAction("Edge Detection...", this);

    binarizeManualAction = new QAction("Manual...", this);
    binarizeGradientAction = new QAction("Gradient (Auto)", this);
    binarizeIterativeAction = new QAction("Iterative Bimodal (Auto)", this);
    binarizeOtsuAction = new QAction("Otsu (Auto)", this);
    binarizeNiblackAction = new QAction("Niblack...", this);

    erodeAction = new QAction("Erode...", this);
    dilateAction = new QAction("Dilate...", this);
    hitAndMissAction = new QAction("Hit-and-Miss", this);
    thickenAction = new QAction("Thicken", this);
    thinAction = new QAction("Thin", this);

    houghTransformAction = new QAction("Hough Transform...", this);
    harrisCornerAction = new QAction("Harris Corner Detection...", this);
    watershedAction = new QAction("Watershed Segmentation...", this);

    // Menu setup
    QMenu *fileMenu = this->menuBar()->addMenu("File");
    QMenu *editMenu = this->menuBar()->addMenu("Edit");
    QMenu *viewMenu = this->menuBar()->addMenu("View");
    QMenu *toolsMenu = this->menuBar()->addMenu("Tools");
    QMenu *filterMenu = this->menuBar()->addMenu("Filters");

    fileMenu->addAction(openAction);
    fileMenu->addSeparator();
    fileMenu->addAction(saveAction);

    editMenu->addAction(undoAction);
    editMenu->addAction(redoAction);

    viewMenu->addAction(zoomInAction);
    viewMenu->addAction(zoomOutAction);
    viewMenu->addAction(zoomNormalAction);
    viewMenu->addSeparator();
    viewMenu->addAction(showHistogramAction);

    toolsMenu->addAction(negativeAction);
    toolsMenu->addAction(desaturateAction);
    toolsMenu->addAction(brightnessAction);
    toolsMenu->addAction(contrastAction);
    toolsMenu->addAction(saturationAction);

    toolsMenu->addSeparator();

    toolsMenu->addAction(addAction);
    toolsMenu->addAction(subtractAction);
    toolsMenu->addAction(multiplyAction);
    toolsMenu->addAction(curvesAction);

    toolsMenu->addSeparator();

    toolsMenu->addAction(stretchHistAction);
    toolsMenu->addAction(equalizeHistAction);

    toolsMenu->addSeparator();

    toolsMenu->addAction(binarizeManualAction);
    toolsMenu->addSeparator();
    toolsMenu->addAction(binarizeGradientAction);
    toolsMenu->addAction(binarizeIterativeAction);
    toolsMenu->addAction(binarizeOtsuAction);
    toolsMenu->addSeparator();

    QMenu *morphologyMenu = toolsMenu->addMenu("Morphology");
    morphologyMenu->addAction(erodeAction);
    morphologyMenu->addAction(dilateAction);
    morphologyMenu->addSeparator();
    morphologyMenu->addAction(hitAndMissAction);
    morphologyMenu->addAction(thickenAction);
    morphologyMenu->addAction(thinAction);
    toolsMenu->addSeparator();

    toolsMenu->addAction(houghTransformAction);
    toolsMenu->addAction(harrisCornerAction);
    toolsMenu->addAction(watershedAction);

    filterMenu->addAction(customFilterAction);
    filterMenu->addSeparator();
    filterMenu->addAction(blurUniformAction);
    filterMenu->addAction(blurGaussianAction);
    filterMenu->addSeparator();
    filterMenu->addAction(sharpenAction);
    filterMenu->addSeparator();
    filterMenu->addAction(edgeDetectionAction);

    // creating a central widget (container) for the main window
    auto *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);
    auto *layout = new QVBoxLayout(centralWidget);
    // ^ creating a vertical layout manager to arrange child widgets in a vertical column

    // Widgets
    imageLabel = new QLabel("Press  Ctrl+O  to open an image", this); // setting their parent to the central widget
    imageLabel->installEventFilter(this);
    imageLabel->setAlignment(Qt::AlignCenter); // set alignment of the label to center
    imageLabel->setScaledContents(true); // allow the image to be scaled
    // to fit the label size (we will control that with the zoom actions)

    scrollArea = new QScrollArea(this);
    scrollArea->setWidget(imageLabel); // put the image label inside the scroll area
    scrollArea->setAlignment(Qt::AlignCenter);
    // ^ center the image within the scroll area when it's smaller than the scroll area
    // add the scroll area (which contains the image label) to the main layout

    layout->addWidget(scrollArea);

    // Status bar setup
    statusFileLabel = new QLabel("No file loaded.", this);
    statusZoomLabel = new QLabel("100%", this);
    btnZoomOut = new QPushButton("-", this);
    btnZoomIn = new QPushButton("+", this);

    btnZoomOut->setMaximumWidth(30);
    btnZoomIn->setMaximumWidth(30);

    statusBar()->addWidget(statusFileLabel, 1);
    statusBar()->addPermanentWidget(btnZoomOut);
    statusBar()->addPermanentWidget(statusZoomLabel);
    statusBar()->addPermanentWidget(btnZoomIn);

    // Signals and slots
    connect(openAction, &QAction::triggered, this, &MainWindow::onLoadButtonClicked);
    connect(saveAction, &QAction::triggered, this, &MainWindow::onSaveButtonClicked);

    connect(zoomInAction, &QAction::triggered, this, &MainWindow::onZoomIn);
    connect(zoomOutAction, &QAction::triggered, this, &MainWindow::onZoomOut);
    connect(zoomNormalAction, &QAction::triggered, this, &MainWindow::onZoomNormal);
    connect(btnZoomIn, &QPushButton::clicked, this, &MainWindow::onZoomIn);
    connect(btnZoomOut, &QPushButton::clicked, this, &MainWindow::onZoomOut);

    connect(undoAction, &QAction::triggered, this, &MainWindow::onUndo);
    connect(redoAction, &QAction::triggered, this, &MainWindow::onRedo);

    connect(negativeAction, &QAction::triggered, this, &MainWindow::onNegative);
    connect(desaturateAction, &QAction::triggered, this, &MainWindow::onDesaturate);
    connect(brightnessAction, &QAction::triggered, this, &MainWindow::onBrightness);
    connect(saturationAction, &QAction::triggered, this, &MainWindow::onSaturation);

    connect(contrastAction, &QAction::triggered, this, &MainWindow::onContrast);

    connect(curvesAction, &QAction::triggered, this, &MainWindow::onCurves);
    connect(showHistogramAction, &QAction::triggered, this, &MainWindow::onShowHistogram);
    connect(stretchHistAction, &QAction::triggered, this, &MainWindow::onStretchHistogram);
    connect(equalizeHistAction, &QAction::triggered, this, &MainWindow::onEqualizeHistogram);
    connect(addAction, &QAction::triggered, this, &MainWindow::onAddImages);
    connect(subtractAction, &QAction::triggered, this, &MainWindow::onSubtractImages);
    connect(multiplyAction, &QAction::triggered, this, &MainWindow::onMultiplyImages);

    connect(customFilterAction, &QAction::triggered, this, &MainWindow::onCustomFilter);
    connect(blurUniformAction, &QAction::triggered, this, &MainWindow::onBlurUniform);
    connect(blurGaussianAction, &QAction::triggered, this, &MainWindow::onBlurGaussian);
    connect(sharpenAction, &QAction::triggered, this, &MainWindow::onSharpen);
    connect(edgeDetectionAction, &QAction::triggered, this, &MainWindow::onEdgeDetection);

    connect(binarizeManualAction, &QAction::triggered, this, &MainWindow::onBinarizeManual);
    connect(binarizeGradientAction, &QAction::triggered, this, &MainWindow::onBinarizeGradient);
    connect(binarizeIterativeAction, &QAction::triggered, this, &MainWindow::onBinarizeIterative);
    connect(binarizeOtsuAction, &QAction::triggered, this, &MainWindow::onBinarizeOtsu);
    connect(binarizeNiblackAction, &QAction::triggered, this, &MainWindow::onBinarizeNiblack);
    connect(erodeAction, &QAction::triggered, this, &MainWindow::onErode);
    connect(dilateAction, &QAction::triggered, this, &MainWindow::onDilate);
    connect(hitAndMissAction, &QAction::triggered, this, &MainWindow::onHitAndMiss);
    connect(thickenAction, &QAction::triggered, this, &MainWindow::onThicken);
    connect(thinAction, &QAction::triggered, this, &MainWindow::onThin);
    connect(houghTransformAction, &QAction::triggered, this, &MainWindow::onHoughTransform);
    connect(harrisCornerAction, &QAction::triggered, this, &MainWindow::onHarrisCorner);
    connect(watershedAction, &QAction::triggered, this, &MainWindow::onWatershed);
}

void MainWindow::onLoadButtonClicked() {
    // opening a file dialog to let the user select an image file
    const QString fileName = QFileDialog::getOpenFileName(
        this, // our main window as the parent of the dialog
        "Choose a file", // window title
        "../images", // default directory (empty string means current working directory)
        "PNM Images (*.pnm *.ppm *.pgm *.pbm);;All files (*.*)" // extension filters
    );

    // handling the case when the user cancels the file dialog
    // (fileName will be empty)
    if (fileName.isEmpty()) {
        qDebug() << "File not found.";
        return;
    }

    qDebug() << "Opened file:" << fileName;

    // converting QString (Qt) to std::string (C++)
    const std::string stdFilePath = fileName.toStdString();

    // reading the selected image file using readPnm function
    this->currentImage = readPnm(stdFilePath);

    // check if the image was loaded successfully
    // (pixels vector is not empty)
    if (currentImage.pixels.empty()) {
        qDebug() << "Error: No pixels found.";
        return;
    }

    displayCurrentImage();

    const QFileInfo fileInfo(fileName);
    statusFileLabel->setText("File: " + fileInfo.fileName());

    // auto-fit window on open: 100% if it fits, otherwise scale down to screen bounds
    fitImageToScreenOnOpen();
}

void MainWindow::onZoomIn() {
    if (imageLabel->pixmap().isNull()) return;

    // prevent zooming in too much (arbitrary limit of 15000 pixels width)
    if (const int nextWidth = imageLabel->pixmap().width() * (currentScaleFactor * 1.25); nextWidth > 15000) {
        return;
    }

    currentScaleFactor *= 1.25; // zoom in by 25%
    updateZoomUI();
}

void MainWindow::onZoomOut() {
    if (imageLabel->pixmap().isNull()) return;

    // prevent zooming out too much (arbitrary limit of 10 pixels width)
    if (const int nextWidth = imageLabel->pixmap().width() * (currentScaleFactor * 0.8); nextWidth < 10) {
        return;
    }

    currentScaleFactor *= 0.8; // zoom out by 20%
    updateZoomUI();
}

void MainWindow::onZoomNormal() {
    currentScaleFactor = 1.0; // back to 1:1
    updateZoomUI();
}

void MainWindow::updateZoomUI() const {
    if (imageLabel->pixmap().isNull()) return;

    // change the size of the image label to reflect the current scale factor
    imageLabel->resize(currentScaleFactor * imageLabel->pixmap().size());

    // update status bar message ("125%")
    const int percent = currentScaleFactor * 100;
    statusZoomLabel->setText(QString::number(percent) + "%");
}

void MainWindow::onSaveButtonClicked() {
    // if there is no image loaded (pixels vector is empty)
    // we should not proceed with saving
    if (currentImage.pixels.empty()) {
        qDebug() << "Error: No image loaded to save.";
        return;
    }

    // set the default file extension based on the magic number of the current image
    QString defaultExtension = ".ppm"; // colored by default
    if (currentImage.magicNumber == "P1" || currentImage.magicNumber == "P4") {
        defaultExtension = ".pbm";
    } else if (currentImage.magicNumber == "P2" || currentImage.magicNumber == "P5") {
        defaultExtension = ".pgm";
    }

    const QString defaultPath = "../images/new_image" + defaultExtension;

    // opening a file dialog to let the user choose where to save the image
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        "Save image as...",
        defaultPath, // default name
        "PNM Images (*.ppm *.pgm *.pbm *.pnm);;All files (*.*)"
    );

    // check if the user canceled the save dialog (fileName will be empty)
    if (fileName.isEmpty()) {
        qDebug() << "Canceled saving.";
        return;
    }

    // convert QString to std::string for use with writePnm function
    const std::string stdFilePath = fileName.toStdString();

    writePnm(currentImage, stdFilePath);

    qDebug() << "Image was saved as:" << fileName;
}

void MainWindow::wheelEvent(QWheelEvent *event) {
    // check if the Ctrl key is pressed during the wheel event
    if (event->modifiers() & Qt::ControlModifier) {
        // if Ctrl is pressed, we want to zoom in/out instead of scrolling
        if (event->angleDelta().y() > 0) {
            onZoomIn();
        } else if (event->angleDelta().y() < 0) {
            onZoomOut();
        }

        // accept the event to prevent it from being propagated further (which would cause the scroll area to scroll)
        event->accept();
    } else {
        // if Ctrl is not pressed, we want the default scrolling behavior
        // so we call the base class implementation of wheelEvent
        QMainWindow::wheelEvent(event);
    }
}

// we want to change the cursor to an open hand when the spacebar is pressed (indicating that the user can click and drag to scroll)
void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        isSpacePressed = true;
        imageLabel->setCursor(Qt::OpenHandCursor);
    }
    QMainWindow::keyPressEvent(event);
}

// when the spacebar is released, we want to change the cursor back to the default
void MainWindow::keyReleaseEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        isSpacePressed = false;
        imageLabel->unsetCursor();
    }
    QMainWindow::keyReleaseEvent(event);
}


bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    if (obj == imageLabel) {
        // mouse events for panning the image when spacebar is pressed
        if (event->type() == QEvent::MouseButtonPress) {
            if (const auto *mouseEvent = dynamic_cast<QMouseEvent *>(event);
                isSpacePressed && mouseEvent
                ->
                button() == Qt::LeftButton
            ) {
                isPanning = true;
                lastMousePos = mouseEvent->globalPosition().toPoint();
                imageLabel->setCursor(Qt::ClosedHandCursor); // change cursor to closed hand when dragging
                return true;
            }
        }

        // mouse button release event to stop panning
        else if (event->type() == QEvent::MouseButtonRelease) {
            if (const auto *mouseEvent = dynamic_cast<QMouseEvent *>(event);
                mouseEvent->button() == Qt::LeftButton && isPanning) {
                isPanning = false;
                imageLabel->setCursor(isSpacePressed ? Qt::OpenHandCursor : Qt::ArrowCursor);
                return true;
            }
        }

        // mouse move event to handle the actual panning logic
        else if (event->type() == QEvent::MouseMove) {
            const auto *mouseEvent = dynamic_cast<QMouseEvent *>(event);
            if (isPanning) {
                // calculate how much the mouse has moved since the last position
                const QPoint delta = mouseEvent->globalPosition().toPoint() - lastMousePos;
                const int dx = delta.x();
                const int dy = delta.y();
                // scroll the scroll area in the opposite direction of the mouse movement to create a panning effect
                scrollArea->horizontalScrollBar()->setValue(scrollArea->horizontalScrollBar()->value() - dx);
                scrollArea->verticalScrollBar()->setValue(scrollArea->verticalScrollBar()->value() - dy);
                // update lastMousePos to the current position for the next move event
                lastMousePos = mouseEvent->globalPosition().toPoint();
                return true;
            }
        }
    }

    // if the event was not handled by our custom logic,
    // we call the base class implementation to ensure normal event processing
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::displayCurrentImage() {
    if (currentImage.pixels.empty()) return;

    QImage::Format qtFormat;
    if (currentImage.magicNumber == "P6" || currentImage.magicNumber == "P3") {
        qtFormat = QImage::Format_RGB888;
    } else {
        qtFormat = QImage::Format_Grayscale8;
    }

    const int channels = (currentImage.magicNumber == "P6" || currentImage.magicNumber == "P3") ? 3 : 1;
    const int bytesPerLine = currentImage.width * channels;

    const QImage qtImage(currentImage.pixels.data(), currentImage.width, currentImage.height, bytesPerLine, qtFormat);

    imageLabel->setPixmap(QPixmap::fromImage(qtImage));
    updateZoomUI();

    if (histogramViewer != nullptr && histogramViewer->isVisible()) {
        histogramViewer->updateImage(currentImage);
    }
}

void MainWindow::fitImageToScreenOnOpen() {
    if (imageLabel->pixmap().isNull()) return;

    QScreen *currentScreen = screen();
    if (currentScreen == nullptr) {
        currentScreen = QGuiApplication::primaryScreen();
    }
    if (currentScreen == nullptr) return;

    const QSize imageSize = imageLabel->pixmap().size();
    const QSize availableScreenSize = currentScreen->availableGeometry().size();

    // Approximate window non-content area (frame + menu + status bar) using current geometry.
    const int chromeWidth = std::max(0, width() - scrollArea->viewport()->width());
    const int chromeHeight = std::max(0, height() - scrollArea->viewport()->height());

    const int maxViewportWidth = std::max(100, availableScreenSize.width() - chromeWidth);
    const int maxViewportHeight = std::max(100, availableScreenSize.height() - chromeHeight);

    const double widthRatio = static_cast<double>(maxViewportWidth) / static_cast<double>(imageSize.width());
    const double heightRatio = static_cast<double>(maxViewportHeight) / static_cast<double>(imageSize.height());
    const double fitScale = std::min(1.0, std::min(widthRatio, heightRatio));

    currentScaleFactor = fitScale;

    const int targetWindowWidth = std::min(availableScreenSize.width(), imageSize.width() + chromeWidth);
    const int targetWindowHeight = std::min(availableScreenSize.height(), imageSize.height() + chromeHeight);
    resize(targetWindowWidth, targetWindowHeight);

    updateZoomUI();
}

void MainWindow::saveImageState() {
    imageHistory.push_back(currentImage);
    redoHistory.clear(); // clear redo history when new changes made
}

void MainWindow::onUndo() {
    // if empty -> return
    if (imageHistory.empty()) {
        return;
    }

    redoHistory.push_back(currentImage);
    // copy last state to current image
    currentImage = imageHistory.back();
    // pop last element
    imageHistory.pop_back();
    // refresh
    displayCurrentImage();
}

void MainWindow::onRedo() {
    if (redoHistory.empty()) return;

    imageHistory.push_back(currentImage);
    currentImage = redoHistory.back();
    redoHistory.pop_back();

    displayCurrentImage();
}

void MainWindow::onNegative() {
    if (currentImage.pixels.empty()) return;

    saveImageState();

    currentImage = applyNegative(currentImage);

    displayCurrentImage();
}

void MainWindow::onDesaturate() {
    if (currentImage.pixels.empty()) return;

    saveImageState(); // save the current state before applying the desaturation, so we can undo it later
    currentImage = applyDesaturation(currentImage);
    displayCurrentImage(); // refresh
}


void MainWindow::onBrightness() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Adjust Brightness (Gamma)");

    auto *mainLayout = new QVBoxLayout(&dialog);
    auto *controlsLayout = new QHBoxLayout();

    auto *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(-100, 100);
    slider->setValue(0);

    auto *spinBox = new QSpinBox(&dialog);
    spinBox->setRange(-100, 100);
    spinBox->setSingleStep(1);
    spinBox->setValue(0);

    auto *resetBtn = new QPushButton("Reset", &dialog);
    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    controlsLayout->addWidget(slider);
    controlsLayout->addWidget(spinBox);
    controlsLayout->addWidget(resetBtn);

    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(buttonBox);

    auto *updateTimer = new QTimer(&dialog);
    updateTimer->setSingleShot(true);
    updateTimer->setInterval(150);

    connect(slider, &QSlider::valueChanged, spinBox, &QSpinBox::setValue);

    connect(spinBox, &QSpinBox::valueChanged, [this, &slider, updateTimer](int value) {
        slider->blockSignals(true);
        slider->setValue(value);
        slider->blockSignals(false);
        updateTimer->start();
    });

    connect(updateTimer, &QTimer::timeout, [this, &backupImage, spinBox]() {
        const int val = spinBox->value();
        double gamma = 1.0;

        if (val > 0) {
            gamma = 1.0 - (val / 100.0) * 0.9;
        } else if (val < 0) {
            gamma = 1.0 + (std::abs(val) / 100.0) * 4.0;
        }

        currentImage = applyBrightness(backupImage, gamma);
        displayCurrentImage();
    });

    connect(resetBtn, &QPushButton::clicked, [&slider]() {
        slider->setValue(0);
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}


void MainWindow::onSaturation() {
    if (currentImage.pixels.empty()) return;

    // backup image
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Adjust Saturation");

    auto *mainLayout = new QVBoxLayout(&dialog);
    auto *controlsLayout = new QHBoxLayout();

    auto *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(0, 500); // 0.0 to 5.0
    slider->setValue(100); // default value

    auto *spinBox = new QDoubleSpinBox(&dialog);
    spinBox->setRange(0.0, 5.0);
    spinBox->setSingleStep(0.1);
    spinBox->setValue(1.0);

    auto *resetBtn = new QPushButton("Reset", &dialog);
    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    controlsLayout->addWidget(slider);
    controlsLayout->addWidget(spinBox);
    controlsLayout->addWidget(resetBtn);

    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(buttonBox);

    connect(slider, &QSlider::valueChanged, [&spinBox](int value) {
        spinBox->setValue(value / 100.0);
    });

    connect(spinBox, &QDoubleSpinBox::valueChanged, [this, &slider, &backupImage](double value) {
        slider->blockSignals(true);
        slider->setValue(static_cast<int>(value * 100));
        slider->blockSignals(false);

        currentImage = applySaturation(backupImage, value);
        displayCurrentImage();
    });

    connect(resetBtn, &QPushButton::clicked, [&slider]() {
        slider->setValue(100); // reset to 1.0
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    // if window closed
    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onContrast() {
    if (currentImage.pixels.empty()) return;

    // backup
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Adjust Contrast (S-Curve)");

    auto *mainLayout = new QVBoxLayout(&dialog);
    auto *controlsLayout = new QHBoxLayout();

    auto *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(0, 2000);
    slider->setValue(100);

    auto *spinBox = new QDoubleSpinBox(&dialog);
    spinBox->setRange(0.1, 20.0);
    spinBox->setSingleStep(0.1);
    spinBox->setValue(1.0);

    auto *resetBtn = new QPushButton("Reset", &dialog);
    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    controlsLayout->addWidget(slider);
    controlsLayout->addWidget(spinBox);
    controlsLayout->addWidget(resetBtn);

    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(buttonBox);

    connect(slider, &QSlider::valueChanged, [&spinBox](const int value) {
        spinBox->setValue(value / 100.0);
    });

    connect(spinBox, &QDoubleSpinBox::valueChanged, [this, &slider, &backupImage](const double value) {
        slider->blockSignals(true);
        slider->setValue(static_cast<int>(value * 100));
        slider->blockSignals(false);

        currentImage = applyContrast(backupImage, value);
        displayCurrentImage();
    });

    connect(resetBtn, &QPushButton::clicked, [&slider, &spinBox]() {
        slider->setValue(100); // set back to default
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}


void MainWindow::onCurves() {
    if (currentImage.pixels.empty()) return;

    const PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Curves transformation");
    dialog.resize(300, 350);

    auto *layout = new QVBoxLayout(&dialog);

    // create and add the widget to the window
    auto *curveEditor = new CurveEditor(&dialog);
    curveEditor->setMinimumSize(256, 256); // graph size

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    layout->addWidget(curveEditor);
    layout->addWidget(buttonBox);

    // connect the curveChanged signal from the curve editor to a lambda
    // function that applies the LUT transformation to the image and updates the display
    connect(curveEditor, &CurveEditor::curveChanged, [&]() {
        const std::vector<int> customLut = curveEditor->getLut();
        currentImage = applyLUT(backupImage, customLut);
        displayCurrentImage();
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onShowHistogram() {
    if (histogramViewer == nullptr) {
        histogramViewer = new HistogramViewer(this);
    }

    histogramViewer->show();
    histogramViewer->raise();
    histogramViewer->activateWindow();
    histogramViewer->updateImage(currentImage);
}


void MainWindow::onStretchHistogram() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = stretchHistogram(currentImage);
    displayCurrentImage();
}

void MainWindow::onEqualizeHistogram() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = equalizeHistogram(currentImage);
    displayCurrentImage();
}

void MainWindow::onAddImages() {
    if (currentImage.pixels.empty()) return;
    const QString fileName = QFileDialog::getOpenFileName(this, "Choose second image to ADD", "../images",
                                                          "PNM Images (*.pnm *.ppm *.pgm *.pbm)");
    if (fileName.isEmpty()) return;

    PnmImage img2 = readPnm(fileName.toStdString());
    if (!img2.pixels.empty()) {
        saveImageState();
        currentImage = addImages(currentImage, img2);
        displayCurrentImage();
    }
}

void MainWindow::onSubtractImages() {
    if (currentImage.pixels.empty()) return;
    const QString fileName = QFileDialog::getOpenFileName(this, "Choose second image to SUBTRACT", "../images",
                                                          "PNM Images (*.pnm *.ppm *.pgm *.pbm)");
    if (fileName.isEmpty()) return;

    PnmImage img2 = readPnm(fileName.toStdString());
    if (!img2.pixels.empty()) {
        saveImageState();
        currentImage = subtractImages(currentImage, img2);
        displayCurrentImage();
    }
}

void MainWindow::onMultiplyImages() {
    if (currentImage.pixels.empty()) return;
    const QString fileName = QFileDialog::getOpenFileName(this, "Choose second image to MULTIPLY", "../images",
                                                          "PNM Images (*.pnm *.ppm *.pgm *.pbm)");
    if (fileName.isEmpty()) return;

    PnmImage img2 = readPnm(fileName.toStdString());
    if (!img2.pixels.empty()) {
        saveImageState();
        currentImage = multiplyImages(currentImage, img2);
        displayCurrentImage();
    }
}

void MainWindow::onBlurUniform() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Uniform Blur");
    auto *layout = new QVBoxLayout(&dialog);

    auto *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(1, 15); // Radius from 1 to 15
    slider->setValue(1);

    auto *label = new QLabel("Radius: 1 (Size: 3x3)", &dialog);
    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    layout->addWidget(label);
    layout->addWidget(slider);
    layout->addWidget(buttonBox);

    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(200);

    connect(slider, &QSlider::valueChanged, [&label, timer](int val) {
        label->setText(QString("Radius: %1 (Size: %2x%2)").arg(val).arg(2 * val + 1));
        timer->start();
    });

    connect(timer, &QTimer::timeout, [this, &backupImage, slider]() {
        const int radius = slider->value();
        currentImage = applyConvolution(backupImage, getUniformBlurMask(2 * radius + 1), EdgeMode::Repeat);
        displayCurrentImage();
    });

    // Force initial preview
    timer->start();

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onBlurGaussian() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Gaussian Blur");
    auto *layout = new QFormLayout(&dialog);

    auto *spinRadius = new QSpinBox(&dialog);
    spinRadius->setRange(1, 15);
    spinRadius->setValue(2);

    auto *spinSigma = new QDoubleSpinBox(&dialog);
    spinSigma->setRange(0.1, 10.0);
    spinSigma->setSingleStep(0.1);
    spinSigma->setValue(1.0);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    layout->addRow("Radius:", spinRadius);
    layout->addRow("Sigma (Variance):", spinSigma);
    layout->addWidget(buttonBox);

    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(200);

    auto updateTrigger = [timer]() { timer->start(); };
    connect(spinRadius, &QSpinBox::valueChanged, updateTrigger);
    connect(spinSigma, &QDoubleSpinBox::valueChanged, updateTrigger);

    connect(timer, &QTimer::timeout, [this, &backupImage, spinRadius, spinSigma]() {
        currentImage = applyConvolution(backupImage, getGaussianBlurMask(spinRadius->value(), spinSigma->value()),
                                        EdgeMode::Repeat);
        displayCurrentImage();
    });

    timer->start(); // Initial preview

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onSharpen() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Sharpen Image");
    auto *layout = new QVBoxLayout(&dialog);

    auto *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(1, 50);
    slider->setValue(10);

    auto *spinBox = new QDoubleSpinBox(&dialog);
    spinBox->setRange(0.1, 5.0);
    spinBox->setSingleStep(0.1);
    spinBox->setValue(1.0);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    layout->addWidget(new QLabel("Sharpen Amount:", &dialog));
    layout->addWidget(slider);
    layout->addWidget(spinBox);
    layout->addWidget(buttonBox);

    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(150);

    connect(slider, &QSlider::valueChanged, [&spinBox](int val) {
        spinBox->setValue(val / 10.0);
    });

    connect(spinBox, &QDoubleSpinBox::valueChanged, [this, &slider, timer](double val) {
        slider->blockSignals(true);
        slider->setValue(static_cast<int>(val * 10.0));
        slider->blockSignals(false);
        timer->start();
    });

    connect(timer, &QTimer::timeout, [this, &backupImage, spinBox]() {
        currentImage = applyConvolution(backupImage, getSharpenMask(spinBox->value()), EdgeMode::Repeat);
        displayCurrentImage();
    });

    timer->start();

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onCustomFilter() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Custom Convolution Matrix");
    auto *layout = new QVBoxLayout(&dialog);

    auto *sizeLayout = new QHBoxLayout();
    sizeLayout->addWidget(new QLabel("Mask Size (odd):", &dialog));
    auto *spinSize = new QSpinBox(&dialog);
    spinSize->setRange(3, 15);
    spinSize->setSingleStep(2);
    spinSize->setValue(3);
    sizeLayout->addWidget(spinSize);
    layout->addLayout(sizeLayout);

    auto *table = new QTableWidget(3, 3, &dialog);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    auto initTable = [table](int size) {
        table->setRowCount(size);
        table->setColumnCount(size);
        for (int i = 0; i < size; ++i) {
            for (int j = 0; j < size; ++j) {
                if (!table->item(i, j)) {
                    table->setItem(i, j, new QTableWidgetItem("0"));
                }
            }
        }
        table->item(size / 2, size / 2)->setText("1");
    };
    initTable(3);

    connect(spinSize, &QSpinBox::valueChanged, [spinSize, &initTable](int size) {
        if (size % 2 == 0) {
            spinSize->blockSignals(true);
            spinSize->setValue(size + 1);
            spinSize->blockSignals(false);
            return;
        }
        initTable(size);
    });

    layout->addWidget(table);

    auto *btnApplyPreview = new QPushButton("Apply / Preview", &dialog);
    layout->addWidget(btnApplyPreview);

    connect(btnApplyPreview, &QPushButton::clicked, [this, &backupImage, table, spinSize]() {
        const int size = spinSize->value();
        ConvolutionMask customMask(size, size);
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                const QTableWidgetItem *item = table->item(y, x);
                customMask.at(x, y) = item ? item->text().toDouble() : 0.0;
            }
        }

        currentImage = applyConvolution(backupImage, customMask, EdgeMode::Repeat);
        displayCurrentImage();
    });

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onEdgeDetection() {
    if (currentImage.pixels.empty()) return;
    const PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Edge Detection / Canny");
    auto *layout = new QVBoxLayout(&dialog);

    auto *combo = new QComboBox(&dialog);
    combo->addItems({"Canny", "Sobel", "Prewitt", "Roberts", "Laplace", "LoG (Laplacian of Gaussian)"});

    auto *sigmaSlider = new QSlider(Qt::Horizontal, &dialog);
    sigmaSlider->setRange(50, 300);
    sigmaSlider->setValue(100);

    auto *sigmaSpin = new QDoubleSpinBox(&dialog);
    sigmaSpin->setRange(0.5, 3.0);
    sigmaSpin->setSingleStep(0.1);
    sigmaSpin->setDecimals(1);
    sigmaSpin->setValue(1.0);

    auto *highSlider = new QSlider(Qt::Horizontal, &dialog);
    highSlider->setRange(0, 255);
    highSlider->setValue(120);

    auto *highSpin = new QSpinBox(&dialog);
    highSpin->setRange(0, 255);
    highSpin->setValue(120);

    auto *lowSlider = new QSlider(Qt::Horizontal, &dialog);
    lowSlider->setRange(0, 255);
    lowSlider->setValue(60);

    auto *lowSpin = new QSpinBox(&dialog);
    lowSpin->setRange(0, 255);
    lowSpin->setValue(60);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    auto *algorithmLayout = new QFormLayout();
    algorithmLayout->addRow("Algorithm:", combo);

    auto *sigmaRow = new QHBoxLayout();
    sigmaRow->addWidget(sigmaSlider);
    sigmaRow->addWidget(sigmaSpin);
    algorithmLayout->addRow("Canny sigma:", sigmaRow);

    auto *highRow = new QHBoxLayout();
    highRow->addWidget(highSlider);
    highRow->addWidget(highSpin);
    algorithmLayout->addRow("Canny T_high:", highRow);

    auto *lowRow = new QHBoxLayout();
    lowRow->addWidget(lowSlider);
    lowRow->addWidget(lowSpin);
    algorithmLayout->addRow("Canny T_low:", lowRow);

    layout->addLayout(algorithmLayout);
    layout->addWidget(buttonBox);

    // Timer for real-time preview
    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(120);

    auto setControlEnabled = [combo, sigmaSlider, sigmaSpin, highSlider, highSpin, lowSlider, lowSpin]() {
        const bool isCanny = combo->currentIndex() == 0;
        sigmaSlider->setEnabled(isCanny);
        sigmaSpin->setEnabled(isCanny);
        highSlider->setEnabled(isCanny);
        highSpin->setEnabled(isCanny);
        lowSlider->setEnabled(isCanny);
        lowSpin->setEnabled(isCanny);
    };

    setControlEnabled();

    connect(combo, &QComboBox::currentIndexChanged,
            [combo, sigmaSlider, sigmaSpin, highSlider, highSpin, lowSlider, lowSpin, timer](int) {
                const bool isCanny = combo->currentIndex() == 0;
                sigmaSlider->setEnabled(isCanny);
                sigmaSpin->setEnabled(isCanny);
                highSlider->setEnabled(isCanny);
                highSpin->setEnabled(isCanny);
                lowSlider->setEnabled(isCanny);
                lowSpin->setEnabled(isCanny);
                timer->start();
            });

    connect(sigmaSlider, &QSlider::valueChanged, [sigmaSpin, timer](const int value) {
        sigmaSpin->blockSignals(true);
        sigmaSpin->setValue(static_cast<double>(value) / 100.0);
        sigmaSpin->blockSignals(false);
        timer->start();
    });
    connect(sigmaSpin, &QDoubleSpinBox::valueChanged, [sigmaSlider, timer](const double value) {
        sigmaSlider->blockSignals(true);
        sigmaSlider->setValue(static_cast<int>(std::round(value * 100.0)));
        sigmaSlider->blockSignals(false);
        timer->start();
    });

    connect(highSlider, &QSlider::valueChanged, [highSpin, lowSpin, timer](const int value) {
        highSpin->blockSignals(true);
        highSpin->setValue(value);
        highSpin->blockSignals(false);

        if (lowSpin->value() > value) {
            lowSpin->blockSignals(true);
            lowSpin->setValue(value);
            lowSpin->blockSignals(false);
        }

        timer->start();
    });
    connect(highSpin, &QSpinBox::valueChanged, [highSlider, lowSpin, timer](const int value) {
        highSlider->blockSignals(true);
        highSlider->setValue(value);
        highSlider->blockSignals(false);

        if (lowSpin->value() > value) {
            lowSpin->blockSignals(true);
            lowSpin->setValue(value);
            lowSpin->blockSignals(false);
        }

        timer->start();
    });

    connect(lowSlider, &QSlider::valueChanged, [lowSpin, highSpin, timer](const int value) {
        lowSpin->blockSignals(true);
        lowSpin->setValue(value);
        lowSpin->blockSignals(false);

        if (highSpin->value() < value) {
            highSpin->blockSignals(true);
            highSpin->setValue(value);
            highSpin->blockSignals(false);
        }

        timer->start();
    });
    connect(lowSpin, &QSpinBox::valueChanged, [lowSlider, highSpin, timer](const int value) {
        lowSlider->blockSignals(true);
        lowSlider->setValue(value);
        lowSlider->blockSignals(false);

        if (highSpin->value() < value) {
            highSpin->blockSignals(true);
            highSpin->setValue(value);
            highSpin->blockSignals(false);
        }

        timer->start();
    });

    connect(timer, &QTimer::timeout, [this, backupImage, combo, sigmaSpin, highSpin, lowSpin]() {
        const int idx = combo->currentIndex();
        if (idx == 0) {
            currentImage =
                    applyCannyEdgeDetection(backupImage, sigmaSpin->value(), highSpin->value(), lowSpin->value());
        } else if (idx == 1) {
            auto [fst, snd] = getSobelMasks();
            currentImage = applyDualConvolution(backupImage, fst, snd, EdgeMode::Repeat);
        } else if (idx == 2) {
            auto [fst, snd] = getPrewittMasks();
            currentImage = applyDualConvolution(backupImage, fst, snd, EdgeMode::Repeat);
        } else if (idx == 3) {
            auto [fst, snd] = getRobertsMasks();
            currentImage = applyDualConvolution(backupImage, fst, snd, EdgeMode::Repeat);
        } else if (idx == 4) {
            currentImage = applyConvolution(backupImage, getLaplaceMask(), EdgeMode::Repeat);
        } else if (idx == 5) {
            currentImage = applyConvolution(backupImage, getLogMask(), EdgeMode::Repeat);
        }
        displayCurrentImage();
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onBinarizeManual() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Manual Binarization");

    auto *layout = new QVBoxLayout(&dialog);
    auto *slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(0, 255);
    slider->setValue(128);

    auto *spinBox = new QSpinBox(&dialog);
    spinBox->setRange(0, 255);
    spinBox->setValue(128);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(new QLabel("Threshold:", &dialog));
    layout->addWidget(slider);
    layout->addWidget(spinBox);
    layout->addWidget(buttonBox);

    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(120);

    connect(slider, &QSlider::valueChanged, spinBox, &QSpinBox::setValue);
    connect(spinBox, &QSpinBox::valueChanged, [slider, timer](int value) {
        slider->blockSignals(true);
        slider->setValue(value);
        slider->blockSignals(false);
        timer->start();
    });

    connect(timer, &QTimer::timeout, [this, &backupImage, spinBox]() {
        currentImage = applyManualBinarization(backupImage, spinBox->value());
        displayCurrentImage();
    });

    timer->start();

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onBinarizeGradient() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = applyGradientBinarization(currentImage);
    displayCurrentImage();
}

void MainWindow::onBinarizeIterative() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = applyIterativeBinarization(currentImage);
    displayCurrentImage();
}

void MainWindow::onBinarizeOtsu() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = applyOtsuBinarization(currentImage);
    displayCurrentImage();
}

void MainWindow::onBinarizeNiblack() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Niblack Binarization");
    auto *layout = new QFormLayout(&dialog);

    auto *windowSpin = new QSpinBox(&dialog);
    windowSpin->setRange(3, 51);
    windowSpin->setSingleStep(2);
    windowSpin->setValue(15);

    auto *aSpin = new QDoubleSpinBox(&dialog);
    aSpin->setRange(-1.0, 0.0);
    aSpin->setSingleStep(0.05);
    aSpin->setDecimals(2);
    aSpin->setValue(-0.2);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    layout->addRow("Window size (odd):", windowSpin);
    layout->addRow("a:", aSpin);
    layout->addWidget(buttonBox);

    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(160);

    auto triggerPreview = [timer]() {
        timer->start();
    };

    connect(windowSpin, &QSpinBox::valueChanged, [windowSpin, triggerPreview](int value) {
        if (value % 2 == 0) {
            windowSpin->blockSignals(true);
            windowSpin->setValue(value + 1);
            windowSpin->blockSignals(false);
            return;
        }
        triggerPreview();
    });

    connect(aSpin, &QDoubleSpinBox::valueChanged, triggerPreview);

    connect(timer, &QTimer::timeout, [this, &backupImage, windowSpin, aSpin]() {
        currentImage = applyNiblackBinarization(backupImage, windowSpin->value(), aSpin->value());
        displayCurrentImage();
    });

    timer->start();

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onErode() {
    if (currentImage.pixels.empty()) return;

    const PnmImage backupImage = currentImage;
    int radius = 1;
    MorphologyShape shape = MorphologyShape::Square;

    if (!showMorphologyDialog(this, "Erosion", radius, shape)) return;

    saveImageState();
    currentImage = applyErosion(backupImage, radius, shape);
    displayCurrentImage();
}

void MainWindow::onDilate() {
    if (currentImage.pixels.empty()) return;

    const PnmImage backupImage = currentImage;
    int radius = 1;
    MorphologyShape shape = MorphologyShape::Square;

    if (!showMorphologyDialog(this, "Dilation", radius, shape)) return;

    saveImageState();
    currentImage = applyDilation(backupImage, radius, shape);
    displayCurrentImage();
}

void MainWindow::onHitAndMiss() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = applyHitAndMiss(currentImage);
    displayCurrentImage();
}

void MainWindow::onThicken() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = applyThickening(currentImage);
    displayCurrentImage();
}

void MainWindow::onThin() {
    if (currentImage.pixels.empty()) return;

    saveImageState();
    currentImage = applyThinning(currentImage);
    displayCurrentImage();
}

void MainWindow::onHoughTransform() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Hough Transform - Line Detection");
    dialog.resize(400, 300);

    auto *mainLayout = new QFormLayout(&dialog);

    // Threshold controls
    auto *thresholdSlider = new QSlider(Qt::Horizontal, &dialog);
    thresholdSlider->setRange(0, 500);
    thresholdSlider->setValue(100);

    auto *thresholdSpin = new QSpinBox(&dialog);
    thresholdSpin->setRange(0, 500);
    thresholdSpin->setValue(100);

    auto *thresholdLayout = new QHBoxLayout();
    thresholdLayout->addWidget(thresholdSlider);
    thresholdLayout->addWidget(thresholdSpin);
    mainLayout->addRow("Threshold:", thresholdLayout);

    // Theta Density control
    auto *thetaDensitySpin = new QSpinBox(&dialog);
    thetaDensitySpin->setRange(1, 10);
    thetaDensitySpin->setValue(3);
    mainLayout->addRow("Theta Density:", thetaDensitySpin);

    // Draw Whole Lines checkbox
    auto *drawWholeLinesCheck = new QCheckBox("Draw Whole Lines", &dialog);
    drawWholeLinesCheck->setChecked(true);
    mainLayout->addRow("", drawWholeLinesCheck);

    // Preview Mode combo
    auto *previewModeCombo = new QComboBox(&dialog);
    previewModeCombo->addItems({"Detected Lines (Overlay on Original)", "Hough Space (Spectrum)"});
    mainLayout->addRow("Preview Mode:", previewModeCombo);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    mainLayout->addWidget(buttonBox);

    // Sync controls
    connect(thresholdSlider, &QSlider::valueChanged, thresholdSpin, &QSpinBox::setValue);
    connect(thresholdSpin, &QSpinBox::valueChanged, [thresholdSlider](int value) {
        thresholdSlider->blockSignals(true);
        thresholdSlider->setValue(value);
        thresholdSlider->blockSignals(false);
    });

    // Timer for real-time preview
    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(200);

    auto triggerPreview = [timer]() {
        timer->start();
    };

    connect(thresholdSlider, &QSlider::valueChanged, triggerPreview);
    connect(thetaDensitySpin, &QSpinBox::valueChanged, triggerPreview);
    connect(drawWholeLinesCheck, &QCheckBox::toggled, triggerPreview);
    connect(previewModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), triggerPreview);

    connect(timer, &QTimer::timeout,
            [this, &backupImage, thresholdSpin, thetaDensitySpin, drawWholeLinesCheck, previewModeCombo]() {
                const int threshold = thresholdSpin->value();
                const int thetaDensity = thetaDensitySpin->value();
                const bool drawWholeLines = drawWholeLinesCheck->isChecked();
                const int previewMode = previewModeCombo->currentIndex();

                if (previewMode == 0) {
                    // Detected Lines (Overlay on Original)
                    currentImage = applyHoughLines(backupImage, threshold, thetaDensity, drawWholeLines);
                } else {
                    // Hough Space (Spectrum)
                    const auto gray = applyDesaturation(backupImage);
                    auto edges = applyConvolution(gray, getLaplaceMask(), EdgeMode::Repeat);
                    // Threshold edges
                    for (auto &p: edges.pixels) {
                        p = (p > 0) ? 255 : 0;
                    }
                    currentImage = generateHoughSpace(edges, thetaDensity);
                }
                displayCurrentImage();
            });

    // Force initial preview
    timer->start();

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onHarrisCorner() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Harris Corner Detection");
    dialog.resize(360, 220);

    auto *layout = new QFormLayout(&dialog);

    auto *sigmaSpin = new QDoubleSpinBox(&dialog);
    sigmaSpin->setRange(0.1, 10.0);
    sigmaSpin->setSingleStep(0.1);
    sigmaSpin->setValue(1.0);

    auto *sigmaWeightSpin = new QDoubleSpinBox(&dialog);
    sigmaWeightSpin->setRange(0.01, 10.0);
    sigmaWeightSpin->setSingleStep(0.01);
    sigmaWeightSpin->setValue(0.76);

    auto *kSpin = new QDoubleSpinBox(&dialog);
    kSpin->setRange(0.001, 0.5);
    kSpin->setSingleStep(0.001);
    kSpin->setDecimals(3);
    kSpin->setValue(0.05);

    auto *thresholdSpin = new QDoubleSpinBox(&dialog);
    thresholdSpin->setRange(0.0, 1e12);
    thresholdSpin->setDecimals(0);
    thresholdSpin->setSingleStep(1000000.0);
    thresholdSpin->setValue(30000000.0);

    layout->addRow("Sigma (window):", sigmaSpin);
    layout->addRow("Sigma weight:", sigmaWeightSpin);
    layout->addRow("k parameter:", kSpin);
    layout->addRow("Threshold:", thresholdSpin);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttonBox);

    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(160);

    auto trigger = [timer]() { timer->start(); };

    connect(sigmaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), trigger);
    connect(sigmaWeightSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), trigger);
    connect(kSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), trigger);
    connect(thresholdSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), trigger);

    connect(timer, &QTimer::timeout, [this, &backupImage, sigmaSpin, sigmaWeightSpin, kSpin, thresholdSpin]() {
        currentImage = applyHarrisCornerDetector(backupImage,
                                                 sigmaSpin->value(),
                                                 sigmaWeightSpin->value(),
                                                 kSpin->value(),
                                                 thresholdSpin->value());
        displayCurrentImage();
    });

    timer->start();

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onWatershed() {
    if (currentImage.pixels.empty()) return;
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Watershed Segmentation");
    auto *layout = new QFormLayout(&dialog);

    auto *sigmaSpin = new QDoubleSpinBox(&dialog);
    sigmaSpin->setRange(0.1, 10.0);
    sigmaSpin->setSingleStep(0.1);
    sigmaSpin->setValue(1.0);

    layout->addRow("Gaussian sigma:", sigmaSpin);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttonBox);

    auto *timer = new QTimer(&dialog);
    timer->setSingleShot(true);
    timer->setInterval(200);

    connect(sigmaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [timer](double) { timer->start(); });

    connect(timer, &QTimer::timeout, [this, &backupImage, sigmaSpin]() {
        currentImage = applyWatershed(backupImage, sigmaSpin->value());
        displayCurrentImage();
    });

    timer->start(); // initial preview

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    } else {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

