cmake_minimum_required(VERSION 3.13)
project(SecurityInstrumentDemo)

# Path to LLVM: adapt LLVM_DIR if needed or build with `clang++` directly and `opt`
find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
include(AddLLVM)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_C_STANDARD 11)

# Build plugin
add_library(SecurityInstrumentPass MODULE SecurityInstrumentPass.cpp)
target_include_directories(SecurityInstrumentPass PRIVATE ${LLVM_INCLUDE_DIRS})
target_compile_definitions(SecurityInstrumentPass PRIVATE ${LLVM_DEFINITIONS})
llvm_map_components_to_libnames(REQ_LIBS support core irreader passes)
target_link_libraries(SecurityInstrumentPass PRIVATE ${REQ_LIBS})

# Build runtime + test
add_library(runtime STATIC runtime.c)
add_executable(vuln_example vuln.c)
target_link_libraries(vuln_example PRIVATE runtime)

# Build fuzz target (link with libFuzzer - user must compile with sanitizer/fuzzer flags)
add_executable(fuzz_target fuzz_target.cpp vuln.c runtime.c)
# Note: to use libFuzzer and ASan, compile with:
# clang++ -g -O1 -fsanitize=address,fuzzer -I. fuzz_target.cpp vuln.c runtime.c -o fuzz_target
