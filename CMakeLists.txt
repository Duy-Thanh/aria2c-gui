cmake_minimum_required(VERSION 3.16)
project(aria2c-gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base)
find_package(CURL REQUIRED)
find_package(nlohmann_json 3 REQUIRED)

add_executable(aria2c-gui
    src/main.cpp
    src/aria2_client.cpp
)

target_include_directories(aria2c-gui PRIVATE ${wxWidgets_INCLUDE_DIRS})
target_compile_definitions(aria2c-gui PRIVATE ${wxWidgets_DEFINITIONS})
target_compile_options(aria2c-gui PRIVATE ${wxWidgets_CXX_FLAGS})
target_link_libraries(aria2c-gui PRIVATE
    ${wxWidgets_LIBRARIES}
    CURL::libcurl
    nlohmann_json::nlohmann_json
)