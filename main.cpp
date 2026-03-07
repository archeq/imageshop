#include <QApplication>
#include <QPushButton>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>

struct PnmImage {
    std::string magicNumber;

    unsigned int width = 0;
    unsigned int height = 0;

    // Maxval
    unsigned int maxColorValue = 0;

    // pixel buffer
    std::vector<unsigned char> pixels;
};

// File reading function, returns PnmImage object.
PnmImage readPnm(const std::string& filename) {
    PnmImage img;

    // creating input file stream
    std::ifstream file(filename);

    // check if file opened successfully
    if ( !file.is_open() ) {
        std::cerr << "Error: Can open this file " << filename << "\n";
        return img; // return empty image object
    }

    // read magic number (format)
    file >> img.magicNumber;

    // cout the format to console for testing measures
    std::cout << "Read format: " << img.magicNumber << "\n";

    return img;
}

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    QPushButton button("Hello world!", nullptr);
    button.resize(200, 100);
    button.show();
    return QApplication::exec();
}
