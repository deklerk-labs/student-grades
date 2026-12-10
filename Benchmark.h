#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "StudentIO.h"
#include <algorithm>
#include <chrono>
#include <deque>
#include <iterator>
#include <list>
#include <string>

enum class Strategy { Copy = 1, Move = 2, Algorithm = 3 };
Strategy parseStrategy(const std::string& value);
const char* strategyName(Strategy strategy);
double peakResidentMiB(); // OS process high-water mark, or -1 if unavailable.

struct Timings {
    std::size_t count = 0, failed = 0, passed = 0, liveRecords = 0;
    double read = 0, sort = 0, split = 0, write = 0, total = 0;
    double peakBeforeSplit = 0, peakAfterSplit = 0, peakTotal = 0;
    void printCsv(const std::string& container, Strategy strategy, std::ostream& out) const;
    static void printHeader(std::ostream& out);
};

inline bool failedGrade(const Person& student) noexcept { return student.finalGrade() < 5.0; }

template<typename Container>
void sortStudents(Container& students) {
    std::sort(students.begin(), students.end(), byName);
}

inline void sortStudents(std::list<Person>& students) {
    students.sort(byName);
}

// Strategy 1: retain every original student and copy each into exactly one
// of two new containers of the same type.
template<typename Container>
std::pair<Container, Container> splitCopy(const Container& students) {
    Container failed, passed;
    if constexpr (std::is_same_v<Container, std::vector<Person>>) {
        const auto n = static_cast<std::size_t>(std::count_if(students.begin(), students.end(), failedGrade));
        failed.reserve(n);
        passed.reserve(students.size() - n);
    }
    for (const auto& student : students) {
        if (failedGrade(student)) failed.push_back(student);
        else passed.push_back(student);
    }
    return {std::move(failed), std::move(passed)};
}

// Strategy 2: one new failed container; compact passed records in place.
// An erase per vector/deque element would repeatedly shift a suffix and can
// become quadratic. Instead, move each survivor at most once and erase once.
template<typename Container>
Container splitMove(Container& students) {
    Container failed;
    if constexpr (std::is_same_v<Container, std::vector<Person>>)
        failed.reserve(static_cast<std::size_t>(std::count_if(students.begin(), students.end(), failedGrade)));
    auto keep = students.begin();
    for (auto it = students.begin(); it != students.end(); ++it) {
        if (failedGrade(*it)) failed.push_back(std::move(*it));
        else {
            if (keep != it) *keep = std::move(*it);
            ++keep;
        }
    }
    students.erase(keep, students.end());
    students.shrink_to_fit(); // Nonbinding capacity-release request, included in timing.
    return failed;
}

// List nodes are transferred without copying Person or allocating new nodes.
inline std::list<Person> splitMove(std::list<Person>& students) {
    std::list<Person> failed;
    for (auto it = students.begin(); it != students.end();) {
        auto current = it++;
        if (failedGrade(*current)) failed.splice(failed.end(), students, current);
    }
    return failed;
}

// Algorithm variant of strategy 2: stable_partition maintains sorted
// order within both groups; move the failed suffix once.
template<typename Container>
Container splitAlgorithm(Container& students) {
    Container failed;
    const auto middle = std::stable_partition(students.begin(), students.end(),
                                              [](const Person& s) { return !failedGrade(s); });
    reserveIfSupported(failed, static_cast<std::size_t>(std::distance(middle, students.end())));
    std::move(middle, students.end(), std::back_inserter(failed));
    students.erase(middle, students.end());
    students.shrink_to_fit();
    return failed;
}

// Algorithm variant for list: find whole runs using standard algorithms,
// then splice the failed runs. Stable ordering and node ownership are retained.
inline std::list<Person> splitAlgorithm(std::list<Person>& students) {
    std::list<Person> failed;
    auto first = std::find_if(students.begin(), students.end(), failedGrade);
    while (first != students.end()) {
        auto last = std::find_if_not(first, students.end(), failedGrade);
        failed.splice(failed.end(), students, first, last);
        first = std::find_if(last, students.end(), failedGrade);
    }
    return failed;
}

template<typename Container>
Timings benchmark(const fs::path& input, const fs::path& output, GradeMethod method, Strategy strategy) {
    fs::create_directories(output);
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto students = readStudents<Container>(input, method, datasetSize(input));
    const auto afterRead = Clock::now();
    const auto count = students.size();
    sortStudents(students);
    auto peakBefore = peakResidentMiB();
    const auto afterSort = Clock::now();

    Container failed, copiedPassed;
    if (strategy == Strategy::Copy) {
        auto groups = splitCopy(students);
        failed = std::move(groups.first);
        copiedPassed = std::move(groups.second);
    } else if (strategy == Strategy::Move) {
        failed = splitMove(students);
    } else {
        failed = splitAlgorithm(students);
    }
    const auto& passed = strategy == Strategy::Copy ? copiedPassed : students;
    const auto afterSplit = Clock::now();
    const auto peakAfter = peakResidentMiB();
    const auto live = students.size() + failed.size() + copiedPassed.size();
    writeStudents(output / "failed.txt", failed, method);
    writeStudents(output / "passed.txt", passed, method);
    const auto afterWrite = Clock::now();
    const auto peakTotal = peakResidentMiB();
    const auto seconds = [](auto a, auto b) {
        return std::chrono::duration<double>(b - a).count();
    };
    return {count, failed.size(), passed.size(), live,
            seconds(start, afterRead), seconds(afterRead, afterSort),
            seconds(afterSort, afterSplit), seconds(afterSplit, afterWrite),
            seconds(start, afterWrite), peakBefore, peakAfter, peakTotal};
}

Timings runBenchmark(const std::string& container, const fs::path& input, const fs::path& output,
                     GradeMethod method, Strategy strategy);

#endif
