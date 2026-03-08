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

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // Window setup
    this->setWindowTitle("ImageShop");
    this->resize(800, 600);

    // Actions
    openAction = new QAction("Open...", this);
    // scale the pixmap to fit the label's size
    scaleAction = new QAction("Scale to window size", this);
    scaleAction->setCheckable(true);
    scaleAction->setChecked(false);  // off by default

    // Menu setup
    QMenu *fileMenu = this->menuBar()->addMenu("File");
    QMenu *viewMenu = this->menuBar()->addMenu("View");

    fileMenu->addAction(openAction);
    fileMenu->addSeparator();
    // TODO: fileMenu->addAction(saveAction);

    viewMenu->addAction(scaleAction);

    // creating a central widget (container) for the main window
    auto *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);
    auto *layout = new QVBoxLayout(centralWidget);
    // ^ creating a vertical layout manager to arrange child widgets in a vertical column

    // Widgets
    imageLabel = new QLabel("Your image will appear here", this); // setting their parent to the central widget
    imageLabel->setAlignment(Qt::AlignCenter); // set alignment of the label to center
    layout->addWidget(imageLabel); // adding label to the layout
    // which will manage its positioning within the central widget

    // Signals and slots
    connect(openAction, &QAction::triggered, this, &MainWindow::onLoadButtonClicked);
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
    PnmImage myImage = readPnm(stdFilePath);

    // check if the image was loaded successfully
    // (pixels vector is not empty)
    if (myImage.pixels.empty()) {
        qDebug() << "Error: No pixels found.";
        return;
    }

    // create QImage from the pixel data in myImage
    QImage qtImage(
        myImage.pixels.data(), // get vector data pointer
        myImage.width, // set the width
        myImage.height, // set the height
        QImage::Format_RGB888 // specify the format of the pixel data (3 bytes per pixel for RGB
    );

    // put the QImage into the QLabel to display it
    imageLabel->setPixmap(QPixmap::fromImage(qtImage));

}

void MainWindow::onScaleToggled(bool checked) {
    // set the QLabel's scaledContents property
    // based on the checked state of the action
    imageLabel->setScaledContents(checked);
}