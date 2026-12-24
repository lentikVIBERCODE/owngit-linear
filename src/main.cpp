#include "diff.hpp"
#include "filters.hpp"
#include "huffman.hpp"
#include "inspector.hpp"
#include "integrity.hpp"
#include "restore.hpp"
#include "statistics.hpp"
#include <iostream>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>
using Args = std::vector<std::string>;
const std::string HELP = R"(owngit [--level debug|info|warn|error] [--file-log] КОМАНДА
Без аргументов открывается меню.

  init                 создать хранилище
  status               показать добавленные, изменённые и удалённые файлы
  commit ТЕКСТ         сохранить рабочую папку
  stats                показать объём и число снимков
  verify               проверить целостность истории
  verify --init        создать недостающие суммы для проверенных вручную снимков
  log [--limit N] [--since ГГГГ-ММ-ДД]
                       вывести историю от новых версий к старым
  search ТЕКСТ         найти текст в сообщениях
  show N               показать файлы и описание версии
  diff N M             сравнить две версии
  checkout N           восстановить всю папку из версии N
  compress N АРХИВ     сжать снимок по Хаффману
  decompress АРХИВ ПАПКА  распаковать снимок в новую папку
  restore N ФАЙЛ       восстановить один файл из версии N
  export txt|bin ПУТЬ  сохранить описания версий
  --load txt|bin ПУТЬ  прочитать описания из файла)";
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
    if (args.size() == FILE_COMMAND_SIZE && args[0] == "decompress") {
        decompressSnapshot(args[1], args[2]);
        std::cout << "Файлы извлечены в " << args[2] << '\n';
        return;
    }
    auto list = history();
    int count = static_cast<int>(list.size());
    if (args == Args{"status"}) {
        printStatus(std::cout, count);
    } else if (args.size() == FILE_COMMAND_SIZE && args[0] == "compress") {
        compressSnapshot(version(list, args[1]).id, args[2]);
        std::cout << "Архив создан: " << fs::file_size(args[2]) << " байт\n";
    } else if (args == Args{"stats"}) {
        printStatistics(std::cout, statistics(list));
    } else if (args.size() == 2 && args[0] == "show") {
        printVersion(std::cout, version(list, args[1]));
    } else if (args.size() == FILE_COMMAND_SIZE && args[0] == "diff") {
        printDiff(std::cout, version(list, args[1]).id, version(list, args[2]).id);
    } else if (args.size() == 2 && args[0] == "commit") {
        checkSequence(count);
        if (count && !checkSnapshot(count)) {
            spdlog::warn("У предыдущей версии нет контрольных сумм");
        }
        commit(count, args[1]);
        try {
            saveChecksums(count + 1);
        } catch (const std::exception& e) {
            throw std::runtime_error(
                "Коммит сохранён без контрольных сумм. После проверки выполните verify --init. "
                + std::string(e.what()));
        }
    } else if (args == Args{"verify"} || args == Args{"verify", "--init"}) {
        verifyHistory(std::cout, list, args.size() == 2);
    } else if (args.size() == FILE_COMMAND_SIZE && args[0] == "restore") {
        restoreFile(count, version(list, args[1]).id, args[2]);
        std::cout << "Восстановлен файл " << args[2] << '\n';
    } else if (args.size() == 2 && args[0] == "checkout") {
        checkSequence(count);
        int target = version(list, args[1]).id;
        bool verified = checkSnapshot(target);
        if (count != target) {
            verified = checkSnapshot(count) && verified;
        }
        if (!verified) {
            spdlog::warn("Старый снимок без контрольных сумм");
        }
        checkout(count, args[1]);
    } else if (args[0] == "log") {
        show(filterHistory(list, {args.begin() + 1, args.end()}));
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
        Args commands =
            group == "1"
                ? Args{"init",          "status",  "commit",   "stats",     "verify",
                       "verify --init", "restore", "compress", "decompress"}
                : Args{"log", "search", "checkout", "export", "--load", "show", "diff", "фильтр"};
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
            if (cmd == "compress") {
                args = {cmd, ask("Номер версии"), ask("Новый архив")};
            }
            if (cmd == "decompress") {
                args = {cmd, ask("Архив"), ask("Новая папка")};
            }
            if (cmd == "restore") {
                args = {cmd, ask("Номер версии"), ask("Имя файла")};
            }
            if (cmd == "verify --init") {
                if (ask("Принять снимки без сумм за исходные? (да/нет)") != "да") {
                    continue;
                }
                args = {"verify", "--init"};
            }
            if (cmd == "commit" || cmd == "search") {
                args.push_back(ask("Текст"));
            }
            if (cmd == "diff") {
                args = {cmd, ask("От версии"), ask("До версии")};
            }
            if (cmd == "фильтр") {
                args = {"log"};
                auto date = ask("С даты ГГГГ-ММ-ДД (Enter — все)");
                auto limit = ask("Количество (Enter — все)");
                if (!date.empty()) {
                    args.insert(args.end(), {"--since", date});
                }
                if (!limit.empty()) {
                    args.insert(args.end(), {"--limit", limit});
                }
            }
            if (cmd == "checkout" || cmd == "show") {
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
