# Student Grades Calculator — v1.0

A C++17 console application for calculating, sorting and classifying student
grades, with reproducible performance experiments for STL containers and
splitting strategies.

## Releases

| Version | Changes and results |
|---|---|
| [v0.1](https://github.com/deklerk-labs/student-grades/releases/tag/release-v0.1) | Person class, rule of three, overloaded streams, manual/random input, average/median, Students.txt and formatted output. |
| [v0.2](https://github.com/deklerk-labs/student-grades/releases/tag/release-v0.2) | Separate source/header files, exceptions, five generated datasets, passed/failed files and vector timing. At 10M records the vector pipeline took 18.885047 s; sorting was the largest phase. |
| [v0.25](https://github.com/deklerk-labs/student-grades/releases/tag/Release-v0.25) | Same workload with vector, list and deque. At 10M records: vector 18.116850 s, list 9.490749 s, deque 22.770178 s. All containers produced identical output. |
| v1.0 | Two selectable splitting strategies, measured peak process memory, STL algorithm variant, automated strategy tests, Makefile and portable CMake build. |

The historical measurements remain in `results/vector.csv` and
`results/containers.csv`, and the input checksums are in
`results/dataset-sha256.txt`. Results are single runs on one machine; compare
releases cautiously because cache state and system load vary.

## Grade calculation

```text
Final points = 0.4 × (average or median of homework) + 0.6 × exam
```

Homework and exam grades are integers 1–10. Failed students have a final grade
strictly below 5.0; passed students have a grade at least 5.0. The comparison
uses the unrounded grade. Output is sorted by first name, then surname, and
displays grades to two decimal places.

## Build and usage guide

### 1. Build on Unix (Linux/macOS) using Make

Clone this repository and select the final branch:

```sh
git clone --branch master https://github.com/deklerk-labs/student-grades.git
cd student-grades
make
make test
./student_grades
```

A C++17-capable compiler and GNU Make are required. The provided Makefile
uses GCC/Clang-compatible options. Override the compiler with
`make CXX=clang++` if needed. `make clean` removes the two built programs.

### 2. Build with CMake on any OS

Install CMake 3.16 or later and a C++17-capable toolchain (e.g. Visual Studio
Build Tools or MinGW-w64 on Windows, GCC or Clang on Unix).
Run from the repository root, not the build directory:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cd build
ctest -C Release --output-on-failure
cd ..
```

Run `./build/student_grades` on most Unix configurations. On Windows with
Visual Studio, run `.\build\Release\student_grades.exe` in PowerShell
(or `.\build\student_grades.exe` for a single-configuration generator).
Keep the working directory at the repository root so `Students.txt` is found.
CMake links Psapi on Windows for working-set measurements; Linux and macOS
use getrusage. The Make build and tests were executed in the Linux benchmark
environment; CMake was prepared but could not be executed there because CMake
was not installed. No IDE files or installers are required in the repository.

### 3. Interactive menu

| Option | Function |
|---|---|
| 1 | Manual grades, choose average or median |
| 2 | Generate random marks for named students |
| 3 | Read Students.txt and display both grades |
| 4 | Choose a container, splitting strategy, calculation method, input and output directory |
| 5 | Generate the five benchmark input files |

For manual mode, enter `John Smith 8 9 10 6 10 0 9` after choosing the number
of students. Zero ends homework entry; the next value is the exam mark.
The expected final average-based grade is 8.84.

For benchmark menu option 4: select vector (1), list (2), or deque (3);
then strategy 1 (copy), 2 (move), or 3 (algorithm variant of 2); then choose
average or median. Enter `Students.txt` as a small example and
`benchmark-output/sample` as the output directory.

### 4. Generate datasets and run benchmarks

```sh
./student_grades generate data
./student_grades bench vector 1 data/students10000.txt benchmark-output/vector/copy avg
./student_grades bench vector 2 data/students10000.txt benchmark-output/vector/move avg
./student_grades bench list 3 data/students10000.txt benchmark-output/list/algorithm avg
bash scripts/run_benchmarks.sh
```

The command syntax is:
`student_grades bench <vector|list|deque> <1|2|3> <input> <output-directory> [avg|median]`.
Strategy names `copy`, `move`, and `algorithm` also work.
The script uses Bash and GNU-compatible SHA-256/cmp utilities; on Windows it
can be run using WSL or Git Bash with a compatible compiler, or use the
individual program commands in PowerShell with the executable's path.

The generator creates 1,000, 10,000, 100,000, 1,000,000 and 10,000,000 records
using the same seed 42, six random grades and sequential NameN/SurnameN
identities as v0.2/v0.25. It does not store generated datasets in GitHub:
regenerate locally (the largest input is about 376 MiB). The full benchmark
uses several GiB of disk space for generated inputs and output files, and
the copy strategy may need over 3 GiB of RAM at 10 million records.
The generator's distribution can vary between standard-library
implementations; the recorded checksums apply to the GCC/libstdc++ inputs.

Each run writes `failed.txt` and `passed.txt` to its output directory.
Invalid grades, malformed records, invalid choices, missing files and write
errors are reported with exceptions and a nonzero exit code.

## Splitting strategies

### Strategy 1 — copy into two new containers

The original sorted container is unchanged. Every record is copied into
exactly one of two new containers, failed or passed. Both originals and
copies are live through output, meaning there are **2N live student records**
after splitting. Vector reserves capacity to reduce unnecessary
reallocation. Homework storage is copied, too.

### Strategy 2 — move only failed students

Only one new container is required. Failed records are moved out and
passed records remain in the original container, leaving **N live student
records** after splitting.

- Vector/deque: a single stable compaction pass moves survivors forward,
  erases the unused tail once, and requests shrink_to_fit. This avoids
  repeated middle erases and quadratic shifting. shrink_to_fit is nonbinding
  and can allocate temporary capacity; peak RSS includes that overhead.
- List: splice transfers failed nodes without copying Person objects or
  allocating new list nodes. The original size decreases automatically.

### Strategy 3 — standard algorithm variant of strategy 2

- List: std::find_if and std::find_if_not locate contiguous runs of failed
  nodes; list::splice transfers each run. Order is unchanged.
- Vector/deque: std::stable_partition divides passed and failed records,
  and std::move with std::back_inserter transfers the failed suffix before
  erasing it. Stable partition preserves the original sorted order in
  each category, but may allocate temporary memory.

The winning baseline combination is selected by the lowest total time at
10 million students. The comparison script benchmarks the algorithm
variant for that container if strategy 2 wins (otherwise it reports the
fastest strategy-2 container for a like-for-like comparison).

## Benchmark methodology

All containers retain the same Person representation, grade formula,
parser, name comparator, and output format. Vector and deque use std::sort;
list uses its member sort for bidirectional iterators. Average grades
are used in the benchmarks.

Elapsed seconds use std::chrono::steady_clock. Read includes validation
and grade calculation; sort includes sorting; split includes all
classification, reallocations and shrinking; write includes both output
files and closing them. Total measures the full pipeline from starting
the read to closing the output. Dataset generation, directory creation,
post-run validation, and cleanup after output are excluded.

The reported memory is the OS process **peak resident set size (MiB)**.
Each benchmark runs in a separate process, measuring the high-water mark
after sorting, after splitting, and after output. Peak RSS includes runtime,
allocator overhead, input data, transient copies and sorting buffers; it
is not an exact calculation of container storage. The separate live-record
count makes the logical 2N versus N difference explicit.

Machine: Linux x86-64, Intel Xeon Platinum 8573C, 9 logical CPUs available,
approximately 9.7 GiB RAM; GCC 14.2.0, C++17, -O2. Single-threaded,
one timed run per combination; cache and system load may affect timings.
Every input checksum was checked and output equality tested after timing.

## Measured v1.0 baseline results

Full raw measurements (all 30 runs): [strategies.csv](results/strategies.csv).

| Records | Vector copy (s) | Vector move (s) | List copy (s) | List move (s) | Deque copy (s) | Deque move (s) |
|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 0.001985 | 0.002092 | 0.000951 | 0.001304 | 0.001664 | 0.001031 |
| 10,000 | 0.017022 | 0.014085 | 0.013148 | 0.013710 | 0.022309 | 0.010735 |
| 100,000 | 0.202153 | 0.181376 | 0.221657 | 0.084328 | 0.240256 | 0.138379 |
| 1,000,000 | 1.545713 | 1.282486 | 0.918501 | 0.878599 | 1.596836 | 1.617864 |
| 10,000,000 | 18.070214 | 15.999906 | 10.878583 | 8.096431 | 19.638166 | 18.207467 |

### All phases at 10 million records

| Container | Strategy | Read (s) | Sort (s) | Split (s) | Write (s) | Total (s) |
|---|---|---:|---:|---:|---:|---:|
| vector | copy | 2.692745 | 8.729719 | 2.983134 | 3.664616 | 18.070214 |
| vector | move | 2.387265 | 9.338698 | 1.298060 | 2.975882 | 15.999906 |
| list | copy | 3.510001 | 2.407074 | 1.815407 | 3.146101 | 10.878583 |
| list | move | 2.713450 | 2.029418 | 0.305485 | 3.048078 | 8.096431 |
| deque | copy | 2.881988 | 11.816250 | 1.768483 | 3.171444 | 19.638166 |
| deque | move | 3.774298 | 11.073574 | 0.692382 | 2.667214 | 18.207467 |

### Memory verification (peak RSS through splitting)

| Records | Vector copy (MiB) | Vector move (MiB) | List copy (MiB) | List move (MiB) | Deque copy (MiB) | Deque move (MiB) |
|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 1.887 | 1.887 | 2.012 | 1.762 | 1.887 | 1.887 |
| 10,000 | 4.387 | 4.137 | 4.762 | 3.137 | 4.387 | 3.512 |
| 100,000 | 27.762 | 24.637 | 32.137 | 16.887 | 28.887 | 19.531 |
| 1,000,000 | 261.262 | 230.637 | 306.637 | 154.262 | 272.594 | 180.453 |
| 10,000,000 | 2595.637 | 2290.512 | 3053.387 | 1527.512 | 2709.922 | 1789.352 |

At 10 million records, the memory savings through splitting for strategy 2 were:

- **vector:** 2,595.637 → 2,290.512 MiB (11.8% reduction).
- **list:** 3,053.387 → 1,527.512 MiB (50.0% reduction).
- **deque:** 2,709.922 → 1,789.352 MiB (34.0% reduction).

The memory measurements support the assignment's hypothesis: Strategy 1
retains twice as many logical records and uses substantially more peak RAM
at large sizes. Vector's reduction is smaller because shrink_to_fit may
need temporary storage, and the peak retains this transient high-water
mark. List strategy 2 maintains its pre-split peak by transferring nodes.
Small datasets have a larger fixed runtime/allocator overhead.

**Fastest baseline at 10 million records: std::list, strategy 2 (8.096431 s).**

## Algorithm comparison for the selected container

The list strategy-2 baseline uses an explicit node-by-node loop. The algorithm variant replaces the loop with std::find_if and std::find_if_not searches for contiguous failed runs and splices each run. Both preserve the sorted order, transfer existing nodes, and retain only N student records.

| Records | Baseline split (s) | Algorithm split (s) | Baseline total (s) | Algorithm total (s) |
|---:|---:|---:|---:|---:|
| 1,000 | 0.000008 | 0.000010 | 0.001304 | 0.002292 |
| 10,000 | 0.000281 | 0.000115 | 0.013710 | 0.011595 |
| 100,000 | 0.001405 | 0.001391 | 0.084328 | 0.095173 |
| 1,000,000 | 0.026658 | 0.020498 | 0.878599 | 0.878109 |
| 10,000,000 | 0.305485 | 0.285834 | 8.096431 | 9.617718 |

See [algorithm.csv](results/algorithm.csv) for each phase and peak memory.

### Three trials at 10 million records (median of each phase)

| Strategy | Read (s) | Sort (s) | Split (s) | Write (s) | Total (s) | Peak after split (MiB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| move | 4.766232 | 2.171957 | 0.299373 | 3.733138 | 11.021737 | 1527.512 |
| algorithm | 3.783707 | 2.414826 | 0.329312 | 3.431075 | 9.837378 | 1527.512 |

The initial algorithm run reduced split time from 0.305485 s to 0.285834 s,
but its total was slower. In the three trials, median split time was
0.299373 s for the baseline and 0.329312 s for the algorithm variant
(10.0% slower). Median total time was 11.021737 s versus
9.837378 s respectively; read, sort and write times varied even though
these stages use identical logic. Therefore the difference in total time
cannot be attributed solely to the split algorithm. Peak RSS was effectively
unchanged. Medians are calculated independently per column and do not have
to add up to the median total. See [winner-repeats.csv](results/winner-repeats.csv).

**Conclusion:** list strategy 2 is the recommended baseline for this workload
because it was the fastest measured baseline and avoided unnecessary record
copies, with a large memory reduction. STL algorithms make the split code
expressive but do not guarantee a speedup: the measured median split was
slightly slower for the run-based algorithm, which remains available as
strategy 3. This ranking is workload-specific (names were generated in sequence)
and may differ on other datasets, machines or compilers.

## Validation and clean repository

- All 30 baseline combinations and five selected algorithm runs completed.
- Four additional 10-million-record trials completed (39 timed runs total).
- Every candidate output pair matched the reference byte for byte; the
  reference also matched v0.25 output at all five sizes.
- At 10 million records all runs classified 4,132,891 failed and 5,867,109 passed.
- Automated tests cover the original grade operations, all strategies and
  containers, empty/all-pass/all-fail cases and the exact 5.0 boundary.
- The repository contains source files, a small sample dataset, build files,
  benchmark scripts, documentation and compact measurement CSVs only.
  Generated inputs, outputs, IDE metadata and binaries are ignored.
