#include "Benchmark.h"

void Timings::printCsv(const std::string& container, std::ostream& out) const {
    out << container << ',' << count << ',' << failed << ',' << passed << ','
        << std::fixed << std::setprecision(6) << read << ',' << sort << ','
        << split << ',' << write << ',' << total << '\n';
}
