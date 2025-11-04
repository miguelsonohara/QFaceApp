cmake_minimum_required(VERSION 3.10)
set(project_name "rknn_face")
project(${project_name})

find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})

set(STB_IMAGE ${CMAKE_SOURCE_DIR}/3rdparty/stb_image)

set(LIB rknn_api rga pthread sqlite3 asound rockchip_mpp turbojpeg curl m)
set(LIB ${LIB} ${OpenCV_LIBS})

include_directories(
    ${STB_IMAGE}
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/module/vl53l0x
    ${CMAKE_SOURCE_DIR}/module/gpio
    ${CMAKE_SOURCE_DIR}/module/uvc
)

set(SRC
    module/vl53l0x/tof.c
    module/gpio/gpio.c
    module/uvc/usb_camera_uvc.c
    module/uvc/usb_camera_ir_uvc.c
    src/logger.c
    src/database.c
    src/vpu_decode.c
    src/rga_control.c
    src/image_utils.c
    src/file_utils.c
    src/play_wav.c
    src/face_align.cpp
    src/face_detect.cpp
    src/face_feature.cpp
    src/post_process_arcface.cpp
    src/post_process_retinaface.cpp
    src/face_control.cpp
    src/integrate.cpp
)

add_library(${project_name} SHARED ${SRC})
target_link_libraries(${project_name} ${LIB})

install(TARGETS ${project_name} DESTINATION lib)

install(FILES include/face_control.h include/logger.h include/employee_interface.h DESTINATION include/rknn_face)

install(DIRECTORY model/release/ DESTINATION ../etc/model)
install(DIRECTORY wav/en/ DESTINATION ../etc/wav)
