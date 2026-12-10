#include "../Benchmark.h"
#include <sstream>
#include <deque>
#include <list>
#include <cassert>
#include <cmath>

bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

template<typename Container>
void testContainer() {
    auto students = readStudents<Container>("Students.txt");
    sortStudents(students);
    assert(students.front().name() == "Name1");
    auto groups = splitStudents(students);
    assert(students.empty() && groups.first.size() == 1 && groups.second.size() == 4);
    assert(groups.first.front().name() == "Name4");
    assert(groups.second.front().name() == "Name1");
}

int main() {
    Person a("Name1", "Surname1", {8, 9, 10, 6, 10}, 9);
    assert(near(a.grade(GradeMethod::Average), 8.84));
    assert(near(a.grade(GradeMethod::Median), 9.0));
    Person b("Even", "Median", {1, 3, 5, 9}, 8);
    assert(near(b.grade(GradeMethod::Median), 6.4));
    Person c("Single", "Grade", {10}, 4);
    assert(near(c.grade(GradeMethod::Median), 6.4));
    Person copied(a);
    Person assigned;
    assigned = b;
    assigned = assigned;
    assert(near(copied.grade(GradeMethod::Average), 8.84));
    assert(near(assigned.grade(GradeMethod::Median), 6.4));
    std::istringstream in("John Smith 1 3 10 0 8");
    Person input;
    assert(in >> input);
    input.calculate(GradeMethod::Median);
    std::ostringstream out;
    out << input;
    assert(out.str().find("6.00") != std::string::npos);
    std::istringstream invalid("John Smith 11 0 8");
    assert(!(invalid >> input));
    std::istringstream empty("John Smith 0 8");
    assert(!(empty >> input));

    std::mt19937 generator(42);
    for (int i = 0; i < 100; ++i) {
        input.randomize(generator);
        const auto avg = input.grade(GradeMethod::Average);
        const auto med = input.grade(GradeMethod::Median);
        assert(avg >= 1.0 && avg <= 10.0 && med >= 1.0 && med <= 10.0);
    }
    auto students = readStudents("Students.txt");
    assert(students.size() == 5);
    std::sort(students.begin(), students.end(), byName);
    assert(students.front().name() == "Name1");
    assert(near(students.front().grade(GradeMethod::Average), 8.84));
    bool missing = false;
    try { readStudents("does-not-exist.txt"); }
    catch (const std::runtime_error&) { missing = true; }
    assert(missing);
    std::vector<Person> boundary{
        Person("Passed", "Boundary", {5}, 5),
        Person("Failed", "Low", {4}, 5),
        Person("Passed", "High", {10}, 9)
    };
    sortStudents(boundary);
    auto groups = splitStudents(boundary);
    assert(boundary.empty() && groups.first.size() == 1 && groups.second.size() == 2);
    assert(groups.second.front().finalGrade() == 5.0);
    testContainer<std::vector<Person>>();
    testContainer<std::list<Person>>();
    testContainer<std::deque<Person>>();
    std::cout << "All tests passed.\n";
}
