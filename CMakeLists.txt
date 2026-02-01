cmake_minimum_required(VERSION 3.12)
set(CMAKE_CXX_STANDARD 20)
project(cascade-cbf)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS "-fopenmp -march=native -std=c++17 -fPIC -I/usr/include/hdf5/serial -L/usr/lib/x86_64-linux-gnu/hdf5/serial -lhdf5_cpp")
set(CMAKE_CXX_FLAGS_DEBUG "-g")
set(CMAKE_CXX_FLAGS_RELEASE "-Ofast")

# Include directories
include_directories(
    include
    lib/HighFive/include/highfive
    lib/HighFive/include
    lib/tqdm-cpp
    lib/tqdm.cpp/include
    lib/boost-headers-only
    lib/xxHash
    experiments/src
)

# Configure HighFive
set(HIGHFIVE_USE_BOOST OFF)
set(HIGHFIVE_EXAMPLES OFF)
set(HIGHFIVE_BUILD_DOCS OFF)
set(HIGHFIVE_PARALLEL_HDF5 OFF)

# Help CMake find HDF5
set(HDF5_PREFER_PARALLEL OFF)
set(HDF5_ROOT /usr)
set(HDF5_INCLUDE_DIRS /usr/include/hdf5/serial)
set(HDF5_C_INCLUDE_DIRS /usr/include/hdf5/serial)
set(HDF5_LIBRARY_DIRS /usr/lib/x86_64-linux-gnu/hdf5/serial)

add_subdirectory(lib/HighFive/)

# Python module (optional - only if building with setup.py or if pybind11 is available)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/pybind11/CMakeLists.txt")
    add_subdirectory(lib/pybind11)

    # Python module source
    set(PYBIND_SOURCES
        python/pybind.cpp
    )

    # Generate Python module
    pybind11_add_module(cascade_cbf ${PYBIND_SOURCES})

    # Link OpenMP for parallel processing
    if(OpenMP_CXX_FOUND)
        target_link_libraries(cascade_cbf PRIVATE OpenMP::OpenMP_CXX)
    endif()
endif()

find_package(OpenMP)
if(OpenMP_CXX_FOUND)

# Unit tests
add_executable(test_bloom_filter tests/test_bloom_filter.cpp)
target_link_libraries(test_bloom_filter PUBLIC OpenMP::OpenMP_CXX)

add_executable(test_cascade_cbf tests/test_cascade_cbf.cpp)
target_link_libraries(test_cascade_cbf PUBLIC OpenMP::OpenMP_CXX)

add_executable(test_variable_increment_bf tests/test_variable_increment_bf.cpp)
target_link_libraries(test_variable_increment_bf PUBLIC OpenMP::OpenMP_CXX)

add_executable(test_spectral_bloom_filter tests/test_spectral_bloom_filter.cpp)
target_link_libraries(test_spectral_bloom_filter PUBLIC OpenMP::OpenMP_CXX)

add_executable(test_dleft_counting_bf tests/test_dleft_counting_bf.cpp)
target_link_libraries(test_dleft_counting_bf PUBLIC OpenMP::OpenMP_CXX)

add_executable(test_count_min_sketch tests/test_count_min_sketch.cpp)
target_link_libraries(test_count_min_sketch PUBLIC OpenMP::OpenMP_CXX)

add_executable(test_cache_optimal_bf tests/test_cache_optimal_bf.cpp)
target_link_libraries(test_cache_optimal_bf PUBLIC OpenMP::OpenMP_CXX)

add_executable(test_multicategory tests/test_multicategory.cpp)
target_link_libraries(test_multicategory PUBLIC OpenMP::OpenMP_CXX)

# Experiments
add_executable(compare_all_implementations experiments/src/compare_all_implementations.cpp)
target_link_libraries(compare_all_implementations PUBLIC OpenMP::OpenMP_CXX)

add_executable(bloom_filter_benchmark experiments/src/bloom_filter_benchmark.cpp)
target_link_libraries(bloom_filter_benchmark PUBLIC OpenMP::OpenMP_CXX)

add_executable(cbf_test_k_compare experiments/src/cbf_test_k_compare.cpp)
target_link_libraries(cbf_test_k_compare PUBLIC OpenMP::OpenMP_CXX)

add_executable(cbf_test_zipfian_memory experiments/src/cbf_test_zipfian_memory.cpp)
target_link_libraries(cbf_test_zipfian_memory PUBLIC OpenMP::OpenMP_CXX)

add_executable(cbf_test_dataset_compare experiments/src/cbf_test_dataset_compare.cpp)
target_link_libraries(cbf_test_dataset_compare PUBLIC HighFive PUBLIC OpenMP::OpenMP_CXX)

add_executable(cbf_test_multicategory_fair experiments/src/cbf_test_multicategory_fair.cpp)
target_link_libraries(cbf_test_multicategory_fair PUBLIC HighFive PUBLIC OpenMP::OpenMP_CXX)

add_executable(cbf_test_timeseries experiments/src/cbf_test_timeseries.cpp)
target_link_libraries(cbf_test_timeseries PUBLIC HighFive PUBLIC OpenMP::OpenMP_CXX)

add_executable(cbf_test_taxi experiments/src/cbf_test_taxi.cpp)
target_link_libraries(cbf_test_taxi PUBLIC HighFive PUBLIC OpenMP::OpenMP_CXX)

endif()
