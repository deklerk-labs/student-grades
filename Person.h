#ifndef PERSON_H
#define PERSON_H

#include <iosfwd>
#include <random>
#include <string>
#include <vector>

enum class GradeMethod { Average, Median };

class Person {
    std::string name_, surname_;
    std::vector<int> homework_;
    int exam_ = 0;
    double final_ = 0.0;

public:
    Person() = default;
    Person(std::string name, std::string surname, std::vector<int> homework, int exam);
    // Rule of three retained from v0.1; moves avoid costly copies during sorting.
    Person(const Person& other);
    Person& operator=(const Person& other);
    ~Person();
    Person(Person&& other) noexcept = default;
    Person& operator=(Person&& other) noexcept = default;

    double grade(GradeMethod method) const;
    void calculate(GradeMethod method);
    double finalGrade() const noexcept { return final_; }
    const std::string& name() const noexcept { return name_; }
    const std::string& surname() const noexcept { return surname_; }
    void randomize(std::mt19937& generator);
    bool readName(std::istream& in);

    friend std::istream& operator>>(std::istream& in, Person& person);
    friend std::ostream& operator<<(std::ostream& out, const Person& person);
};

bool byName(const Person& a, const Person& b);

#endif
