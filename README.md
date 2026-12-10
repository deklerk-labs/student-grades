# Student Grades Calculator — v0.25

C++17 console application for calculating, sorting and classifying student grades.
This release refactors v0.1 into separate classes and compilation units, adds
exception handling, reproducible input generation, passed/failed files and
phase-by-phase performance measurements using `std::vector`, `std::list` and `std::deque`. v0.25 builds directly on v0.2.

## Final grade formula

```text
Final points = 0.4 × (average or median of homework) + 0.6 × exam
```

Homework and exam grades are integers 1–10. Final grades with a value less than
5.0 are failed; grades at least 5.0 are passed. Classification uses the unrounded
grade; displayed grades have two decimals.

## Project structure

| File | Purpose |
|---|---|
| `Person.h / Person.cpp` | Student class, rule of three, move operations, calculations, stream operators |
| `StudentIO.h / StudentIO.cpp` | Validated file parsing, generation and output |
| `Benchmark.h / Benchmark.cpp` | Sort, split, timed pipeline and CSV reporting |
| `main.cpp` | User interface and command line dispatch |
| `Students.txt` | Small sample input from v0.1 |
| `tests/test.cpp` | Automated assertions |
| `scripts/run_benchmarks.sh` | Reproduce benchmark datasets and results |
| `results/vector.csv` | Actual v0.2 vector measurements |
| `results/containers.csv` | Actual v0.25 measurements for all three containers |

## Build and run

```sh
make
make test
./student_grades
```

Alternatively: `g++ -std=c++17 -O2 main.cpp Person.cpp StudentIO.cpp Benchmark.cpp -o student_grades`.
Manual entry, random marks and the original sample file display modes are
retained. In manual mode use 0 after entering the homework grades, then enter
the exam grade. The user can choose average or median.

```sh
./student_grades Students.txt
./student_grades generate data
./student_grades bench vector data/students10000.txt benchmark-output/vector/10000 avg
./student_grades bench list data/students10000.txt benchmark-output/list/10000 avg
./student_grades bench deque data/students10000.txt benchmark-output/deque/10000 avg
./student_grades bench list Students.txt benchmark-output/sample median
bash scripts/run_benchmarks.sh
```

The generator creates five files with 1,000 (control), 10,000, 100,000,
1,000,000 and 10,000,000 records. Names are Name1/Surname1 etc.; five homework
marks and an exam mark come from a uniform 1–10 distribution with seed 42.
The same input files are reused in v0.25. The large inputs and sorted outputs
are generated on demand rather than committed to GitHub; the data checksums
are recorded in `results/dataset-sha256.txt`.

Each benchmark creates `failed.txt` and `passed.txt` inside the chosen
output directory. Both are sorted lexicographically by name, then surname.
Invalid grades, column counts, missing files, bad options, and failed file
writes are reported via exceptions and a nonzero exit status.

## v0.2 vector speed analysis (historical run)

Measured using `std::chrono::steady_clock` (elapsed seconds). Each run
includes reading and validating the file, calculating average final grades,
sorting, splitting and writing/closing both output files. The total is measured
from just before reading until both output files have been closed. Dataset
generation, output directory creation, post-run validation, and destruction of
the result containers after writing are excluded. Vector reserves capacity from
the known generated filename and counts category sizes before splitting, so
reallocation is reduced. The timings are single-run results, not averages.
Disk cache and system load can affect them; no cold-cache claim is made.

Environment: Linux x86-64, Intel Xeon Platinum 8573C, 9 logical CPUs available,
approximately 9.7 GiB RAM; GCC 14.2.0, C++17, -O2. The benchmark is single-threaded.

| Records | Read (s) | Sort (s) | Split (s) | Write (s) | Total (s) |
|---:|---:|---:|---:|---:|---:|
| 1,000 | 0.000400 | 0.000315 | 0.000060 | 0.000555 | 0.001330 |
| 10,000 | 0.006048 | 0.003593 | 0.002082 | 0.002673 | 0.014395 |
| 100,000 | 0.032277 | 0.056629 | 0.007954 | 0.025603 | 0.122462 |
| 1,000,000 | 0.396466 | 0.625185 | 0.340068 | 0.232667 | 1.594385 |
| 10,000,000 | 4.542268 | 9.189245 | 1.146733 | 4.006801 | 18.885047 |

