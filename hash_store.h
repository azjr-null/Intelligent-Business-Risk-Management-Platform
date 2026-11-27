// hash_store.h - Module 1: chained hash table (by Risk ID) + category index
#pragma once
#include "risk.h"
#include <list>
#include <vector>
#include <utility>
#include <algorithm>

inline size_t polyHash(const std::string& k, size_t m) {
    unsigned long long h = 0;
    for (unsigned char c : k) h = h * 131ULL + c;   // polynomial rolling sum
    return (size_t)(h % m);
}

struct Node { Risk r; int heapPos = -1; Node* next = nullptr; };

class RiskStore {
    std::vector<Node*> b; size_t n = 0;
public:
    explicit RiskStore(size_t buckets = 53) : b(buckets, nullptr) {}
    RiskStore(const RiskStore&) = delete; RiskStore& operator=(const RiskStore&) = delete;
    ~RiskStore() { for (Node* h : b) while (h) { Node* t = h->next; delete h; h = t; } }
    bool insert(const Risk& r) {                       // O(1) average, link at chain head
        if (find(r.id)) return false;
        size_t i = polyHash(r.id, b.size());
        Node* nd = new Node{r, -1, b[i]}; b[i] = nd; ++n; return true;
    }
    Node* find(const std::string& id) const {          // O(1 + alpha/2) expected
        for (Node* p = b[polyHash(id, b.size())]; p; p = p->next) if (p->r.id == id) return p;
        return nullptr;
    }
    bool erase(const std::string& id) {
        Node** pp = &b[polyHash(id, b.size())];
        while (*pp) { if ((*pp)->r.id == id) { Node* t = *pp; *pp = t->next; delete t; --n; return true; } pp = &(*pp)->next; }
        return false;
    }
    size_t size() const { return n; }
    size_t bucketCount() const { return b.size(); }
    double loadFactor() const { return (double)n / b.size(); }
    size_t longestChain() const { size_t m = 0; for (Node* h : b) { size_t c = 0; for (; h; h = h->next) ++c; m = std::max(m, c); } return m; }
    std::vector<Risk> all() const { std::vector<Risk> v; for (Node* h : b) for (; h; h = h->next) v.push_back(h->r); return v; }
};

// Category -> risk IDs, chained buckets, insertion order preserved
class CategoryIndex {
    typedef std::pair<std::string, std::vector<std::string>> Entry;
    std::vector<std::list<Entry>> b;
public:
    explicit CategoryIndex(size_t buckets = 7) : b(buckets) {}
    void add(const std::string& cat, const std::string& id) {
        auto& ch = b[polyHash(cat, b.size())];
        for (auto& e : ch) if (e.first == cat) { e.second.push_back(id); return; }
        ch.push_back({cat, {id}});
    }
    void remove(const std::string& cat, const std::string& id) {
        for (auto& e : b[polyHash(cat, b.size())]) if (e.first == cat) { e.second.erase(std::remove(e.second.begin(), e.second.end(), id), e.second.end()); return; }
    }
    std::vector<std::string> list(const std::string& cat) const {
        for (auto& e : b[polyHash(cat, b.size())]) if (e.first == cat) return e.second;
        return {};
    }
};
