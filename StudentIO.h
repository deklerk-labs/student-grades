#ifndef STUDENT_IO_H
#define STUDENT_IO_H

#include "Person.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace fs = std::filesystem;

// Streaming parser: validates a header and one complete record at a time.
class StudentReader {
    std::ifstream file_;
    std::string line_, filename_;
    std::size_t homeworkCount_ = 0, lineNumber_ = 1;
public:
    explicit StudentReader(const fs::path& filename);
    bool next(Person& student);
};

void generateDataset(const fs::path& filename, std::size_t count, unsigned seed);
void generateDatasets(const fs::path& directory);
std::size_t datasetSize(const fs::path& input);
GradeMethod parseMethod(const std::string& value);

// Reserving is available only for vector; the other containers need no reserve.
template<typename Container>
void reserveIfSupported(Container& students, std::size_t count) {
    if constexpr (std::is_same_v<Container, std::vector<Person>>) {
        if (count) students.reserve(count);
    }
}

template<typename Container = std::vector<Person>>
Container readStudents(const fs::path& filename, GradeMethod method = GradeMethod::Average,
                       std::size_t expected = 0) {
    StudentReader reader(filename);
    Container students;
    reserveIfSupported(students, expected);
    Person student;
    while (reader.next(student)) {
        if (method == GradeMethod::Median) student.calculate(method);
        students.push_back(std::move(student));
    }
    if (expected && students.size() != expected)
        throw std::runtime_error("Unexpected record count in " + filename.string());
    return students;
}

template<typename Container>
void printBothGrades(const Container& students) {
    std::cout << std::left << std::setw(18) << "Name"
              << std::setw(18) << "Surname" << std::right << std::setw(14)
              << "Final (Avg.)" << " | " << std::setw(14) << "Final (Med.)"
              << '\n' << std::string(67, '-') << '\n';
    for (const auto& s : students) {
        std::cout << std::left << std::setw(18) << s.name() << std::setw(18) << s.surname()
                  << std::right << std::fixed << std::setprecision(2)
                  << std::setw(14) << s.grade(GradeMethod::Average)
                  << " | " << std::setw(14) << s.grade(GradeMethod::Median) << '\n';
    }
}

template<typename Container>
void writeStudents(const fs::path& filename, const Container& students, GradeMethod method) {
    std::ofstream out(filename);
    if (!out) throw std::runtime_error("Cannot open output file: " + filename.string());
    out << std::left << std::setw(18) << "Name" << std::setw(18) << "Surname"
        << std::right << std::setw(18)
        << (method == GradeMethod::Average ? "Final (Avg.)" : "Final (Med.)") << '\n';
    for (const auto& student : students) out << student << '\n';
    out.close(); // Include flushing and closing the output file in the measured phase.
    if (!out) throw std::runtime_error("Error writing " + filename.string());
}
#endif
