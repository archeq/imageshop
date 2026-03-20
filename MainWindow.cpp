//
// Created by arche on 8.03.2026.
//

#include "MainWindow.h"
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>
#include <QFileDialog>
#include <QMenuBar>
#include <QInputDialog>
#include <QDialog>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QTimer>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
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

    contrastAction = new QAction("Adjust Contrast (Linear)", this);
    logContrastAction = new QAction("Contrast (Logarithmic)", this);
    powerContrastAction = new QAction("Contrast (Power/Gamma)...", this);

    lutAction = new QAction("LUT Transform (Demo)", this);
    addAction = new QAction("Add Image...", this);
    subtractAction = new QAction("Subtract Image...", this);
    multiplyAction = new QAction("Multiply Image...", this);


    // Menu setup
    QMenu* fileMenu = this->menuBar()->addMenu("File");
    QMenu* editMenu = this->menuBar()->addMenu("Edit");
    QMenu* viewMenu = this->menuBar()->addMenu("View");
    QMenu* toolsMenu = this->menuBar()->addMenu("Tools");


    fileMenu->addAction(openAction);
    fileMenu->addSeparator();
    fileMenu->addAction(saveAction);

    editMenu->addAction(undoAction);
    editMenu->addAction(redoAction);

    viewMenu->addAction(zoomInAction);
    viewMenu->addAction(zoomOutAction);
    viewMenu->addAction(zoomNormalAction);

    toolsMenu->addAction(negativeAction);
    toolsMenu->addAction(desaturateAction);
    toolsMenu->addAction(brightnessAction);
    toolsMenu->addAction(saturationAction);

    toolsMenu->addSeparator();

    toolsMenu->addAction(contrastAction);
    toolsMenu->addAction(logContrastAction);
    toolsMenu->addAction(powerContrastAction);

    toolsMenu->addSeparator();

    toolsMenu->addAction(lutAction);
    toolsMenu->addAction(addAction);
    toolsMenu->addAction(subtractAction);
    toolsMenu->addAction(multiplyAction);

    // creating a central widget (container) for the main window
    auto* centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);
    auto* layout = new QVBoxLayout(centralWidget);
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
    connect(logContrastAction, &QAction::triggered, this, &MainWindow::onLogContrast);
    connect(powerContrastAction, &QAction::triggered, this, &MainWindow::onPowerContrast);

    connect(lutAction, &QAction::triggered, this, &MainWindow::onLutTransform);
    connect(addAction, &QAction::triggered, this, &MainWindow::onAddImages);
    connect(subtractAction, &QAction::triggered, this, &MainWindow::onSubtractImages);
    connect(multiplyAction, &QAction::triggered, this, &MainWindow::onMultiplyImages);
}

