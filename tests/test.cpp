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
    const auto copy = splitCopy(students);
    assert(students.size() == 5 && copy.first.size() == 1 && copy.second.size() == 4);
    assert(copy.first.front().name() == "Name4" && copy.second.front().name() == "Name1");
    auto moved = students;
    auto failed = splitMove(moved);
    assert(moved.size() == 4 && failed.size() == 1);
    auto withAlgorithms = students;
    auto failedAlgorithms = splitAlgorithm(withAlgorithms);
    assert(withAlgorithms.size() == 4 && failedAlgorithms.size() == 1);
    const auto namesMatch = [](const Container& a, const Container& b) {
        return std::equal(a.begin(), a.end(), b.begin(), b.end(),
                          [](const Person& x, const Person& y) {
            return x.name() == y.name() && x.surname() == y.surname() && near(x.finalGrade(), y.finalGrade());
        });
    };
    assert(namesMatch(copy.first, failed) && namesMatch(copy.second, moved));
    assert(namesMatch(copy.first, failedAlgorithms) && namesMatch(copy.second, withAlgorithms));

    // Edge cases: empty, all failed, all passed, and the exact boundary.
    for (int kind = 0; kind < 3; ++kind) {
        Container edge;
        if (kind) edge.emplace_back("A", "A", std::vector<int>{kind == 1 ? 4 : 5}, 5);
        auto copied = splitCopy(edge);
        auto edgeMove = edge;
        auto edgeAlgo = edge;
        auto failMove = splitMove(edgeMove);
        auto failAlgo = splitAlgorithm(edgeAlgo);
        assert(namesMatch(copied.first, failMove) && namesMatch(copied.second, edgeMove));
        assert(namesMatch(copied.first, failAlgo) && namesMatch(copied.second, edgeAlgo));
        assert(copied.first.size() == (kind == 1 ? 1u : 0u));
        assert(copied.second.size() == (kind == 2 ? 1u : 0u));
    }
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
    auto failedBoundary = splitMove(boundary);
    assert(failedBoundary.size() == 1 && boundary.size() == 2);
    assert(boundary.front().finalGrade() == 5.0);
    testContainer<std::vector<Person>>();
    testContainer<std::list<Person>>();
    testContainer<std::deque<Person>>();
    std::cout << "All tests passed.\n";
}