At 10,000,000 records, sorting was the largest single measured phase (9.189245 s). The pipeline processed all records: 4,132,891 failed and 5,867,109 passed. Output line counts were checked for all five sizes (excluding the header). See the CSV for full precision and category counts.

## v0.25 container comparison

All containers use the same Person representation, grade formula, input
parser, name/surname comparator, split condition and output formatter.
Vector and deque use std::sort; list uses its member sort because its
iterators are bidirectional. Splitting moves each record into the matching
container and clears the original. Vector reserves capacity in advance,
whereas list and deque allocate dynamically. No sorting or splitting
operations are performed outside their respective measured phases.

The script checks the v0.2 SHA-256 dataset hashes before benchmarking
and compares both output files byte for byte across containers for each
size. Results below report single runs in vector/list/deque order for each
size, using exactly the same files, machine, compiler and methodology.
The v0.2 historical vector run above remains unchanged; compare containers
using the new v0.25 runs in the table below.

| Container | Records | Read (s) | Sort (s) | Split (s) | Write (s) | Total (s) |
|---|---:|---:|---:|---:|---:|---:|
| vector | 1,000 | 0.000326 | 0.000266 | 0.000060 | 0.000427 | 0.001080 |
| list | 1,000 | 0.000291 | 0.000068 | 0.000091 | 0.000732 | 0.001182 |
| deque | 1,000 | 0.000280 | 0.000256 | 0.000066 | 0.000512 | 0.001114 |
| vector | 10,000 | 0.002087 | 0.003553 | 0.000648 | 0.002909 | 0.009198 |
| list | 10,000 | 0.002356 | 0.000928 | 0.000904 | 0.002707 | 0.006895 |
| deque | 10,000 | 0.002408 | 0.003848 | 0.001571 | 0.002705 | 0.010531 |
| vector | 100,000 | 0.022453 | 0.044041 | 0.006825 | 0.029947 | 0.103266 |
| list | 100,000 | 0.039116 | 0.016356 | 0.014161 | 0.039993 | 0.109626 |
| deque | 100,000 | 0.028474 | 0.058467 | 0.011929 | 0.049274 | 0.148144 |
| vector | 1,000,000 | 0.574754 | 0.640595 | 0.359996 | 0.268552 | 1.843896 |
| list | 1,000,000 | 0.315812 | 0.181056 | 0.502437 | 0.515164 | 1.514469 |
| deque | 1,000,000 | 0.298931 | 0.832316 | 0.118654 | 0.357496 | 1.607396 |
| vector | 10,000,000 | 5.499301 | 8.015640 | 1.041638 | 3.560271 | 18.116850 |
| list | 10,000,000 | 3.696406 | 1.818409 | 1.166195 | 2.809738 | 9.490749 |
| deque | 10,000,000 | 3.434079 | 13.657530 | 2.038986 | 3.639583 | 22.770178 |

### Total elapsed time comparison

| Records | Vector (s) | List (s) | Deque (s) | Fastest in this run |
|---:|---:|---:|---:|---|
| 1,000 | 0.001080 | 0.001182 | 0.001114 | vector |
| 10,000 | 0.009198 | 0.006895 | 0.010531 | list |
| 100,000 | 0.103266 | 0.109626 | 0.148144 | vector |
| 1,000,000 | 1.843896 | 1.514469 | 1.607396 | list |
| 10,000,000 | 18.116850 | 9.490749 | 22.770178 | list |

At 10,000,000 records, list was fastest in this specific test (9.490749 s),
followed by vector (18.116850 s) and deque (22.770178 s). List sorting took
1.818409 s, less than vector sorting (8.015640 s) and deque sorting
(13.657530 s); the input order is partly lexicographically ordered and the
list member sort uses a different algorithm. This is not a universal ranking
of C++ containers: shuffled records, different hardware and other workloads
may produce different results. Vector and deque results depend on random
access and moving Person objects, whereas list sort relinks nodes.

All 15 runs had identical category counts for a given input size. Both
output files were compared byte-for-byte across the three containers for
every size: all 10 file comparisons per alternative container passed. The
10-million-record run had 4,132,891 failed and 5,867,109 passed in each
container. Raw CSV results are in `results/containers.csv`.
