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

    // cout for testing measures
    std::cout << "Read format: " << img.magicNumber << "\n";
    std::cout << "Dimensions: " << img.width << " x " << img.height << "\n";
    std::cout << "Max color value: " << img.maxColorValue << "\n";

    return img;
}
