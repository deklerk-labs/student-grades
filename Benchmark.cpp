#include "Benchmark.h"
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

Strategy parseStrategy(const std::string& value) {
    if (value == "1" || value == "copy") return Strategy::Copy;
    if (value == "2" || value == "move") return Strategy::Move;
    if (value == "3" || value == "algorithm") return Strategy::Algorithm;
    throw std::invalid_argument("Strategy must be 1 (copy), 2 (move), or 3 (algorithm).");
}

const char* strategyName(Strategy strategy) {
    switch (strategy) {
        case Strategy::Copy: return "copy";
        case Strategy::Move: return "move";
        case Strategy::Algorithm: return "algorithm";
    }
    return "unknown";
}

double peakResidentMiB() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)))
        return static_cast<double>(counters.PeakWorkingSetSize) / (1024.0 * 1024.0);
#elif defined(__unix__) || defined(__APPLE__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
#if defined(__APPLE__)
        return static_cast<double>(usage.ru_maxrss) / (1024.0 * 1024.0);
#else
        return static_cast<double>(usage.ru_maxrss) / 1024.0;
#endif
    }
#endif
    return -1.0;
}

void Timings::printHeader(std::ostream& out) {
    out << "container,strategy,records,failed,passed,live_records,read_s,sort_s,split_s,write_s,total_s,"
           "peak_before_split_mib,peak_after_split_mib,peak_total_mib\n";
}

void Timings::printCsv(const std::string& container, Strategy strategy, std::ostream& out) const {
    out << container << ',' << strategyName(strategy) << ',' << count << ',' << failed << ',' << passed
        << ',' << liveRecords << ',' << std::fixed << std::setprecision(6) << read << ',' << sort << ','
        << split << ',' << write << ',' << total << ','
        << std::setprecision(3) << peakBeforeSplit << ',' << peakAfterSplit << ',' << peakTotal << '\n';
}

Timings runBenchmark(const std::string& container, const fs::path& input, const fs::path& output,
                     GradeMethod method, Strategy strategy) {
    if (container == "vector") return benchmark<std::vector<Person>>(input, output, method, strategy);
    if (container == "list") return benchmark<std::list<Person>>(input, output, method, strategy);
    if (container == "deque") return benchmark<std::deque<Person>>(input, output, method, strategy);
    throw std::invalid_argument("Container must be vector, list or deque.");
}
