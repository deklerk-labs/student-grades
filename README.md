# Student Grades Calculator — v0.2

C++17 console application for calculating, sorting and classifying student grades.
This release refactors v0.1 into separate classes and compilation units, adds
exception handling, reproducible input generation, passed/failed files and
phase-by-phase performance measurements using `std::vector`.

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
| `results/vector.csv` | Actual vector measurements |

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
./student_grades bench data/students10000.txt benchmark-output/vector/10000 avg
./student_grades bench Students.txt benchmark-output/sample median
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

## Speed analysis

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
