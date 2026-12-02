#include "repository.hpp"
#include <iostream>
using Args = std::vector<std::string>;
const std::string HELP = "init | status | commit ТЕКСТ | log | search ТЕКСТ | checkout N | export "
                         "txt/bin ПУТЬ | --load txt/bin ПУТЬ";
const HistoryFile& formatOf(const std::string& name)
{
    static TextFile text;
    static BinaryFile binary;
    if (name == "txt") {
        return text;
    }
    if (name == "bin") {
        return binary;
    }
    throw std::runtime_error("Выберите txt или bin");
}
void show(const History& list, const std::string& filter = "")
{
    for (const auto& c : list) {
        if (c.message.find(filter) != std::string::npos) {
            std::cout << c.id << " " << c.date << " " << c.message << '\n';
        }
    }
}
void run(const Args& args)
{
    if (args == Args{"init"}) {
        if (!fs::create_directory(ROOT)) {
            throw std::runtime_error("Уже создано");
        }
        return;
    }
    if (args == Args{"--help"}) {
        std::cout << HELP << '\n';
        return;
    }
    if (args.size() == 3 && args[0] == "--load") {
        return show(formatOf(args[1]).load(args[2]));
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
        show(list);
    } else if (args.size() == 2 && args[0] == "search" && !args[1].empty()) {
        show(list, args[1]);
    } else if (args.size() == 3 && args[0] == "export") {
        formatOf(args[1]).save(args[2], list);
    } else {
        throw std::runtime_error(HELP);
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
