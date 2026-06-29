#include "SqliteStore.hpp"
#include <sqlite3.h>
#include <sstream>
#include <random>
#include <iostream>
#include <cstring>

namespace relaykit {

SqliteStore::SqliteStore(std::string_view db_path)
    : db_path_(db_path)
{
}

SqliteStore::~SqliteStore() {
    if (db_) {
        sqlite3_close(db_);
    }
}

std::string_view SqliteStore::name() const {
    return "SqliteStore";
}

void SqliteStore::initialize() {
    int rc = sqlite3_open(db_path_.c_str(), &db_);
    if (rc != SQLITE_OK) {
        throw std::runtime_error("Failed to open SQLite: " + std::string(sqlite3_errmsg(db_)));
    }

    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS relay_messages (
            id          TEXT PRIMARY KEY,
            data        BLOB NOT NULL,
            created_at  TEXT NOT NULL DEFAULT (datetime('now')),
            forwarded   INTEGER NOT NULL DEFAULT 0,
            forwarded_at TEXT,
            retry_count INTEGER NOT NULL DEFAULT 0,
            error_msg   TEXT
        );
        CREATE INDEX IF NOT EXISTS idx_pending ON relay_messages(forwarded, created_at);
    )";

    exec(sql);
}

std::string SqliteStore::store(const Bytes& data) {
    auto id = generate_id();

    std::lock_guard<std::mutex> lock(mutex_);

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO relay_messages (id, data) VALUES (?, ?)";
    sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 2, data.data(), (int)data.size(), SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        std::cerr << "[SqliteStore] store error: " << sqlite3_errmsg(db_) << std::endl;
    }
    sqlite3_finalize(stmt);

    return id;
}

std::vector<PendingMessage> SqliteStore::fetch_pending(size_t max_count) {
    std::lock_guard<std::mutex> lock(mutex_);

    sqlite3_stmt* stmt = nullptr;
    std::string sql = "SELECT id, data FROM relay_messages WHERE forwarded = 0 ORDER BY created_at LIMIT ?";
    sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, (int)max_count);

    std::vector<PendingMessage> result;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        PendingMessage pm;
        pm.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));

        int blob_size = sqlite3_column_bytes(stmt, 1);
        const char* blob = static_cast<const char*>(sqlite3_column_blob(stmt, 1));
        pm.data.assign(blob, blob + blob_size);

        result.push_back(std::move(pm));
    }
    sqlite3_finalize(stmt);

    return result;
}

void SqliteStore::mark_sent(std::string_view msg_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE relay_messages SET forwarded = 1, forwarded_at = datetime('now') WHERE id = ?";
    sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, msg_id.data(), (int)msg_id.size(), SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

void SqliteStore::mark_failed(std::string_view msg_id, std::string_view reason) {
    std::lock_guard<std::mutex> lock(mutex_);

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE relay_messages SET retry_count = retry_count + 1, error_msg = ? WHERE id = ?";
    sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, reason.data(), (int)reason.size(), SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, msg_id.data(), (int)msg_id.size(), SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

size_t SqliteStore::pending_count() const {
    std::lock_guard<std::mutex> lock(mutex_);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM relay_messages WHERE forwarded = 0", -1, &stmt, nullptr);
    sqlite3_step(stmt);
    int count = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);

    return static_cast<size_t>(count);
}

void SqliteStore::exec(const std::string& sql) {
    char* err = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "unknown error";
        sqlite3_free(err);
        throw std::runtime_error("SQLite exec error: " + msg);
    }
}

std::string SqliteStore::generate_id() {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<int> dist(0, 15);

    std::stringstream ss;
    ss << std::hex;
    for (int i = 0; i < 16; ++i) ss << dist(rng);
    return ss.str();
}

} // namespace relaykit
