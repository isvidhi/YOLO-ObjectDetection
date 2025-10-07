cmake_minimum_required(VERSION 3.16)

project(RealTimeObjectDetection VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)

find_package(Qt6 REQUIRED COMPONENTS Quick Multimedia)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appRealTimeObjectDetection
    main.cpp
)

qt_add_qml_module(appRealTimeObjectDetection
    URI RealTimeObjectDetection
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/VideoView.qml
        qml/ControlPanel.qml
        qml/BoundingBox.qml
        SOURCES backendcontroller.h backendcontroller.cpp
        SOURCES detectionpostprocessor.h detectionpostprocessor.cpp
        SOURCES onnxdetector.h onnxdetector.cpp
        SOURCES videocapturemanager.h videocapturemanager.cpp
        RESOURCES build/Desktop_Qt_6_9_0_MSVC2022_64bit-Debug/models/yolov8n.onnx
)

set(OpenCV_DIR "C:/opencv/OpenCV-MSVC-2022-Build-4.10.0/build/x64/vc16/lib")
set(ONNXRUNTIME_ROOT "C:/onnxruntime/onnxruntime-win-x64-1.17.1")
find_package(OpenCV REQUIRED)
target_include_directories(appRealTimeObjectDetection
    PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${ONNXRUNTIME_ROOT}/include
)

target_link_directories(appRealTimeObjectDetection PRIVATE ${ONNXRUNTIME_ROOT}/lib)
# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appRealTimeObjectDetection PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appRealTimeObjectDetection
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appRealTimeObjectDetection
    PRIVATE
    Qt6::Quick
    Qt6::Multimedia
    ${OpenCV_LIBS}
    onnxruntime
)

include(GNUInstallDirs)
install(TARGETS appRealTimeObjectDetection
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
