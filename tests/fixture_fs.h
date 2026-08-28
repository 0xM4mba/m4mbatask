#ifndef TESTS_FIXTURE_FS_H
#define TESTS_FIXTURE_FS_H

#include <string>

// A throwaway directory tree for collectors that read sysfs/procfs layouts.
// Created under /tmp, removed recursively on destruction.
class FixtureFS {
public:
    FixtureFS();
    ~FixtureFS();

    const std::string& root() const { return root_; }

    // Creates parent directories as needed.
    void add(const std::string& relpath, const std::string& content);
    void add_dir(const std::string& relpath);
    void add_symlink(const std::string& relpath, const std::string& target);

private:
    void mkdirs(const std::string& rel_dir);
    std::string root_;
};

#endif
