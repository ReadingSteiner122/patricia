cmake_minimum_required(VERSION 3.10)
project(patricia LANGUAGES C CXX)

find_package(MPI REQUIRED)

set(PARMETIS_ROOT "/apps/spack/opt/spack/linux-rocky9-zen4/gcc-11.5.0/parmetis-4.0.3-acpouis4qfw7ibnfhjdh6rlaacbu4s6c")
set(METIS_ROOT "/apps/spack/opt/spack/linux-rocky9-zen4/gcc-11.5.0/metis-5.1.0-uodozno6bukoibn7bq47diyfytlfdt5k")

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
