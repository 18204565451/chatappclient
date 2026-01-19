cmake_minimum_required(VERSION 4.1.2)
project("Chatapp")

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 导入头文件
include_directories(
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/include
)

# 导入MySQL动态库
add_library(libmysqlclient SHARED IMPORTED)
set_target_properties(libmysqlclient PROPERTIES
        IMPORTED_LOCATION ${CMAKE_SOURCE_DIR}/libs/${ANDROID_ABI}/arm64-v8a
)

# 编译本地库
add_library(
        im_server
        SHARED
        TcpServer.cpp
        TcpServerMediator.cpp
        CMySql.cpp
        CKernel.cpp
        main.cpp
        def.h
        INet.h
        IMediator.h
        TcpServer.h
        TcpServerMediator.h
        CMySql.h
        CKernel.h
)

# 链接依赖库
target_link_libraries(
        im_server
        libmysqlclient
        pthread
        log
        android
)