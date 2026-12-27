#include "model.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace pulse;
namespace fs = std::filesystem;
namespace {
double number(const std::string& s) {
    std::size_t used = 0;
    const double x = std::stod(s, &used);
    if (used != s.size() || !std::isfinite(x)) {
        throw std::invalid_argument("Invalid number");
    }
    return x;
}

template<class Consume>
int read_csv(const fs::path& path, Consume consume) {
    std::ifstream file(path);
    std::string line;
    if (!std::getline(file, line)) {
        throw std::runtime_error("Cannot open CSV or missing header");
    }
    if (line.compare(0, 3, "\xef\xbb\xbf") == 0) {
        line.erase(0, 3);
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const bool garden = line == "offset,status,sequence,temperature_c,humidity_pct,missing,raw_hex";
    if (!garden && line != "sequence,temperature_c,humidity_pct") {
        throw std::runtime_error("Expected FrameGarden CSV or sequence,temperature_c,humidity_pct");
    }
    int row = 1, count = 0;
    while (std::getline(file, line)) {
        ++row;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (row > 200001) throw std::runtime_error("Limit: 200000 records");
        std::istringstream in(line);
        std::vector<std::string> fields;
        for (std::string part; std::getline(in, part, ',');) {
            fields.push_back(part);
        }
        if (fields.size() != (garden ? 7u : 3u) || line.back() == ',') {
            throw std::runtime_error("Wrong column count at line " + std::to_string(row));
        }
        if (garden) {
            const auto& status = fields[1];
            if (status == "crc_error" || status == "duplicate") continue;
            if (status != "ok" && status != "gap" && status != "discontinuity") {
                throw std::runtime_error("Unknown status on line " + std::to_string(row));
            }
        }
        const int start = garden ? 2 : 0;
        try {
            const auto id = number(fields[start]);
            Reading p{number(fields[start + 1]), number(fields[start + 2])};
            if (std::trunc(id) != id || id < 0 || id > 4294967295. ||
                std::abs(p.temperature) > 1000 || std::abs(p.humidity) > 1000) {
                throw std::invalid_argument("Range");
            }
            consume(static_cast<unsigned>(id), p);
        } catch (const std::exception&) {
            throw std::runtime_error("Invalid reading on line " + std::to_string(row));
        }
        ++count;
    }
    if (file.bad() || !count) throw std::runtime_error("No usable data or read failure");
    return count;
}
}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
#else
int main(int argc, char** argv) {
#endif
    if (argc < 3 || argc > 4) {
        std::cerr << "pulse normal.csv observed.csv [threshold]\n";
        return 2;
    }
    try {
        const double limit = argc == 4 ? number(fs::path(argv[3]).u8string()) : 3;
        if (limit <= 0) throw std::invalid_argument("Threshold must be positive");
        Trainer trainer;
        const int trained = read_csv(argv[1], [&](unsigned, Reading p) { trainer.add(p); });
        const Model model = trainer.fit();
        int alerts = 0;
        std::ostringstream report;
        report << "sequence,temperature_c,humidity_pct,along,across,score,status\n";
        report << std::fixed << std::setprecision(4);
        const int tested = read_csv(argv[2], [&](unsigned id, Reading p) {
            const auto result = model.predict(p);
            const bool alert = result.score() >= limit;
            alerts += alert;
            const char* status = "ok";
            if (alert) status = result.along > result.across ? "extreme" : "mismatch";
            report << id << ',' << p.temperature << ',' << p.humidity << ',' << result.along
                   << ',' << result.across << ',' << result.score() << ',' << status << '\n';
        });
        std::cout << report.str() << std::flush;
        if (!std::cout) throw std::runtime_error("Cannot write result");
        std::cerr << "train=" << trained << " correlation=" << model.correlation
                  << " observed=" << tested << " alerts=" << alerts << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
