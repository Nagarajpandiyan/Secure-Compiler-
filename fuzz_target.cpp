// fuzz_target.cpp
#include <cstdint>
#include <cstddef>

extern "C" void process_input(const uint8_t *data, size_t size);

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    process_input(data, size);
    return 0;
}
