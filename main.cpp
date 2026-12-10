#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>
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

    friend std::istream& operator>>(std::istream& in, Person& person) {
        Person temp;
        if (!(in >> temp.name_ >> temp.surname_)) return in;
        std::cout << "Enter 5 homework grades and exam grade (1-10): ";
        for (int i = 0; i < 5; ++i) {
            int value;
            if (!(in >> value) || value < 1 || value > 10) {
                in.setstate(std::ios::failbit);
                return in;
            }
            temp.homework_.push_back(value);
        }
        if (!(in >> temp.exam_) || temp.exam_ < 1 || temp.exam_ > 10) {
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

int main() {
    int count;
    std::cout << "Number of students: ";
    if (!(std::cin >> count) || count <= 0) {
        std::cerr << "Enter a positive number of students.\n";
        return 1;
    }
    std::vector<Person> students;
    for (int i = 0; i < count; ++i) {
        Person student;
        std::cout << "Student " << i + 1 << " (name surname): ";
        if (!(std::cin >> student)) {
            std::cerr << "Invalid student data.\n";
            return 1;
        }
        students.push_back(student);
    }
    std::cout << std::left << std::setw(18) << "Name"
              << std::setw(18) << "Surname" << std::right << std::setw(18)
              << "Final_Point(Aver.)" << '\n' << std::string(54, '-') << '\n';
    for (const auto& student : students) std::cout << student << '\n';
}
