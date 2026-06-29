//
// Created by arche on 8.03.2026.
//

#include "PnmImage.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <array>
#include <QColor>
#include <cmath>
#include <thread>
#include <queue>
#include <unordered_map>
#include <random>
#include <functional>


void skipComments(std::ifstream &file) {
    file >> std::ws; // skip whitespace

    // check if the next character is a comment character '#'
    while (file.peek() == '#') {
        std::string dummy;

        // read the entire line (comment) and discard it
        std::getline(file, dummy);

        file >> std::ws;
    }
}


// File reading function, returns PnmImage object.
PnmImage readPnm(const std::string &filename) {
    PnmImage img;

    // creating input file stream (binary mode to prevent \r\n translation on Windows)
    std::ifstream file(filename, std::ios::binary);

    // check if file opened successfully
    if (!file.is_open()) {
        std::cerr << "Error: Can open this file " << filename << "\n";
        return img; // return empty image object
    }

    // skip the comments and read the header information
    // read magic number (format)
    skipComments(file);
    file >> img.magicNumber;

    skipComments(file);
    file >> img.width;

    skipComments(file);
    file >> img.height;

    // no max color value for P1 and P4 formats
    // we need to handle that case separately
    if (img.magicNumber != "P1" && img.magicNumber != "P4") {
        skipComments(file);
        file >> img.maxColorValue;
    } else {
        img.maxColorValue = 1;
    }

    // skip the single whitespace character after the header before reading pixel data
    file.get();

    // depending on the format, we will read the pixel data differently
    // set the number of bytes per pixel based on the magic number
    // 1 byte for pixel by default
    unsigned int bytesPerPixel = 1;
    if (img.magicNumber == "P3" || img.magicNumber == "P6") {
        bytesPerPixel = 3; // 3 bytes for RGB (color images)
    }

    const unsigned int totalBytes = img.width * img.height * bytesPerPixel;
    img.pixels.resize(totalBytes);

    // read the pixel data
    if (img.magicNumber == "P5" || img.magicNumber == "P6") {
        // binary types - we can read the pixel data directly into the vector
        file.read(reinterpret_cast<char *>(img.pixels.data()), totalBytes);

        if (!file) {
            std::cerr << "Error: Encountered an error while reading binary data\n";
        }
    } else if (img.magicNumber == "P1" || img.magicNumber == "P2" || img.magicNumber == "P3") {
        // ascii type
        if (img.magicNumber == "P1") {
            // read chars because they may have no whitespace between them
            // (e.g. 111000111)
            char pixelChar;
            for (unsigned int i = 0; i < totalBytes; ++i) {
                file >> pixelChar;
                // translate the pixel value
                // 0 or 1 to 255 or 0
                img.pixels[i] = (pixelChar == '1') ? 0 : 255;
            }
        } else {
            // for P2 and P3 read as integers
            int pixelValue;
            for (unsigned int i = 0; i < totalBytes; ++i) {
                file >> pixelValue;
                // cast int to unsigned char (single bit) and store in the pixel vector
                img.pixels[i] = static_cast<unsigned char>(pixelValue);
            }
        }
    } else if (img.magicNumber == "P4") {
        // (width + 7) / 8 gives us the number of bytes needed
        // to store one row of pixels (with padding)
        unsigned int bytesPerRow = (img.width + 7) / 8;

        // read the pixel data row by row
        for (unsigned int y = 0; y < img.height; ++y) {
            // read each byte in the row, which contains 8 pixels (bits)
            for (unsigned int b = 0; b < bytesPerRow; ++b) {
                char byteRead;
                file.read(&byteRead, 1); // read one byte (8 bits) from the file

                // unpack the bits in the byte to get the individual pixel values
                for (int bit = 7; bit >= 0; --bit) {
                    // calculate the x coordinate of the pixel corresponding to the current bit
                    unsigned int x = b * 8 + (7 - bit);

                    // padding
                    if (x < img.width) {
                        bool isBlack = (byteRead >> bit) & 1;
                        img.pixels[y * img.width + x] = isBlack ? 0 : 255;
                    }
                }
            }
        }
    }

    // cout for testing measures
    std::cout << "Read format: " << img.magicNumber << "\n";
    std::cout << "Dimensions: " << img.width << " x " << img.height << "\n";
    std::cout << "Max color value: " << img.maxColorValue << "\n";

    return img;
}


void writePnm(const PnmImage &img, const std::string &filename) {
    std::ofstream file(filename, std::ios::binary);

    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file for writing: " << filename << "\n";
        return;
    }

    // saving the header information
    file << img.magicNumber << '\n';
    file << img.width << ' ' << img.height << '\n';

    // P1 and P4 have no MaxVal
    if (img.magicNumber != "P1" && img.magicNumber != "P4") {
        file << img.maxColorValue << '\n';
    }

    if (img.magicNumber == "P5" || img.magicNumber == "P6") {
        // cast the pixel data to char* and write it directly for binary formats
        const auto byteCount = static_cast<std::streamsize>(img.pixels.size());
        file.write(reinterpret_cast<const char *>(img.pixels.data()), byteCount);
    } else if (img.magicNumber == "P1" || img.magicNumber == "P2" || img.magicNumber == "P3") {
        // ascii
        const int channels = (img.magicNumber == "P3") ? 3 : 1;
        const unsigned int valuesPerRow = img.width * channels;

        for (unsigned int i = 0; i < img.pixels.size(); ++i) {
            if (img.magicNumber == "P1") {
                // translate back
                file << (img.pixels[i] == 0 ? '1' : '0') << ' ';
            } else {
                // P2 and P3: cast to int to write the pixel value as a number
                file << static_cast<int>(img.pixels[i]) << ' ';
            }

            // new line after each row of pixel values for better readability
            if ((i + 1) % valuesPerRow == 0) {
                file << '\n';
            }
        }
    } else if (img.magicNumber == "P4") {
        for (unsigned int y = 0; y < img.height; ++y) {
            unsigned char currentByte = 0; // empty byte to pack bits into
            int bitIndex = 0; // index of the current bit in the byte (0-7)

            for (unsigned int x = 0; x < img.width; ++x) {
                // translate the pixel value back to a bit (0 for black, 1 for white)
                bool isBlack = (img.pixels[y * img.width + x] == 0);

                if (isBlack) {
                    // set the corresponding bit in the current byte (1 for black)
                    currentByte |= (1 << (7 - bitIndex));
                }

                bitIndex++;

                // if we've filled a byte (8 bits), write it and reset for the next byte
                if (bitIndex == 8) {
                    file.write(reinterpret_cast<const char *>(&currentByte), 1);
                    currentByte = 0;
                    bitIndex = 0;
                }
            }

            // if there are remaining bits in the current byte after processing the row, write it (with padding)
            if (bitIndex > 0) {
                file.write(reinterpret_cast<const char *>(&currentByte), 1);
            }
        }
    }

    std::cout << "Successfully saved: " << filename << "\n";
}

PnmImage applyNegative(const PnmImage &input) {
    PnmImage output = input;

    // go through every pixel
    for (unsigned char &pixel: output.pixels) {
        pixel = 255 - pixel;
    }

    return output;
}


// Harris corner detector implementation moved to after helper functions to ensure helpers are visible

PnmImage applyDesaturation(const PnmImage &input) {
    PnmImage output = input;

    // desaturate p3 and p6
    if (output.magicNumber == "P3" || output.magicNumber == "P6") {
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            // get colors
            const uint8_t r = output.pixels[i];
            const uint8_t g = output.pixels[i + 1];
            const uint8_t b = output.pixels[i + 2];

            // calculate mean
            const uint8_t gray = (r + g + b) / 3;

            // replace with grayscale
            output.pixels[i] = gray;
            output.pixels[i + 1] = gray;
            output.pixels[i + 2] = gray;
        }
    }
    // if it's not p3 or p6 return
    return output;
}

PnmImage applyBrightness(const PnmImage &input, double gamma) {
    PnmImage output = input;

    // precompute a gamma LUT (Look-Up Table) to speed up the processing
    std::vector<int> gammaLut(256);
    for (int i = 0; i < 256; ++i) {
        const double normalized = i / 255.0;
        gammaLut[i] = static_cast<int>(std::clamp(255.0 * std::pow(normalized, gamma), 0.0, 255.0));
    }

    if (output.magicNumber == "P3" || output.magicNumber == "P6") {
        // for colorful pixels - edit only V in HSV
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            QColor col(output.pixels[i], output.pixels[i + 1], output.pixels[i + 2]);
            int h, s, v;
            col.getHsv(&h, &s, &v);

            v = gammaLut[v]; // power the brightness

            col.setHsv(h, s, v);
            output.pixels[i] = col.red();
            output.pixels[i + 1] = col.green();
            output.pixels[i + 2] = col.blue();
        }
    } else {
        // for grayscale power the pixel directly
        for (auto &pixel: output.pixels) {
            pixel = gammaLut[pixel];
        }
    }
    return output;
}

