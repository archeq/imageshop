//
// Created by arche on 8.03.2026.
//

#include "MainWindow.h"
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    this->setWindowTitle("ImageShop");
    this->resize(800, 600);

    // creating a central widget (container) for the main window
    auto* centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    // creating a vertical layout manager to arrange child widgets in a vertical column
    auto* layout = new QVBoxLayout(centralWidget);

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
    qDebug() << "Works";
}