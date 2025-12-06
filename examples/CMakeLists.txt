# Basic usage example
add_executable(basic_usage basic_usage.cpp)
target_compile_features(basic_usage PRIVATE cxx_std_23)
target_link_libraries(basic_usage PRIVATE pamac::pamac-cpp)

# Enable coroutines for GCC
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(basic_usage PRIVATE -fcoroutines)
endif()