PnmImage applySaturation(const PnmImage &input, double factor) {
    PnmImage output = input;
    if (output.magicNumber == "P3" || output.magicNumber == "P6") {
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            QColor col(output.pixels[i], output.pixels[i + 1], output.pixels[i + 2]);
            int h, s, v;
            col.getHsv(&h, &s, &v);
            s = std::clamp((int) (s * factor), 0, 255); // multiply the saturation
            col.setHsv(h, s, v);
            output.pixels[i] = col.red();
            output.pixels[i + 1] = col.green();
            output.pixels[i + 2] = col.blue();
        }
    }
    return output;
}

PnmImage applyContrast(const PnmImage &input, double factor) {
    PnmImage output = input;

    // Create LUT table
    std::vector<int> sCurveLut(256);
    for (int i = 0; i < 256; ++i) {
        const double normalized = i / 255.0;
        double blended;

        if (factor < 1.0) {
            blended = 0.5 + (normalized - 0.5) * factor;
        } else {
            // coos S-curve
            const double sCurve = 0.5 - 0.5 * std::cos(M_PI * normalized);
            blended = normalized + (sCurve - normalized) * (factor - 1.0);
        }

        sCurveLut[i] = static_cast<int>(std::clamp(255.0 * blended, 0.0, 255.0));
    }

    // Apply contrast
    for (auto &p: output.pixels) {
        p = sCurveLut[p];
    }

    return output;
}


PnmImage applyLUT(const PnmImage &input, const std::vector<int> &lut) {
    PnmImage output = input;
    // LUT must have 256 elements
    if (lut.size() != 256) return output;

    for (auto &p: output.pixels) {
        p = std::clamp(lut[p], 0, 255); // change old pixel to the new one
    }
    return output;
}

PnmImage addImages(const PnmImage &img1, const PnmImage &img2) {
    if (img1.width != img2.width || img1.height != img2.height) return img1; // must be equal
    PnmImage output = img1;
    for (size_t i = 0; i < output.pixels.size(); ++i) {
        output.pixels[i] = std::clamp(img1.pixels[i] + img2.pixels[i], 0, 255);
    }
    return output;
}

PnmImage subtractImages(const PnmImage &img1, const PnmImage &img2) {
    if (img1.width != img2.width || img1.height != img2.height) return img1;
    PnmImage output = img1;
    for (size_t i = 0; i < output.pixels.size(); ++i) {
        output.pixels[i] = std::clamp(img1.pixels[i] - img2.pixels[i], 0, 255);
    }
    return output;
}

PnmImage multiplyImages(const PnmImage &img1, const PnmImage &img2) {
    if (img1.width != img2.width || img1.height != img2.height) return img1;
    PnmImage output = img1;
    for (size_t i = 0; i < output.pixels.size(); ++i) {
        // multiply and scale to 0-255
        output.pixels[i] = std::clamp((img1.pixels[i] * img2.pixels[i]) / 255, 0, 255);
    }
    return output;
}

PnmImage stretchHistogram(const PnmImage &input) {
    PnmImage output = input;
    if (output.pixels.empty()) return output;

    const bool isColor = (output.magicNumber == "P3" || output.magicNumber == "P6");

    if (!isColor) {
        uint8_t minVal = 255;
        uint8_t maxVal = 0;
        for (const uint8_t p: output.pixels) {
            minVal = std::min(minVal, p);
            maxVal = std::max(maxVal, p);
        }

        if (minVal == maxVal) return output;

        std::vector<int> lut(256);
        for (int i = 0; i < 256; ++i) {
            lut[i] = std::clamp(static_cast<int>(std::round(255.0 * (i - minVal) / (maxVal - minVal))), 0, 255);
        }

        for (auto &p: output.pixels) {
            p = static_cast<uint8_t>(lut[p]);
        }
    } else {
        uint8_t minR = 255;
        uint8_t maxR = 0;
        uint8_t minG = 255;
        uint8_t maxG = 0;
        uint8_t minB = 255;
        uint8_t maxB = 0;

        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            minR = std::min(minR, output.pixels[i]);
            maxR = std::max(maxR, output.pixels[i]);
            minG = std::min(minG, output.pixels[i + 1]);
            maxG = std::max(maxG, output.pixels[i + 1]);
            minB = std::min(minB, output.pixels[i + 2]);
            maxB = std::max(maxB, output.pixels[i + 2]);
        }

        std::vector<int> lutR(256);
        std::vector<int> lutG(256);
        std::vector<int> lutB(256);

        for (int i = 0; i < 256; ++i) {
            lutR[i] = (minR == maxR)
                          ? i
                          : std::clamp(static_cast<int>(std::round(255.0 * (i - minR) / (maxR - minR))), 0, 255);
            lutG[i] = (minG == maxG)
                          ? i
                          : std::clamp(static_cast<int>(std::round(255.0 * (i - minG) / (maxG - minG))), 0, 255);
            lutB[i] = (minB == maxB)
                          ? i
                          : std::clamp(static_cast<int>(std::round(255.0 * (i - minB) / (maxB - minB))), 0, 255);
        }

        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            output.pixels[i] = static_cast<uint8_t>(lutR[output.pixels[i]]);
            output.pixels[i + 1] = static_cast<uint8_t>(lutG[output.pixels[i + 1]]);
            output.pixels[i + 2] = static_cast<uint8_t>(lutB[output.pixels[i + 2]]);
        }
    }

    return output;
}

PnmImage equalizeHistogram(const PnmImage &input) {
    PnmImage output = input;
    if (output.pixels.empty()) return output;

    const bool isColor = (output.magicNumber == "P3" || output.magicNumber == "P6");
    const int totalPixels = isColor
                                ? static_cast<int>(output.pixels.size() / 3)
                                : static_cast<int>(output.pixels.size());
    if (totalPixels <= 0) return output;

    if (!isColor) {
        std::vector<int> hist(256, 0);
        for (const uint8_t p: output.pixels) {
            hist[p]++;
        }

        std::vector<int> cdf(256, 0);
        cdf[0] = hist[0];
        for (int i = 1; i < 256; ++i) {
            cdf[i] = cdf[i - 1] + hist[i];
        }

        std::vector<int> lut(256);
        for (int i = 0; i < 256; ++i) {
            lut[i] = std::clamp(static_cast<int>(std::round(255.0 * cdf[i] / totalPixels)), 0, 255);
        }

        for (auto &p: output.pixels) {
            p = static_cast<uint8_t>(lut[p]);
        }
    } else {
        std::vector<int> histR(256, 0);
        std::vector<int> histG(256, 0);
        std::vector<int> histB(256, 0);
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            histR[output.pixels[i]]++;
            histG[output.pixels[i + 1]]++;
            histB[output.pixels[i + 2]]++;
        }

        std::vector<int> cdfR(256, 0);
        std::vector<int> cdfG(256, 0);
        std::vector<int> cdfB(256, 0);
        cdfR[0] = histR[0];
        cdfG[0] = histG[0];
        cdfB[0] = histB[0];
        for (int i = 1; i < 256; ++i) {
            cdfR[i] = cdfR[i - 1] + histR[i];
            cdfG[i] = cdfG[i - 1] + histG[i];
            cdfB[i] = cdfB[i - 1] + histB[i];
        }

        std::vector<int> lutR(256);
        std::vector<int> lutG(256);
        std::vector<int> lutB(256);
        for (int i = 0; i < 256; ++i) {
            lutR[i] = std::clamp(static_cast<int>(std::round(255.0 * cdfR[i] / totalPixels)), 0, 255);
            lutG[i] = std::clamp(static_cast<int>(std::round(255.0 * cdfG[i] / totalPixels)), 0, 255);
            lutB[i] = std::clamp(static_cast<int>(std::round(255.0 * cdfB[i] / totalPixels)), 0, 255);
        }

        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            output.pixels[i] = static_cast<uint8_t>(lutR[output.pixels[i]]);
            output.pixels[i + 1] = static_cast<uint8_t>(lutG[output.pixels[i + 1]]);
            output.pixels[i + 2] = static_cast<uint8_t>(lutB[output.pixels[i + 2]]);
        }
    }

    return output;
}

namespace {
    bool isColorImage(const PnmImage &img) {
        return img.magicNumber == "P3" || img.magicNumber == "P6";
    }

