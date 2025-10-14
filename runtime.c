// runtime.c
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <inttypes.h>
#include <unistd.h>
#include <time.h>

// Simple module-level guard -- in real code, initialize with high entropy and per-thread
static uint64_t global_guard = 0;

static void init_global_guard() {
    if (global_guard == 0) {
        // use pid/time for demo; replace with strong RNG
        global_guard = ((uint64_t)getpid() << 32) ^ (uint64_t)time(NULL);
    }
}

// sets the canary value in the provided slot (slot located on stack)
void __set_stack_canary(uint64_t *slot) {
    init_global_guard();
    uint64_t val = global_guard ^ (uint64_t)(uintptr_t)slot;
    // store it
    *slot = val;
    // For demo, optionally print (comment out in production)
    // printf("[canary] set %p = 0x%016" PRIx64 "\\n", (void*)slot, val);
}

// checks the canary, aborts if mismatch
void __check_stack_canary(uint64_t *slot) {
    uint64_t expected = global_guard ^ (uint64_t)(uintptr_t)slot;
    if (*slot != expected) {
        fprintf(stderr, "Stack canary corruption detected at %p (got 0x%016" PRIx64 ", expected 0x%016" PRIx64 ")\\n",
                (void*)slot, *slot, expected);
        abort();
    }
}

// Simple CFI check: democratically accept or reject: here we just check pointer alignment/low-entropy check.
// In research, replace with type-id table or shadow table of allowed targets.
void __cfi_check(void *target) {
    if (target == NULL) {
        fprintf(stderr, "CFI: null target!\\n");
        abort();
    }
    uintptr_t t = (uintptr_t)target;
    // trivial check: enforce 8-byte alignment and a simple xor with global guard
    if ((t & 0x7) != 0) {
        fprintf(stderr, "CFI: unaligned target %p\\n", target);
        abort();
    }
    // extra toy check: require that low 16 bits XOR guard low 16 bits != 0 (nonsense but demo)
    if (((t ^ global_guard) & 0xFFFF) == 0) {
        fprintf(stderr, "CFI: target failed entropy check %p\\n", target);
        abort();
    }
    // otherwise ok (in real CFI you'd check permitted target list)
}
