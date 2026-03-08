//
// Created by arche on 8.03.2026.
//

#pragma once

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>

#include "PnmImage.h"

// inheriting from QMainWindow, which is the base class for all main application windows in Qt
class MainWindow : public QMainWindow {
    // macro required for all classes that define signals and slots in Qt
    Q_OBJECT

public:
    // constructor of our MainWindow class
    // with an optional parent widget parameter (default is nullptr)
    explicit MainWindow(QWidget *parent = nullptr);

private slots: // configure slots
    void onLoadButtonClicked();

    void onSaveButtonClicked();

    void onScaleToggled(bool checked) const;

private:
    // Declaring widgets as private members of the MainWindow class
    // (pointers)
    QAction *openAction;
    QAction *saveAction;

    PnmImage currentImage;

    QAction *scaleAction;

    QLabel *imageLabel;
};
