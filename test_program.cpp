#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>

int main() {
    std::cout << "=== ModelManager2.0 Decimation Removal Test ===" << std::endl;
    std::cout << std::endl;
    
    // Test 1: Check UIManager.cpp for decimation code
    std::cout << "1. Checking UIManager.cpp for decimation-related code..." << std::endl;
    std::ifstream uiFile("src/UIManager.cpp");
    if (!uiFile.is_open()) {
        std::cout << "   ❌ Could not open UIManager.cpp" << std::endl;
        return 1;
    }
    
    std::string line;
    int lineNum = 0;
    bool foundDecimation = false;
    
    while (std::getline(uiFile, line)) {
        lineNum++;
        if (line.find("decimation") != std::string::npos || 
            line.find("decimate") != std::string::npos ||
            line.find("reductionFactor") != std::string::npos ||
            line.find("borderMode") != std::string::npos ||
            line.find("cornerMode") != std::string::npos) {
            std::cout << "   FOUND at line " << lineNum << ": " << line << std::endl;
            foundDecimation = true;
        }
    }
    uiFile.close();
    
    if (!foundDecimation) {
        std::cout << "   ✅ No decimation-related code found" << std::endl;
    }
    
    // Test 2: Check for MeshOptimizer files
    std::cout << std::endl << "2. Checking for MeshOptimizer files..." << std::endl;
    
    if (std::filesystem::exists("src/MeshOptimizer.cpp")) {
        std::cout << "   ❌ MeshOptimizer.cpp still exists" << std::endl;
    } else {
        std::cout << "   ✅ MeshOptimizer.cpp has been removed" << std::endl;
    }
    
    if (std::filesystem::exists("include/MeshOptimizerApp.h")) {
        std::cout << "   ❌ MeshOptimizerApp.h still exists" << std::endl;
    } else {
        std::cout << "   ✅ MeshOptimizerApp.h has been removed" << std::endl;
    }
    
    // Test 3: Check for optimization UI elements
    std::cout << std::endl << "3. Checking for optimization UI elements..." << std::endl;
    
    uiFile.open("src/UIManager.cpp");
    if (uiFile.is_open()) {
        bool foundOptimizationPanel = false;
        bool foundOptimizationButton = false;
        lineNum = 0;
        
        while (std::getline(uiFile, line)) {
            lineNum++;
            if (line.find("OptimizationPanel") != std::string::npos) {
                std::cout << "   FOUND OptimizationPanel at line " << lineNum << ": " << line << std::endl;
                foundOptimizationPanel = true;
            }
            if (line.find("Optimize") != std::string::npos && line.find("Button") != std::string::npos) {
                std::cout << "   FOUND Optimize button at line " << lineNum << ": " << line << std::endl;
                foundOptimizationButton = true;
            }
        }
        uiFile.close();
        
        if (!foundOptimizationPanel && !foundOptimizationButton) {
            std::cout << "   ✅ No optimization UI elements found" << std::endl;
        }
    }
    
    // Summary
    std::cout << std::endl << "=== TEST RESULTS ===" << std::endl;
    
    bool success = !foundDecimation && 
                 !std::filesystem::exists("src/MeshOptimizer.cpp") &&
                 !std::filesystem::exists("include/MeshOptimizerApp.h");
    
    if (success) {
        std::cout << "✅ SUCCESS: All decimation functionality has been removed!" << std::endl;
        std::cout << "The application is ready for testing without decimation features." << std::endl;
    } else {
        std::cout << "❌ FAIL: Some decimation components still exist" << std::endl;
    }
    
    return success ? 0 : 1;
}