void MainWindow::onLoadButtonClicked()
{
    // opening a file dialog to let the user select an image file
    const QString fileName = QFileDialog::getOpenFileName(
        this, // our main window as the parent of the dialog
        "Choose a file", // window title
        "../images", // default directory (empty string means current working directory)
        "PNM Images (*.pnm *.ppm *.pgm *.pbm);;All files (*.*)" // extension filters
    );

    // handling the case when the user cancels the file dialog
    // (fileName will be empty)
    if (fileName.isEmpty())
    {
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
    if (currentImage.pixels.empty())
    {
        qDebug() << "Error: No pixels found.";
        return;
    }

    displayCurrentImage();

    const QFileInfo fileInfo(fileName);
    statusFileLabel->setText("File: " + fileInfo.fileName());

    // put the image back to normal size when a new file is loaded
    onZoomNormal();
}

void MainWindow::onZoomIn()
{
    if (imageLabel->pixmap().isNull()) return;

    // prevent zooming in too much (arbitrary limit of 15000 pixels width)
    if (const int nextWidth = imageLabel->pixmap().width() * (currentScaleFactor * 1.25); nextWidth > 15000)
    {
        return;
    }

    currentScaleFactor *= 1.25; // zoom in by 25%
    updateZoomUI();
}

void MainWindow::onZoomOut()
{
    if (imageLabel->pixmap().isNull()) return;

    // prevent zooming out too much (arbitrary limit of 10 pixels width)
    if (const int nextWidth = imageLabel->pixmap().width() * (currentScaleFactor * 0.8); nextWidth < 10)
    {
        return;
    }

    currentScaleFactor *= 0.8; // zoom out by 20%
    updateZoomUI();
}

void MainWindow::onZoomNormal()
{
    currentScaleFactor = 1.0; // back to 1:1
    updateZoomUI();
}

void MainWindow::updateZoomUI() const
{
    if (imageLabel->pixmap().isNull()) return;

    // change the size of the image label to reflect the current scale factor
    imageLabel->resize(currentScaleFactor * imageLabel->pixmap().size());

    // update status bar message ("125%")
    const int percent = currentScaleFactor * 100;
    statusZoomLabel->setText(QString::number(percent) + "%");
}

void MainWindow::onSaveButtonClicked()
{
    // if there is no image loaded (pixels vector is empty)
    // we should not proceed with saving
    if (currentImage.pixels.empty())
    {
        qDebug() << "Error: No image loaded to save.";
        return;
    }

    // set the default file extension based on the magic number of the current image
    QString defaultExtension = ".ppm"; // colored by default
    if (currentImage.magicNumber == "P1" || currentImage.magicNumber == "P4")
    {
        defaultExtension = ".pbm";
    }
    else if (currentImage.magicNumber == "P2" || currentImage.magicNumber == "P5")
    {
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
    if (fileName.isEmpty())
    {
        qDebug() << "Canceled saving.";
        return;
    }

    // convert QString to std::string for use with writePnm function
    const std::string stdFilePath = fileName.toStdString();

    writePnm(currentImage, stdFilePath);

    qDebug() << "Image was saved as:" << fileName;
}

void MainWindow::wheelEvent(QWheelEvent* event)
{
    // check if the Ctrl key is pressed during the wheel event
    if (event->modifiers() & Qt::ControlModifier)
    {
        // if Ctrl is pressed, we want to zoom in/out instead of scrolling
        if (event->angleDelta().y() > 0)
        {
            onZoomIn();
        }
        else if (event->angleDelta().y() < 0)
        {
            onZoomOut();
        }

        // accept the event to prevent it from being propagated further (which would cause the scroll area to scroll)
        event->accept();
    }
    else
    {
        // if Ctrl is not pressed, we want the default scrolling behavior
        // so we call the base class implementation of wheelEvent
        QMainWindow::wheelEvent(event);
    }
}

// we want to change the cursor to an open hand when the spacebar is pressed (indicating that the user can click and drag to scroll)
void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat())
    {
        isSpacePressed = true;
        imageLabel->setCursor(Qt::OpenHandCursor);
    }
    QMainWindow::keyPressEvent(event);
}

// when the spacebar is released, we want to change the cursor back to the default
void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat())
    {
        isSpacePressed = false;
        imageLabel->unsetCursor();
    }
    QMainWindow::keyReleaseEvent(event);
}


