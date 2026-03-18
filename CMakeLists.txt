cmake_minimum_required(VERSION 3.10)
project(ModelManager2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)



include_directories(include external/meshoptimizer "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/include")

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(ModelManager2.0 main.cpp ${SOURCES})

target_link_libraries(ModelManager2.0 
    PRIVATE 
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/glfw3dll.lib"
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/glad.lib"
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/glm.lib"
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/imgui.lib"
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/assimp-vc143-mt.lib"
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/nfd.lib"
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/meshoptimizer.lib"
)

# Plugins (Shared Libraries)
add_library(ModelPlugin INTERFACE)
target_include_directories(ModelPlugin INTERFACE include)

# SketchUp Plugin
set(SKP_SDK_DIR "D:/SOFTWARES/Coding/ModelManager2.0/SDK")
add_library(SkpPlugin SHARED 
    plugins/SkpPlugin/SkpPlugin.cpp
    src/Mesh.cpp
)
target_include_directories(SkpPlugin PRIVATE 
    "${SKP_SDK_DIR}/headers"
    "D:/SOFTWARES/Coding/ModelManager2.0/include"
)
target_link_libraries(SkpPlugin PRIVATE 
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/glm.lib"
    "D:/SOFTWARES/Coding/ModelManager2.0/vcpkg_installed/x64-windows/lib/glad.lib"
    "${SKP_SDK_DIR}/binaries/sketchup/x64/SketchUpAPI.lib"
)
set_target_properties(SkpPlugin PROPERTIES 
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/Release/plugins"
)

# Copy SketchUp DLLs to the executable directory
add_custom_command(TARGET SkpPlugin POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${SKP_SDK_DIR}/binaries/sketchup/x64"
        "$<TARGET_FILE_DIR:SkpPlugin>"
)

# Export settings for shaders
configure_file(shaders/phong.vert ${CMAKE_BINARY_DIR}/shaders/phong.vert COPYONLY)
configure_file(shaders/phong.frag ${CMAKE_BINARY_DIR}/shaders/phong.frag COPYONLY)
configure_file(shaders/picking.vert ${CMAKE_BINARY_DIR}/shaders/picking.vert COPYONLY)
configure_file(shaders/picking.frag ${CMAKE_BINARY_DIR}/shaders/picking.frag COPYONLY)
configure_file(shaders/axis.vert ${CMAKE_BINARY_DIR}/shaders/axis.vert COPYONLY)
configure_file(shaders/axis.frag ${CMAKE_BINARY_DIR}/shaders/axis.frag COPYONLY)

configure_file(shaders/phong.vert ${CMAKE_BINARY_DIR}/Release/shaders/phong.vert COPYONLY)
configure_file(shaders/phong.frag ${CMAKE_BINARY_DIR}/Release/shaders/phong.frag COPYONLY)
configure_file(shaders/picking.vert ${CMAKE_BINARY_DIR}/Release/shaders/picking.vert COPYONLY)
configure_file(shaders/picking.frag ${CMAKE_BINARY_DIR}/Release/shaders/picking.frag COPYONLY)
configure_file(shaders/axis.vert ${CMAKE_BINARY_DIR}/Release/shaders/axis.vert COPYONLY)
configure_file(shaders/axis.frag ${CMAKE_BINARY_DIR}/Release/shaders/axis.frag COPYONLY)