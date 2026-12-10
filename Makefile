CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
SOURCES = Person.cpp StudentIO.cpp Benchmark.cpp
HEADERS = Person.h StudentIO.h Benchmark.h

student_grades: main.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) main.cpp $(SOURCES) -o $@

student_grades_tests: tests/test.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/test.cpp $(SOURCES) -o $@

test: student_grades_tests
	./student_grades_tests

.PHONY: test clean
clean:
	rm -f student_grades student_grades_tests
