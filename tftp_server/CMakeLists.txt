project(tftp_server)

set(FILES_PATH "${CMAKE_SOURCE_DIR}/tftp_server/files")

add_executable(server_tftp
    server.cpp
)

target_compile_definitions(server_tftp PRIVATE -DFILES_PATH="${FILES_PATH}")