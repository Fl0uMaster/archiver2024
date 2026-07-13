#pragma once

#include "advanced_streams.h"
#include "trie.h"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <vector>

struct TrieNodeComparator {
    bool operator()(TrieNode* a, TrieNode* b);
};

TrieNode* MergeNodes(TrieNode* a, TrieNode* b);

Trie MakeHuffmanTrie(const std::map<uint16_t, int>& frequencies);

std::map<uint16_t, std::string> Prepare(const std::string& file_name, const std::vector<uint16_t> extra_characters,
                                        AdvancedInputStream& in);
