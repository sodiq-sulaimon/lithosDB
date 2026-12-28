#include <benchmark/benchmark.h>
#include "lithosdb/status.hpp"

// static void BM_SmokeAdd(benchmark::State& state) {
//     for (auto _ : state) {
//         benchmark::DoNotOptimize(lithosdb::Add(2, 3));
//     }
// }
// BENCHMARK(BM_SmokeAdd);