// risk_heap.h - Module 2: array-based max-heap priority queue with position tracking
#pragma once
#include <string>
#include <vector>
#include <functional>
#include <utility>

struct HeapEntry { std::string id; int score; std::string date; };

class RiskHeap {
    std::vector<HeapEntry> h;
    std::function<void(const std::string&, int)> cb;   // reports each risk's current heap index (-1 = not in heap)
    static bool higher(const HeapEntry& a, const HeapEntry& b) {   // higher score first, then earlier date, then ID
        if (a.score != b.score) return a.score > b.score;
        if (a.date != b.date) return a.date < b.date;
        return a.id < b.id;
    }
    void swapN(int i, int j) { std::swap(h[i], h[j]); cb(h[i].id, i); cb(h[j].id, j); }
    void siftUp(int i) { while (i > 0) { int p = (i - 1) / 2; if (higher(h[i], h[p])) { swapN(i, p); i = p; } else break; } }
    void siftDown(int i) {
        int n = (int)h.size();
        for (;;) {
            int l = 2 * i + 1, r = l + 1, best = i;
            if (l < n && higher(h[l], h[best])) best = l;
            if (r < n && higher(h[r], h[best])) best = r;
            if (best == i) break;
            swapN(i, best); i = best;
        }
    }
public:
    explicit RiskHeap(std::function<void(const std::string&, int)> onMove = [](const std::string&, int) {}) : cb(onMove) {}
    bool empty() const { return h.empty(); }
    size_t size() const { return h.size(); }
    const HeapEntry& peek() const { return h[0]; }                      // O(1)
    void push(const HeapEntry& e) { h.push_back(e); cb(e.id, (int)h.size() - 1); siftUp((int)h.size() - 1); }   // O(log n)
    HeapEntry extractMax() {                                            // O(log n)
        HeapEntry top = h[0]; remove(0); return top;
    }
    void remove(int pos) {                                              // O(log n)
        HeapEntry gone = h[pos];
        if (pos == (int)h.size() - 1) { h.pop_back(); cb(gone.id, -1); return; }
        h[pos] = h.back(); h.pop_back(); cb(gone.id, -1); cb(h[pos].id, pos);
        siftUp(pos); siftDown(h.empty() ? 0 : pos);
    }
    void updateScore(int pos, int newScore) { h[pos].score = newScore; siftUp(pos); siftDown(pos); }   // O(log n)
    void build(const std::vector<HeapEntry>& v) {                       // O(n) bottom-up build
        h = v; for (size_t i = 0; i < h.size(); ++i) cb(h[i].id, (int)i);
        for (int i = (int)h.size() / 2 - 1; i >= 0; --i) siftDown(i);
    }
    bool isHeap() const { for (size_t i = 1; i < h.size(); ++i) if (higher(h[i], h[(i - 1) / 2])) return false; return true; }
    std::vector<HeapEntry> sortedDesc() const {                         // heap sort on a copy, O(n log n)
        RiskHeap t; t.build(h); std::vector<HeapEntry> out;
        while (!t.empty()) out.push_back(t.extractMax());
        return out;
    }
};
