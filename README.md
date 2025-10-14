# SecurityInstrumentDemo

This demo contains:
- `SecurityInstrumentPass.cpp` — an LLVM pass that instruments functions with a simple stack canary and CFI checks for indirect calls.
- `runtime.c` — runtime helpers for canary and CFI checks.
- `vuln.c` — example code containing an indirect call and a buffer access function `process_input`.
- `fuzz_target.cpp` — libFuzzer harness for `process_input`.
- `CMakeLists.txt` — build file (adjust LLVM paths as needed).

Quick build hints:
- You can compile the pass as a plugin using `clang++` and `llvm-config` or with CMake.
- To instrument `vuln.c`, generate LLVM bitcode with:
  `clang -O1 -emit-llvm -c -g vuln.c -o vuln.bc`
  then run `opt` with the pass plugin:
  `opt -load-pass-plugin ./SecurityInstrumentPass.so -passes=security-instrument -S vuln.bc -o vuln.instrumented.bc`

- Compile instrumented IR to native and link runtime:
  `llc -filetype=obj vuln.instrumented.bc -o vuln_instrumented.o`
  `clang vuln_instrumented.o runtime.c -o vuln_instrumented`

- For fuzzing with libFuzzer (no pass required to see fuzzing):
  `clang++ -g -O1 -fsanitize=address,fuzzer fuzz_target.cpp vuln.c runtime.c -o fuzz_target`
  `./fuzz_target`

This is a prototype/demo. Replace toy checks with robust implementations for research/production use.