    int imageChannels(const PnmImage &img) {
        return isColorImage(img) ? 3 : 1;
    }

    PnmImage prepareForBinarization(const PnmImage &img) {
        return isColorImage(img) ? applyDesaturation(img) : img;
    }

    int clampToByte(const int value) {
        return std::clamp(value, 0, 255);
    }

    unsigned char getGrayPixelClamped(const PnmImage &img, int x, int y) {
        const int w = static_cast<int>(img.width);
        const int h = static_cast<int>(img.height);
        x = std::clamp(x, 0, w - 1);
        y = std::clamp(y, 0, h - 1);
        const int channels = imageChannels(img);
        return img.pixels[(y * w + x) * channels];
    }

    void setBinaryPixel(PnmImage &img, const int idx, const int channels, const unsigned char value) {
        if (channels == 1) {
            img.pixels[idx] = value;
            return;
        }
        const int base = idx * channels;
        img.pixels[base] = value;
        img.pixels[base + 1] = value;
        img.pixels[base + 2] = value;
    }

    PnmImage toGrayscaleWorkingImage(const PnmImage &img) {
        if (img.pixels.empty()) return img;
        if (!isColorImage(img)) return img;

        PnmImage gray;
        gray.magicNumber = (img.magicNumber == "P6") ? "P5" : "P2";
        gray.width = img.width;
        gray.height = img.height;
        gray.maxColorValue = 255;
        gray.pixels.resize(static_cast<size_t>(gray.width) * static_cast<size_t>(gray.height));

        for (size_t i = 0, j = 0; i + 2 < img.pixels.size(); i += 3, ++j) {
            const int r = img.pixels[i];
            const int g = img.pixels[i + 1];
            const int b = img.pixels[i + 2];
            const double luminance = 0.299 * static_cast<double>(r) +
                                     0.587 * static_cast<double>(g) +
                                     0.114 * static_cast<double>(b);
            gray.pixels[j] = static_cast<unsigned char>(std::clamp(static_cast<int>(std::round(luminance)), 0, 255));
        }

        return gray;
    }

    PnmImage expandBinaryEdgesToOriginalFormat(const PnmImage &reference, const std::vector<unsigned char> &edges) {
        PnmImage output;
        output.magicNumber = reference.magicNumber;
        output.width = reference.width;
        output.height = reference.height;
        output.maxColorValue = reference.maxColorValue == 0 ? 255 : reference.maxColorValue;

        const bool color = isColorImage(reference);
        if (!color) {
            output.pixels = edges;
            return output;
        }

        output.pixels.resize(edges.size() * 3);
        for (size_t i = 0; i < edges.size(); ++i) {
            const size_t base = i * 3;
            output.pixels[base] = edges[i];
            output.pixels[base + 1] = edges[i];
            output.pixels[base + 2] = edges[i];
        }

        return output;
    }

    int clampThreshold(const int value) {
        return std::clamp(value, 0, 255);
    }

    int orientationBinFromAngle(const double angleRadians) {
        double angleDeg = angleRadians * 180.0 / M_PI;
        if (angleDeg < 0.0) angleDeg += 180.0;

        if ((0.0 <= angleDeg && angleDeg < 22.5) || (157.5 <= angleDeg && angleDeg < 180.0)) return 0;
        if (22.5 <= angleDeg && angleDeg < 67.5) return 1;
        if (67.5 <= angleDeg && angleDeg < 112.5) return 2;
        return 3;
    }

    bool binsAreSimilar(const int a, const int b) {
        const int diff = std::abs(a - b);
        return diff <= 1 || diff >= 3;
    }

    std::vector<double> convolveGrayToDouble(const PnmImage &img, const ConvolutionMask &mask, const EdgeMode mode) {
        const int width = static_cast<int>(img.width);
        const int height = static_cast<int>(img.height);
        std::vector<double> output(static_cast<size_t>(width) * static_cast<size_t>(height), 0.0);

        const int cx = mask.width / 2;
        const int cy = mask.height / 2;

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                double acc = 0.0;
                for (int my = 0; my < mask.height; ++my) {
                    for (int mx = 0; mx < mask.width; ++mx) {
                        int sx = x + mx - cx;
                        int sy = y + my - cy;
                        if (sx < 0 || sx >= width || sy < 0 || sy >= height) {
                            if (mode == EdgeMode::Null) {
                                continue;
                            }
                            if (mode == EdgeMode::Repeat) {
                                sx = std::clamp(sx, 0, width - 1);
                                sy = std::clamp(sy, 0, height - 1);
                            } else {
                                sx = (sx % width + width) % width;
                                sy = (sy % height + height) % height;
                            }
                        }
                        const size_t idx = static_cast<size_t>(sy) * static_cast<size_t>(width) + static_cast<size_t>(
                                               sx);
                        acc += static_cast<double>(img.pixels[idx]) * mask.get(mx, my);
                    }
                }
                output[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)] = acc;
            }
        }

        return output;
    }

    ConvolutionMask getRawGaussianMask(const int radius, const double sigma) {
        const int size = 2 * radius + 1;
        ConvolutionMask mask(size, size);
        const int cx = radius;
        const int cy = radius;

        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                const auto distanceSq = static_cast<double>((x - cx) * (x - cx) + (y - cy) * (y - cy));
                mask.at(x, y) = std::exp(-distanceSq / (2.0 * sigma * sigma));
            }
        }

        return mask;
    }
}

PnmImage applyHarrisCornerDetector(const PnmImage &input,
                                   double sigma,
                                   double sigma_weight,
                                   double k_param,
                                   double threshold) {
    if (input.pixels.empty()) return input;

    if (sigma <= 0.0) sigma = 1.0;
    if (sigma_weight <= 0.0) sigma_weight = 0.76;

    // 1. Grayscale
    const PnmImage gray = toGrayscaleWorkingImage(input);
    if (gray.pixels.empty()) return input;

    // 2. Pre-blur with fixed sigma = 1.6 and 3x3 mask (radius=1)
    const std::vector<double> preblur = convolveGrayToDouble(gray, getRawGaussianMask(1, 1.6), EdgeMode::Repeat);

    // 3. Gradients via Sobel
    const auto [sobelX, sobelY] = getSobelMasks();
    std::vector<double> gradX(preblur.size(), 0.0);
    std::vector<double> gradY(preblur.size(), 0.0);

    const int width = static_cast<int>(gray.width);
    const int height = static_cast<int>(gray.height);
    const int total = width * height;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            double accX = 0.0;
            double accY = 0.0;
            for (int my = 0; my < sobelX.height; ++my) {
                for (int mx = 0; mx < sobelX.width; ++mx) {
                    int sx = x + mx - sobelX.width / 2;
                    int sy = y + my - sobelX.height / 2;
                    if (sx < 0 || sx >= width || sy < 0 || sy >= height) {
                        sx = std::clamp(sx, 0, width - 1);
                        sy = std::clamp(sy, 0, height - 1);
                    }
                    const size_t idx = static_cast<size_t>(sy) * static_cast<size_t>(width) + static_cast<size_t>(sx);
                    const double pixel = preblur[idx];
                    accX += pixel * sobelX.get(mx, my);
                    accY += pixel * sobelY.get(mx, my);
                }
            }
            const size_t idx = static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
            gradX[idx] = accX;
            gradY[idx] = accY;
        }
    }

    // derivative products
    std::vector<double> Ixx(total, 0.0), Iyy(total, 0.0), Ixy(total, 0.0);
    for (int i = 0; i < total; ++i) {
        const double gx = gradX[static_cast<size_t>(i)];
        const double gy = gradY[static_cast<size_t>(i)];
        Ixx[static_cast<size_t>(i)] = gx * gx;
        Iyy[static_cast<size_t>(i)] = gy * gy;
        Ixy[static_cast<size_t>(i)] = gx * gy;
    }

    // Gaussian window (3x3) with provided sigma
    const ConvolutionMask window = getRawGaussianMask(1, sigma);

    std::vector<double> cornerCandidates(total, 0.0);

    // Step 3 & 4: compute structure tensor sums and Harris response
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            double Sxx = 0.0, Syy = 0.0, Sxy = 0.0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    const int sx = std::clamp(x + dx, 0, width - 1);
                    const int sy = std::clamp(y + dy, 0, height - 1);
                    const int idx = sy * width + sx;
                    const double w = window.get(dx + 1, dy + 1) / sigma_weight;
                    Sxx += Ixx[idx] * w;
                    Syy += Iyy[idx] * w;
                    Sxy += Ixy[idx] * w;
                }
            }

            const double det = Sxx * Syy - Sxy * Sxy;
            const double trace = Sxx + Syy;
            const double r = det - k_param * trace * trace;
            const int idx = y * width + x;
            if (r > threshold) cornerCandidates[idx] = r;
            else cornerCandidates[idx] = 0.0;
        }
    }

    // Step 5: Iterative non-maximum suppression
    std::vector<double> suppressed(total, 0.0);
    bool search = true;
    while (search) {
        search = false;
        std::ranges::fill(suppressed, 0.0);

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const int idx = y * width + x;
                const double val = cornerCandidates[idx];
                if (val <= 0.0) continue;

                bool isMax = true;
                for (int dy = -1; dy <= 1 && isMax; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (dx == 0 && dy == 0) continue;
                        const int nx = std::clamp(x + dx, 0, width - 1);
                        const int ny = std::clamp(y + dy, 0, height - 1);
                        const int nidx = ny * width + nx;
                        if (cornerCandidates[nidx] > val) {
                            // only strictly greater neighbor suppresses the point
                            isMax = false;
                            break;
                        }
                    }
                }

                if (isMax) {
                    suppressed[idx] = val;
                } else {
                    // there is at least one neighbor bigger or equal -> mark for another pass
                    search = true;
                    suppressed[idx] = 0.0;
                }
            }
        }

        // copy back
        cornerCandidates = suppressed;
    }

    // Step 6: Final thresholding -> binary map
    std::vector<unsigned char> edges(total, 0);
    for (int i = 0; i < total; ++i) {
        if (cornerCandidates[i] > 0.0) edges[i] = 255;
    }

    return expandBinaryEdgesToOriginalFormat(input, edges);
}

