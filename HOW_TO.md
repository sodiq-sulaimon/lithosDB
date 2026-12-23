How to Run Cmake:

From the root `LithosDB/` repository:

```bash
# 1. Configure (generates build files inside build/debug)
cmake --preset debug

# 2. Compile (builds liblithosdb.a, tests, and benchmarks)
cmake --build build/debug -j

# 3. Run unit tests via CTest
ctest --test-dir build/debug --output-on-failure

# 4. Run under AddressSanitizer
cmake --preset asan && cmake --build build/asan -j
ctest --test-dir build/asan --output-on-failure

# 5. Run under ThreadSanitizer
cmake --preset tsan && cmake --build build/tsan -j
ctest --test-dir build/tsan --output-on-failure
```