#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

enum class GradeMethod { Average, Median };

class Person {
private:
    std::string name_, surname_;
    std::vector<int> homework_;
    int exam_ = 0;
    double final_ = 0.0;

public:
    Person() = default;
    Person(const std::string& name, const std::string& surname,
           const std::vector<int>& homework, int exam)
        : name_(name), surname_(surname), homework_(homework), exam_(exam) {
        if (name_.empty() || surname_.empty() || homework_.empty() ||
            exam_ < 1 || exam_ > 10 ||
            std::any_of(homework_.begin(), homework_.end(),
                        [](int value) { return value < 1 || value > 10; }))
            throw std::invalid_argument("Invalid student data.");
        calculate(GradeMethod::Average);
    }

    // Rule of three: copy constructor, copy assignment, destructor.
    Person(const Person& other)
        : name_(other.name_), surname_(other.surname_), homework_(other.homework_),
          exam_(other.exam_), final_(other.final_) {}

    Person& operator=(const Person& other) {
        if (this != &other) {
            name_ = other.name_;
            surname_ = other.surname_;
            homework_ = other.homework_;
            exam_ = other.exam_;
            final_ = other.final_;
        }
        return *this;
    }

    ~Person() = default;

    double grade(GradeMethod method) const {
        if (homework_.empty())
            throw std::invalid_argument("At least one homework grade is required.");
        double hw = 0.0;
        if (method == GradeMethod::Average) {
            hw = std::accumulate(homework_.begin(), homework_.end(), 0.0) /
                 homework_.size();
        } else {
            auto sorted = homework_;
            std::sort(sorted.begin(), sorted.end());
            const auto middle = sorted.size() / 2;
            hw = sorted.size() % 2 ? sorted[middle]
                : (sorted[middle - 1] + sorted[middle]) / 2.0;
        }
        return 0.4 * hw + 0.6 * exam_;
    }

    void calculate(GradeMethod method) { final_ = grade(method); }

    void randomize(std::mt19937& generator) {
        std::uniform_int_distribution<int> gradeDistribution(1, 10);
        std::uniform_int_distribution<int> countDistribution(1, 10);
        homework_.clear();
        const int count = countDistribution(generator);
        for (int i = 0; i < count; ++i)
            homework_.push_back(gradeDistribution(generator));
        exam_ = gradeDistribution(generator);
        calculate(GradeMethod::Average);
    }

    const std::string& name() const { return name_; }
    const std::string& surname() const { return surname_; }

    bool readName(std::istream& in) { return bool(in >> name_ >> surname_); }

    friend std::istream& operator>>(std::istream& in, Person& person) {
        Person temp;
        if (!(in >> temp.name_ >> temp.surname_)) return in;
        int value;
        while (in >> value && value != 0) {
            if (value < 1 || value > 10) {
                in.setstate(std::ios::failbit);
                return in;
            }
            temp.homework_.push_back(value);
        }
        if (temp.homework_.empty() || !(in >> temp.exam_) ||
            temp.exam_ < 1 || temp.exam_ > 10) {
            in.setstate(std::ios::failbit);
            return in;
        }
        temp.calculate(GradeMethod::Average);
        person = temp;
        return in;
    }

    friend std::ostream& operator<<(std::ostream& out, const Person& person) {
        return out << std::left << std::setw(18) << person.name_
                   << std::setw(18) << person.surname_
                   << std::right << std::setw(18) << std::fixed
                   << std::setprecision(2) << person.final_;
    }
};

bool byName(const Person& a, const Person& b) {
    if (a.name() != b.name()) return a.name() < b.name();
    return a.surname() < b.surname();
}