PnmImage applyManualBinarization(const PnmImage &img, int threshold) {
    PnmImage output = prepareForBinarization(img);
    if (output.pixels.empty()) return output;

    const int t = clampToByte(threshold);
    const int channels = imageChannels(output);
    const int totalPixels = static_cast<int>(output.width * output.height);

    for (int i = 0; i < totalPixels; ++i) {
        const int intensity = output.pixels[i * channels];
        const unsigned char bw = (intensity < t) ? 0 : 255;
        setBinaryPixel(output, i, channels, bw);
    }

    return output;
}

PnmImage applyGradientBinarization(const PnmImage &img) {
    PnmImage output = prepareForBinarization(img);
    if (output.pixels.empty()) return output;

    const int w = static_cast<int>(output.width);
    const int h = static_cast<int>(output.height);
    const int channels = imageChannels(output);

    double weightedSum = 0.0;
    double weightTotal = 0.0;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int gx = static_cast<int>(getGrayPixelClamped(output, x + 1, y)) -
                           static_cast<int>(getGrayPixelClamped(output, x - 1, y));
            const int gy = static_cast<int>(getGrayPixelClamped(output, x, y + 1)) -
                           static_cast<int>(getGrayPixelClamped(output, x, y - 1));
            const double weight = static_cast<double>(std::max(std::abs(gx), std::abs(gy)));
            const auto intensity = static_cast<double>(getGrayPixelClamped(output, x, y));
            weightedSum += weight * intensity;
            weightTotal += weight;
        }
    }

    const int threshold = (weightTotal > 0.0)
                              ? static_cast<int>(std::round(weightedSum / weightTotal))
                              : 128;

    const int totalPixels = static_cast<int>(output.width * output.height);
    for (int i = 0; i < totalPixels; ++i) {
        const int intensity = output.pixels[i * channels];
        const unsigned char bw = (intensity < threshold) ? 0 : 255;
        setBinaryPixel(output, i, channels, bw);
    }

    return output;
}

PnmImage applyIterativeBinarization(const PnmImage &img) {
    PnmImage output = prepareForBinarization(img);
    if (output.pixels.empty()) return output;

    const int channels = imageChannels(output);
    const int totalPixels = static_cast<int>(output.width * output.height);

    int threshold = 128;
    constexpr int maxIterations = 100;
    for (int iter = 0; iter < maxIterations; ++iter) {
        long long sum0 = 0;
        long long sum1 = 0;
        int count0 = 0;
        int count1 = 0;

        for (int i = 0; i < totalPixels; ++i) {
            const int intensity = output.pixels[i * channels];
            if (intensity < threshold) {
                sum0 += intensity;
                ++count0;
            } else {
                sum1 += intensity;
                ++count1;
            }
        }

        if (count0 == 0 || count1 == 0) break;

        const double mu0 = static_cast<double>(sum0) / static_cast<double>(count0);
        const double mu1 = static_cast<double>(sum1) / static_cast<double>(count1);
        const int newThreshold = static_cast<int>(std::round((mu0 + mu1) / 2.0));

        if (newThreshold == threshold) break;
        threshold = newThreshold;
    }

    for (int i = 0; i < totalPixels; ++i) {
        const int intensity = output.pixels[i * channels];
        const unsigned char bw = (intensity < threshold) ? 0 : 255;
        setBinaryPixel(output, i, channels, bw);
    }

    return output;
}

PnmImage applyOtsuBinarization(const PnmImage &img) {
    PnmImage output = prepareForBinarization(img);
    if (output.pixels.empty()) return output;

    const int channels = imageChannels(output);
    const int totalPixels = static_cast<int>(output.width * output.height);

    std::vector<int> histogram(256, 0);
    for (int i = 0; i < totalPixels; ++i) {
        histogram[output.pixels[i * channels]]++;
    }

    double sumAll = 0.0;
    for (int i = 0; i < 256; ++i) {
        sumAll += static_cast<double>(i * histogram[i]);
    }

    double sumBackground = 0.0;
    int weightBackground = 0;
    double maxVariance = -1.0;
    int bestThreshold = 0;

    for (int t = 0; t < 256; ++t) {
        weightBackground += histogram[t];
        if (weightBackground == 0) continue;

        const int weightForeground = totalPixels - weightBackground;
        if (weightForeground == 0) break;

        sumBackground += static_cast<double>(t * histogram[t]);
        const double mu0 = sumBackground / static_cast<double>(weightBackground);
        const double mu1 = (sumAll - sumBackground) / static_cast<double>(weightForeground);
        const double p0 = static_cast<double>(weightBackground) / static_cast<double>(totalPixels);
        const double p1 = static_cast<double>(weightForeground) / static_cast<double>(totalPixels);
        const double variance = p0 * p1 * (mu0 - mu1) * (mu0 - mu1);

        if (variance > maxVariance) {
            maxVariance = variance;
            bestThreshold = t;
        }
    }

    for (int i = 0; i < totalPixels; ++i) {
        const int intensity = output.pixels[i * channels];
        const unsigned char bw = (intensity < bestThreshold) ? 0 : 255;
        setBinaryPixel(output, i, channels, bw);
    }

    return output;
}

PnmImage applyNiblackBinarization(const PnmImage &img, int windowSize, double a) {
    PnmImage output = prepareForBinarization(img);
    if (output.pixels.empty()) return output;

    if (windowSize < 3) windowSize = 3;
    if (windowSize % 2 == 0) windowSize += 1;

    const int w = static_cast<int>(output.width);
    const int h = static_cast<int>(output.height);
    const int channels = imageChannels(output);
    const int radius = windowSize / 2;

    std::vector<double> integral((w + 1) * (h + 1), 0.0);
    std::vector<double> integralSq((w + 1) * (h + 1), 0.0);

    for (int y = 1; y <= h; ++y) {
        double rowSum = 0.0;
        double rowSqSum = 0.0;
        for (int x = 1; x <= w; ++x) {
            const auto v = static_cast<double>(output.pixels[((y - 1) * w + (x - 1)) * channels]);
            rowSum += v;
            rowSqSum += v * v;
            const int idx = y * (w + 1) + x;
            integral[idx] = integral[idx - (w + 1)] + rowSum;
            integralSq[idx] = integralSq[idx - (w + 1)] + rowSqSum;
        }
    }

    PnmImage result = output;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int x0 = std::max(0, x - radius);
            const int y0 = std::max(0, y - radius);
            const int x1 = std::min(w - 1, x + radius);
            const int y1 = std::min(h - 1, y + radius);

            const int ax = x0;
            const int ay = y0;
            const int bx = x1 + 1;
            const int by = y1 + 1;
            const int area = (x1 - x0 + 1) * (y1 - y0 + 1);

            const double sum = integral[by * (w + 1) + bx] - integral[ay * (w + 1) + bx] -
                               integral[by * (w + 1) + ax] + integral[ay * (w + 1) + ax];
            const double sumSq = integralSq[by * (w + 1) + bx] - integralSq[ay * (w + 1) + bx] -
                                 integralSq[by * (w + 1) + ax] + integralSq[ay * (w + 1) + ax];

            const double mean = sum / static_cast<double>(area);
            const double variance = std::max(0.0, sumSq / static_cast<double>(area) - mean * mean);
            const double sigma = std::sqrt(variance);
            const double threshold = mean + a * sigma;

            const int pixelIdx = y * w + x;
            const int intensity = output.pixels[pixelIdx * channels];
            const unsigned char bw = (static_cast<double>(intensity) < threshold) ? 0 : 255;
            setBinaryPixel(result, pixelIdx, channels, bw);
        }
    }

    return result;
}

