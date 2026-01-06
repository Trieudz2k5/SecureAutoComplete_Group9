#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include "trie.hpp"
#include "hashmap.hpp"  // to access HashMapCharStats

using Clock = std::chrono::steady_clock;

static std::vector<std::pair<std::string,int>> readDictFile(const std::string& path) {
    std::vector<std::pair<std::string,int>> items;
    std::ifstream fin(path);
    if (!fin.is_open()) return items;

    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string word;
        int freq = 1;

        iss >> word;
        if (word.empty()) continue;
        if (!(iss >> freq)) freq = 1;

        items.push_back({word, freq});
    }
    return items;
}

static void loadWordsFromItems(SecureTrie& trie, const std::vector<std::pair<std::string,int>>& items) {
    for (auto &it : items) {
        trie.insert(it.first, it.second);
    }
}

static void appendWordToFile(const std::string& path, const std::string& word, int freq) {
    std::ofstream fout(path, std::ios::app);
    if (!fout.is_open()) {
        std::cout << "Warning: cannot write to file: " << path << "\n";
        return;
    }
    fout << word << " " << freq << "\n";
}

static void runBenchmark(const std::vector<std::pair<std::string,int>>& items) {
    if (items.empty()) {
        std::cout << "[BENCH] No data loaded.\n";
        return;
    }

    // 1) Benchmark INSERT
    HashMapCharStats::reset();
    SecureTrie t;

    auto t0 = Clock::now();
    loadWordsFromItems(t, items);
    auto t1 = Clock::now();

    auto insert_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    // 2) Benchmark SUGGEST
    // Create prefixes from words (take first 1..3 chars)
    std::size_t Q = std::min<std::size_t>(5000, items.size());
    std::size_t k = 5;

    auto q0 = Clock::now();
    std::size_t total_returned = 0;
    for (std::size_t i = 0; i < Q; ++i) {
        const std::string& w = items[i].first;
        if (w.empty()) continue;

        std::size_t len = std::min<std::size_t>(3, w.size());
        std::string pref = w.substr(0, len);

        auto res = t.suggest(pref, k);
        total_returned += res.size();
    }
    auto q1 = Clock::now();

    auto suggest_ms = std::chrono::duration_cast<std::chrono::milliseconds>(q1 - q0).count();

    // Print results
    std::cout << "\n===== BENCHMARK RESULT =====\n";
    std::cout << "N words: " << items.size() << "\n";
    std::cout << "Insert time: " << insert_ms << " ms"
              << " (avg " << (items.size() ? (1000.0 * insert_ms / items.size()) : 0.0) << " us/word)\n";

    std::cout << "Queries: " << Q << ", k=" << k << "\n";
    std::cout << "Suggest time: " << suggest_ms << " ms"
              << " (avg " << (Q ? (1000.0 * suggest_ms / Q) : 0.0) << " us/query)\n";
    std::cout << "Total suggestions returned: " << total_returned << "\n";

    std::cout << "\n[HashMap Stats]\n";
    std::cout << "put_calls: " << HashMapCharStats::put_calls << "\n";
    std::cout << "new_inserts: " << HashMapCharStats::new_inserts << "\n";
    std::cout << "collision_inserts: " << HashMapCharStats::collision_inserts << "\n";
    std::cout << "rehash_count: " << HashMapCharStats::rehash_count << "\n";
    std::cout << "============================\n\n";
}

int main() {
    const std::string dictPath = "data/words.txt";

    auto items = readDictFile(dictPath);

    SecureTrie trie;
    loadWordsFromItems(trie, items);

    std::cout << "Loaded " << items.size() << " words from " << dictPath << "\n";
    std::cout << "Secure Auto-Complete Demo\n";
    std::cout << "- Type a prefix to get suggestions\n";
    std::cout << "- Type: + <word> <freq> to add/update a word (and save to file)\n";
    std::cout << "- Type: :bench to run benchmark\n";
    std::cout << "- Type: exit to quit\n";

    while (true) {
        std::cout << "\nPrefix> ";
        std::string input;
        std::getline(std::cin, input);

        if (input == "exit") break;
        if (input.empty()) continue;

        if (input == ":bench") {
            // reload items from file to benchmark with latest data
            auto latest = readDictFile(dictPath);
            runBenchmark(latest);
            continue;
        }

        // Add/update command: + hello 12
        if (input[0] == '+') {
            std::istringstream iss(input);
            char plus;
            std::string word;
            int freq = 1;

            iss >> plus >> word;
            if (word.empty()) {
                std::cout << "Usage: + <word> <freq>\n";
                continue;
            }
            if (!(iss >> freq)) freq = 1;

            trie.insert(word, freq);
            appendWordToFile(dictPath, word, freq);

            std::cout << "Inserted/updated: " << word << " (+" << freq << ") [saved]\n";
            continue;
        }

        // Normal prefix query
        auto res = trie.suggest(input, 5);
        if (res.empty()) {
            std::cout << "(no suggestion)\n";
        } else {
            std::cout << "Suggestions:\n";
            for (auto &w : res) std::cout << " - " << w << "\n";
        }
    }

    return 0;
}
