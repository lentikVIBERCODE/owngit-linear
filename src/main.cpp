#include <filesystem>
#include <iostream>
#include <string>
namespace fs = std::filesystem;
int main(int argc, char** argv)
{
    if (argc == 2 && std::string(argv[1]) == "init") {
        return fs::create_directory(".owngit") ? 0 : 1;
    }
    std::cout << "owngit init\n";
}