namespace {
    constexpr unsigned char MORPH_BLACK = 0;
    constexpr unsigned char MORPH_WHITE = 255;
    constexpr int MORPH_DONT_CARE = 2;

    using MorphMask = std::array<std::array < int, 3>
    ,
    3
    >;

    PnmImage prepareForMorphology(const PnmImage &img) {
        PnmImage working = toGrayscaleWorkingImage(img);
        if (working.pixels.empty()) return working;

        working.maxColorValue = 255;
        return working;
    }

    PnmImage prepareBinaryMorphology(const PnmImage &img) {
        PnmImage working = prepareForMorphology(img);
        if (working.pixels.empty()) return working;

        for (auto &pixel: working.pixels) {
            pixel = (pixel < 128) ? MORPH_BLACK : MORPH_WHITE;
        }

        return working;
    }

    unsigned char getBinaryPixelClamped(const PnmImage &img, int x, int y) {
        const int width = static_cast<int>(img.width);
        const int height = static_cast<int>(img.height);
        if (width <= 0 || height <= 0 || img.pixels.empty()) return MORPH_BLACK;

        x = std::clamp(x, 0, width - 1);
        y = std::clamp(y, 0, height - 1);

        const int channels = imageChannels(img);
        return img.pixels[(y * width + x) * channels];
    }

    PnmImage cloneBinaryLike(const PnmImage &reference) {
        PnmImage output = reference;
        output.maxColorValue = 255;
        return output;
    }

    MorphMask rotateMask90(const MorphMask &mask) {
        MorphMask rotated{};
        for (int y = 0; y < 3; ++y) {
            for (int x = 0; x < 3; ++x) {
                rotated[x][2 - y] = mask[y][x];
            }
        }
        return rotated;
    }

    bool matchesMaskAt(const PnmImage &img, const int x, const int y, const MorphMask &mask) {
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const int requirement = mask[dy + 1][dx + 1];
                if (requirement == MORPH_DONT_CARE) continue;

                const unsigned char pixel = getBinaryPixelClamped(img, x + dx, y + dy);
                if (requirement == 1) {
                    if (pixel != MORPH_WHITE) return false;
                } else {
                    if (pixel != MORPH_BLACK) return false;
                }
            }
        }

        return true;
    }

    std::vector<MorphMask> getHitAndMissMasks() {
        return {
            MorphMask{
                {
                    {MORPH_DONT_CARE, MORPH_BLACK, MORPH_DONT_CARE},
                    {MORPH_BLACK, MORPH_WHITE, MORPH_BLACK},
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_DONT_CARE}
                }
            },
            MorphMask{
                {
                    {MORPH_DONT_CARE, MORPH_DONT_CARE, MORPH_BLACK},
                    {MORPH_BLACK, MORPH_WHITE, MORPH_BLACK},
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_DONT_CARE}
                }
            },
            MorphMask{
                {
                    {MORPH_DONT_CARE, MORPH_BLACK, MORPH_DONT_CARE},
                    {MORPH_BLACK, MORPH_WHITE, MORPH_BLACK},
                    {MORPH_DONT_CARE, MORPH_DONT_CARE, MORPH_BLACK}
                }
            },
            MorphMask{
                {
                    {MORPH_BLACK, MORPH_DONT_CARE, MORPH_DONT_CARE},
                    {MORPH_BLACK, MORPH_WHITE, MORPH_BLACK},
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_DONT_CARE}
                }
            },
            MorphMask{
                {
                    {MORPH_BLACK, MORPH_BLACK, MORPH_BLACK},
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_DONT_CARE},
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_DONT_CARE}
                }
            },
            MorphMask{
                {
                    {MORPH_DONT_CARE, MORPH_BLACK, MORPH_DONT_CARE},
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_BLACK},
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_BLACK}
                }
            },
            MorphMask{
                {
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_DONT_CARE},
                    {MORPH_BLACK, MORPH_WHITE, MORPH_BLACK},
                    {MORPH_BLACK, MORPH_BLACK, MORPH_BLACK}
                }
            },
            MorphMask{
                {
                    {MORPH_DONT_CARE, MORPH_WHITE, MORPH_BLACK},
                    {MORPH_BLACK, MORPH_WHITE, MORPH_DONT_CARE},
                    {MORPH_BLACK, MORPH_WHITE, MORPH_DONT_CARE}
                }
            }
        };
    }

    std::vector<MorphMask> getThinningMasks() {
        constexpr MorphMask base1{
            {
                {MORPH_DONT_CARE, MORPH_DONT_CARE, MORPH_DONT_CARE},
                {MORPH_BLACK, MORPH_WHITE, MORPH_BLACK},
                {MORPH_WHITE, MORPH_WHITE, MORPH_WHITE}
            }
        };
        constexpr MorphMask base2{
            {
                {MORPH_BLACK, MORPH_DONT_CARE, MORPH_DONT_CARE},
                {MORPH_WHITE, MORPH_WHITE, MORPH_DONT_CARE},
                {MORPH_WHITE, MORPH_WHITE, MORPH_DONT_CARE}
            }
        };

        const MorphMask base1r1 = rotateMask90(base1);
        const MorphMask base1r2 = rotateMask90(base1r1);
        const MorphMask base1r3 = rotateMask90(base1r2);
        const MorphMask base2r1 = rotateMask90(base2);
        const MorphMask base2r2 = rotateMask90(base2r1);
        const MorphMask base2r3 = rotateMask90(base2r2);

        return {base1, base1r1, base1r2, base1r3, base2, base2r1, base2r2, base2r3};
    }

    void complementBinaryImage(PnmImage &img) {
        for (auto &pixel: img.pixels) {
            pixel = static_cast<unsigned char>(MORPH_WHITE - pixel);
        }
    }

    bool isInsideCross(const int dx, const int dy) {
        return dx == 0 || dy == 0;
    }
}


PnmImage alinaMorphology(const PnmImage &input, int operation) {
    PnmImage grayImg = toGrayscaleWorkingImage(input);
    if (grayImg.pixels.empty()) return grayImg;
    int width = static_cast<int>(grayImg.width);
    int height = static_cast<int>(grayImg.height);
    PnmImage result = cloneBinaryLike(grayImg);
    for (size_t i = 0; i < result.pixels.size(); ++i) result.pixels[i] = 0;

    std::vector<int> mask;
    if (operation == 0 || operation == 1) {
        mask = {1, 1, 1, 1, 1, 1, 1, 1, 1};
    } else {
        mask = {-1, -1, -1, 0, 1, 0, 1, 1, 1}; // some hit and miss mask
    }

    for (int y = 1; y < height - 1; ++y) {
        for (int x = 1; x < width - 1; ++x) {
            int prevLine[3] = {
                grayImg.pixels[(y - 1) * width + x - 1], grayImg.pixels[(y - 1) * width + x],
                grayImg.pixels[(y - 1) * width + x + 1]
            };
            int currLine[3] = {
                grayImg.pixels[y * width + x - 1], grayImg.pixels[y * width + x], grayImg.pixels[y * width + x + 1]
            };
            int nextLine[3] = {
                grayImg.pixels[(y + 1) * width + x - 1], grayImg.pixels[(y + 1) * width + x],
                grayImg.pixels[(y + 1) * width + x + 1]
            };

            int neighbors[9] = {
                prevLine[0], prevLine[1], prevLine[2],
                currLine[0], currLine[1], currLine[2],
                nextLine[0], nextLine[1], nextLine[2]
            };

            bool hit = false;
            if (operation == 0) {
                // dilation
                hit = false;
                for (int i = 0; i < 9; ++i) {
                    if (mask[i] == 1 && neighbors[i] > 128) {
                        hit = true;
                        break;
                    }
                }
                result.pixels[y * width + x] = hit ? 255 : 0;
            } else if (operation == 1) {
                // erosion
                hit = true;
                for (int i = 0; i < 9; ++i) {
                    if (mask[i] == 1 && neighbors[i] <= 128) {
                        hit = false;
                        break;
                    }
                }
                result.pixels[y * width + x] = hit ? 255 : 0;
            } else {
                hit = true;
                for (int i = 0; i < 9; ++i) {
                    if (mask[i] == 1 && neighbors[i] <= 128) {
                        hit = false;
                        break;
                    }
                    if (mask[i] == -1 && neighbors[i] > 128) {
                        hit = false;
                        break;
                    }
                }

                if (operation == 2) {
                    // hit-and-miss
                    result.pixels[y * width + x] = hit ? 255 : 0;
                } else if (operation == 3) {
                    // thickening
                    result.pixels[y * width + x] = (currLine[1] > 128 || hit) ? 255 : 0;
                } else if (operation == 4) {
                    // thinning
                    result.pixels[y * width + x] = (currLine[1] > 128 && !hit) ? 255 : 0;
                }
            }
        }
    }

    // border management
    for (int x = 0; x < width; ++x) {
        result.pixels[x] = grayImg.pixels[x] > 128 ? 255 : 0;
        result.pixels[(height - 1) * width + x] = grayImg.pixels[(height - 1) * width + x] > 128 ? 255 : 0;
    }
    for (int y = 0; y < height; ++y) {
        result.pixels[y * width] = grayImg.pixels[y * width] > 128 ? 255 : 0;
        result.pixels[y * width + width - 1] = grayImg.pixels[y * width + width - 1] > 128 ? 255 : 0;
    }

    return result;
}

