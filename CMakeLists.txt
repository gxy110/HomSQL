cmake_minimum_required(VERSION 3.16)
project(HomSQL VERSION 1.0 LANGUAGES CXX)

# make details
# set (CMAKE_VERBOSE_MAKEFILE on) 
set(CMAKE_CXX_STANDARD 20)
if(CMAKE_BUILD_TYPE STREQUAL Debug)
    ADD_DEFINITIONS(-DHomSQL_DEBUG)
    message(STATUS "STRAT HomSQL DEBUG MODE")
    set(CMAKE_CXX_FLAGS "-O0 -g")
else() 
    set(CMAKE_CXX_FLAGS "-march=native -O3 -funroll-loops")
ENDIF()

#--------------------------Source tree-----------------------------
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin)
set(CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")


#------------------------------Install-----------------------------
set(HomSQL_INCLUDES_INSTALL_DIR ${CMAKE_INSTALL_INCLUDEDIR}/HomSQL)

# ------Add source files to library and header files to install----
set(HomSQL_SOURCE_FILES "")
add_subdirectory(src/HomSQL/client)
add_subdirectory(src/HomSQL/server)
add_subdirectory(src/HomSQL/common)
add_subdirectory(src/HomSQL/utils)

# -------------------------Add thirdparty--------------------------
set(CMAKE_VERBOSE_MAKEFILE on)

find_library(HOMSQL_LIB_PATH NAMES libHomSQL.a HINTS ${CMAKE_BINARY_DIR}/lib)

add_subdirectory(thirdparty/HE3DB)    

find_package(OpenMP)
if(OpenMP_FOUND)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
endif()

#-------------------Build only a static library--------------------
add_library(HomSQL STATIC ${HomSQL_SOURCE_FILES})

target_include_directories(HomSQL PRIVATE src)
target_include_directories(HomSQL PRIVATE thirdparty/HE3DB/src)

target_link_libraries(HomSQL PRIVATE HEDB tfhe++)

add_subdirectory(test)
