#include "Benchmark.h"
#include <iostream>
#include <deque>
#include <list>

int main(int argc, char* argv[]) {
    try {
        if (argc >= 2 && std::string(argv[1]) == "generate") {
            if (argc != 3) throw std::invalid_argument("Usage: student_grades generate <directory>");
            generateDatasets(argv[2]);
            return 0;
        }
        if (argc >= 2 && std::string(argv[1]) == "bench") {
            if (argc != 5 && argc != 6)
                throw std::invalid_argument("Usage: student_grades bench <vector|list|deque> <input> <output-directory> [avg|median]");
            const std::string container = argv[2];
            const auto method = argc == 6 ? parseMethod(argv[5]) : GradeMethod::Average;
            Timings result;
            if (container == "vector") result = benchmark<std::vector<Person>>(argv[3], argv[4], method);
            else if (container == "list") result = benchmark<std::list<Person>>(argv[3], argv[4], method);
            else if (container == "deque") result = benchmark<std::deque<Person>>(argv[3], argv[4], method);
            else throw std::invalid_argument("Container must be vector, list or deque.");
            result.printCsv(container, std::cout);
            return 0;
        }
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