PnmImage applyErosion(const PnmImage &input, int /*radius*/) {
    return alinaMorphology(input, 1);
}

PnmImage applyErosion(const PnmImage &input, int /*radius*/, MorphologyShape /*shape*/) {
    return alinaMorphology(input, 1);
}

PnmImage applyDilation(const PnmImage &input, int /*radius*/) {
    return alinaMorphology(input, 0);
}

PnmImage applyDilation(const PnmImage &input, int /*radius*/, MorphologyShape /*shape*/) {
    return alinaMorphology(input, 0);
}

PnmImage applyHitAndMiss(const PnmImage &input) {
    return alinaMorphology(input, 2);
}

PnmImage applyThinning(const PnmImage &input) {
    return alinaMorphology(input, 4);
}

PnmImage applyThickening(const PnmImage &input) {
    return alinaMorphology(input, 3);
}

// --- SAFE PIXEL ACCESS (BORDER HANDLING) ---
double getPixelSafe(const PnmImage &img, int x, int y, const int c, const int channels, const EdgeMode mode) {
    const int width = static_cast<int>(img.width);
    const int height = static_cast<int>(img.height);

    if (x < 0 || x >= width || y < 0 || y >= height) {
        if (mode == EdgeMode::Null) {
            return 0.0; // Outside the image treat pixels as black
        }
        if (mode == EdgeMode::Repeat) {
            x = std::clamp(x, 0, width - 1);
            y = std::clamp(y, 0, height - 1);
        } else if (mode == EdgeMode::Cyclic) {
            x = (x % width + width) % width;
            y = (y % height + height) % height;
        }
    }
    return static_cast<double>(img.pixels[(y * img.width + x) * channels + c]);
}

// --- CONVOLUTION ENGINE ---
PnmImage applyConvolution(const PnmImage &input, const ConvolutionMask &mask, const EdgeMode mode) {
    if (input.pixels.empty()) return input;
    PnmImage output = input;
    const int channels = (input.magicNumber == "P3" || input.magicNumber == "P6") ? 3 : 1;

    // 1. Compute mask weight (weight = sum(mask))
    double weight = mask.getWeight();
    if (std::abs(weight) < 0.0001) weight = 1.0; // Prevent division by zero

    const int cx = mask.width / 2;
    const int cy = mask.height / 2;

    const int imageWidth = static_cast<int>(input.width);
    const int imageHeight = static_cast<int>(input.height);
    int numThreads = static_cast<int>(std::thread::hardware_concurrency());
    if (numThreads <= 0) numThreads = 4;
    numThreads = std::max(1, std::min(numThreads, imageHeight));

    const int chunkSize = (imageHeight + numThreads - 1) / numThreads;
    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    for (int t = 0; t < numThreads; ++t) {
        const int startY = t * chunkSize;
        if (startY >= imageHeight) break;
        const int endY = std::min(imageHeight, startY + chunkSize);

        threads.emplace_back([&, startY, endY]() {
            for (int y = startY; y < endY; ++y) {
                for (int x = 0; x < imageWidth; ++x) {
                    for (int c = 0; c < channels; ++c) {
                        double accumulator = 0.0;
                        for (int my = 0; my < mask.height; ++my) {
                            for (int mx = 0; mx < mask.width; ++mx) {
                                const double pixelVal = getPixelSafe(input, x + mx - cx, y + my - cy, c, channels,
                                                                     mode);
                                accumulator += pixelVal * mask.get(mx, my);
                            }
                        }

                        accumulator /= weight;
                        const size_t idx = (static_cast<size_t>(y) * input.width + static_cast<size_t>(x)) *
                                           static_cast<size_t>(channels) + static_cast<size_t>(c);
                        output.pixels[idx] = static_cast<uint8_t>(std::clamp(accumulator, 0.0, 255.0));
                    }
                }
            }
        });
    }

    for (auto &th: threads) {
        if (th.joinable()) th.join();
    }

    return output;
}

// --- ENGINE FOR EDGE FILTERS (X and Y together) ---
PnmImage applyDualConvolution(const PnmImage &input, const ConvolutionMask &maskX, const ConvolutionMask &maskY,
                              const EdgeMode mode) {
    if (input.pixels.empty()) return input;
    PnmImage output = input;
    const int channels = (input.magicNumber == "P3" || input.magicNumber == "P6") ? 3 : 1;

    const int cxX = maskX.width / 2;
    const int cyX = maskX.height / 2;
    const int cxY = maskY.width / 2;
    const int cyY = maskY.height / 2;

    for (int y = 0; y < static_cast<int>(input.height); ++y) {
        for (int x = 0; x < static_cast<int>(input.width); ++x) {
            for (int c = 0; c < channels; ++c) {
                double accX = 0.0, accY = 0.0;

                for (int my = 0; my < maskX.height; ++my) {
                    for (int mx = 0; mx < maskX.width; ++mx) {
                        double p = getPixelSafe(input, x + mx - cxX, y + my - cyX, c, channels, mode);
                        accX += p * maskX.get(mx, my);
                    }
                }
                for (int my = 0; my < maskY.height; ++my) {
                    for (int mx = 0; mx < maskY.width; ++mx) {
                        const double p = getPixelSafe(input, x + mx - cxY, y + my - cyY, c, channels, mode);
                        accY += p * maskY.get(mx, my);
                    }
                }

                // Resulting edge gradient = sqrt(X^2 + Y^2)
                double magnitude = std::sqrt(accX * accX + accY * accY);
                output.pixels[(y * input.width + x) * channels + c] = static_cast<uint8_t>(std::clamp(
                    magnitude, 0.0, 255.0));
            }
        }
    }
    return output;
}

