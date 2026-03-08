cmake_minimum_required(VERSION 3.10)
project(xiaozhi-simple C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")

# 第三方库
set(CJSON_DIR ${CMAKE_SOURCE_DIR}/third_party/cjson)

# 包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CJSON_DIR}
)

# 源文件
set(SOURCES
    src/main.c
    src/websocket.c
    src/tls.c
    src/http.c
    src/ota.c
    src/device.c
    src/message.c
    src/audio_record.c
    src/audio_play.c
    src/audio_util.c
    src/opus.c
    src/webrtc_audio.cpp
    ${CJSON_DIR}/cJSON.c
)

# 可执行文件
add_executable(xiaozhi-simple ${SOURCES})

# 链接库
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)
find_package(ALSA REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(OPUS REQUIRED opus)
pkg_check_modules(WEBRTC REQUIRED webrtc-audio-processing-1)

target_link_libraries(xiaozhi-simple
    OpenSSL::SSL
    OpenSSL::Crypto
    CURL::libcurl
    ALSA::ALSA
    ${OPUS_LIBRARIES}
    ${WEBRTC_LIBRARIES}
    pthread
    m
)

target_include_directories(xiaozhi-simple PRIVATE
    ${OPUS_INCLUDE_DIRS}
    ${WEBRTC_INCLUDE_DIRS}
)

target_include_directories(xiaozhi-simple PRIVATE ${OPUS_INCLUDE_DIRS})

# 音频测试程序
add_executable(audio-test test/audio_test.c src/audio_record.c src/audio_play.c src/audio_util.c ${CJSON_DIR}/cJSON.c)
target_link_libraries(audio-test ALSA::ALSA m)

# Opus 测试程序
add_executable(opus-test test/opus_test.c src/opus.c ${CJSON_DIR}/cJSON.c)
target_include_directories(opus-test PRIVATE ${CMAKE_SOURCE_DIR}/include ${OPUS_INCLUDE_DIRS})
target_link_libraries(opus-test ${OPUS_LIBRARIES} m)

# WebRTC 音频处理测试程序
add_executable(webrtc-test test/webrtc_test.c src/webrtc_audio.cpp src/audio_record.c src/audio_play.c src/audio_util.c ${CJSON_DIR}/cJSON.c)
target_link_libraries(webrtc-test ALSA::ALSA ${WEBRTC_LIBRARIES} m)
target_include_directories(webrtc-test PRIVATE ${WEBRTC_INCLUDE_DIRS})

# 安装 (可选)
install(TARGETS xiaozhi-simple DESTINATION bin)
