#include "ImageProcessor.h"
#include <iostream>
#include <cstdlib>

void ImageProcessor::ConvertToWebP(const std::string& inputPath, const std::string& outputPath) {
    std::string command = "magick convert \"" + inputPath + "\" \"" + outputPath + ".webp\"";
    ExecuteCommand(command);
}

void ImageProcessor::ResizeImage(const std::string& inputPath, int width, int height) {
    std::string command = "magick convert \"" + inputPath + "\" -resize " + std::to_string(width) + "x" + std::to_string(height) + " \"" + inputPath + "_resized.png\"";
    ExecuteCommand(command);
}

void ImageProcessor::ProcessRAW(const std::string& inputPath, const std::string& outputPath) {
    std::string command = "dcraw -c -w \"" + inputPath + "\" | magick convert - \"" + outputPath + ".png\"";
    ExecuteCommand(command);
}

void ImageProcessor::ExecuteCommand(const std::string& command) {
    std::cout << "Executing image processing command: " << command << std::endl;
    int result = std::system(command.c_str());
    if (result != 0) {
        std::cerr << "Command failed with error code: " << result << std::endl;
    }
}