PnmImage applyCannyEdgeDetection(const PnmImage &input, double sigma, int highThreshold, int lowThreshold) {
    if (input.pixels.empty()) return input;

    const double safeSigma = std::max(0.5, sigma);
    const int high = clampThreshold(highThreshold);
    const int low = clampThreshold(lowThreshold);
    const int strongThreshold = std::max(low, high);
    const int weakThreshold = std::min(low, high);

    const PnmImage gray = toGrayscaleWorkingImage(input);
    if (gray.pixels.empty()) return input;

    const int radius = std::max(1, static_cast<int>(std::ceil(3.0 * safeSigma)));
    PnmImage blurred = applyConvolution(gray, getGaussianBlurMask(radius, safeSigma), EdgeMode::Repeat);

    const auto [sobelX, sobelY] = getSobelMasks();
    const PnmImage gradX = applyConvolution(blurred, sobelX, EdgeMode::Repeat);
    const PnmImage gradY = applyConvolution(blurred, sobelY, EdgeMode::Repeat);

    const int width = static_cast<int>(blurred.width);
    const int height = static_cast<int>(blurred.height);
    const int totalPixels = width * height;

    std::vector<double> magnitude(totalPixels, 0.0);
    std::vector<int> angleBins(totalPixels, 0);

    double maxMagnitude = 0.0;
    for (int i = 0; i < totalPixels; ++i) {
        const auto gx = static_cast<double>(gradX.pixels[i]);
        const auto gy = static_cast<double>(gradY.pixels[i]);
        const double mag = std::sqrt(gx * gx + gy * gy);
        magnitude[i] = mag;
        angleBins[i] = orientationBinFromAngle(std::atan2(gy, gx));
        maxMagnitude = std::max(maxMagnitude, mag);
    }

    if (maxMagnitude <= 0.0) {
        return expandBinaryEdgesToOriginalFormat(input, std::vector<unsigned char>(totalPixels, 0));
    }

    std::vector<unsigned char> normalized(totalPixels, 0);
    const double scale = 255.0 / maxMagnitude;
    for (int i = 0; i < totalPixels; ++i) {
        normalized[i] = static_cast<unsigned char>(std::clamp(static_cast<int>(std::round(magnitude[i] * scale)), 0,
                                                              255));
    }

    std::vector<unsigned char> suppressed(totalPixels, 0);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int idx = y * width + x;
            const unsigned char current = normalized[idx];
            if (current < weakThreshold) continue;

            int nx1 = x, ny1 = y, nx2 = x, ny2 = y;
            switch (angleBins[idx]) {
                case 0:
                    nx1 = x - 1;
                    ny1 = y;
                    nx2 = x + 1;
                    ny2 = y;
                    break;
                case 1:
                    nx1 = x - 1;
                    ny1 = y + 1;
                    nx2 = x + 1;
                    ny2 = y - 1;
                    break;
                case 2:
                    nx1 = x;
                    ny1 = y - 1;
                    nx2 = x;
                    ny2 = y + 1;
                    break;
                case 3:
                default:
                    nx1 = x - 1;
                    ny1 = y - 1;
                    nx2 = x + 1;
                    ny2 = y + 1;
                    break;
            }

            const auto sample = [&](const int sx, const int sy) -> unsigned char {
                if (sx < 0 || sx >= width || sy < 0 || sy >= height) return 0;
                return normalized[sy * width + sx];
            };

            const unsigned char n1 = sample(nx1, ny1);
            const unsigned char n2 = sample(nx2, ny2);
            if (current >= n1 && current >= n2) {
                suppressed[idx] = current;
            }
        }
    }

    std::vector<unsigned char> edges(totalPixels, 0);
    std::vector<unsigned char> visited(totalPixels, 0);
    std::vector<int> stack;
    stack.reserve(totalPixels);

    for (int i = 0; i < totalPixels; ++i) {
        if (suppressed[i] >= strongThreshold) {
            stack.push_back(i);
        }
    }

    while (!stack.empty()) {
        const std::array<std::pair<int, int>, 8> neighbors = {
            {
                {-1, -1}, {0, -1}, {1, -1},
                {-1, 0}, {1, 0},
                {-1, 1}, {0, 1}, {1, 1}
            }
        };
        const int idx = stack.back();
        stack.pop_back();
        if (visited[idx]) continue;
        visited[idx] = 1;

        if (suppressed[idx] < weakThreshold) continue;
        edges[idx] = 255;

        const int x = idx % width;
        const int y = idx / width;

        for (const auto &[dx, dy]: neighbors) {
            const int nx = x + dx;
            const int ny = y + dy;
            if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;

            const int nIdx = ny * width + nx;
            if (visited[nIdx]) continue;
            if (suppressed[nIdx] < weakThreshold) continue;
            if (!binsAreSimilar(angleBins[idx], angleBins[nIdx])) continue;

            stack.push_back(nIdx);
        }
    }

    return expandBinaryEdgesToOriginalFormat(input, edges);
}

// Mask generators

ConvolutionMask getUniformBlurMask(int size) {
    ConvolutionMask mask(size, size);
    for (int i = 0; i < size * size; ++i) mask.data[i] = 1.0;
    return mask;
}

ConvolutionMask getGaussianBlurMask(const int radius, const double sigma) {
    const int size = 2 * radius + 1;
    ConvolutionMask mask(size, size);
    const int cx = radius;
    const int cy = radius;

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const double distanceSq = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            // 2D Gaussian formula
            mask.at(x, y) = std::exp(-distanceSq / (2.0 * sigma * sigma)) / (2.0 * M_PI * sigma * sigma);
        }
    }
    return mask;
}

ConvolutionMask getSharpenMask(const double amount) {
    ConvolutionMask mask(3, 3);
    mask.data = {
        0, -amount, 0,
        -amount, 1 + 4 * amount, -amount,
        0, -amount, 0
    };
    return mask;
}

ConvolutionMask getLaplaceMask() {
    ConvolutionMask mask(3, 3);
    mask.data = {
        0, -1, 0,
        -1, 4, -1,
        0, -1, 0
    };
    return mask;
}

ConvolutionMask getLogMask() {
    // Laplacian of Gaussian (LoG) 5x5
    ConvolutionMask mask(5, 5);
    mask.data = {
        0, 0, -1, 0, 0,
        0, -1, -2, -1, 0,
        -1, -2, 16, -2, -1,
        0, -1, -2, -1, 0,
        0, 0, -1, 0, 0
    };
    return mask;
}

std::pair<ConvolutionMask, ConvolutionMask> getSobelMasks() {
    ConvolutionMask x(3, 3), y(3, 3);
    x.data = {-1, 0, 1, -2, 0, 2, -1, 0, 1};
    y.data = {-1, -2, -1, 0, 0, 0, 1, 2, 1};
    return {x, y};
}

std::pair<ConvolutionMask, ConvolutionMask> getPrewittMasks() {
    ConvolutionMask x(3, 3), y(3, 3);
    x.data = {-1, 0, 1, -1, 0, 1, -1, 0, 1};
    y.data = {-1, -1, -1, 0, 0, 0, 1, 1, 1};
    return {x, y};
}

std::pair<ConvolutionMask, ConvolutionMask> getRobertsMasks() {
    ConvolutionMask x(2, 2), y(2, 2);
    x.data = {1, 0, 0, -1};
    y.data = {0, 1, -1, 0};
    return {x, y};
}

// HOUGH TRANSFORM FOR LINE DETECTION
PnmImage generateHoughSpace(const PnmImage &edgeImage, int thetaDensity) {
    if (edgeImage.pixels.empty()) return edgeImage;

    const int width = static_cast<int>(edgeImage.width);
    const int height = static_cast<int>(edgeImage.height);
    const double rhoMax = std::sqrt(width * width + height * height);
    const int thetaSize = 180 * thetaDensity;
    const int rhoSize = static_cast<int>(2 * rhoMax) + 1;

    // Create accumulator array (initialized to zero)
    std::vector<int> accumulator(thetaSize * rhoSize, 0);
    int maxAccum = 1;

    // Iterate through pixels and accumulate
    const int channels = (edgeImage.magicNumber == "P3" || edgeImage.magicNumber == "P6") ? 3 : 1;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int pixelIdx = (y * width + x) * channels;
            if (edgeImage.pixels[pixelIdx] > 0) {
                // Iterate through theta
                for (int k = 0; k < thetaSize; ++k) {
                    const double theta = (k * M_PI) / (thetaDensity * 180.0);
                    const double rho = x * std::cos(theta) + y * std::sin(theta);
                    const int rhoIdx = static_cast<int>(std::round(rho)) + static_cast<int>(rhoMax);

                    if (rhoIdx >= 0 && rhoIdx < rhoSize) {
                        const int accumIdx = k * rhoSize + rhoIdx;
                        accumulator[accumIdx]++;
                        maxAccum = std::max(maxAccum, accumulator[accumIdx]);
                    }
                }
            }
        }
    }

    // Normalize accumulator to [0, 255] and return as PnmImage
    PnmImage houghSpace;
    houghSpace.magicNumber = "P5";
    houghSpace.width = thetaSize;
    houghSpace.height = rhoSize;
    houghSpace.maxColorValue = 255;
    houghSpace.pixels.resize(thetaSize * rhoSize);

    if (maxAccum <= 1) maxAccum = 1;
    for (int i = 0; i < thetaSize * rhoSize; ++i) {
        houghSpace.pixels[i] = static_cast<unsigned char>(
            std::clamp(static_cast<int>(255.0 * accumulator[i] / maxAccum), 0, 255)
        );
    }

    return houghSpace;
}

