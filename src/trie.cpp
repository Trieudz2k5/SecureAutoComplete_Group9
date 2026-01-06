#include "trie.hpp"
#include "hashmap.hpp"

#include <memory>
#include <queue>
#include <algorithm>

struct SecureTrie::Node {
    bool is_end = false;
    int freq = 0;

    // children map: char -> Node*
    HashMapChar<Node*> next;

    Node() : next(16) {}
};

SecureTrie::~SecureTrie() = default;

SecureTrie::SecureTrie() {
    root_ = newNode();
}

SecureTrie::Node* SecureTrie::newNode() {
    nodes_.push_back(std::make_unique<Node>());
    return nodes_.back().get();
}

void SecureTrie::insert(const std::string& word, int add_freq) {
    Node* cur = root_;
    for (unsigned char c : word) {
        Node* child = nullptr;

        if (auto p = cur->next.get(c)) {
            child = *p; // get returns Node** because V = Node*
        }

        if (!child) {
            child = newNode();
            cur->next.put(c, child);
        }
        cur = child;
    }

    cur->is_end = true;
    cur->freq += add_freq;
}

bool SecureTrie::contains(const std::string& word) const {
    const Node* n = findNode(word);
    return n && n->is_end;
}

bool SecureTrie::startsWith(const std::string& prefix) const {
    return findNode(prefix) != nullptr;
}

const SecureTrie::Node* SecureTrie::findNode(const std::string& s) const {
    const Node* cur = root_;
    for (unsigned char c : s) {
        const Node* child = nullptr;
        if (auto p = cur->next.get(c)) child = *p;
        if (!child) return nullptr;
        cur = child;
    }
    return cur;
}

SecureTrie::Node* SecureTrie::findNodeMutable(const std::string& s) {
    Node* cur = root_;
    for (unsigned char c : s) {
        Node* child = nullptr;
        if (auto p = cur->next.get(c)) child = *p;
        if (!child) return nullptr;
        cur = child;
    }
    return cur;
}

// Helper item for top-k (min-heap)
struct Cand {
    int freq;
    std::string word;
};

// min-heap comparator: smallest on top
struct CandMinCmp {
    bool operator()(const Cand& a, const Cand& b) const {
        if (a.freq != b.freq) return a.freq > b.freq;  // smaller freq has higher priority in pq
        return a.word < b.word;                        // reverse for stable tie handling
    }
};

std::vector<std::string> SecureTrie::suggest(const std::string& prefix, std::size_t k) const {
    std::vector<std::string> out;
    if (k == 0) return out;

    const Node* start = findNode(prefix);
    if (!start) return out;

    std::priority_queue<Cand, std::vector<Cand>, CandMinCmp> pq;

    // Self-recursive lambda (no need <functional>)
    auto dfs = [&](auto&& self, const Node* node, std::string& s) -> void {
        if (node->is_end) {
            Cand cand{node->freq, s};

            if (pq.size() < k) {
                pq.push(std::move(cand));
            } else {
                const Cand& worst = pq.top();
                bool better = (cand.freq > worst.freq) ||
                              (cand.freq == worst.freq && cand.word < worst.word);

                if (better) {
                    pq.pop();
                    pq.push(std::move(cand));
                }
            }
        }

        //  iterate real children from HashMap
        node->next.forEach([&](unsigned char key, Node* child) {
            s.push_back(static_cast<char>(key));
            self(self, child, s);
            s.pop_back();
        });
    };

    std::string s = prefix;
    dfs(dfs, start, s);

    // heap -> vector sorted best-first
    std::vector<Cand> cands;
    cands.reserve(pq.size());
    while (!pq.empty()) { cands.push_back(pq.top()); pq.pop(); }

    std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) {
        if (a.freq != b.freq) return a.freq > b.freq;
        return a.word < b.word;
    });

    out.reserve(cands.size());
    for (auto& c : cands) out.push_back(c.word);
    return out;
}
