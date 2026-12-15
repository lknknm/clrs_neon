#include <array>
#include <benchmark/benchmark.h>
#include <clrs/maximal_munch.hxx>
#include <cstdint>

static void BM_LexScalar(benchmark::State& state) {
    constexpr std::string_view code = "int main(void) { return x<<=2; }";
    std::array<Token, code.size()> storage{};

    for (auto _ : state) {
        auto r = clrs::lex_scalar(code, storage);
        benchmark::DoNotOptimize(r);
    }
    state.SetItemsProcessed(static_cast<int64_t>(state.iterations()) * code.size());
}

BENCHMARK(BM_LexScalar)->Range(8, 1 << 20);

BENCHMARK_MAIN();
