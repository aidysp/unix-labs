#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <unordered_map>
#include <string>
#include <iomanip>
#include <sstream>
#include <sys/stat.h> 
#include <openssl/evp.h> 

namespace fs = std::filesystem;

std::string calculate_sha1(const fs::path& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл: " + filepath.string());
    }

    EVP_MD_CTX* mdctx = EVP_MD_CTX_new();
    if (!mdctx) {
        throw std::runtime_error("Ошибка инициализации EVP_MD_CTX");
    }

    if (EVP_DigestInit_ex(mdctx, EVP_sha1(), nullptr) != 1) {
        EVP_MD_CTX_free(mdctx);
        throw std::runtime_error("Ошибка EVP_DigestInit_ex");
    }

    char buffer[8192]; 
    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        if (EVP_DigestUpdate(mdctx, buffer, file.gcount()) != 1) {
            EVP_MD_CTX_free(mdctx);
            throw std::runtime_error("Ошибка EVP_DigestUpdate");
        }
    }

    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len = 0;
    if (EVP_DigestFinal_ex(mdctx, hash, &hash_len) != 1) {
        EVP_MD_CTX_free(mdctx);
        throw std::runtime_error("Ошибка EVP_DigestFinal_ex");
    }
    EVP_MD_CTX_free(mdctx);

    std::ostringstream oss;
    for (unsigned int i = 0; i < hash_len; ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return oss.str();
}

bool is_same_inode(const fs::path& p1, const fs::path& p2) {
    struct stat s1, s2;
    if (stat(p1.c_str(), &s1) != 0 || stat(p2.c_str(), &s2) != 0) {
        return false;
    }
    return (s1.st_dev == s2.st_dev) && (s1.st_ino == s2.st_ino);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Использование: " << argv[0] << " <путь_к_каталогу>\n";
        return 1;
    }

    fs::path target_dir(argv[1]);
    if (!fs::exists(target_dir) || !fs::is_directory(target_dir)) {
        std::cerr << "Ошибка: указанный путь не существует или не является каталогом.\n";
        return 1;
    }

    std::unordered_map<uintmax_t, std::vector<fs::path>> files_by_size;

    for (const auto& entry : fs::recursive_directory_iterator(target_dir, fs::directory_options::skip_permission_denied)) {
        if (!entry.is_symlink() && entry.is_regular_file()) {
            files_by_size[entry.file_size()].push_back(entry.path());
        }
    }

    for (const auto& [size, paths] : files_by_size) {
        if (paths.size() < 2) continue;

        std::unordered_map<std::string, fs::path> hash_map;

        for (const auto& current_path : paths) {
            try {
                std::string hash = calculate_sha1(current_path);

                auto it = hash_map.find(hash);
                if (it == hash_map.end()) {
                    hash_map[hash] = current_path;
                } else {
                    const fs::path& original_path = it->second;

                    if (is_same_inode(original_path, current_path)) {
                        std::cout << "[ПРОПУСК] Уже жесткая ссылка: " << current_path << "\n";
                        continue;
                    }

                    fs::path temp_link = current_path;
                    temp_link += ".tmp_hardlink";

                    fs::create_hard_link(original_path, temp_link);
                    fs::rename(temp_link, current_path);

                    std::cout << "[ЗАМЕНЕНО] " << current_path << " -> " << original_path << "\n";
                }
            } catch (const std::exception& e) {
                std::cerr << "Ошибка при обработке " << current_path << ": " << e.what() << "\n";
            }
        }
    }

    return 0;
}

