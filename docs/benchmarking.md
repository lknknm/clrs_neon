# Publishing benchmark results

Run benchmarks on real ARM hardware (the `clang-release` preset on Apple Silicon), not under QEMU.

## 1. Save the raw results

```sh
mkdir -p results
./build/clang-release/sum_bench \
    --benchmark_repetitions=10 --benchmark_report_aggregates_only=true \
    --benchmark_out=results/sum-<machine>-<date>.json --benchmark_out_format=json
```

Commit the JSON. It holds every number plus a `context` block (date, CPU count, caches), so tables can be regenerated and runs compared later.

## 2. Generate the table

```sh
python3 tools/bench_table.py results/sum-<machine>-<date>.json
```

It prints a Markdown table of median throughput: sizes as rows, benchmark families as columns, plus a NEON-vs-scalar ratio. It works for any benchmark named `Family/size`.

## 3. Write it up

Add or update `docs/results/<algorithm>.md`:

```markdown
# sum: scalar vs NEON

## Setup
- Machine: Apple M4, macOS version, on charger
- Compiler: Homebrew Clang 22.1.4, `-O3 -std=c++26` (CMake Release)
- Commit: `abc1234`
- Command: `sum_bench --benchmark_repetitions=10 ...`
- Raw data: [results/sum-m4-2026-11-24.json](../../results/sum-m4-2026-11-24.json)

## Results (median of 10)
<output of bench_table.py>

## Observations
- What you expected, what happened, and why.
```

Without the compiler, flags and commit in **Setup**, the numbers can't be reproduced or compared.

## Comparing two runs

Google Benchmark's `compare.py` tests whether a difference between two runs is significant or noise:

```sh
pip install -r build/clang-release/_deps/benchmark-src/tools/requirements.txt
python3 build/clang-release/_deps/benchmark-src/tools/compare.py \
    benchmarks results/sum-before.json results/sum-after.json
```

See also: [Google Benchmark output files](https://github.com/google/benchmark/blob/main/docs/user_guide.md#output-files) and [`compare.py`](https://github.com/google/benchmark/blob/main/docs/tools.md).
