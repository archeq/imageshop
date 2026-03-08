//
// Created by arche on 8.03.2026.
//

#include "MainWindow.h"
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>
#include <QFileDialog>
#include "PnmImage.h"
#include <QMenuBar>
#include <QScrollArea>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // Window setup
    this->setWindowTitle("ImageShop");
    this->resize(800, 600);

    // Actions
    openAction = new QAction("Open...", this);
    openAction->setShortcut(QKeySequence::Open); // set standard shortcut for opening files (Ctrl+O)
    saveAction = new QAction("Save as...", this);
    saveAction->setShortcut(QKeySequence::Save);
    // scale the pixmap to fit the label's size
    scaleAction = new QAction("Scale to window size", this);
    scaleAction->setCheckable(true);
    scaleAction->setChecked(false); // off by default

    // Menu setup
    QMenu *fileMenu = this->menuBar()->addMenu("File");
    QMenu *viewMenu = this->menuBar()->addMenu("View");

    fileMenu->addAction(openAction);
    fileMenu->addSeparator();
    fileMenu->addAction(saveAction);

    viewMenu->addAction(scaleAction);

    // creating a central widget (container) for the main window
    auto *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);
    auto *layout = new QVBoxLayout(centralWidget);
    // ^ creating a vertical layout manager to arrange child widgets in a vertical column

    // Widgets
    imageLabel = new QLabel("Press  Ctrl+O  to open an image", this); // setting their parent to the central widget
    imageLabel->setAlignment(Qt::AlignCenter); // set alignment of the label to center

    scrollArea = new QScrollArea(this);
    scrollArea->setWidget(imageLabel); // put the image label inside the scroll area
    scrollArea->setAlignment(Qt::AlignCenter);
    // ^ center the image within the scroll area when it's smaller than the scroll area
    // add the scroll area (which contains the image label) to the main layout
    layout->addWidget(scrollArea);

    // Signals and slots
    connect(openAction, &QAction::triggered, this, &MainWindow::onLoadButtonClicked);
    connect(saveAction, &QAction::triggered, this, &MainWindow::onSaveButtonClicked);
    connect(scaleAction, &QAction::toggled, this, &MainWindow::onScaleToggled);
}

void MainWindow::onLoadButtonClicked() {
    // opening a file dialog to let the user select an image file
    QString fileName = QFileDialog::getOpenFileName(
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

    // create QImage from the pixel data in myImage
    QImage::Format qtFormat;
    if (currentImage.magicNumber == "P6" || currentImage.magicNumber == "P3") {
        qtFormat = QImage::Format_RGB888;
    } else {
        qtFormat = QImage::Format_Grayscale8;
    }

    QImage qtImage(
        currentImage.pixels.data(),
        currentImage.width,
        currentImage.height,
        qtFormat
    );

    // put the QImage into the QLabel to display it
    imageLabel->setPixmap(QPixmap::fromImage(qtImage));
    // setPixmap() will automatically scale the image to fit the label if scaledContents is true,
    // but since we want to control that with the scaleAction, we will set scaledContents in the onScaleToggled slot
    if (!scaleAction->isChecked()) {
        imageLabel->adjustSize();
    }
}

// TODO: remove this feature and add a zoom in/out feature instead
void MainWindow::onScaleToggled(const bool checked) const {
    // set the QLabel's scaledContents property
    // based on the checked state of the action
    imageLabel->setScaledContents(checked);
    // if true, the pixmap will be scaled to fit the label's size;
    // if false, it will be displayed at its original size
    scrollArea->setWidgetResizable(checked);
    // if true, the scroll area will resize the image label to fit the scroll area;
    // if false, the image label will keep its original size and scroll bars
    // will appear if the image is larger than the scroll area

    if (!checked) {
        // if scaling is turned off, we need to adjust the size of the QLabel to fit the image
        imageLabel->adjustSize();
    }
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

    QString defaultPath = "../images/new_image" + defaultExtension;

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
