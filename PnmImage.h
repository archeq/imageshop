//
// Created by arche on 8.03.2026.
//


#pragma once

#include <vector>
#include <string>
#include <utility>

// image structure
struct PnmImage {
    std::string magicNumber;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int maxColorValue = 0;
    std::vector<unsigned char> pixels;
};

// declare
PnmImage readPnm(const std::string &filename);

void writePnm(const PnmImage &img, const std::string &filename);

PnmImage applyNegative(const PnmImage &input);

PnmImage applyDesaturation(const PnmImage &input);

PnmImage applyBrightness(const PnmImage &input, double gamma);

PnmImage applySaturation(const PnmImage &input, double factor);

PnmImage applyContrast(const PnmImage &input, double factor);

// LUT
PnmImage applyLUT(const PnmImage &input, const std::vector<int> &lut);

// multiple image operations
PnmImage addImages(const PnmImage &img1, const PnmImage &img2);

PnmImage subtractImages(const PnmImage &img1, const PnmImage &img2);

PnmImage multiplyImages(const PnmImage &img1, const PnmImage &img2);

PnmImage stretchHistogram(const PnmImage &input);

PnmImage equalizeHistogram(const PnmImage &input);

PnmImage applyManualBinarization(const PnmImage &img, int threshold);

PnmImage applyGradientBinarization(const PnmImage &img);

PnmImage applyIterativeBinarization(const PnmImage &img);

PnmImage applyOtsuBinarization(const PnmImage &img);

PnmImage applyNiblackBinarization(const PnmImage &img, int windowSize, double a);

enum class MorphologyShape {
    Square,
    Cross
};

PnmImage applyErosion(const PnmImage &input, int radius);

PnmImage applyErosion(const PnmImage &input, int radius, MorphologyShape shape);

PnmImage applyDilation(const PnmImage &input, int radius);

PnmImage applyDilation(const PnmImage &input, int radius, MorphologyShape shape);

PnmImage applyHitAndMiss(const PnmImage &input);

PnmImage applyThickening(const PnmImage &input);

PnmImage applyThinning(const PnmImage &input);

// --- CONVOLUTION FILTERS ---

// Border handling modes
enum class EdgeMode {
    Repeat, // repeat edge pixels (usually best visual quality)
    Null, // black border outside the image
    Cyclic // wrap around (left side connects with right side)
};

// Class for defining a filter mask of arbitrary size
class ConvolutionMask {
public:
    int width;
    int height;
    std::vector<double> data;

    ConvolutionMask(int w, int h) : width(w), height(h), data(w * h, 0.0) {
    }

    // Convenient 2D element access
    double &at(int x, int y) { return data[y * width + x]; }
    [[nodiscard]] double get(int x, int y) const { return data[y * width + x]; }

    // Computes mask weight (sum of all coefficients)
    [[nodiscard]] double getWeight() const {
        double sum = 0.0;
        for (const double val: data) sum += val;
        return sum;
    }
};

// Mask generators
ConvolutionMask getUniformBlurMask(int size);

ConvolutionMask getGaussianBlurMask(int radius, double sigma);

ConvolutionMask getSharpenMask(double amount);

ConvolutionMask getLaplaceMask();

ConvolutionMask getLogMask();

// Edge masks (often require two masks: horizontal X and vertical Y)
std::pair<ConvolutionMask, ConvolutionMask> getSobelMasks();

std::pair<ConvolutionMask, ConvolutionMask> getPrewittMasks();

std::pair<ConvolutionMask, ConvolutionMask> getRobertsMasks();

// Convolution engine
PnmImage applyConvolution(const PnmImage &input, const ConvolutionMask &mask, EdgeMode mode = EdgeMode::Repeat);

// Engine for directional filters (Sobel, Prewitt, Roberts) -> computes sqrt(X^2 + Y^2)
PnmImage applyDualConvolution(const PnmImage &input, const ConvolutionMask &maskX, const ConvolutionMask &maskY,
                              EdgeMode mode = EdgeMode::Repeat);

// Canny edge detection pipeline
PnmImage applyCannyEdgeDetection(const PnmImage &input, double sigma, int highThreshold, int lowThreshold);

// Hough Transform for line detection
PnmImage generateHoughSpace(const PnmImage &edgeImage, int thetaDensity);

PnmImage applyHoughLines(const PnmImage &originalImage, int threshold, int thetaDensity, bool drawWholeLines);

// Harris corner detector
PnmImage applyHarrisCornerDetector(const PnmImage &input,
                                   double sigma = 1.0,
                                   double sigma_weight = 0.76,
                                   double k_param = 0.05,
                                   double threshold = 30000000.0);

// Watershed segmentation (Vincent-Soille style) - returns colored labeled image (P6)
PnmImage applyWatershed(const PnmImage &input, double blurSigma);

