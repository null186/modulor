cmake_minimum_required(VERSION 3.27)
project(modulor)

set(CMAKE_CXX_STANDARD 20)

add_executable(modulor main.cpp
        include/multitask.h
        include/remote_config.h
        include/local_config.h
        include/network.h
        include/serializable.h
        include/logs.h
        include/heartbeat.h
        include/cloud_res.h
        include/time_service.h
        include/dump_crash.h)
