cmake_minimum_required(VERSION 3.24)
project(plenorvs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(EXECUTABLE_OUTPUT_PATH "${PROJECT_BINARY_DIR}/bin")

include(FetchContent)

# OpenGL (plenoptic synthesis runs on the OpenGL path only)
find_package(OpenGL REQUIRED)
find_package(X11 REQUIRED)
find_package(OpenMP)
add_compile_definitions(WITH_OPENGL WITH_RENDERDOC=false)

FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glm)

# OpenCV 4 with OpenEXR: built from source, or an installed one with -DUSE_SYSTEM_OPENCV=ON
option(USE_SYSTEM_OPENCV "Use an installed OpenCV instead of building it" OFF)
if(USE_SYSTEM_OPENCV)
    find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs photo highgui)
else()
    set(BUILD_LIST core,imgproc,imgcodecs,photo,highgui CACHE STRING "" FORCE)
    set(BUILD_OPENEXR ON CACHE BOOL "" FORCE)
    set(WITH_OPENEXR ON CACHE BOOL "" FORCE)
    foreach(opt BUILD_TESTS BUILD_PERF_TESTS BUILD_EXAMPLES BUILD_opencv_apps BUILD_JAVA BUILD_opencv_python3 WITH_VTK WITH_GTK WITH_QT WITH_FFMPEG WITH_GSTREAMER WITH_IPP)
        set(${opt} OFF CACHE BOOL "" FORCE)
    endforeach()
    FetchContent_Declare(opencv GIT_REPOSITORY https://github.com/opencv/opencv.git GIT_TAG 4.9.0 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(opencv)
    set(OpenCV_LIBS opencv_core opencv_imgproc opencv_imgcodecs opencv_photo opencv_highgui)
    set(OpenCV_INCLUDE_DIRS
        ${OPENCV_CONFIG_FILE_INCLUDE_DIR}
        ${OPENCV_MODULE_opencv_core_LOCATION}/include
        ${OPENCV_MODULE_opencv_imgproc_LOCATION}/include
        ${OPENCV_MODULE_opencv_imgcodecs_LOCATION}/include
        ${OPENCV_MODULE_opencv_photo_LOCATION}/include
        ${OPENCV_MODULE_opencv_highgui_LOCATION}/include
        ${OPENCV_MODULE_opencv_videoio_LOCATION}/include)
endif()

set(RVS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/rvs)
file(GLOB RVS_SOURCES ${RVS_DIR}/src/*.cpp ${RVS_DIR}/src/opengl/*.cpp)

add_library(rvslib STATIC ${RVS_SOURCES})
target_include_directories(rvslib PUBLIC ${RVS_DIR}/include ${OpenCV_INCLUDE_DIRS} ${OPENGL_INCLUDE_DIR} ${X11_INCLUDE_DIR})
target_link_libraries(rvslib PUBLIC glm::glm ${OpenCV_LIBS} OpenGL::GL ${X11_LIBRARIES})
if(OpenMP_CXX_FOUND)
    target_link_libraries(rvslib PUBLIC OpenMP::OpenMP_CXX)
endif()

add_executable(rvs ${RVS_DIR}/rvs-plenoptic/view_synthesis.cpp ${RVS_DIR}/rvs-plenoptic/Application.cpp ${RVS_DIR}/rvs-plenoptic/Analyzer.cpp)
target_link_libraries(rvs PRIVATE rvslib)

# the shaders are read from bin/shaders
add_custom_command(TARGET rvs POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${RVS_DIR}/shaders ${EXECUTABLE_OUTPUT_PATH}/shaders)
