//
// Created by arche on 8.03.2026.
//

#include "PnmImage.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <QColor>
#include <cmath>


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
        file.write(reinterpret_cast<const char *>(img.pixels.data()), img.pixels.size());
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

    uint8_t minVal = 255;
    uint8_t maxVal = 0;

    if (isColor) {
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            QColor col(output.pixels[i], output.pixels[i + 1], output.pixels[i + 2]);
            int h;
            int s;
            int v;
            col.getHsv(&h, &s, &v);
            minVal = std::min(minVal, static_cast<uint8_t>(v));
            maxVal = std::max(maxVal, static_cast<uint8_t>(v));
        }
    } else {
        for (const uint8_t p: output.pixels) {
            minVal = std::min(minVal, p);
            maxVal = std::max(maxVal, p);
        }
    }

    if (minVal == maxVal) return output;

    std::vector<int> lut(256);
    for (int i = 0; i < 256; ++i) {
        const int val = static_cast<int>(std::round(255.0 * (i - minVal) / (maxVal - minVal)));
        lut[i] = std::clamp(val, 0, 255);
    }

    if (isColor) {
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            QColor col(output.pixels[i], output.pixels[i + 1], output.pixels[i + 2]);
            int h;
            int s;
            int v;
            col.getHsv(&h, &s, &v);
            col.setHsv(h, s, lut[v]);
            output.pixels[i] = static_cast<uint8_t>(col.red());
            output.pixels[i + 1] = static_cast<uint8_t>(col.green());
            output.pixels[i + 2] = static_cast<uint8_t>(col.blue());
        }
    } else {
        for (auto &p: output.pixels) {
            p = static_cast<uint8_t>(lut[p]);
        }
    }

    return output;
}

PnmImage equalizeHistogram(const PnmImage &input) {
    PnmImage output = input;
    if (output.pixels.empty()) return output;

    const bool isColor = (output.magicNumber == "P3" || output.magicNumber == "P6");
    std::vector<int> hist(256, 0);
    std::vector<int> vChannel;

    if (isColor) {
        vChannel.reserve(output.pixels.size() / 3);
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            QColor col(output.pixels[i], output.pixels[i + 1], output.pixels[i + 2]);
            int h;
            int s;
            int v;
            col.getHsv(&h, &s, &v);
            hist[v]++;
            vChannel.push_back(v);
        }
    } else {
        for (const uint8_t p: output.pixels) {
            hist[p]++;
        }
    }

    std::vector<int> cdf(256, 0);
    cdf[0] = hist[0];
    for (int i = 1; i < 256; ++i) {
        cdf[i] = cdf[i - 1] + hist[i];
    }

    const int totalPixels = isColor
                                ? static_cast<int>(output.pixels.size() / 3)
                                : static_cast<int>(output.pixels.size());
    if (totalPixels <= 0) return output;

    // F(v) = CDF(v) / N (normalized cumulative distribution in range 0..1)
    std::vector<double> normalizedCdf(256, 0.0);
    for (int i = 0; i < 256; ++i) {
        normalizedCdf[i] = static_cast<double>(cdf[i]) / static_cast<double>(totalPixels);
    }

    // LUT for Y = F(X), scaled back to 8-bit domain [0, 255]
    std::vector<int> lut(256);
    for (int i = 0; i < 256; ++i) {
        const int mapped = static_cast<int>(std::round(normalizedCdf[i] * 255.0));
        lut[i] = std::clamp(mapped, 0, 255);
    }

    if (isColor) {
        size_t vIndex = 0;
        for (size_t i = 0; i < output.pixels.size(); i += 3) {
            QColor col(output.pixels[i], output.pixels[i + 1], output.pixels[i + 2]);
            int h;
            int s;
            int v;
            col.getHsv(&h, &s, &v);
            col.setHsv(h, s, lut[vChannel[vIndex++]]);
            output.pixels[i] = static_cast<uint8_t>(col.red());
            output.pixels[i + 1] = static_cast<uint8_t>(col.green());
            output.pixels[i + 2] = static_cast<uint8_t>(col.blue());
        }
    } else {
        for (auto &p: output.pixels) {
            p = static_cast<uint8_t>(lut[p]);
        }
    }

    return output;
}
