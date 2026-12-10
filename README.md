# Student Grades Calculator

A C++ console application for calculating students' final grades from homework and exam results.

## Final grade formula

```text
Final points = 0.4 × (average or median of homework) + 0.6 × exam
```

Homework and exam grades are integers from 1 to 10. Final grades are displayed with two decimal places. The application will support manual and random grade entry, reading student records from files, and sorted results.

## Release v0.1

Implemented in C++17:

- A `Person` class with private student data, constructors, copy constructor,
  copy assignment operator, destructor (rule of three), and overloaded
  stream input/output operators.
- Student and homework collections use `std::vector`.
- Manual entry accepts any positive number of homework grades; enter
  `0` to finish homework and then enter the exam grade.
- Random generation creates 1–10 homework grades and an exam grade, all 1–10.
- Manual/random modes let the user choose average or median.
- File mode calculates both final grades and sorts by first name, then surname.
- Invalid grades, malformed records and missing files are reported as errors.

## Build and run

From the repository directory, using a C++17 compiler:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o student_grades
./student_grades
```

On Windows with MinGW, use `g++ -std=c++17 main.cpp -o student_grades.exe`
and run `student_grades.exe`.

Choose an input mode: 1 = manual, 2 = random, 3 = read Students.txt.
For manual entry, after choosing the method and number of students,
an example student record is:

```text
Name1 Surname1 8 9 10 6 10 0 9
```

Here, 0 ends homework input and 9 is the exam grade.
Alternatively, supply any file with a compatible header as a command-line argument:

```sh
./student_grades Students.txt
```

The sample file has five homework columns, but the file reader accepts any
positive number of sequentially named HW columns followed by Exam.
For example, Name1's homework average is 8.60 and median is 9,
so the final grades are 8.84 and 9.00.

## Tests

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic tests/test.cpp -o student_grades_tests
./student_grades_tests
```

The tests cover odd/even/single-value medians, average, copying, self-assignment,
stream input/output, random score bounds, file parsing, malformed input, missing
files and sorting. Run from the repository root.