bool MainWindow::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == imageLabel)
    {
        // mouse events for panning the image when spacebar is pressed
        if (event->type() == QEvent::MouseButtonPress)
        {
            if (const auto* mouseEvent = dynamic_cast<QMouseEvent*>(event);
                isSpacePressed && mouseEvent->button() == Qt::LeftButton)
            {
                isPanning = true;
                lastMousePos = mouseEvent->globalPosition().toPoint();
                imageLabel->setCursor(Qt::ClosedHandCursor); // change cursor to closed hand when dragging
                return true;
            }
        }

        // mouse button release event to stop panning
        else if (event->type() == QEvent::MouseButtonRelease)
        {
            if (const auto* mouseEvent = dynamic_cast<QMouseEvent*>(event);
                mouseEvent->button() == Qt::LeftButton && isPanning)
            {
                isPanning = false;
                imageLabel->setCursor(isSpacePressed ? Qt::OpenHandCursor : Qt::ArrowCursor);
                return true;
            }
        }

        // mouse move event to handle the actual panning logic
        else if (event->type() == QEvent::MouseMove)
        {
            const auto* mouseEvent = dynamic_cast<QMouseEvent*>(event);
            if (isPanning)
            {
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

void MainWindow::displayCurrentImage()
{
    if (currentImage.pixels.empty()) return;

    QImage::Format qtFormat;
    if (currentImage.magicNumber == "P6" || currentImage.magicNumber == "P3")
    {
        qtFormat = QImage::Format_RGB888;
    }
    else
    {
        qtFormat = QImage::Format_Grayscale8;
    }

    const int channels = (currentImage.magicNumber == "P6" || currentImage.magicNumber == "P3") ? 3 : 1;
    const int bytesPerLine = currentImage.width * channels;

    const QImage qtImage(currentImage.pixels.data(), currentImage.width, currentImage.height, bytesPerLine, qtFormat);

    imageLabel->setPixmap(QPixmap::fromImage(qtImage));
    updateZoomUI();
}

void MainWindow::saveImageState()
{
    imageHistory.push_back(currentImage);
    redoHistory.clear(); // clear redo history when new changes made
}

void MainWindow::onUndo()
{
    // if empty -> return
    if (imageHistory.empty())
    {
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

void MainWindow::onRedo()
{
    if (redoHistory.empty()) return;

    imageHistory.push_back(currentImage);
    currentImage = redoHistory.back();
    redoHistory.pop_back();

    displayCurrentImage();
}

void MainWindow::onNegative()
{
    if (currentImage.pixels.empty()) return;

    saveImageState();

    currentImage = applyNegative(currentImage);

    displayCurrentImage();
}

void MainWindow::onDesaturate()
{
    if (currentImage.pixels.empty()) return;

    saveImageState(); // save the current state before applying the desaturation, so we can undo it later
    currentImage = applyDesaturation(currentImage);
    displayCurrentImage(); // refresh
}


void MainWindow::onBrightness()
{
    if (currentImage.pixels.empty()) return;

    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Adjust Brightness");

    auto* mainLayout = new QVBoxLayout(&dialog);
    auto* controlsLayout = new QHBoxLayout();

    auto* slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(-255, 255);
    slider->setValue(0);

    auto* spinBox = new QSpinBox(&dialog);
    spinBox->setRange(-255, 255);
    spinBox->setValue(0);

    auto* resetBtn = new QPushButton("Reset", &dialog);
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    controlsLayout->addWidget(slider);
    controlsLayout->addWidget(spinBox);
    controlsLayout->addWidget(resetBtn);

    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(buttonBox);

    connect(slider, &QSlider::valueChanged, spinBox, &QSpinBox::setValue);

    connect(spinBox, &QSpinBox::valueChanged, [this, &slider, &backupImage](int value)
    {
        slider->blockSignals(true);
        slider->setValue(value);
        slider->blockSignals(false);

        // calculate on every step of the slider
        currentImage = applyBrightness(backupImage, value);
        displayCurrentImage();
    });

    connect(resetBtn, &QPushButton::clicked, [&slider]()
    {
        slider->setValue(0);
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        saveImageState(); // backupImage to history
    }
    else
    {
        currentImage = backupImage;
        displayCurrentImage();
    }
}


void MainWindow::onSaturation()
{
    if (currentImage.pixels.empty()) return;

    // backup image
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Adjust Saturation");

    auto* mainLayout = new QVBoxLayout(&dialog);
    auto* controlsLayout = new QHBoxLayout();

    auto* slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(0, 500); // 0.0 to 5.0
    slider->setValue(100); // default value

    auto* spinBox = new QDoubleSpinBox(&dialog);
    spinBox->setRange(0.0, 5.0);
    spinBox->setSingleStep(0.1);
    spinBox->setValue(1.0);

    auto* resetBtn = new QPushButton("Reset", &dialog);
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    controlsLayout->addWidget(slider);
    controlsLayout->addWidget(spinBox);
    controlsLayout->addWidget(resetBtn);

    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(buttonBox);

    connect(slider, &QSlider::valueChanged, [&spinBox](int value)
    {
        spinBox->setValue(value / 100.0);
    });

    connect(spinBox, &QDoubleSpinBox::valueChanged, [this, &slider, &backupImage](double value)
    {
        slider->blockSignals(true);
        slider->setValue(static_cast<int>(value * 100));
        slider->blockSignals(false);

        currentImage = applySaturation(backupImage, value);
        displayCurrentImage();
    });

    connect(resetBtn, &QPushButton::clicked, [&slider]()
    {
        slider->setValue(100); // reset to 1.0
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    // if window closed
    if (dialog.exec() == QDialog::Accepted)
    {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    }
    else
    {
        currentImage = backupImage;
        displayCurrentImage();
    }
}

void MainWindow::onContrast()
{
    if (currentImage.pixels.empty()) return;

    // backup
    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Adjust Contrast");

    auto* mainLayout = new QVBoxLayout(&dialog);
    auto* controlsLayout = new QHBoxLayout();

    auto* slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(0, 500);
    slider->setValue(100);

    auto* spinBox = new QDoubleSpinBox(&dialog);
    spinBox->setRange(0.0, 5.0);
    spinBox->setSingleStep(0.1);
    spinBox->setValue(1.0);

    auto* resetBtn = new QPushButton("Reset", &dialog);
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    controlsLayout->addWidget(slider);
    controlsLayout->addWidget(spinBox);
    controlsLayout->addWidget(resetBtn);

    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(buttonBox);

    connect(slider, &QSlider::valueChanged, [&spinBox](int value)
    {
        spinBox->setValue(value / 100.0);
    });

    connect(spinBox, &QDoubleSpinBox::valueChanged, [this, &slider, &backupImage](double value)
    {
        slider->blockSignals(true);
        slider->setValue(static_cast<int>(value * 100));
        slider->blockSignals(false);

        currentImage = applyContrast(backupImage, value);
        displayCurrentImage();
    });

    // reset button
    connect(resetBtn, &QPushButton::clicked, [&slider, &spinBox]()
    {
        slider->setValue(100); // set back to default
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    }
    else
    {
        currentImage = backupImage;
        displayCurrentImage();
    }
}


void MainWindow::onLutTransform()
{
    if (currentImage.pixels.empty()) return;

    // create demo lut table
    std::vector<int> customLut(256);
    for (int i = 0; i < 256; ++i)
    {
        if (i < 128) customLut[i] = i * 2; // values below 128 will be stretched to the range 0-255
        else customLut[i] = 255 - (i - 128) * 2;
        // values above 128 will be inverted and compressed to the range 128-255
    }

    saveImageState();
    currentImage = applyLUT(currentImage, customLut);
    displayCurrentImage();
}

void MainWindow::onAddImages()
{
    if (currentImage.pixels.empty()) return;
    const QString fileName = QFileDialog::getOpenFileName(this, "Choose second image to ADD", "../images",
                                                          "PNM Images (*.pnm *.ppm *.pgm *.pbm)");
    if (fileName.isEmpty()) return;

    PnmImage img2 = readPnm(fileName.toStdString());
    if (!img2.pixels.empty())
    {
        saveImageState();
        currentImage = addImages(currentImage, img2);
        displayCurrentImage();
    }
}

void MainWindow::onSubtractImages()
{
    if (currentImage.pixels.empty()) return;
    const QString fileName = QFileDialog::getOpenFileName(this, "Choose second image to SUBTRACT", "../images",
                                                          "PNM Images (*.pnm *.ppm *.pgm *.pbm)");
    if (fileName.isEmpty()) return;

    PnmImage img2 = readPnm(fileName.toStdString());
    if (!img2.pixels.empty())
    {
        saveImageState();
        currentImage = subtractImages(currentImage, img2);
        displayCurrentImage();
    }
}

void MainWindow::onMultiplyImages()
{
    if (currentImage.pixels.empty()) return;
    const QString fileName = QFileDialog::getOpenFileName(this, "Choose second image to MULTIPLY", "../images",
                                                          "PNM Images (*.pnm *.ppm *.pgm *.pbm)");
    if (fileName.isEmpty()) return;

    PnmImage img2 = readPnm(fileName.toStdString());
    if (!img2.pixels.empty())
    {
        saveImageState();
        currentImage = multiplyImages(currentImage, img2);
        displayCurrentImage();
    }
}

void MainWindow::onLogContrast()
{
    if (currentImage.pixels.empty()) return;

    saveImageState(); // put to history
    currentImage = applyLogContrast(currentImage);
    displayCurrentImage();
}

void MainWindow::onPowerContrast()
{
    if (currentImage.pixels.empty()) return;

    PnmImage backupImage = currentImage;

    QDialog dialog(this);
    dialog.setWindowTitle("Adjust Power (Gamma) Contrast");

    auto* mainLayout = new QVBoxLayout(&dialog);
    auto* controlsLayout = new QHBoxLayout();

    auto* slider = new QSlider(Qt::Horizontal, &dialog);
    slider->setRange(10, 500); // Gamma from 0.1 to 5.0
    slider->setValue(100); // default gamma = 1.0

    auto* spinBox = new QDoubleSpinBox(&dialog);
    spinBox->setRange(0.1, 5.0);
    spinBox->setSingleStep(0.1);
    spinBox->setValue(1.0);

    auto* resetBtn = new QPushButton("Reset", &dialog);
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);

    controlsLayout->addWidget(slider);
    controlsLayout->addWidget(spinBox);
    controlsLayout->addWidget(resetBtn);

    mainLayout->addLayout(controlsLayout);
    mainLayout->addWidget(buttonBox);

    auto* updateTimer = new QTimer(&dialog);
    updateTimer->setSingleShot(true);
    updateTimer->setInterval(150); // wait 150ms

    connect(slider, &QSlider::valueChanged, [&spinBox](int value)
    {
        spinBox->setValue(value / 100.0);
    });

    connect(spinBox, &QDoubleSpinBox::valueChanged, [this, &slider, updateTimer](double value)
    {
        slider->blockSignals(true);
        slider->setValue(static_cast<int>(value * 100));
        slider->blockSignals(false);

        // start/restart timer after every slider change
        updateTimer->start();
    });

    // when slider is stopped, start calculating
    connect(updateTimer, &QTimer::timeout, [this, &backupImage, spinBox]()
    {
        currentImage = applyPowerContrast(backupImage, spinBox->value());
        displayCurrentImage();
    });

    connect(resetBtn, &QPushButton::clicked, [&slider]()
    {
        slider->setValue(100);
    });

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted)
    {
        imageHistory.push_back(backupImage);
        redoHistory.clear();
    }
    else
    {
        currentImage = backupImage;
        displayCurrentImage();
    }
}
