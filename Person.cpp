#include "Person.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <utility>

Person::Person(std::string name, std::string surname, std::vector<int> homework, int exam)
    : name_(std::move(name)), surname_(std::move(surname)),
      homework_(std::move(homework)), exam_(exam) {
    if (name_.empty() || surname_.empty() || homework_.empty() ||
        exam_ < 1 || exam_ > 10 ||
        std::any_of(homework_.begin(), homework_.end(),
                    [](int value) { return value < 1 || value > 10; }))
        throw std::invalid_argument("Invalid student data.");
    calculate(GradeMethod::Average);
}

Person::Person(const Person& other) = default;
Person& Person::operator=(const Person& other) = default;
Person::~Person() = default;

double Person::grade(GradeMethod method) const {
    if (homework_.empty()) throw std::invalid_argument("At least one homework grade is required.");
    // Integer numerator prevents rounding errors at the exact pass boundary.
    if (method == GradeMethod::Average) {
        const double sum = std::accumulate(homework_.begin(), homework_.end(), 0.0);
        const double n = static_cast<double>(homework_.size());
        return (2.0 * sum + 3.0 * exam_ * n) / (5.0 * n);
    }
    auto sorted = homework_;
    std::sort(sorted.begin(), sorted.end());
    const auto middle = sorted.size() / 2;
    const int twiceMedian = sorted.size() % 2 ? 2 * sorted[middle]
                            : sorted[middle - 1] + sorted[middle];
    return (twiceMedian + 3.0 * exam_) / 5.0;
}

void Person::calculate(GradeMethod method) { final_ = grade(method); }

void Person::randomize(std::mt19937& generator) {
    std::uniform_int_distribution<int> gradeDistribution(1, 10), countDistribution(1, 10);
    homework_.clear();
    const int count = countDistribution(generator);
    for (int i = 0; i < count; ++i) homework_.push_back(gradeDistribution(generator));
    exam_ = gradeDistribution(generator);
    calculate(GradeMethod::Average);
}

bool Person::readName(std::istream& in) { return bool(in >> name_ >> surname_); }

std::istream& operator>>(std::istream& in, Person& person) {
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
    person = std::move(temp);
    return in;
}

std::ostream& operator<<(std::ostream& out, const Person& person) {
    return out << std::left << std::setw(18) << person.name_
               << std::setw(18) << person.surname_
               << std::right << std::setw(18) << std::fixed
               << std::setprecision(2) << person.final_;
}

bool byName(const Person& a, const Person& b) {
    if (a.name() != b.name()) return a.name() < b.name();
    return a.surname() < b.surname();
}
