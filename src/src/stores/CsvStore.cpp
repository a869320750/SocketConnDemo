#include "CsvStore.hpp"
#include <sstream>
#include <random>
#include <algorithm>
#include <iostream>
#include <ctime>

namespace relaykit {

CsvStore::CsvStore(std::string_view file_path)
    : file_path_(file_path)
{
}

CsvStore::~CsvStore() {
    if (!entries_.empty()) {
        flush_to_file();
    }
}

std::string_view CsvStore::name() const {
    return "CsvStore";
}

void CsvStore::initialize() {
    // If file exists, load it
    std::ifstream infile(file_path_);
    if (infile.good()) {
        load_from_file();
    }
}

std::string CsvStore::store(const Bytes& data) {
    auto id = generate_id();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        entries_[id] = Entry{data, false, 0, ""};
    }
    return id;
}

std::vector<PendingMessage> CsvStore::fetch_pending(size_t max_count) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<PendingMessage> result;
    for (auto& [id, entry] : entries_) {
        if (!entry.forwarded && result.size() < max_count) {
            result.push_back({id, entry.data});
        }
    }
    return result;
}

void CsvStore::mark_sent(std::string_view msg_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(std::string(msg_id));
    if (it != entries_.end()) {
        it->second.forwarded = true;
    }
}

void CsvStore::mark_failed(std::string_view msg_id, std::string_view reason) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(std::string(msg_id));
    if (it != entries_.end()) {
        it->second.retry_count++;
        it->second.error_msg = std::string(reason);
    }
}

size_t CsvStore::pending_count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::count_if(entries_.begin(), entries_.end(),
        [](const auto& p) { return !p.second.forwarded; });
}

void CsvStore::load_from_file() {
    std::ifstream file(file_path_);
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        // CSV format: id,data_base64,forwarded,retry_count,error_msg
        auto pos1 = line.find(',');
        if (pos1 == std::string::npos) continue;
        auto pos2 = line.find(',', pos1 + 1);
        if (pos2 == std::string::npos) continue;
        auto pos3 = line.find(',', pos2 + 1);
        if (pos3 == std::string::npos) continue;

        std::string id = line.substr(0, pos1);
        bool forwarded = (line[pos2 + 1] == '1');
        // For simplicity, just store metadata; in production you'd decode base64
        entries_[id] = Entry{{}, forwarded, 0, ""};
    }
}

void CsvStore::flush_to_file() {
    std::ofstream file(file_path_, std::ios::app);
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [id, entry] : entries_) {
        file << escape_csv(id) << ","
             << "\"" << id << "\","
             << (entry.forwarded ? "1" : "0") << ","
             << entry.retry_count << ","
             << escape_csv(entry.error_msg) << "\n";
    }
    entries_.clear();
}

std::string CsvStore::escape_csv(const std::string& s) const {
    if (s.find(',') == std::string::npos && s.find('"') == std::string::npos) {
        return s;
    }
    std::string escaped = "\"";
    for (char c : s) {
        if (c == '"') escaped += "\"\"";
        else escaped += c;
    }
    escaped += "\"";
    return escaped;
}

std::string CsvStore::generate_id() {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<int> dist(0, 15);

    std::stringstream ss;
    ss << std::hex;
    for (int i = 0; i < 16; ++i) ss << dist(rng);
    return ss.str();
}

} // namespace relaykit
