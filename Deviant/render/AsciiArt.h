#pragma once

#include <string>

const int MAX_ROWS = 80;

// ASCII art, either converted from an image or read from a hand-drawn text file, one string per row
struct AsciiArt
{
    int columns;
    int rows;
    std::string lines[MAX_ROWS];
};

// Turns an image into ASCII art: each character cell's mean brightness picks a character
// Raylib only loads the image and its pixels, the conversion is ours
class AsciiConverter
{
public:
    AsciiConverter();

    // The row count is 0 when the image cannot be loaded or columns is 0
    AsciiArt convert(const char* imagePath, int columns);

private:
    std::string ramp; // Characters from dark to light
};
