#pragma once

#include <filesystem>
#include <string>
#include <vector>

struct SerializedGame {
    std::string initialFen;
    std::vector<std::string> moves;
};

class BinarySerializer {
public:
    static void save(const std::filesystem::path& file,
                     const SerializedGame& game);
    static SerializedGame load(const std::filesystem::path& file);
};
