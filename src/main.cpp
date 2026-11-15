#include "history.hpp"
#include <filesystem>
#include <iostream>
#include <string>
namespace fs = std::filesystem;
int main(int argc, char** argv)
{
    if (argc == 2 && std::string(argv[1]) == "init") {
        return fs::create_directory(".owngit") ? 0 : 1;
    }
    if (argc == 3 && std::string(argv[1]) == "log") {
        for (auto& c : TextFile().load(argv[2])) {
            std::cout << c.id << " " << c.message << "\n";
        }
        return 0;
    }
    std::cout << "owngit init\n";
}
