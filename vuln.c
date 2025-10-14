// vuln.c
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

void target_a(const uint8_t *data, size_t size) {
    if (size > 0 && data[0] == 0x41) {
        // do something
        // printf("A hit\n");
    }
}

void target_b(const uint8_t *data, size_t size) {
    if (size > 1 && data[1] == 0x42) {
        // printf("B hit\n");
    }
}

typedef void (*handler_t)(const uint8_t*, size_t);

void process_input(const uint8_t *data, size_t size) {
    // choose handler based on first byte (this will produce an indirect call)
    handler_t h = NULL;
    if (size > 0 && data[0] % 2 == 0)
        h = target_a;
    else
        h = target_b;

    // indirect call - will be instrumented by pass
    h(data, size);

    // trivial buffer access that could trigger sanitizer-detected errors
    if (size > 100) {
        char buf[64];
        memcpy(buf, data, 64); // safe copy of 64
    }
}
