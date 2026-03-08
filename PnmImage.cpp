//
// Created by arche on 8.03.2026.
//

#include "PnmImage.h"
#include <fstream>
#include <iostream>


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

    // creating input file stream
    std::ifstream file(filename);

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

    skipComments(file);
    file >> img.maxColorValue;

    // skip the single whitespace character after the header before reading pixel data
    file.get();

    // depending on the format, we will read the pixel data differently
    if (img.magicNumber == "P6") {
        const unsigned int totalBytes = img.height * img.width * 3;

        // stretch the pixel vector to hold all the pixel data (3 bytes per pixel for RGB)
        img.pixels.resize(totalBytes);

        // read the binary pixel data directly into the vector's memory
        // img.pixels.data() returns a pointer to the underlying array of the vector
        // which is suitable for reading binary data directly into it
        file.read(reinterpret_cast<char *>(img.pixels.data()), totalBytes);

        if (!file) {
            std::cerr << "Error: Encountered an error while reading binary data\n";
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
    file << img.maxColorValue << '\n';

    if (img.magicNumber == "P6") {
        file.write(reinterpret_cast<const char *>(img.pixels.data()), img.pixels.size());
    }

    std::cout << "Successfully saved: " << filename << "\n";
}
