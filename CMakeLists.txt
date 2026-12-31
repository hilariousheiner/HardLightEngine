cmake_minimum_required(VERSION 3.20)

project(HardLightEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED CONFIG)
find_package(Vulkan REQUIRED)
find_package(SQLite3 REQUIRED)

add_executable(hle
    src/main.cpp
    src/HLEngine.cpp
    src/Managers/VulkanManager.cpp
    src/Systems/ASystem.cpp
    src/Systems/Graphics/GraphicsSystem.cpp
    src/Systems/Input/InputsSystem.cpp
    src/Systems/Sound/SoundsSystem.cpp
)

target_link_libraries(hle PRIVATE SDL3::SDL3 Vulkan::Vulkan SQLite3::SQLite3)