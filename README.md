# Prime Ladder Graph Explorer

This project builds and analyses `(d, b)` prime ladder graphs.

The core C++ program:
- builds the prime ladder graph for a chosen number of digits and base
- prints degree statistics
- prints connected-component statistics
- prints largest-component shortest-path statistics
- optionally writes the results to JSON for later analysis

## Files

- [explore.cpp](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/explore.cpp): main entry point
- [prime_graph.cpp](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/prime_graph.cpp): graph construction and statistics
- [json_writer.cpp](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/json_writer.cpp): optional JSON export
- [run_explore_batch.sh](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/run_explore_batch.sh): batch runner for many bases/digits
- [analyze_prime_ladder_json.py](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/analyze_prime_ladder_json.py): JSON analysis and plot generation

## Compile

Compile the program:

```bash
g++ -std=c++20 -Wall -Wextra explore.cpp prime_graph.cpp prime_sieve.cpp json_writer.cpp -o explore
```

Notes:
- JSON export is enabled in [json_writer.hpp](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/json_writer.hpp).
- JSON files are written to `/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/Json-Output`.

## Run the explorer

Usage:

```bash
./explore <digitCount> [base]
```

Examples:

```bash
./explore 2
./explore 3 10
./explore 4 7
```

Rules:
- `digitCount` must be positive
- `base` must be at least `2`
- if `base` is omitted it defaults to `10`

## JSON output

Each run writes a file named:

```text
<base>b-<digits>d-prime-ladder.json
```

Example:

```text
10b-3d-prime-ladder.json
```

Each JSON file includes:
- metadata: base, digits, lower bound, upper bound
- graph summary: vertex count, edge count, possible substitutions
- prime density summary
- degree statistics and histogram
- connected-component statistics and histogram
- largest-component shortest-path statistics
- approximation settings used for large graphs

## Batch execution

Use the batch runner to generate many graph summaries in one command.

Usage:

```bash
./run_explore_batch.sh <explore_executable> <min_digits> <max_digits> <min_base> <max_base> [max_parallel] [log_dir]
```

Example:

```bash
./run_explore_batch.sh ./explore 2 4 2 12 8 batch-logs
```

Backward-compatible example using the old style with only a log directory:

```bash
./run_explore_batch.sh ./explore 2 4 2 12 batch-logs
```

Behavior:
- runs every `(digits, base)` pair in the inclusive ranges
- launches multiple runs in parallel using separate processes
- defaults `max_parallel` to the detected CPU count
- prints launch progress for each run
- optionally writes each run's stdout/stderr to a log file
- continues past per-run failures, but exits non-zero if any run failed

## Analyse JSON output

The analysis script reads all `.json` files in a directory, computes summary statistics, generates plots, and writes a markdown summary.

Usage:

```bash
python3 analyze_prime_ladder_json.py <json_dir> [output_dir]
```

Example:

```bash
python3 analyze_prime_ladder_json.py /Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/Json-Output generated-analysis-output
```

Outputs:
- plot images
- `data-analysis-sparknotes.md`

The script analyses:
- average degree across bases and digit counts
- degree distributions
- connected-component counts and size distributions
- largest connected-component fraction
- average shortest path in the largest component
- largest-component diameter
- prime-number-theorem comparisons

## Plotting in this workspace

This workspace currently uses a local Python dependency directory for plotting.

If you want plot generation to work in this exact environment, run:

```bash
MPLCONFIGDIR=/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/.mplconfig \
PYTHONPATH=/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/.pydeps \
python3 analyze_prime_ladder_json.py /Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/Json-Output /Users/wjubb/Documents/repos/School/DSA_31251/A3-copy
```

This writes:
- plots into [/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/plots](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/plots)
- the markdown summary into [data-analysis-sparknotes.md](/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/data-analysis-sparknotes.md)

## Suggested workflow

1. Compile `explore`.
2. Run a batch sweep across the bases and digit counts you want to study.
3. Run the Python analysis script on the JSON output directory.
4. Use `data-analysis-sparknotes.md` and the generated plots when writing your report.

## Example end-to-end workflow

```bash
g++ -std=c++20 -Wall -Wextra explore.cpp prime_graph.cpp prime_sieve.cpp json_writer.cpp -o explore
./run_explore_batch.sh ./explore 2 4 2 12 8 batch-logs
MPLCONFIGDIR=/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/.mplconfig \
PYTHONPATH=/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/.pydeps \
python3 analyze_prime_ladder_json.py /Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/Json-Output /Users/wjubb/Documents/repos/School/DSA_31251/A3-copy
```
