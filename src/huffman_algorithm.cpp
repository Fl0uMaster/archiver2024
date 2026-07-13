#include "huffman_algorithm.h"
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <vector>

bool TrieNodeComparator::operator()(TrieNode* a, TrieNode* b) {
    if (a->GetFrequency() != b->GetFrequency()) {
        return a->GetFrequency() > b->GetFrequency();
    }

    return a->GetMinSymbol() > b->GetMinSymbol();
}

TrieNode* MergeNodes(TrieNode* a, TrieNode* b) {
    int new_frequency = a->GetFrequency() + b->GetFrequency();

    uint16_t new_min_symbol = std::min(a->GetMinSymbol(), b->GetMinSymbol());
    TrieNode* result = new TrieNode(new_frequency, false, new_min_symbol);

    result->ConnectVertex('0', a);
    result->ConnectVertex('1', b);

    return result;
}

Trie MakeHuffmanTrie(const std::map<uint16_t, int>& frequencies) {  // создаём бор для минимальной кодировки
    std::priority_queue<TrieNode*, std::vector<TrieNode*>, TrieNodeComparator> freak_queue;

    for (const auto& [symbol, frequency] : frequencies) {
        freak_queue.push(new TrieNode(frequency, true, symbol));  // создаём терминальные вершины для бора
    }

    while (freak_queue.size() > 1) {
        TrieNode* min1 = freak_queue.top();
        freak_queue.pop();

        TrieNode* min2 = freak_queue.top();
        freak_queue.pop();

        freak_queue.push(MergeNodes(min1, min2));
    }

    return Trie(freak_queue.top());
}

std::map<uint16_t, std::string> Prepare(const std::string& file_name, const std::vector<uint16_t> extra_characters,
                                        AdvancedInputStream& in) {
    std::map<uint16_t, int> frequencies;

    for (const uint16_t& extra_character : extra_characters) {  // обрабатываем доп символы
        frequencies[extra_character] = 1;
    }

    for (auto& c : file_name) {  // отдельно обрабатываем имя файла
        ++frequencies[static_cast<uint16_t>(c)];
    }

    char c = 0;
    while (in.ReadChar(c)) {  // читаем ровно 1 байт и обрабатываем каждый символ в файле
        ++frequencies[static_cast<uint16_t>(c)];
    }

    Trie trie = MakeHuffmanTrie(frequencies);  // строим искомый бор

    std::map<uint16_t, std::string> codes;
    trie.MakeCodes(codes);  // записываем в мапу коды из данного полученного бора

    std::vector<std::pair<uint16_t, std::string>> symbols(
        codes.begin(), codes.end());  // копируем содержимое мапа в вектор для дальнейшей сортировки

    return codes;
}