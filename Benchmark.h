#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "StudentIO.h"
#include <algorithm>
#include <chrono>
#include <list>
#include <string>

struct Timings {
    std::size_t count = 0, failed = 0, passed = 0;
    double read = 0, sort = 0, split = 0, write = 0, total = 0;
    void printCsv(const std::string& container, std::ostream& out) const;
};

template<typename Container>
void sortStudents(Container& students) {
    std::sort(students.begin(), students.end(), byName);
}

inline void sortStudents(std::list<Person>& students) {
    students.sort(byName); // List has bidirectional iterators, not random access.
}

template<typename Container>
std::pair<Container, Container> splitStudents(Container& students) {
    Container failed, passed;
    // Count once to allow vector to reserve exact capacity, avoiding reallocation.
    if constexpr (std::is_same_v<Container, std::vector<Person>>) {
        const auto n = std::count_if(students.begin(), students.end(),
                                    [](const Person& s) { return s.finalGrade() < 5.0; });
        failed.reserve(static_cast<std::size_t>(n));
        passed.reserve(students.size() - static_cast<std::size_t>(n));
    }
    for (auto& student : students) {
        if (student.finalGrade() < 5.0) failed.push_back(std::move(student));
        else passed.push_back(std::move(student));
    }
    // Clear the original container including its capacity; included in split timing.
    Container{}.swap(students);
    return {std::move(failed), std::move(passed)};
}

template<typename Container>
Timings benchmark(const fs::path& input, const fs::path& output, GradeMethod method) {
    fs::create_directories(output);
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto students = readStudents<Container>(input, method, datasetSize(input));
    const auto afterRead = Clock::now();
    const auto count = students.size();
    sortStudents(students);
    const auto afterSort = Clock::now();
    auto categories = splitStudents(students);
    const auto afterSplit = Clock::now();
    writeStudents(output / "failed.txt", categories.first, method);
    writeStudents(output / "passed.txt", categories.second, method);
    const auto afterWrite = Clock::now();
    const auto seconds = [](auto a, auto b) {
        return std::chrono::duration<double>(b - a).count();
    };
    return {count, categories.first.size(), categories.second.size(),
            seconds(start, afterRead), seconds(afterRead, afterSort),
            seconds(afterSort, afterSplit), seconds(afterSplit, afterWrite),
            seconds(start, afterWrite)};
}
#endif
