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
            if (argc != 6 && argc != 7)
                throw std::invalid_argument("Usage: student_grades bench <vector|list|deque> <1|2|3> <input> <output-directory> [avg|median]");
            const std::string container = argv[2];
            const auto strategy = parseStrategy(argv[3]);
            const auto method = argc == 7 ? parseMethod(argv[6]) : GradeMethod::Average;
            runBenchmark(container, argv[4], argv[5], method, strategy).printCsv(container, strategy, std::cout);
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
        std::cout << "1 - Manual entry, 2 - Random grades, 3 - Read Students.txt, "
                     "4 - Benchmark strategies, 5 - Generate datasets: ";
        if (!(std::cin >> mode) || (mode < 1 || mode > 5)) {
            std::cerr << "Invalid input mode.\n";
            return 1;
        }
        if (mode == 4) {
            int containerChoice, strategyChoice, gradeChoice;
            std::string input, output;
            std::cout << "Container (1 - vector, 2 - list, 3 - deque): ";
            if (!(std::cin >> containerChoice) || containerChoice < 1 || containerChoice > 3)
                throw std::invalid_argument("Invalid container choice.");
            const std::string container = containerChoice == 1 ? "vector" : containerChoice == 2 ? "list" : "deque";
            std::cout << "Strategy (1 - copy to two new containers, 2 - move failed only, "
                         "3 - STL algorithm variant of strategy 2): ";
            if (!(std::cin >> strategyChoice)) throw std::invalid_argument("Invalid strategy.");
            auto strategy = parseStrategy(std::to_string(strategyChoice));
            std::cout << "Grade (1 - average, 2 - median): ";
            if (!(std::cin >> gradeChoice) || (gradeChoice != 1 && gradeChoice != 2))
                throw std::invalid_argument("Invalid grade choice.");
            std::cout << "Input filename: ";
            if (!std::getline(std::cin >> std::ws, input) || input.empty())
                throw std::invalid_argument("Input filename is required.");
            std::cout << "Output directory: ";
            if (!std::getline(std::cin >> std::ws, output) || output.empty())
                throw std::invalid_argument("Output directory is required.");
            auto method = gradeChoice == 1 ? GradeMethod::Average : GradeMethod::Median;
            auto result = runBenchmark(container, input, output, method, strategy);
            Timings::printHeader(std::cout);
            result.printCsv(container, strategy, std::cout);
            return 0;
        }
        if (mode == 5) {
            std::string output;
            std::cout << "Dataset directory: ";
            if (!std::getline(std::cin >> std::ws, output) || output.empty())
                throw std::invalid_argument("Dataset directory required.");
            generateDatasets(output);
            return 0;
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
