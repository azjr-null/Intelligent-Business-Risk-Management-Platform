// avl_index.h - Module 4: AVL tree keyed by (score, id) with range queries
#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include <cstdlib>

struct Key {
    int score; std::string id;
    bool operator<(const Key& o) const { return score != o.score ? score < o.score : id < o.id; }
};

class AVLIndex {
    struct N { Key k; int h = 1; N *l = nullptr, *r = nullptr; explicit N(const Key& key) : k(key) {} };
    N* root = nullptr; size_t n = 0;
    static int ht(N* x) { return x ? x->h : 0; }
    static void upd(N* x) { x->h = 1 + std::max(ht(x->l), ht(x->r)); }
    static int bf(N* x) { return ht(x->l) - ht(x->r); }
    static N* rotR(N* y) { N* x = y->l; y->l = x->r; x->r = y; upd(y); upd(x); return x; }
    static N* rotL(N* x) { N* y = x->r; x->r = y->l; y->l = x; upd(x); upd(y); return y; }
    static N* rebalance(N* t) {
        upd(t); int b = bf(t);
        if (b > 1) { if (bf(t->l) < 0) t->l = rotL(t->l); return rotR(t); }     // LL or LR
        if (b < -1) { if (bf(t->r) > 0) t->r = rotR(t->r); return rotL(t); }    // RR or RL
        return t;
    }
    N* ins(N* t, const Key& k, bool& ok) {
        if (!t) { ok = true; return new N(k); }
        if (k < t->k) t->l = ins(t->l, k, ok); else if (t->k < k) t->r = ins(t->r, k, ok); else return t;
        return rebalance(t);
    }
    N* del(N* t, const Key& k, bool& ok) {
        if (!t) return t;
        if (k < t->k) t->l = del(t->l, k, ok);
        else if (t->k < k) t->r = del(t->r, k, ok);
        else {
            ok = true;
            if (!t->l || !t->r) { N* c = t->l ? t->l : t->r; delete t; return c; }
            N* s = t->r; while (s->l) s = s->l;
            t->k = s->k; bool d = false; t->r = del(t->r, t->k, d);
        }
        return rebalance(t);
    }
    static void range(N* t, int lo, int hi, std::vector<Key>& out) {
        if (!t) return;
        if (t->k.score >= lo) range(t->l, lo, hi, out);
        if (t->k.score >= lo && t->k.score <= hi) out.push_back(t->k);
        if (t->k.score <= hi) range(t->r, lo, hi, out);
    }
    static bool ok(N* t) { return !t || (std::abs(bf(t)) <= 1 && t->h == 1 + std::max(ht(t->l), ht(t->r)) && ok(t->l) && ok(t->r)); }
    static void freeAll(N* t) { if (t) { freeAll(t->l); freeAll(t->r); delete t; } }
public:
    AVLIndex() = default; AVLIndex(const AVLIndex&) = delete; AVLIndex& operator=(const AVLIndex&) = delete;
    ~AVLIndex() { freeAll(root); }
    bool insert(const Key& k) { bool o = false; root = ins(root, k, o); if (o) ++n; return o; }   // O(log n)
    bool erase(const Key& k) { bool o = false; root = del(root, k, o); if (o) --n; return o; }    // O(log n)
    std::vector<Key> rangeQuery(int lo, int hi) const { std::vector<Key> v; range(root, lo, hi, v); return v; }  // O(log n + k)
    std::vector<Key> inorder() const { return rangeQuery(-1000000, 1000000); }
    bool isBalanced() const { return ok(root); }
    int height() const { return ht(root); }
    size_t size() const { return n; }
};
