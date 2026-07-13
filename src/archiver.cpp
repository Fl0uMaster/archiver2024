#include "advanced_streams.h"
#include "huffman_algorithm.h"
#include "trie.h"

#include <algorithm>
#include <bitset>
#include <fstream>
#include <iostream>
#include <map>
#include <vector>

#define ERROR(message)                     \
    {                                      \
        std::cout << message << std::endl; \
        return 111;                        \
    }

const u_int16_t FILENAME_END = 256;
const u_int16_t ONE_MORE_FILE = 257;
const u_int16_t ARCHIVE_END = 258;
const int ALPHABET_BITS = 9;
const int BINARY_BASE = 2;

bool IsCorrect(const std::string& archive_path) {
    std::map<char, bool> taboo;
    taboo[':'] = true;
    taboo['*'] = true;
    taboo['?'] = true;
    taboo['<'] = true;
    taboo['>'] = true;
    taboo['|'] = true;

    for (auto element : archive_path) {
        if (taboo[element]) {
            return false;
        }
    }
    return true;
}

bool ValidFile(const std::string& file_name) {
    std::ifstream opening(file_name);
    bool is_good = opening.good();
    opening.close();
    return is_good;
}

bool CanonicalComparator(const std::pair<uint16_t, size_t>& a, const std::pair<uint16_t, size_t>& b) {
    return a.second < b.second;
}

std::string GetNameFromPath(const std::string& path) {
    std::string name;
    for (size_t i = path.size() - 1; i >= 0; --i) {
        if (path[i] == '/') {
            break;
        }
        name.push_back(path[i]);  // имя реверснуто, т.к. идем с конца
    }
    reverse(name.begin(), name.end());  // давайте исправим это!
    return name;
}

std::string ToBinaryString(int a, size_t bits_count) {
    std::string tmp;
    for (int i = static_cast<int>(bits_count) - 1; i >= 0; i--) {
        if ((a >> i) & 1) {
            tmp.push_back('1');
        } else {
            tmp.push_back('0');
        }
    }
    return tmp;
}

std::map<uint16_t, std::string> PreContentWrite(const std::map<uint16_t, std::string>& codes,
                                                AdvancedOutputStream& out) {

    std::vector<std::pair<uint16_t, size_t>> canonical_order;

    for (auto& [symbol, symbol_hcode] : codes) {
        canonical_order.push_back({symbol, symbol_hcode.size()});
    }

    std::sort(canonical_order.begin(), canonical_order.end(), CanonicalComparator);

    std::map<uint16_t, std::string> canonical_codes;
    int current_code = 0;

    size_t previous = canonical_order[0].second;

    const size_t max_length = canonical_order.back().second;
    std::vector<int> lengths_count(max_length, 0);

    for (size_t i = 0; i < canonical_order.size(); i++) {

        lengths_count[canonical_order[i].second - 1]++;

        current_code <<= (static_cast<int>(canonical_order[i].second - previous));
        std::string new_code = ToBinaryString(current_code, canonical_order[i].second);
        canonical_codes[canonical_order[i].first] = new_code;

        previous = canonical_order[i].second;
        current_code++;
    }

    out.WriteNumberLE(static_cast<int>(canonical_order.size()), ALPHABET_BITS);  // кол-во всех символов
    for (const auto& [symbol, symbol_hcode] : canonical_order) {
        out.WriteNumberLE(static_cast<int>(symbol),
                          ALPHABET_BITS);  // выводим каждый символ в порядке возрастания длин кодов
    }

    for (size_t length = 0; length < max_length; length++) {
        out.WriteNumberLE(static_cast<int>(lengths_count[length]),
                          ALPHABET_BITS);  // выводим кол-во символов с данной длиной+1
    }

    return canonical_codes;
}

void WriteSymbolCode(const std::string& symbol_code, AdvancedOutputStream& out) {
    std::string tmp = symbol_code;
    reverse(tmp.begin(), tmp.end());
    out.WriteNumberLE(stoi(tmp, nullptr, BINARY_BASE), symbol_code.size());
}

