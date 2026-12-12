#include "repository.hpp"
#include <iostream>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>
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
    constexpr std::size_t FILE_COMMAND_SIZE = 3;
    spdlog::info("Команда {}", args.at(0));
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
    if (args.size() == FILE_COMMAND_SIZE && args[0] == "--load") {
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
    } else if (args.size() == FILE_COMMAND_SIZE && args[0] == "export") {
        formatOf(args[1]).save(args[2], list);
    } else {
        throw std::runtime_error(HELP);
    }
}
std::string ask(const std::string& prompt)
{
    std::cout << prompt << " > ";
    std::string value;
    if (!std::getline(std::cin, value)) {
        return "0";
    }
    return value;
}
/// Меню вызывает те же команды, что и прямой запуск.
void menu()
{
    while (std::cin) {
        auto group = ask("1 Репозиторий  2 История  0 Выход");
        if (group == "0") {
            return;
        }
        if (group != "1" && group != "2") {
            std::cout << "Введите 0, 1 или 2\n";
            continue;
        }
        Args commands = group == "1" ? Args{"init", "status", "commit"}
                                     : Args{"log", "search", "checkout", "export", "--load"};
        while (std::cin) {
            for (size_t i = 0; i < commands.size(); ++i) {
                std::cout << i + 1 << " " << commands[i] << "  ";
            }
            auto choice = ask("0 Назад");
            if (choice == "0") {
                break;
            }
            if (choice.size() != 1 || choice[0] < '1'
                || choice[0] > '0' + static_cast<int>(commands.size())) {
                std::cout << "Неверный пункт\n";
                continue;
            }
            auto cmd = commands[choice[0] - '1'];
            Args args{cmd};
            if (cmd == "commit" || cmd == "search") {
                args.push_back(ask("Текст"));
            }
            if (cmd == "checkout") {
                args.push_back(ask("Номер"));
            }
            if (cmd == "export" || cmd == "--load") {
                args = {cmd, ask("txt или bin"), ask("Путь")};
            }
            if (!std::cin) {
                return;
            }
            try {
                run(args);
            } catch (const std::exception& e) {
                spdlog::error("{}", e.what());
            }
        }
    }
}
int main(int argc, char** argv)
{
    try {
        Args args{argv + 1, argv + argc};
        std::string level = "warn";
        if (args.size() >= 2 && args.front() == "--level") {
            level = args[1];
            args.erase(args.begin(), args.begin() + 2);
            if (level != "debug" && level != "info" && level != "warn" && level != "error") {
                throw std::runtime_error("Неизвестный уровень");
            }
        }
        if (!args.empty() && args.front() == "--file-log") {
            if (!fs::is_directory(ROOT)) {
                throw std::runtime_error("Сначала выполните init");
            }
            spdlog::set_default_logger(spdlog::basic_logger_mt("events", ".owngit/events.log"));
            args.erase(args.begin());
        }
        spdlog::set_level(spdlog::level::from_str(level));
        if (args.empty()) {
            menu();
        } else {
            run(args);
        }
    } catch (const std::exception& e) {
        spdlog::error("{}", e.what());
        return 1;
    }
}
