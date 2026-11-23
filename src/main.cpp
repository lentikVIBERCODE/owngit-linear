#include "repository.hpp"
#include <iostream>
using Args = std::vector<std::string>;
void run(const Args& args)
{
    if (args == Args{"init"}) {
        if (!fs::create_directory(ROOT)) {
            throw std::runtime_error("Уже создано");
        }
        return;
    }
    auto list = history();
    int count = static_cast<int>(list.size());
    if (args == Args{"status"}) {
        std::cout << (files(".") == latest(count) ? "Чисто" : "Есть изменения") << '\n';
    } else if (args.size() == 2 && args[0] == "commit") {
        commit(count, args[1]);
    } else if (args.size() == 2 && args[0] == "checkout") {
        checkout(count, args[1]);
    } else if (args == Args{"log"}) {
        for (auto& c : list) {
            std::cout << c.id << " " << c.message << '\n';
        }
    } else {
        throw std::runtime_error("Команды: init, status, commit ТЕКСТ, log");
    }
}
int main(int argc, char** argv)
{
    try {
        run({argv + 1, argv + argc});
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
