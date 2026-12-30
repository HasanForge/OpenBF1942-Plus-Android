// Virtual file system over a mod stack. Same rules as tools/conscript.py Vfs.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "rfa.h"

namespace obf {

class Vfs {
public:
    // Mounts every archive in Mods/<mod>/init.con's addModPath list (first = highest priority).
    void mount_mod(const std::string& game_dir, const std::string& mod);
    // Later mounts override earlier ones; patches (x_001.rfa) override their base archive.
    void mount(const std::string& mod_dir);
    void add(const std::string& path, std::vector<uint8_t> data);  // in-memory file; overrides archives
    bool has(const std::string& path) const;
    std::vector<uint8_t> read(const std::string& path) const;
    size_t size() const { return files_.size() + mem_.size(); }
    static inline std::function<void()> on_read;  // after each file read, of any Vfs (a loading screen); by one thread only
    std::vector<std::string> paths(const std::string& prefix) const;  // keys starting with prefix

    static std::string key(std::string path);  // lower case, '/' separators

private:
    std::unordered_map<std::string, RfaEntry> files_;
    std::unordered_map<std::string, std::vector<uint8_t>> mem_;
};

}  // namespace obf
