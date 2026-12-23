cmake_minimum_required(VERSION 3.24)
project(qya_common LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive- /Zc:__cplusplus)
    add_compile_definitions(UNICODE _UNICODE NOMINMAX WINVER=0x0A00 _WIN32_WINNT=0x0A00)
endif()

add_library(qya_comm_base SHARED contract/product.cpp)
set_target_properties(qya_comm_base PROPERTIES OUTPUT_NAME "QYaComm.Base")
target_include_directories(qya_comm_base PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(qya_comm_base PUBLIC cxx_std_17)

add_library(qya_comm_ipc SHARED ipc/child_process.cpp ipc/framed_io.cpp)
set_target_properties(qya_comm_ipc PROPERTIES OUTPUT_NAME "QYaComm.Ipc")
target_include_directories(qya_comm_ipc PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(qya_comm_ipc PUBLIC qya_comm_base)

add_library(qya_comm_router SHARED router/router.cpp)
set_target_properties(qya_comm_router PROPERTIES OUTPUT_NAME "QYaComm.Router")
target_include_directories(qya_comm_router PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(qya_comm_router PUBLIC qya_comm_base)

add_executable(qya_common_tests tests/common_tests.cpp)
target_include_directories(qya_common_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(qya_common_tests PRIVATE qya_comm_base qya_comm_ipc qya_comm_router)

enable_testing()
add_test(NAME common_tests COMMAND qya_common_tests)