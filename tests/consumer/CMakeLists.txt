# Another project that uses easi: as a part of itself if it gets the path of the sources, and
# installed otherwise

cmake_minimum_required(VERSION 3.13)

project(consumer LANGUAGES C CXX)

if (CONSUMER_EASI_SOURCES)
    add_subdirectory(${CONSUMER_EASI_SOURCES} easi)
else()
    find_package(easi REQUIRED)
endif()

add_executable(consumer consumer.cpp)
target_link_libraries(consumer PRIVATE easi::easi)
