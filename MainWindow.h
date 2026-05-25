//
// Created by arche on 8.03.2026.
//

#pragma once

#include "PnmImage.h"
#include "HistogramViewer.h"
#include <QMainWindow>
#include <QLabel>
#include <QScrollArea>
#include <QTableWidget>


class QScrollArea;

// inheriting from QMainWindow, which is the base class for all main application windows in Qt
class MainWindow : public QMainWindow {
    // macro required for all classes that define signals and slots in Qt
    Q_OBJECT

public:
    // constructor of our MainWindow class
    // with an optional parent widget parameter (default is nullptr)
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void wheelEvent(QWheelEvent *event) override;

    void keyPressEvent(QKeyEvent *event) override;

    void keyReleaseEvent(QKeyEvent *event) override;

    bool eventFilter(QObject *obj, QEvent *event) override;

private
slots: // configure slots

    void onLoadButtonClicked();

    void onSaveButtonClicked();

    void onZoomIn();

    void onZoomOut();

    void onZoomNormal();

    void updateZoomUI() const;

    void onUndo();

    void onRedo();

    void onNegative();

    void onDesaturate();

    void onBrightness();

    void onSaturation();

    void onContrast();

    void onCurves();

    void onShowHistogram();

    void onStretchHistogram();

    void onEqualizeHistogram();

    void onAddImages();

    void onSubtractImages();

    void onMultiplyImages();

    void onBlurUniform();

    void onBlurGaussian();

    void onCustomFilter();

    void onSharpen();

    void onEdgeDetection();

    void onBinarizeManual();

    void onBinarizeGradient();

    void onBinarizeIterative();

    void onBinarizeOtsu();

    void onBinarizeNiblack();

    void onErode();

    void onDilate();

    void onHitAndMiss();

    void onThicken();

    void onThin();

    void onHoughTransform();

    void onHarrisCorner();

    void onWatershed();

private:
    // Declaring widgets as private members of the MainWindow class
    // (pointers)
    QAction *openAction;
    QAction *saveAction;

    QLabel *imageLabel;

    QScrollArea *scrollArea;

    double currentScaleFactor = 1.0;
    QLabel *statusFileLabel;
    QLabel *statusZoomLabel;
    QAction *zoomInAction;
    QAction *zoomOutAction;
    QAction *zoomNormalAction;
    QPushButton *btnZoomIn;
    QPushButton *btnZoomOut;

    PnmImage currentImage;

    bool isSpacePressed = false;
    bool isPanning = false;
    QPoint lastMousePos;

    std::vector<PnmImage> imageHistory; // history stack

    QAction *undoAction;
    QAction *negativeAction;

    // saves current image state to the history
    void saveImageState();

    std::vector<PnmImage> redoHistory;
    QAction *redoAction;

    void displayCurrentImage();

    void fitImageToScreenOnOpen();

    QAction *desaturateAction;

    QAction *brightnessAction;
    QAction *saturationAction;

    QAction *contrastAction;

    QAction *curvesAction;
    QAction *showHistogramAction;
    QAction *stretchHistAction;
    QAction *equalizeHistAction;
    QAction *addAction;
    QAction *subtractAction;
    QAction *multiplyAction;

    HistogramViewer *histogramViewer = nullptr;

    // filters
    QAction *blurUniformAction;
    QAction *blurGaussianAction;
    QAction *customFilterAction;
    QAction *sharpenAction;
    QAction *edgeDetectionAction;

    QAction *binarizeManualAction;
    QAction *binarizeGradientAction;
    QAction *binarizeIterativeAction;
    QAction *binarizeOtsuAction;
    QAction *binarizeNiblackAction;
    QAction *erodeAction;
    QAction *dilateAction;
    QAction *hitAndMissAction;
    QAction *thickenAction;
    QAction *thinAction;
    QAction *houghTransformAction;
    QAction *harrisCornerAction;
    QAction *watershedAction;
};
