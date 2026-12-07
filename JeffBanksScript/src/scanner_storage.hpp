#pragma once
#include "scanner_core.hpp"
#include <filesystem>
#include <optional>
#include <string>

namespace sum3::scan
{
// Creates a NEW SQLite database with the existing scannedrange schema.
// The loader and pre-existing databases are never modified.
// Only v8 databases have atomic, row-boundary checkpoints. Never infer a
// checkpoint from the number of rows in an older or incomplete SQLite file.
struct Checkpoint
{
    Options options{};
    Stats stats{};
    std::string status;
};
std::optional<Checkpoint> readCheckpoint(const std::filesystem::path& file);
Stats resumeDatabase(const std::filesystem::path& existingFile,
                     const Progress& onProgress = {},
                     const std::atomic_bool* cancel = nullptr);

Stats writeDatabase(const Options& options, const std::filesystem::path& newFile,
                    const Progress& onProgress = {},
                    const std::atomic_bool* cancel = nullptr);

// Read-only SQLite online-backup snapshot. Never overwrites existing data.
// Unlike raw file copying, this handles source databases in WAL mode safely.
void saveDatabaseCopy(const std::filesystem::path& source,
                      const std::filesystem::path& destination);

}
