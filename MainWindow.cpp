//
// Created by arche on 8.03.2026.
//

#include "MainWindow.h"
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>
#include <QFileDialog>
#include "PnmImage.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    this->setWindowTitle("ImageShop");
    this->resize(800, 600);

    // creating a central widget (container) for the main window
    auto *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    // creating a vertical layout manager to arrange child widgets in a vertical column
    auto *layout = new QVBoxLayout(centralWidget);

    // creating our button and label widgets
    // and setting their parent to the central widget
    loadButton = new QPushButton("Load image", this);
    imageLabel = new QLabel("Your image will appear here", this);

    // set alignment of the label to center
    imageLabel->setAlignment(Qt::AlignCenter);

    // adding the button and label to the layout
    // which will manage their positioning within the central widget
    layout->addWidget(loadButton);
    layout->addWidget(imageLabel);


    connect(loadButton, &QPushButton::clicked, this, &MainWindow::onLoadButtonClicked);
}

void MainWindow::onLoadButtonClicked() {
    // opening a file dialog to let the user select an image file
    QString fileName = QFileDialog::getOpenFileName(
        this,                                                      // our main window as the parent of the dialog
        "Choose a file",                                        // window title
        "../images",                                                     // default directory (empty string means current working directory)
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
}