std::vector<Person> readStudents(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) throw std::runtime_error("Cannot open " + filename);

    std::string line, name, surname, column;
    if (!std::getline(file, line))
        throw std::runtime_error("File is empty: " + filename);
    std::istringstream header(line);
    if (!(header >> name >> surname) || name != "Name" || surname != "Surname")
        throw std::runtime_error("Expected Name and Surname columns.");
    std::vector<std::string> columns;
    while (header >> column) columns.push_back(column);
    if (columns.size() < 2 || columns.back() != "Exam")
        throw std::runtime_error("Expected homework columns followed by Exam.");
    const auto hwCount = columns.size() - 1;
    for (std::size_t i = 0; i < hwCount; ++i) {
        if (columns[i] != "HW" + std::to_string(i + 1))
            throw std::runtime_error("Invalid homework column: " + columns[i]);
    }

    std::vector<Person> students;
    std::size_t lineNumber = 1;
    while (std::getline(file, line)) {
        ++lineNumber;
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        std::istringstream row(line);
        std::vector<int> homework;
        int grade, exam;
        std::string extra;
        bool valid = bool(row >> name >> surname);
        for (std::size_t i = 0; valid && i < hwCount; ++i) {
            if (!(row >> grade) || grade < 1 || grade > 10) valid = false;
            else homework.push_back(grade);
        }
        if (!valid || !(row >> exam) || exam < 1 || exam > 10 || row >> extra)
            throw std::runtime_error("Invalid student record at line " +
                                     std::to_string(lineNumber));
        students.emplace_back(name, surname, homework, exam);
    }
    if (file.bad()) throw std::runtime_error("Error while reading " + filename);
    return students;
}

void printBothGrades(const std::vector<Person>& students) {
    std::cout << std::left << std::setw(18) << "Name"
              << std::setw(18) << "Surname" << std::right << std::setw(14)
              << "Final (Avg.)" << " | " << std::setw(14) << "Final (Med.)"
              << '\n' << std::string(67, '-') << '\n';
    for (const auto& student : students) {
        std::cout << std::left << std::setw(18) << student.name()
                  << std::setw(18) << student.surname()
                  << std::right << std::fixed << std::setprecision(2)
                  << std::setw(14) << student.grade(GradeMethod::Average)
                  << " | " << std::setw(14) << student.grade(GradeMethod::Median)
                  << '\n';
    }
}

#ifndef STUDENT_GRADES_TEST
int main(int argc, char* argv[]) {
    try {
        if (argc > 2) throw std::invalid_argument("Usage: student_grades [file]");
        if (argc == 2) {
            auto students = readStudents(argv[1]);
            std::sort(students.begin(), students.end(), byName);
            printBothGrades(students);
            return 0;
        }
        int mode, methodChoice, count;
        std::cout << "1 - Manual entry, 2 - Random grades, 3 - Read Students.txt: ";
        if (!(std::cin >> mode) || (mode < 1 || mode > 3)) {
            std::cerr << "Invalid input mode.\n";
            return 1;
        }
        if (mode == 3) {
            auto students = readStudents("Students.txt");
            std::sort(students.begin(), students.end(), byName);
            printBothGrades(students);
            return 0;
        }
        std::cout << "1 - Average, 2 - Median: ";
        if (!(std::cin >> methodChoice) || (methodChoice != 1 && methodChoice != 2)) {
            std::cerr << "Invalid calculation method.\n";
            return 1;
        }
        const auto method = methodChoice == 1 ? GradeMethod::Average : GradeMethod::Median;
        std::cout << "Number of students: ";
        if (!(std::cin >> count) || count <= 0) {
            std::cerr << "Enter a positive number of students.\n";
            return 1;
        }
        std::mt19937 generator(std::random_device{}());
        std::vector<Person> students;
        for (int i = 0; i < count; ++i) {
            Person student;
            std::cout << "Student " << i + 1 << " (name surname): ";
            if (mode == 1) {
                std::cout << "Enter name, surname, any number of homework grades, "
                             "0 to finish homework, then the exam grade: ";
                if (!(std::cin >> student)) {
                    std::cerr << "Invalid student data.\n";
                    return 1;
                }
            } else {
                if (!student.readName(std::cin)) {
                    std::cerr << "Invalid student name.\n";
                    return 1;
                }
                student.randomize(generator);
            }
            student.calculate(method);
            students.push_back(student);
        }
        std::sort(students.begin(), students.end(), byName);
        std::cout << std::left << std::setw(18) << "Name"
                  << std::setw(18) << "Surname" << std::right << std::setw(18)
                  << (methodChoice == 1 ? "Final_Point(Aver.)" : "Final_Point(Med.)")
                  << '\n' << std::string(54, '-') << '\n';
        for (const auto& student : students) std::cout << student << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
#endif
