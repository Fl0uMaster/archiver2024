#include "trie.h"

TrieNode::TrieNode() {
    is_terminal_ = false;
}

TrieNode::TrieNode(int frequency, bool is_terminal, uint16_t min_symbol) {
    frequency_ = frequency;
    min_symbol_ = min_symbol;
    is_terminal_ = is_terminal;
}

void TrieNode::ConnectVertex(char c, TrieNode* a) {
    go_[c] = a;
}

int TrieNode::GetFrequency() const {
    return frequency_;
}

uint16_t TrieNode::GetMinSymbol() const {
    return min_symbol_;
}

bool TrieNode::IsTerminal() const {
    return is_terminal_;
}

Trie::Trie() {
    trie_root_ = new TrieNode();
}

Trie::Trie(TrieNode* trie_root) {
    trie_root_ = trie_root;
}

void Trie::RecursiveNodeDeletion(TrieNode* cur) {
    for (auto& [binary_symbol, next_node] : cur->go_) {
        RecursiveNodeDeletion(next_node);
    }
    delete cur;
}

Trie::~Trie() {  // по окочании удаляем все возможные объекты бора во избежание утечек памяти
    RecursiveNodeDeletion(trie_root_);
}

void Trie::MakeCodes(TrieNode* cur, std::map<uint16_t, std::string>& symbol_codes, std::string& cur_str) {
    if (cur->IsTerminal()) {
        symbol_codes[static_cast<uint16_t>(cur->GetMinSymbol())] = cur_str;
        return;
    }

    for (auto& [binary_symbol, next_node] : cur->go_) {
        cur_str.push_back(binary_symbol);

        MakeCodes(next_node, symbol_codes, cur_str);

        cur_str.pop_back();
    }
}

void Trie::MakeCodes(std::map<uint16_t, std::string>& symbol_codes) {
    std::string cur_str;
    MakeCodes(trie_root_, symbol_codes, cur_str);
}

void Trie::InsertCode(const uint16_t& symbol, const std::string& code) {
    traversal_vertex_ = trie_root_;  // начинаем с корня

    for (const auto& element : code) {

        if (traversal_vertex_->go_.find(element) ==
            traversal_vertex_->go_.end()) {  // если мы не нашли нужное ребро в боре, создадим его
            traversal_vertex_->ConnectVertex(element, new TrieNode());
        }
        traversal_vertex_ = traversal_vertex_->go_[element];
    }

    traversal_vertex_->is_terminal_ = true;  // итого, мы пришли в терминальную вершину
    traversal_vertex_->min_symbol_ = symbol;  // поставим в неё соотв. символ
}

void Trie::TrieTraversalInitalize() {
    traversal_vertex_ = trie_root_;
}

void Trie::ResetTraversalVertex() {
    traversal_vertex_ = trie_root_;
}

bool Trie::MoveTraversalVertex(const char& c) {  // пытается "сдвинуть" обходную вершину вниз и если достигает
                                                 // терминальной - возвращает true, иначе - false
    if (traversal_vertex_->go_.find(c) == traversal_vertex_->go_.end()) {
        throw std::runtime_error("Failed to dearchive. Make sure that the file is valid.");
    }

    traversal_vertex_ = traversal_vertex_->go_[c];
    return traversal_vertex_->IsTerminal();
}

uint16_t Trie::GetTerminalVertexSymbol() {
    return traversal_vertex_->GetMinSymbol();
}
