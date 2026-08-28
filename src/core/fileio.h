#ifndef EVILDOJO_TMOG_CORE_FILEIO_H
#define EVILDOJO_TMOG_CORE_FILEIO_H

#include <string>
#include <vector>

namespace tmog {

// Slurp an entire file (procfs-safe: no seeking, no size assumptions).
// Returns false and leaves out empty on any error.
bool read_file(const std::string& path, std::string& out);

// Slurp + strip surrounding whitespace: the shape of every sysfs value.
bool read_file_trim(const std::string& path, std::string& out);

// Whole file as a single number (sysfs style). False on absent/garbage.
bool read_ull_file(const std::string& path, unsigned long long& out);
bool read_ll_file(const std::string& path, long long& out);

// Sorted entry names, "." and ".." excluded; empty vector on error.
std::vector<std::string> list_dir(const std::string& path);

bool path_exists(const std::string& path);

std::string trim(const std::string& s);

} // namespace tmog

#endif
