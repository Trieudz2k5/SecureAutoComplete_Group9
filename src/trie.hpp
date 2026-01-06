#pragma once
#include <string>
#include <vector>
#include <memory>

class SecureTrie {
public:
    SecureTrie();
    ~SecureTrie();
    // Insert word. If word already exists, you can choose:
    // - overwrite freq (set mode), or
    // - add freq (accumulate mode). Here: accumulate.
    void insert(const std::string& word, int add_freq = 1);

    bool contains(const std::string& word) const;
    bool startsWith(const std::string& prefix) const;

    // Return up to k suggestions, ranked by freq descending (ties: lexicographic)
    std::vector<std::string> suggest(const std::string& prefix, std::size_t k) const;

private:
    struct Node;
    Node* root_;

    // node pool to avoid manual delete and recursion
    std::vector<std::unique_ptr<Node>> nodes_;

    Node* newNode();

    const Node* findNode(const std::string& s) const;
    Node* findNodeMutable(const std::string& s);

    void dfsCollectTopK(const Node* start,
                        std::string& current,
                        std::size_t k,
                        std::vector<std::string>& out) const;
};
