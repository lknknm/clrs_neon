#include <benchmark/benchmark.h>
#include <clrs/maximal_munch.hxx>
#include <cstdint>
#include <lib/c_corpus.h>
#include <string_view>
#include <vector>

static void BM_LexScalarBase(benchmark::State& state) {
    constexpr std::size_t kMaxBytes = 1 << 20;
    static const std::string kMasterSrc = generate_c_corpus(kMaxBytes);
    static std::vector<clrs::Token> buffer(kMasterSrc.size());

    const std::size_t target_bytes = static_cast<std::size_t>(state.range(0));
    const std::string_view src = std::string_view(kMasterSrc).substr(0, target_bytes);

    auto probe = clrs::lex_scalar_base(src, buffer);
    if (!probe) { state.SkipWithError("lex_scalar_base failed"); return; }
    const std::size_t token_count = probe->size();

    for (auto _ : state) {
        auto r = clrs::lex_scalar_base(src, buffer);
        benchmark::DoNotOptimize(r);
    }

    state.SetBytesProcessed(state.iterations() * static_cast<int64_t>(src.size()));
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(token_count));
}

BENCHMARK(BM_LexScalarBase)->Range(8, 1 << 20);

BENCHMARK_MAIN();
