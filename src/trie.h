#pragma once

#include <cstdint>
#include <stdexcept>
#include <map>
#include <string>

class TrieNode {
public:
    explicit TrieNode();

    explicit TrieNode(int frequency, bool is_terminal, uint16_t min_symbol);

    void ConnectVertex(char c, TrieNode* a);

    int GetFrequency() const;

    uint16_t GetMinSymbol() const;

    bool IsTerminal() const;

    friend class Trie;

private:
    std::map<char, TrieNode*> go_;
    bool is_terminal_;
    uint16_t min_symbol_;
    int frequency_;
};

class Trie {
public:
    explicit Trie();

    explicit Trie(TrieNode* trie_root);

    ~Trie();

    void RecursiveNodeDeletion(TrieNode* cur);

    void MakeCodes(TrieNode* cur, std::map<uint16_t, std::string>& symbol_codes, std::string& cur_str);

    void MakeCodes(std::map<uint16_t, std::string>& symbol_codes);

    void InsertCode(const uint16_t& symbol, const std::string& code);

    void TrieTraversalInitalize();

    void ResetTraversalVertex();

    bool MoveTraversalVertex(const char& c);

    uint16_t GetTerminalVertexSymbol();

private:
    TrieNode* trie_root_;
    TrieNode* traversal_vertex_;  // доп вершина для обхода
};