void ArchiveWrite(AdvancedOutputStream& archive_out, const std::string& file_name, AdvancedInputStream& file_in,
                  bool is_last) {

    const auto codes = Prepare(file_name, std::vector<uint16_t>({FILENAME_END, ONE_MORE_FILE, ARCHIVE_END}),
                               file_in);  // reading 1st time (to cypher)
    auto canonical_codes = PreContentWrite(codes, archive_out);

    for (size_t i = 0; i < file_name.size(); i++) {  // пишем имя файла
        WriteSymbolCode(canonical_codes[static_cast<uint16_t>(file_name[i])], archive_out);
    }

    WriteSymbolCode(canonical_codes[FILENAME_END], archive_out);  // пишем символ конца имени файла

    file_in.MoveToTheStart();
    char c = 0;
    while (file_in.ReadChar(c)) {
        WriteSymbolCode(canonical_codes[static_cast<uint16_t>(c)],
                        archive_out);  // пишем закодированное содержимое файла
    }

    if (is_last) {
        WriteSymbolCode(canonical_codes[ARCHIVE_END], archive_out);  // если файл последний то пишем символ конца архива
    } else {
        WriteSymbolCode(canonical_codes[ONE_MORE_FILE], archive_out);  // если нет, то пишем символ нового файла
    }
}

bool Dearchive(AdvancedInputStream& archive_in) {
    uint16_t symbols_count = archive_in.ReadNumber(ALPHABET_BITS);  // считываем кол-во всех символов в файле
    std::vector<uint16_t> symbols(symbols_count);

    for (uint16_t i = 0; i < symbols_count; i++) {
        symbols[i] = archive_in.ReadNumber(ALPHABET_BITS);  // считываем каждый символ который был в исходном файле
    }

    std::vector<std::pair<uint16_t, size_t>> canonical_order;

    for (size_t i = 0; static_cast<uint16_t>(canonical_order.size()) < symbols_count;
         i++) {  // восстанавливаем канонический порядок символов
        uint16_t ith_length_count = archive_in.ReadNumber(ALPHABET_BITS);

        for (uint16_t j = 0; j < ith_length_count; j++) {

            size_t another_symbol_index = canonical_order.size();

            if (another_symbol_index > symbols.size()) {  // такого быть не могло изначально, возвращаем ошибку
                throw std::runtime_error("Failed to dearchive. Make sure that the file is valid.");
            }

            uint16_t relevant_symbol =
                symbols[another_symbol_index];  // взяли очередной сл. символ и сопоставили ему длину кода
            canonical_order.push_back({relevant_symbol, i + 1});
        }
    }

    if (static_cast<uint16_t>(canonical_order.size()) !=
        symbols_count) {  // всё должно обязательно совпать - иначе файл некорректен
        throw std::runtime_error("Failed to dearchive. Make sure that the file is valid.");
    }

    int current_code = 0;
    size_t previous = canonical_order[0].second;

    const size_t max_length = canonical_order.back().second;
    std::vector<int> lengths_count(max_length, 0);

    std::vector<std::pair<uint16_t, std::string>> codes;

    for (size_t i = 0; i < canonical_order.size();
         i++) {  // восстанавливаем канонические коды символов, зная их порядок и длины

        lengths_count[canonical_order[i].second - 1]++;

        current_code <<= static_cast<int>(canonical_order[i].second - previous);
        std::string new_code = ToBinaryString(current_code, canonical_order[i].second);
        codes.push_back(
            {canonical_order[i].first, new_code});  // добавили в вектор очередной символ и соотв. ему канонический код

        previous = canonical_order[i].second;
        current_code++;
    }

    Trie trie = Trie();  // создаём бор, он пригодится нам для расшифровки содержимого

    for (const auto& [symbol, code] : codes) {  // добавили очередной код в созданный ранее бор
        trie.InsertCode(symbol, code);
    }

    trie.TrieTraversalInitalize();  // инициализировали вершину для спуска по бору

    std::string file_name;
    bool found_filename_end = false;

    while (!found_filename_end) {

        try {
            uint8_t another_bit = archive_in.ReadBit();

            const char element =
                static_cast<char>('0' + static_cast<char>(another_bit));  // преобразуем бит в char для работы с бором

            if (trie.MoveTraversalVertex(element)) {
                uint16_t symbol = trie.GetTerminalVertexSymbol();
                trie.ResetTraversalVertex();

                if (symbol == FILENAME_END) {  // если нашли символ конца имени файла, выходим из цикла
                    found_filename_end = true;
                } else {
                    file_name.push_back(static_cast<char>(symbol));
                }
            }

        } catch (const std::exception& e) {
            throw std::runtime_error(e.what());
        }
    }

    std::cout << "got new file: '" << file_name << "'" << std::endl;

    std::ofstream output(
        file_name, std::ios::binary);  // из предыдущего цикла мы получили файлнейм, создаём нужный файл с данным именем
    AdvancedOutputStream file_out(output);

    bool found_one_more_file = false;
    bool found_archive_end = false;

    while (!found_one_more_file && !found_archive_end) {

        try {
            uint8_t another_bit = archive_in.ReadBit();
            const char element =
                static_cast<char>('0' + static_cast<char>(another_bit));  // преобразуем бит в char для работы с бором

            if (trie.MoveTraversalVertex(element)) {  // дошли до терминальной
                uint16_t symbol = trie.GetTerminalVertexSymbol();  // получаем значение соответсвующего символа
                                                                   // в терминальной вершине т.е. расшифровали код
                trie.ResetTraversalVertex();  // ресетаем и начинаем идти заново от корня

                if (symbol == ONE_MORE_FILE) {
                    found_one_more_file = true;
                } else if (symbol == ARCHIVE_END) {
                    found_archive_end = true;
                } else if (symbol == FILENAME_END) {  // если снова нашли файлнейм, значит то-то не так....
                    throw std::runtime_error("Failed to dearchive. Make sure that the file is valid.");
                } else {
                    file_out.WriteChar(static_cast<char>(symbol));  // расшифровываем содержимое архива и пишем в файл
                }
            }

        } catch (const std::exception& e) {
            throw std::runtime_error(e.what());
        }
    }

    file_out.CloseStream();
    output.close();

    return found_archive_end;
}

