cmake_minimum_required(VERSION 3.16)

project(Photobooth VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Khai báo thư viện Qt cần thiết (đã có VirtualKeyboard)
find_package(Qt6 REQUIRED COMPONENTS Core Quick Multimedia Network VirtualKeyboard PrintSupport Concurrent)

qt_standard_project_setup(REQUIRES 6.8)

# 2. Cấu hình đường dẫn Canon SDK
set(CANON_SDK_BASE "${CMAKE_CURRENT_SOURCE_DIR}/lib/EDSDK/Windows")
set(CANON_INCLUDE_DIR "${CANON_SDK_BASE}/EDSDK/Header")
set(CANON_LIB "${CANON_SDK_BASE}/EDSDK_64/Library/EDSDK.lib")
set(CANON_DLL "${CANON_SDK_BASE}/EDSDK_64/Dll/EDSDK.dll")

if(NOT EXISTS "${CANON_INCLUDE_DIR}/EDSDK.h")
    #message(FATAL_ERROR "KHÔNG TÌM THẤY file EDSDK.h tại: ${CANON_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${CANON_LIB}")
    #message(FATAL_ERROR "KHÔNG TÌM THẤY file EDSDK.lib tại: ${CANON_LIB}")
endif()

# =================================================================
# Cấu hình thư viện máy in DNP QW-410 SDK
# =================================================================
# Trỏ tới thư mục gốc chứa bộ SDK của DNP (bạn nhớ để đúng tên thư mục)
set(DNP_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/DP-QW410_SDK(Status API) V1.02")

# 1. Tìm file header QW410Stat.h tự động
file(GLOB_RECURSE DNP_H_FILE "${DNP_ROOT_DIR}/*QW410Stat.h")
if(NOT DNP_H_FILE)
    message(FATAL_ERROR "KHÔNG TÌM THẤY file QW410Stat.h trong: ${DNP_ROOT_DIR}")
endif()
list(GET DNP_H_FILE 0 DNP_HEADER)
get_filename_component(DNP_INCLUDE_DIR "${DNP_HEADER}" DIRECTORY)

# 2. Xác định tên file lib theo kiến trúc máy tính
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(DNP_LIB_NAME "QW410Stat64.lib")
else()
    set(DNP_LIB_NAME "QW410Stat.lib")
endif()

# 3. Tìm file .lib tự động
file(GLOB_RECURSE DNP_LIB_FILES "${DNP_ROOT_DIR}/*${DNP_LIB_NAME}")
if(NOT DNP_LIB_FILES)
    message(FATAL_ERROR "KHÔNG TÌM THẤY file ${DNP_LIB_NAME} trong: ${DNP_ROOT_DIR}")
endif()
list(GET DNP_LIB_FILES 0 DNP_LIB)

# Cấu hình thư viện FFmpeg C API SDK
set(FFMPEG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/ffmpeg")
set(FFMPEG_INCLUDE_DIR "${FFMPEG_DIR}/include")
set(FFMPEG_LIB_DIR "${FFMPEG_DIR}/lib")

find_library(AVCODEC_LIB avcodec HINTS ${FFMPEG_LIB_DIR})
find_library(AVFORMAT_LIB avformat HINTS ${FFMPEG_LIB_DIR})
find_library(AVUTIL_LIB avutil HINTS ${FFMPEG_LIB_DIR})
find_library(SWSCALE_LIB swscale HINTS ${FFMPEG_LIB_DIR})

# 3. Khai báo Target Executable và danh sách file C++
qt_add_executable(appPhotobooth
    src/main/main.cpp
    src/camera_control/cameracontrol.h
    src/camera_control/cameracontrol.cpp
    src/time_countdown/timeout.h
    src/time_countdown/timeout.cpp
    src/photoslot/photoslotmodel.cpp
    src/photoslot/photoslotmodel.h
    src/system_setting/SystemSettings.cpp
    src/system_setting/SystemSettings.h
    src/vouchermanage/vouchermanage.cpp
    src/vouchermanage/vouchermanage.h
    src/imageprocessor/imageprocessor.cpp
    src/imageprocessor/imageprocessor.h
    src/printer/PrinterSettings.cpp
    src/printer/PrinterSettings.h
    src/camera_local/cameralocal.cpp
    src/camera_local/cameralocal.h
    src/filter/imagefilter.cpp
    src/filter/imagefilter.h
    src/videoprocessing/videoprocessing.cpp
    src/videoprocessing/videoprocessing.h
    src/imageprocessor/thumbnailprovider.cpp
    src/imageprocessor/thumbnailprovider.h
    src/uiscaler/uiscaler.cpp
    src/uiscaler/uiscaler.h
    src/keypadcontroller/keypadcontroller.cpp
    src/keypadcontroller/keypadcontroller.h
    src/thumbnailConfig/thumbnailconfig.cpp
    src/thumbnailConfig/thumbnailconfig.h
    src/camera_monitor/cameramonitor.cpp
    src/camera_monitor/cameramonitor.h
    src/postapi/httppostengine.cpp
    src/postapi/httppostengine.h
    src/postapi/iHttppostengine.h
    src/invoicemanager/invoiceapiclient.cpp
    src/invoicemanager/invoiceapiclient.h
    src/getapi/getapiclient.cpp
    src/getapi/getapiclient.h
    src/auth/boothauth.cpp
    src/auth/boothauth.h
    src/framesync/framesyncconfig.h
    src/framesync/framesyncmanager.cpp
    src/framesync/framesyncmanager.h
    src/settingsync/getsettingconfig.h
    src/settingsync/getsettingmanager.cpp
    src/settingsync/getsettingmanager.h
    src/network/networkchecking.cpp
    src/network/networkchecking.h
    src/postResult/postresult.cpp
    src/postResult/postresult.h
    src/postResult/postResultConfig.h
    src/config/serverconfig.h
)

# 4. Include các thư mục Header cho C++
target_include_directories(appPhotobooth PRIVATE
    ${CANON_INCLUDE_DIR}
    ${DNP_INCLUDE_DIR}
    ${FFMPEG_INCLUDE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/camera_control
    ${CMAKE_CURRENT_SOURCE_DIR}/src/time_countdown
    ${CMAKE_CURRENT_SOURCE_DIR}/src/photoslot
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system_setting
    ${CMAKE_CURRENT_SOURCE_DIR}/src/vouchermanage
    ${CMAKE_CURRENT_SOURCE_DIR}/src/imageprocessor
    ${CMAKE_CURRENT_SOURCE_DIR}/src/printer
    ${CMAKE_CURRENT_SOURCE_DIR}/src/camera_local
    ${CMAKE_CURRENT_SOURCE_DIR}/src/filter
    ${CMAKE_CURRENT_SOURCE_DIR}/src/getapi
    ${CMAKE_CURRENT_SOURCE_DIR}/src/auth
    ${CMAKE_CURRENT_SOURCE_DIR}/src/framesync
    ${CMAKE_CURRENT_SOURCE_DIR}/src/videoprocessing
    ${CMAKE_CURRENT_SOURCE_DIR}/src/uiscaler
    ${CMAKE_CURRENT_SOURCE_DIR}/src/keypadcontroller
    ${CMAKE_CURRENT_SOURCE_DIR}/src/thumbnailConfig
    ${CMAKE_CURRENT_SOURCE_DIR}/src/camera_monitor
    ${CMAKE_CURRENT_SOURCE_DIR}/src/postapi
    ${CMAKE_CURRENT_SOURCE_DIR}/src/invoicemanager
    ${CMAKE_CURRENT_SOURCE_DIR}/src/settingsync
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network
    ${CMAKE_CURRENT_SOURCE_DIR}/src/postResult
    ${CMAKE_CURRENT_SOURCE_DIR}/src/config
)

# FontConfig.qml là "pragma Singleton": phải đánh dấu để qmldir sinh ra có dòng "singleton".
set_source_files_properties(ui/component/FontConfig.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# 5. Khai báo Module QML (Đã gom gọn từ khóa QML_FILES và RESOURCES)
qt_add_qml_module(appPhotobooth
    URI Photobooth
    VERSION 1.0
    QML_FILES
    ui/main/Main.qml
    ui/screen/WaitingScreen.qml
    ui/screen/StartScreen.qml
    ui/screen/LayoutScreen.qml
    ui/screen/SubjectScreen.qml
    ui/screen/FrameScreen.qml
    ui/screen/PaymentScreen.qml
    ui/screen/CaptureScreen.qml
    ui/screen/PickImageScreen.qml
    ui/screen/FilterScreen.qml
    ui/screen/FinalScreen.qml
    ui/component/AppButton.qml
    ui/component/Clockcountdown.qml
    ui/component/SubjectFrame.qml
    ui/window/CameraSetting.qml
    ui/component/Background.qml
    ui/slotimage/FrameRenderer.qml
    ui/slotimage/PhotoSlot.qml
    ui/window/AdminSetting.qml
    ui/window/CustomGroupBox.qml
    ui/window/PrinterSettings.qml
    ui/window/SystemSettings.qml
    ui/component/WaitingConnect.qml
    ui/component/FilterGrid.qml
    ui/component/FilterIcon.qml
    ui/component/FontConfig.qml
    ui/component/NumPad.qml
    ui/component/PrintingProcessing.qml
    ui/component/ScreenHeader.qml

    RESOURCES
    assets/images/image_4cut.png
    assets/images/image_8cut.png
    assets/images/image_multicut.png
    assets/images/image_sub2_9cut.gif
    assets/images/image_logo.png
    assets/images/frame_cat.png
    assets/images/Cat_Background.png
    assets/images/Cat_Item.png
    assets/images/Cat_Subject.png
    assets/images/animal_subject.png
    assets/images/wc2026_final_bg.png
    assets/images/wc2026_final_overlay.png
    assets/images/wc2026_final_sj.png
    assets/videos/background.mp4
    assets/images/normal_background.png
    assets/images/logoBeautyWorld.png
    assets/images/touchicon.png
    assets/images/backicon.png
    assets/fonts/Roboto-Bold.ttf
    assets/fonts/Roboto-Italic.ttf
    assets/fonts/Roboto-Regular.ttf
    assets/fonts/Roboto_Condensed-Bold.ttf
    assets/fonts/Roboto_Condensed-Italic.ttf
    assets/fonts/Roboto_Condensed-Regular.ttf
    assets/images/littleBtn.png
    assets/images/voucherBtnicon.png
    assets/images/paymentBtnicon.png
    assets/images/extraBtn.png
    assets/images/norBtn.png
    assets/images/shutterBtn.png
    assets/images/underline.png
    assets/filtericon/bw.png
    assets/filtericon/cool.png
    assets/filtericon/fresh.png
    assets/filtericon/golden.png
    assets/filtericon/original.png
    assets/filtericon/sepia.png
    assets/filtericon/smooth.png
    assets/filtericon/vintage.png
    assets/filtericon/warm.png
    assets/images/printer.png
)

set_target_properties(appPhotobooth PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    # Bỏ comment dòng dưới nếu muốn ẩn cửa sổ Console (cmd) khi chạy App trên Windows
    # WIN32_EXECUTABLE TRUE
)

# 6. Liên kết thư viện (Gom chung các PRIVATE cho gọn)
target_link_libraries(appPhotobooth
    PRIVATE
    Qt6::Quick
    Qt6::Multimedia
    Qt6::Network
    Qt6::Concurrent
    Qt6::VirtualKeyboard
    Qt6::PrintSupport
    "${CANON_LIB}"
    "${DNP_LIB}"
    ${AVCODEC_LIB}
    ${AVFORMAT_LIB}
    ${AVUTIL_LIB}
    ${SWSCALE_LIB}
)

include(GNUInstallDirs)
install(TARGETS appPhotobooth
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# 7. Copy file dll của Canon vào thư mục Build để chạy không bị lỗi thiếu dll
file(GLOB_RECURSE ALL_EXTERNAL_DLLS "${CMAKE_CURRENT_SOURCE_DIR}/lib/*.dll")


foreach(DLL_PATH ${ALL_EXTERNAL_DLLS})
    # Trích xuất tên file (ví dụ: EDSDK.dll hoặc cspstat64.dll) để hiển thị thông báo
    get_filename_component(DLL_NAME "${DLL_PATH}" NAME)

    # Tạo lệnh copy sau khi build xong target appPhotobooth
    add_custom_command(TARGET appPhotobooth POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${DLL_PATH}"
        $<TARGET_FILE_DIR:appPhotobooth>
        COMMENT "Auto-copying external dependency: ${DLL_NAME}"
    )
endforeach()

# 8. Tự động copy .dll của FFmpeg
file(GLOB_RECURSE ALL_EXTERNAL_DLLS "${CMAKE_CURRENT_SOURCE_DIR}/lib/*.dll")

# 9. Cấu hình Install (Đóng gói ứng dụng)
install(TARGETS appPhotobooth
    BUNDLE  DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(EXISTS "${FFMPEG_EXE}")
    install(FILES "${FFMPEG_EXE}"
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()
