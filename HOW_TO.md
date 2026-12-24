How to Run Cmake:

From the root of your `LithosDB/` repository:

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

## Configure, Build, and Run Tests

From the root of your `LithosDB/` repository:

```bash
# 1. Configure the ASan build tree
cmake --preset asan

# 2. Compile with all available cores
cmake --build build/asan -j

# 3. Run the GoogleTest suite via CTest
ctest --test-dir build/asan --output-on-failure
```

If you want to run a single test binary directly with ASan:

```bash
./build/asan/lithosdb_tests --gtest_filter=WalTest.*
```

---

## Useful Runtime Options (`ASAN_OPTIONS`)

ASan behavior can be tuned at runtime without recompiling by setting environment variables before running your tests:

```bash
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1:check_initialization_order=1 \
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
ctest --test-dir build/asan --output-on-failure
```

* **`detect_leaks=1`**: Enables LeakSanitizer (default on Linux; useful for catching unfreed arena slabs or SSTable buffers).
* **`halt_on_error=1`**: Stops immediately on the first memory error or undefined behavior so CI fails loudly.
* **`check_initialization_order=1`**: Catches static initialization-order bugs across `.cpp` files.
* **`print_stacktrace=1`**: Forces UBSan to dump a full stack trace, not just a one-line warning.

---

## Sanity-Check That ASan Is Actually Working

Before trusting a green test run, temporarily confirm ASan catches an intentional bug in a scratch test:

```cpp
TEST(SanitizerCheck, CatchesHeapOverflow) {
    int* arr = new int[4];
    arr[4] = 42;  // Out-of-bounds write
    delete[] arr;
}
```

When you run `ctest --test-dir build/asan --output-on-failure`, you should see an explicit **`ERROR: AddressSanitizer: heap-buffer-overflow`** report pointing to the exact line. *Will remove the scratch test once verified*.

---