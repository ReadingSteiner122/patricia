cmake_minimum_required(VERSION 3.10)
project(patricia LANGUAGES C CXX)

find_package(MPI REQUIRED)

set(PARMETIS_ROOT "" CACHE PATH "Path to Parmetis")
set(METIS_ROOT "" CACHE PATH "Path to Metis")

if(NOT PARMETIS_ROOT)
    message(FATAL_ERROR "PARMETIS_ROOT not set, please pass it via -D")
endif()

if(NOT METIS_ROOT)
    message(FATAL_ERROR "METIS_ROOT not set, please pass it via -D")
endif()

add_executable(patricia
    src/main.cpp
    src/mesh_reader.cpp
    src/partitioner.cpp
    src/partition_writer.cpp)

target_include_directories(patricia PRIVATE
    ${MPI_CXX_INCLUDE_DIRS}
    ${PARMETIS_ROOT}/include
    ${METIS_ROOT}/include
    )

target_link_directories(patricia PRIVATE
    ${PARMETIS_ROOT}/lib
    ${METIS_ROOT}/lib
    )

target_link_libraries(patricia PRIVATE
    ${MPI_CXX_LIBRARIES}
    parmetis
    metis
    )