PnmImage applyHoughLines(const PnmImage &originalImage, const int threshold, const int thetaDensity,
                         const bool drawWholeLines) {
    if (originalImage.pixels.empty()) return originalImage;

    // Grayscale
    const auto gray = applyDesaturation(originalImage);

    // Edge Detection (Laplace with threshold)
    auto edges = applyConvolution(gray, getLaplaceMask(), EdgeMode::Repeat);

    // Threshold edges: values > 0 become edges
    for (auto &p: edges.pixels) {
        p = (p > 0) ? 255 : 0;
    }

    // Generate Hough space (raw, not normalized)
    const int width = static_cast<int>(originalImage.width);
    const int height = static_cast<int>(originalImage.height);
    const double rhoMax = std::sqrt(width * width + height * height);
    const int thetaSize = 180 * thetaDensity;
    const int rhoSize = static_cast<int>(2 * rhoMax) + 1;

    std::vector<int> accumulator(thetaSize * rhoSize, 0);

    const int channels = (edges.magicNumber == "P3" || edges.magicNumber == "P6") ? 3 : 1;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int pixelIdx = (y * width + x) * channels;
            if (edges.pixels[pixelIdx] > 0) {
                for (int k = 0; k < thetaSize; ++k) {
                    const double theta = (k * M_PI) / (thetaDensity * 180.0);
                    const double rho = x * std::cos(theta) + y * std::sin(theta);
                    const int rhoIdx = static_cast<int>(std::round(rho)) + static_cast<int>(rhoMax);

                    if (rhoIdx >= 0 && rhoIdx < rhoSize) {
                        accumulator[k * rhoSize + rhoIdx]++;
                    }
                }
            }
        }
    }

    // Create output image
    PnmImage output = originalImage;
    const bool isColor = (output.magicNumber == "P3" || output.magicNumber == "P6");
    const int outputChannels = isColor ? 3 : 1;

    // Drawing logic
    auto drawPixel = [&](const int px, const int py, const bool isEdgePixel) {
        if (px < 0 || px >= width || py < 0 || py >= height) return;

        if (!drawWholeLines && !isEdgePixel) return; // Skip if not an edge and drawWholeLines is false

        const size_t idx = (py * width + px) * outputChannels;
        if (isColor) {
            // RED for color images
            output.pixels[idx] = 255; // R
            output.pixels[idx + 1] = 0; // G
            output.pixels[idx + 2] = 0; // B
        } else {
            // WHITE for grayscale
            output.pixels[idx] = 255;
        }
    };

    // Process accumulator for detected lines
    for (int k = 0; k < thetaSize; ++k) {
        for (int rhoIdx = 0; rhoIdx < rhoSize; ++rhoIdx) {
            if (accumulator[k * rhoSize + rhoIdx] > threshold) {
                const double theta = (k * M_PI) / (thetaDensity * 180.0);
                const double rho = rhoIdx - rhoMax;

                // Draw the line on the output image
                if (std::abs(std::sin(theta)) > 0.1) {
                    // Iterate x and compute y
                    for (int x = 0; x < width; ++x) {
                        const double y_float = (rho - x * std::cos(theta)) / std::sin(theta);
                        const int y = static_cast<int>(std::round(y_float));

                        // Check if the pixel is an edge
                        const bool isEdgePixel = (y >= 0 && y < height && edges.pixels[(y * width + x) * channels] > 0);
                        drawPixel(x, y, isEdgePixel);
                    }
                } else {
                    // Iterate y for steep/vertical lines
                    for (int y = 0; y < height; ++y) {
                        const double x_float = (rho - y * std::sin(theta)) / std::cos(theta);
                        const int x = static_cast<int>(std::round(x_float));

                        // Check if the pixel is an edge
                        const bool isEdgePixel = (x >= 0 && x < width && edges.pixels[(y * width + x) * channels] > 0);
                        drawPixel(x, y, isEdgePixel);
                    }
                }
            }
        }
    }

    return output;
}

// Simple Vincent-Soille style watershed.
PnmImage applyWatershed(const PnmImage &input, double blurSigma) {
    if (input.pixels.empty()) return input;

    const int INIT = -1;
    const int MASK = -2;
    const int WSHED = 0;
    const int FICTITIOUS = -1;

    PnmImage grayImg = toGrayscaleWorkingImage(input);
    PnmImage workingImg = grayImg;
    if (blurSigma > 0.0) {
        const double safeSigma = std::max(0.1, blurSigma);
        const int radius = std::max(1, static_cast<int>(std::ceil(3.0 * safeSigma)));
        workingImg = applyConvolution(grayImg, getGaussianBlurMask(radius, safeSigma), EdgeMode::Repeat);
    }

    int width = static_cast<int>(workingImg.width);
    int height = static_cast<int>(workingImg.height);
    int numPixels = width * height;

    std::vector<int> lab(numPixels, INIT);
    std::vector<int> dist(numPixels, 0);

    std::vector<std::vector<int> > pixels_at_level(256);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int p = y * width + x;
            int v = workingImg.pixels[p];
            pixels_at_level[v].push_back(p);
        }
    }

    int curlab = 0;
    std::queue<int> fifo;
    int dx[] = {-1, 0, 1, -1, 1, -1, 0, 1};
    int dy[] = {-1, -1, -1, 0, 0, 1, 1, 1};

    for (int h = 0; h < 256; ++h) {
        if (pixels_at_level[h].empty()) continue;

        for (int p: pixels_at_level[h]) {
            lab[p] = MASK;
            int px = p % width;
            int py = p / width;
            bool has_labeled_neighbor = false;
            for (int i = 0; i < 8; ++i) {
                int nx = px + dx[i];
                int ny = py + dy[i];
                if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                    int q = ny * width + nx;
                    if (lab[q] > 0 || lab[q] == WSHED) {
                        has_labeled_neighbor = true;
                        break;
                    }
                }
            }
            if (has_labeled_neighbor) {
                dist[p] = 1;
                fifo.push(p);
            }
        }

        int curdist = 1;
        fifo.push(FICTITIOUS);

        while (true) {
            int p = fifo.front();
            fifo.pop();

            if (p == FICTITIOUS) {
                if (fifo.empty()) {
                    break;
                } else {
                    fifo.push(FICTITIOUS);
                    curdist++;
                    p = fifo.front();
                    fifo.pop();
                }
            }

            int px = p % width;
            int py = p / width;
            for (int i = 0; i < 8; ++i) {
                int nx = px + dx[i];
                int ny = py + dy[i];
                if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                    int q = ny * width + nx;
                    if (dist[q] < curdist && (lab[q] > 0 || lab[q] == WSHED)) {
                        if (lab[q] > 0) {
                            if (lab[p] == MASK || lab[p] == WSHED) {
                                lab[p] = lab[q];
                            } else if (lab[p] != lab[q]) {
                                lab[p] = WSHED;
                            }
                        } else if (lab[p] == MASK) {
                            lab[p] = WSHED;
                        }
                    } else if (lab[q] == MASK && dist[q] == 0) {
                        dist[q] = curdist + 1;
                        fifo.push(q);
                    }
                }
            }
        }

        for (int p: pixels_at_level[h]) {
            dist[p] = 0;
            if (lab[p] == MASK) {
                curlab++;
                fifo.push(p);
                lab[p] = curlab;
                while (!fifo.empty()) {
                    int q = fifo.front();
                    fifo.pop();
                    int qx = q % width;
                    int qy = q / width;
                    for (int i = 0; i < 8; ++i) {
                        int nx = qx + dx[i];
                        int ny = qy + dy[i];
                        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                            int r = ny * width + nx;
                            if (lab[r] == MASK) {
                                fifo.push(r);
                                lab[r] = curlab;
                            }
                        }
                    }
                }
            }
        }
    }

    PnmImage output;
    output.magicNumber = "P6";
    output.width = static_cast<unsigned int>(width);
    output.height = static_cast<unsigned int>(height);
    output.maxColorValue = 255;
    output.pixels.resize(static_cast<size_t>(numPixels) * 3);

    std::vector<std::array<unsigned char, 3> > colors(curlab + 1);
    colors[WSHED] = {0, 0, 0};
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist_c(50, 255);

    for (int i = 1; i <= curlab; ++i) {
        colors[i] = {
            static_cast<unsigned char>(dist_c(rng)),
            static_cast<unsigned char>(dist_c(rng)),
            static_cast<unsigned char>(dist_c(rng))
        };
    }

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int p = y * width + x;
            int l = lab[p];
            size_t base = p * 3;
            if (l == WSHED) {
                output.pixels[base] = colors[WSHED][0];
                output.pixels[base+1] = colors[WSHED][1];
                output.pixels[base+2] = colors[WSHED][2];
            } else if (l > 0) {
                output.pixels[base] = colors[l][0];
                output.pixels[base+1] = colors[l][1];
                output.pixels[base+2] = colors[l][2];
            } else {
                output.pixels[base] = 255;
                output.pixels[base+1] = 255;
                output.pixels[base+2] = 255;
            }
        }
    }

    return output;
}
