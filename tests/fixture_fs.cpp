#include "fixture_fs.h"

#include "core/fileio.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

namespace {

void remove_tree(const std::string& path) {
    struct stat st;
    if (lstat(path.c_str(), &st) != 0)
        return;
    if (S_ISDIR(st.st_mode)) {
        std::vector<std::string> entries = tmog::list_dir(path);
        for (size_t i = 0; i < entries.size(); ++i)
            remove_tree(path + "/" + entries[i]);
        rmdir(path.c_str());
    } else {
        unlink(path.c_str());
    }
}

} // namespace

FixtureFS::FixtureFS() {
    char tmpl[] = "/tmp/tmog-test-XXXXXX";
    char* dir = mkdtemp(tmpl);
    root_ = dir ? dir : "/tmp/tmog-test-fallback";
}

FixtureFS::~FixtureFS() {
    if (root_.compare(0, 15, "/tmp/tmog-test-") == 0) // paranoia guard
        remove_tree(root_);
}

void FixtureFS::mkdirs(const std::string& rel_dir) {
    std::string cur = root_;
    size_t pos = 0;
    while (pos < rel_dir.size()) {
        size_t slash = rel_dir.find('/', pos);
        if (slash == std::string::npos)
            slash = rel_dir.size();
        cur += "/" + rel_dir.substr(pos, slash - pos);
        mkdir(cur.c_str(), 0755); // EEXIST is fine
        pos = slash + 1;
    }
}

void FixtureFS::add(const std::string& relpath, const std::string& content) {
    size_t slash = relpath.rfind('/');
    if (slash != std::string::npos)
        mkdirs(relpath.substr(0, slash));
    std::FILE* f = std::fopen((root_ + "/" + relpath).c_str(), "wb");
    if (!f)
        return;
    std::fwrite(content.data(), 1, content.size(), f);
    std::fclose(f);
}

void FixtureFS::add_dir(const std::string& relpath) { mkdirs(relpath); }

void FixtureFS::add_symlink(const std::string& relpath,
                            const std::string& target) {
    size_t slash = relpath.rfind('/');
    if (slash != std::string::npos)
        mkdirs(relpath.substr(0, slash));
    symlink(target.c_str(), (root_ + "/" + relpath).c_str());
}
