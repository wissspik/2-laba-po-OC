#include <iostream>
#include <filesystem>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;

uint64_t getHash(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);

    if (!file)
        throw std::runtime_error("Cannot open file");

    uint64_t hash = 14695981039346656037ULL;
    char byte;

    while (file.get(byte)) {
        hash ^= static_cast<unsigned char>(byte);
        hash *= 1099511628211ULL;
    }

    if (file.bad() || !file.eof())
        throw std::runtime_error("Cannot read file");

    return hash;
}

int main() {
    fs::path directory = fs::current_path();

    std::unordered_map<uint64_t, std::vector<fs::path>> hashes;

    // Обходим каталог и заполняем мапу
    for (const auto& entry : fs::recursive_directory_iterator(directory)) {
        if (fs::is_regular_file(entry.symlink_status())) {
            uint64_t hash = getHash(entry.path());

            hashes[hash].push_back(entry.path());
        }
    }

    // Заменяем дубликаты жёсткими ссылками
    for (const auto& [hash, paths] : hashes) {
        if (paths.size() < 2)
            continue;

        const fs::path& original = paths[0];

        for (size_t i = 1; i < paths.size(); i++) {
            if (fs::equivalent(original, paths[i]))
                continue;

            fs::path temp = paths[i];
            temp += ".tmp_link";

            fs::create_hard_link(original, temp);
            fs::rename(temp, paths[i]);
        }
    }

    return 0;
}
