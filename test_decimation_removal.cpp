#include <iostream>
#include <string>
#include <fstream>

int main() {
    std::cout << "Testing decimation removal..." << std::endl;
    
    // Check if UIManager.cpp contains any decimation-related code
    std::ifstream file("src/UIManager.cpp");
    if (!file.is_open()) {
        std::cout << "ERROR: Could not open UIManager.cpp" << std::endl;
        return 1;
    }
    
    std::string line;
    int lineNum = 0;
    bool foundDecimation = false;
    
    while (std::getline(file, line)) {
        lineNum++;
        
        // Check for decimation-related terms
        if (line.find("decimation") != std::string::npos || 
            line.find("decimate") != std::string::npos ||
            line.find("reductionFactor") != std::string::npos ||
            line.find("borderMode") != std::string::npos ||
            line.find("cornerMode") != std::string::npos) {
            std::cout << "Found decimation-related code at line " << lineNum << ": " << line << std::endl;
            foundDecimation = true;
        }
    }
    
    file.close();
    
    if (foundDecimation) {
        std::cout << "FAIL: Decimation-related code still exists in UIManager.cpp" << std::endl;
        return 1;
    } else {
        std::cout << "SUCCESS: No decimation-related code found in UIManager.cpp" << std::endl;
    }
    
    // Check if MeshOptimizer files exist
    std::ifstream meshOptFile("src/MeshOptimizer.cpp");
    if (meshOptFile.is_open()) {
        std::cout << "FAIL: MeshOptimizer.cpp still exists" << std::endl;
        meshOptFile.close();
        return 1;
    } else {
        std::cout << "SUCCESS: MeshOptimizer.cpp has been removed" << std::endl;
    }
    
    std::ifstream meshOptHeader("include/MeshOptimizerApp.h");
    if (meshOptHeader.is_open()) {
        std::cout << "FAIL: MeshOptimizerApp.h still exists" << std::endl;
        meshOptHeader.close();
        return 1;
    } else {
        std::cout << "SUCCESS: MeshOptimizerApp.h has been removed" << std::endl;
    }
    
    std::cout << "\n=== DECIMATION REMOVAL TEST PASSED ===" << std::endl;
    std::cout << "All decimation-related functionality has been successfully removed!" << std::endl;
    
    return 0;
}