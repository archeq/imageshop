//
// Created by arche on 8.03.2026.
//


#pragma once

#include <vector>
#include <string>
#include <cstdint>

// image structure
struct PnmImage
{
    std::string magicNumber;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int maxColorValue = 0;
    std::vector<unsigned char> pixels;
};

// declare
PnmImage readPnm(const std::string& filename);

void writePnm(const PnmImage& img, const std::string& filename);

PnmImage applyNegative(const PnmImage& input);

PnmImage applyDesaturation(const PnmImage& input);

PnmImage applyBrightness(const PnmImage& input, int delta);

PnmImage applySaturation(const PnmImage& input, double factor);

PnmImage applyContrast(const PnmImage& input, double factor);

// LUT
PnmImage applyLUT(const PnmImage& input, const std::vector<int>& lut);

// multiple image operations
PnmImage addImages(const PnmImage& img1, const PnmImage& img2);

PnmImage subtractImages(const PnmImage& img1, const PnmImage& img2);

PnmImage multiplyImages(const PnmImage& img1, const PnmImage& img2);

PnmImage applyLogContrast(const PnmImage& input);

PnmImage applyPowerContrast(const PnmImage& input, double gamma);