int main(int argc, char** argv) {
    if (argc == 1) {
        std::cout << "Enter some arguments. For more information: 'archiver -h'." << std::endl;
        return 0;
    }

    std::string command = std::string(argv[1]);

    if (command == "-c") {

        const int min_args_count = 4;
        if (argc < min_args_count) {
            ERROR("Invalid arguments. Make sure you specified it the proper way.");
        }

        const size_t archive_path_index = 2;
        std::string archive_path = std::string(argv[archive_path_index]);

        if (!IsCorrect(archive_path)) {
            ERROR("Invalid archive name. Please make sure you typed it without ':*?<>|' .");
        }

        for (int file_index = 3; file_index < argc; file_index++) {
            // const std::string magic = "opt/shad/tasks/archiver/tests/data/compress_decompress/";
            const std::string file_path = std::string(argv[file_index]);
            if (!ValidFile(file_path)) {
                ERROR("Error. Couldn't open file '" + file_path + "'  Make sure that the file exists.");
            }
        }

        std::ofstream output(archive_path, std::ios::binary);

        AdvancedOutputStream archive_out(output);

        for (int file_index = 3; file_index < argc; file_index++) {
            // const std::string magic = "opt/shad/tasks/archiver/tests/data/compress_decompress/";
            const std::string file_path = std::string(argv[file_index]);

            const std::string file_name = GetNameFromPath(file_path);

            std::cout << "archiving " << file_name << " ..." << "\n";

            bool is_last = (file_index == argc - 1);

            std::ifstream input(file_path, std::ios::binary);
            AdvancedInputStream file_in(input);

            ArchiveWrite(archive_out, file_name, file_in, is_last);

            input.close();
        }

        archive_out.CloseStream();
        output.close();

    } else if (command == "-d") {

        const size_t archive_path_index = 2;

        const std::string archive_path = std::string(argv[archive_path_index]);

        if (!ValidFile(archive_path)) {
            ERROR("Error. Couldn't open file '" + archive_path + "'.  Make sure that the file exists.");
        }

        std::cout << "dearchiving '" << archive_path << "'..." << std::endl;

        std::ifstream input(archive_path, std::ios::binary);
        AdvancedInputStream in(input);

        try {
            while (!Dearchive(in)) {
                std::cout << "Processing...";
            }
        } catch (std::exception& e) {
            ERROR(std::string(e.what()));
        }

        std::cout << "Archive successfully dearchived!" << std::endl;
        input.close();

    } else if (command == "-h") {

        std::cout << "Archiver commands list: " << std::endl;
        std::cout << "'-c archive_path file1 [file2...]'  -- archives specified files" << std::endl;
        std::cout << "'-d archive_path' -- dearcvhies specified archive" << std::endl;

    } else {
        ERROR("Unknown command. Use 'archiver -h' for command list");
    }

    return 0;
}
