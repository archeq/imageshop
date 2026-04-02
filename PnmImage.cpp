//
// Created by arche on 8.03.2026.
//

#include "PnmImage.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <QColor>
#include <cmath>
#include <thread>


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
