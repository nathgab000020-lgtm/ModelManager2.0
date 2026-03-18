#ifndef IMAGE_PROCESSOR_H
#define IMAGE_PROCESSOR_H

#include <string>
#include <vector>

class ImageProcessor {
public:
    static void ConvertToWebP(const std::string& inputPath, const std::string& outputPath);
    static void ResizeImage(const std::string& inputPath, int width, int height);
    static void ProcessRAW(const std::string& inputPath, const std::string& outputPath);

private:
    // This class could use ImageMagick's Magick++ or a command-line wrapper
    static void ExecuteCommand(const std::string& command);
};

#endif
