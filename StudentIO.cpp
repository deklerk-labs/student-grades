#include "StudentIO.h"
#include <charconv>
#include <sstream>
#include <string_view>

namespace {
bool space(char c) { return c == ' ' || c == '\t' || c == '\r'; }

std::string_view token(std::string_view& line) {
    while (!line.empty() && space(line.front())) line.remove_prefix(1);
    std::size_t length = 0;
    while (length < line.size() && !space(line[length])) ++length;
    auto word = line.substr(0, length);
    line.remove_prefix(length);
    return word;
}

bool parseGrade(std::string_view word, int& value) {
    if (word.empty()) return false;
    const auto result = std::from_chars(word.data(), word.data() + word.size(), value);
    return result.ec == std::errc{} && result.ptr == word.data() + word.size()
           && value >= 1 && value <= 10;
}
}

StudentReader::StudentReader(const fs::path& filename)
    : file_(filename), filename_(filename.string()) {
    if (!file_) throw std::runtime_error("Cannot open " + filename_);
    if (!std::getline(file_, line_)) throw std::runtime_error("File is empty: " + filename_);
    std::istringstream header(line_);
    std::string name, surname, column;
    if (!(header >> name >> surname) || name != "Name" || surname != "Surname")
        throw std::runtime_error("Expected Name and Surname columns.");
    bool hasExam = false;
    while (header >> column) {
        if (column == "Exam") { hasExam = true; break; }
        if (column != "HW" + std::to_string(++homeworkCount_))
            throw std::runtime_error("Invalid homework column: " + column);
    }
    if (!hasExam || homeworkCount_ == 0 || header >> column)
        throw std::runtime_error("Expected homework columns followed by Exam.");
}

bool StudentReader::next(Person& student) {
    while (std::getline(file_, line_)) {
        ++lineNumber_;
        std::string_view remaining(line_);
        const auto name = token(remaining);
        if (name.empty()) continue;
        const auto surname = token(remaining);
        std::vector<int> homework;
        homework.reserve(homeworkCount_);
        int value = 0, exam = 0;
        bool valid = !surname.empty();
        for (std::size_t i = 0; valid && i < homeworkCount_; ++i) {
            valid = parseGrade(token(remaining), value);
            if (valid) homework.push_back(value);
        }
        if (!valid || !parseGrade(token(remaining), exam) || !token(remaining).empty())
            throw std::runtime_error("Invalid student record at line " + std::to_string(lineNumber_));
        student = Person(std::string(name), std::string(surname), std::move(homework), exam);
        return true;
    }
    if (file_.bad()) throw std::runtime_error("Error reading " + filename_);
    return false;
}

void generateDataset(const fs::path& filename, std::size_t count, unsigned seed) {
    std::ofstream out(filename);
    if (!out) throw std::runtime_error("Cannot create " + filename.string());
    std::mt19937 generator(seed);
    std::uniform_int_distribution<int> grade(1, 10);
    out << "Name Surname HW1 HW2 HW3 HW4 HW5 Exam\n";
    for (std::size_t i = 1; i <= count; ++i) {
        out << "Name" << i << " Surname" << i;
        for (int j = 0; j < 6; ++j) out << ' ' << grade(generator);
        out << '\n';
    }
    out.close();
    if (!out) throw std::runtime_error("Error creating " + filename.string());
}

void generateDatasets(const fs::path& directory) {
    fs::create_directories(directory);
    for (std::size_t count : {1000, 10000, 100000, 1000000, 10000000}) {
        generateDataset(directory / ("students" + std::to_string(count) + ".txt"),
                        count, 42);
        std::cout << "Generated " << count << " records.\n";
    }
}

std::size_t datasetSize(const fs::path& input) {
    // An optional size hint for generated filenames.
    const std::string stem = input.stem().string();
    if (stem.rfind("students", 0) != 0 || stem.size() == 8) return 0;
    std::size_t count = 0;
    const auto result = std::from_chars(stem.data()+8, stem.data()+stem.size(), count);
    return result.ec == std::errc{} && result.ptr == stem.data()+stem.size() ? count : 0;
}

GradeMethod parseMethod(const std::string& value) {
    if (value == "avg") return GradeMethod::Average;
    if (value == "median") return GradeMethod::Median;
    throw std::invalid_argument("Grade method must be avg or median.");
}
