// main.cpp - Intelligent Business Risk Management Platform (console controller + test suite)
// Usage: ./risk_platform          interactive menu
//        ./risk_platform --demo   scripted walkthrough on the sample register
//        ./risk_platform --test   run test cases TC-01 .. TC-05
#include "risk.h"
#include "hash_store.h"
#include "risk_heap.h"
#include "risk_graph.h"
#include "avl_index.h"
#include "mitigation_dp.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <cstdlib>
using namespace std;

static bool validCategory(const string& c) { return c == "Operational" || c == "Financial" || c == "Compliance"; }
static const char* band(int s) { return s >= 15 ? "CRITICAL" : s >= 8 ? "Medium" : "Low"; }

class Platform {
public:
    RiskStore store; CategoryIndex cats; RiskHeap heap; AVLIndex avl; RiskGraph graph;
    explicit Platform(size_t buckets = 53)
        : store(buckets), heap([this](const string& id, int pos) { if (Node* n = store.find(id)) n->heapPos = pos; }) {}

    // validate -> store -> category index -> heap -> AVL
    bool addRisk(Risk r, string& err) {
        if (r.id.empty()) { err = "Risk ID cannot be empty"; return false; }
        if (!validCategory(r.category)) { err = "Category must be Operational, Financial or Compliance"; return false; }
        if (r.likelihood < 1 || r.likelihood > 5 || r.impact < 1 || r.impact > 5) { err = "Likelihood and impact must be 1..5"; return false; }
        if (r.cost < 0 || r.benefit < 0) { err = "Cost and benefit cannot be negative"; return false; }
        r.score = r.likelihood * r.impact;
        if (!store.insert(r)) { err = "Risk ID already exists"; return false; }
        cats.add(r.category, r.id);
        heap.push({r.id, r.score, r.date});
        avl.insert({r.score, r.id});
        graph.addVertex(r.id);
        return true;
    }
    bool updateRisk(const string& id, int L, int I, string& err) {
        Node* n = store.find(id); if (!n) { err = "Risk not found"; return false; }
        if (L < 1 || L > 5 || I < 1 || I > 5) { err = "Likelihood and impact must be 1..5"; return false; }
        avl.erase({n->r.score, id});
        n->r.likelihood = L; n->r.impact = I; n->r.score = L * I;
        avl.insert({n->r.score, id});
        if (n->heapPos >= 0) heap.updateScore(n->heapPos, n->r.score);
        return true;
    }
    bool removeRisk(const string& id) {
        Node* n = store.find(id); if (!n) return false;
        if (n->heapPos >= 0) heap.remove(n->heapPos);
        avl.erase({n->r.score, id}); cats.remove(n->r.category, id);
        return store.erase(id);
    }
    // take the highest-priority open risk: mark In Progress
    bool handleNext(Risk& out) {
        if (heap.empty()) return false;
        HeapEntry e = heap.extractMax(); Node* n = store.find(e.id);
        n->r.status = "In Progress"; out = n->r; return true;
    }
    Plan mitigationPlan(int budget, bool greedy = false) const {
        vector<Action> acts;
        for (auto& r : store.all()) if (r.status == "Open" && r.cost > 0 && r.benefit > 0) acts.push_back({r.id, r.cost, r.benefit});
        sort(acts.begin(), acts.end(), [](const Action& a, const Action& b) { return a.id < b.id; });
        return greedy ? planGreedy(acts, budget) : planDP(acts, budget);
    }
};

static void printRisk(const Risk& r) {
    cout << left << setw(6) << r.id << setw(13) << r.category << " L=" << r.likelihood << " I=" << r.impact
         << " score=" << setw(3) << r.score << setw(9) << band(r.score) << setw(12) << r.status << " owner=" << setw(10) << r.owner
         << " cost=" << setw(3) << r.cost << " benefit=" << setw(3) << r.benefit << " " << r.date << "  " << r.description << "\n";
}

static void loadSample(Platform& p) {
    struct S { const char *id, *cat, *desc, *owner, *date; int L, I, cost, ben; };
    S d[] = {
        {"R1", "Operational", "Key supplier delays shipments",          "Procurement", "2026-09-02", 4, 4, 6, 30},
        {"R2", "Operational", "Missed customer deliveries",             "Logistics",   "2026-09-03", 4, 3, 5, 24},
        {"R3", "Financial",   "Quarterly revenue loss",                 "Finance",     "2026-09-05", 3, 5, 5, 24},
        {"R4", "Operational", "Warehouse stock-out",                    "Logistics",   "2026-09-06", 3, 3, 2, 8},
        {"R5", "Financial",   "Cash-flow shortfall",                    "CFO",         "2026-09-08", 3, 5, 4, 20},
        {"R6", "Compliance",  "Late statutory filing",                  "Legal",       "2026-09-10", 2, 5, 3, 12},
        {"R7", "Compliance",  "Regulatory penalty",                     "Legal",       "2026-09-11", 2, 4, 3, 9},
        {"R8", "Financial",   "Customer credit default",                "Finance",     "2026-09-12", 2, 3, 2, 6},
        {"R9", "Operational", "ERP system outage",                      "IT",          "2026-09-15", 3, 4, 5, 18},
        {"R10", "Compliance", "Data-protection audit failure",          "IT",          "2026-09-18", 2, 5, 4, 14},
        {"R11", "Operational", "Key employee attrition",                "HR",          "2026-09-20", 3, 2, 2, 7},
        {"R12", "Financial",  "Currency exchange loss",                 "Treasury",    "2026-09-22", 4, 2, 3, 9},
    };
    string err;
    for (auto& s : d) { Risk r; r.id = s.id; r.category = s.cat; r.description = s.desc; r.owner = s.owner; r.date = s.date;
        r.likelihood = s.L; r.impact = s.I; r.cost = s.cost; r.benefit = s.ben; p.addRisk(r, err); }
    p.graph.addEdge("R1", "R2", 0.8); p.graph.addEdge("R1", "R4", 0.5); p.graph.addEdge("R2", "R3", 0.6);
    p.graph.addEdge("R4", "R3", 0.7); p.graph.addEdge("R3", "R5", 0.7); p.graph.addEdge("R6", "R7", 0.6);
    p.graph.addEdge("R7", "R5", 0.5); p.graph.addEdge("R9", "R2", 0.4);
}

static void showPropagation(Platform& p, const string& id) {
    if (!p.graph.has(id)) { cout << "Unknown risk.\n"; return; }
    auto a = p.graph.affectedBy(id);
    cout << "Risks that can be affected by " << id << " (DFS): ";
    if (a.empty()) cout << "none";
    for (auto& x : a) cout << x << " ";
    cout << "\nHops (BFS): ";
    for (auto& l : p.graph.levels(id)) cout << l.first << "@" << l.second << " ";
    cout << "\n";
}
static void showPath(Platform& p, const string& a, const string& b) {
    PathResult r = p.graph.mostLikelyPath(a, b);
    if (!r.found) { cout << "No propagation path from " << a << " to " << b << ".\n"; return; }
    cout << "Most likely path: "; for (size_t i = 0; i < r.path.size(); ++i) cout << (i ? " -> " : "") << r.path[i];
    cout << "  (probability " << fixed << setprecision(3) << r.probability << ")\n";
}
static void showPlan(Platform& p, int budget) {
    Plan dp = p.mitigationPlan(budget), gr = p.mitigationPlan(budget, true);
    auto line = [](const char* t, const Plan& x) { cout << t << ": "; for (auto& c : x.chosen) cout << c << " "; cout << "| cost " << x.totalCost << " | score reduction " << x.totalBenefit << "\n"; };
    line("Optimal (DP)   ", dp); line("Greedy (compare)", gr);
}
static void showLoops(Platform& p) {
    vector<string> order, loop; bool ok = p.graph.topoOrder(order, &loop);
    if (ok) { cout << "Mitigation order (triggers first): "; for (auto& x : order) cout << x << " "; cout << "\n"; }
    else { cout << "WARNING: feedback loop among: "; for (auto& x : loop) cout << x << " "; cout << "\n"; }
}

// ------------------------------ tests ------------------------------
static int fails = 0;
#define CHECK(c) do { if (!(c)) { cout << "    FAILED: " #c " (line " << __LINE__ << ")\n"; ++fails; } } while (0)

static bool tc01() {
    int f = fails; Platform p(7); string err;                 // 7 buckets, 50 risks => forced collisions
    const char* cats[] = {"Operational", "Financial", "Compliance"};
    for (int i = 1; i <= 50; ++i) { Risk r; r.id = "T" + to_string(i); r.category = cats[i % 3]; r.likelihood = 1 + i % 5; r.impact = 1 + (i / 5) % 5;
        r.date = "2026-10-" + string(i % 28 + 1 < 10 ? "0" : "") + to_string(i % 28 + 1); CHECK(p.addRisk(r, err)); }
    CHECK(p.store.size() == 50); CHECK(p.store.longestChain() > 1);
    for (int i = 1; i <= 50; ++i) CHECK(p.store.find("T" + to_string(i)) != nullptr);
    Risk dup; dup.id = "T1"; dup.category = "Financial"; CHECK(!p.addRisk(dup, err));
    size_t total = 0; for (auto c : cats) total += p.cats.list(c).size(); CHECK(total == 50);
    auto op = p.cats.list("Operational"); CHECK(!op.empty()); for (size_t i = 1; i < op.size(); ++i) CHECK(stoi(op[i - 1].substr(1)) < stoi(op[i].substr(1)));
    CHECK(p.removeRisk("T10")); CHECK(p.store.find("T10") == nullptr); CHECK(p.store.size() == 49);
    return fails == f;
}
static bool tc02() {
    int f = fails; Platform p; loadSample(p); string err;
    Risk r; r.id = "TIE"; r.category = "Financial"; r.likelihood = 4; r.impact = 4; r.date = "2026-01-01"; CHECK(p.addRisk(r, err));   // ties with R1 (16) but earlier date
    CHECK(p.heap.isHeap()); CHECK(p.heap.peek().id == "TIE");
    CHECK(p.updateRisk("R12", 5, 5, err)); CHECK(p.heap.peek().score == 25 && p.heap.peek().id == "R12"); CHECK(p.heap.isHeap());
    auto s = p.heap.sortedDesc(); for (size_t i = 1; i < s.size(); ++i) CHECK(s[i - 1].score >= s[i].score);
    Risk x; int last = 100; size_t n = 0; while (p.handleNext(x)) { CHECK(x.score <= last); last = x.score; ++n; } CHECK(n == 13);
    return fails == f;
}
static bool tc03() {
    int f = fails; Platform p; loadSample(p);
    auto a = p.graph.affectedBy("R1"); CHECK((a == vector<string>{"R2", "R3", "R4", "R5"}));
    PathResult r = p.graph.mostLikelyPath("R1", "R5"); CHECK(r.found); CHECK((r.path == vector<string>{"R1", "R2", "R3", "R5"})); CHECK(fabs(r.probability - 0.336) < 1e-9);
    vector<string> order; CHECK(p.graph.topoOrder(order)); CHECK(!p.graph.mostLikelyPath("R5", "R1").found);
    p.graph.addEdge("R5", "R1", 0.3);                          // cash shortfall -> supplier delay: feedback loop
    vector<string> loop; CHECK(!p.graph.topoOrder(order, &loop)); CHECK(!loop.empty());
    CHECK(p.graph.affectedBy("R1").size() == 4);               // traversal still terminates
    return fails == f;
}
static bool tc04() {
    int f = fails; AVLIndex t; for (int i = 1; i <= 200; ++i) { CHECK(t.insert({i % 26, "K" + to_string(1000 + i)})); }
    AVLIndex asc; for (int i = 1; i <= 1000; ++i) asc.insert({i, "A"}); CHECK(asc.isBalanced()); CHECK(asc.height() <= 14);   // 1.44*log2(1002) ~ 14.4
    for (int i = 1; i <= 200; i += 3) CHECK(t.erase({i % 26, "K" + to_string(1000 + i)}));
    CHECK(t.isBalanced());
    auto rq = t.rangeQuery(15, 25); size_t want = 0; for (int i = 1; i <= 200; ++i) if ((i - 1) % 3 != 0 && i % 26 >= 15) ++want;
    CHECK(rq.size() == want); for (size_t i = 1; i < rq.size(); ++i) CHECK(!(rq[i] < rq[i - 1]));
    Platform p; loadSample(p); auto all = p.avl.inorder(); auto hs = p.heap.sortedDesc(); CHECK(all.size() == hs.size());
    for (size_t i = 0; i < all.size(); ++i) CHECK(all[i].score == hs[hs.size() - 1 - i].score);   // AVL order == heap-sort order
    return fails == f;
}
static bool tc05() {
    int f = fails; vector<Action> a = {{"A", 6, 30}, {"B", 5, 24}, {"C", 5, 24}};
    Plan dp = planDP(a, 10), gr = planGreedy(a, 10);
    CHECK(dp.totalBenefit == 48); CHECK((dp.chosen == vector<string>{"B", "C"})); CHECK(dp.totalCost == 10); CHECK(gr.totalBenefit == 30);
    Platform p; loadSample(p); Plan pl = p.mitigationPlan(15); CHECK(pl.totalCost <= 15); CHECK(pl.totalBenefit >= p.mitigationPlan(15, true).totalBenefit);
    string err; Risk bad; bad.id = "BAD"; bad.category = "Financial"; bad.likelihood = 9; bad.impact = 2; CHECK(!p.addRisk(bad, err));
    Risk x; CHECK(p.handleNext(x)); CHECK(p.mitigationPlan(15).totalBenefit >= 0);
    return fails == f;
}
static int runTests() {
    struct T { const char* id; const char* what; bool (*fn)(); } ts[] = {
        {"TC-01", "Module 1  Hash table + category index (collisions)", tc01}, {"TC-02", "Module 2  Max-heap (ties, update, extract)", tc02},
        {"TC-03", "Module 3  Dependency graph (DFS/BFS/Dijkstra/loop)", tc03}, {"TC-04", "Module 4  AVL tree (balance, range query)", tc04},
        {"TC-05", "Module 5  Knapsack + integrated flow", tc05}};
    int passed = 0; for (auto& t : ts) { bool ok = t.fn(); cout << t.id << "  " << t.what << "  ->  " << (ok ? "PASSED" : "FAILED") << "\n"; passed += ok; }
    cout << passed << "/5 test cases passed\n"; return passed == 5 ? 0 : 1;
}

// ------------------------------ menu ------------------------------
static string ask(const string& q) { cout << q; string s; getline(cin, s); return s; }
static int askInt(const string& q) { try { return stoi(ask(q)); } catch (...) { return -1; } }

static void demo() {
    Platform p; loadSample(p);
    cout << "== Sample register loaded: " << p.store.size() << " risks, load factor " << fixed << setprecision(2) << p.store.loadFactor() << " ==\n";
    cout << "\n[Module 1] Lookup R3:\n  "; printRisk(p.store.find("R3")->r);
    cout << "[Module 1] Financial risks:\n"; for (auto& id : p.cats.list("Financial")) { cout << "  "; printRisk(p.store.find(id)->r); }
    cout << "\n[Module 2] Ranked report (heap sort):\n"; for (auto& e : p.heap.sortedDesc()) { cout << "  "; printRisk(p.store.find(e.id)->r); }
    cout << "\n[Module 4] Critical risks, score 15..25 (AVL range query): "; for (auto& k : p.avl.rangeQuery(15, 25)) cout << k.id << "(" << k.score << ") "; cout << "\n";
    cout << "\n[Module 3] "; showPropagation(p, "R1"); cout << "[Module 3] "; showPath(p, "R1", "R5"); cout << "[Module 3] "; showLoops(p);
    cout << "\n[Module 5] Budget 15:\n"; showPlan(p, 15);
}

static void menu() {
    Platform p; string err;
    for (;;) {
        cout << "\n=== Intelligent Business Risk Management Platform ===\n"
             << " 1 Add risk            2 Search by ID         3 List by category\n"
             << " 4 Handle next risk    5 Ranked report        6 Score range query\n"
             << " 7 Update L/I          8 Add dependency       9 Propagation of a risk\n"
             << "10 Most likely path   11 Mitigation plan     12 Load sample data\n"
             << "13 Remove risk        14 Check feedback loops 0 Exit\n";
        int c = askInt("Choice: ");
        if (c == 0) return;
        if (c == 1) { Risk r; r.id = ask("Risk ID: "); r.category = ask("Category (Operational/Financial/Compliance): "); r.description = ask("Description: "); r.owner = ask("Owner: ");
            r.date = ask("Date (YYYY-MM-DD): "); r.likelihood = askInt("Likelihood 1-5: "); r.impact = askInt("Impact 1-5: "); r.cost = askInt("Mitigation cost (whole units): "); r.benefit = askInt("Mitigation benefit (score reduction): ");
            cout << (p.addRisk(r, err) ? "Risk added.\n" : "Rejected: " + err + "\n"); }
        else if (c == 2) { Node* n = p.store.find(ask("Risk ID: ")); if (n) printRisk(n->r); else cout << "Not found.\n"; }
        else if (c == 3) { auto v = p.cats.list(ask("Category: ")); if (v.empty()) cout << "No risks.\n"; for (auto& id : v) printRisk(p.store.find(id)->r); }
        else if (c == 4) { Risk r; if (p.handleNext(r)) { cout << "Handle now: "; printRisk(r); } else cout << "No open risks.\n"; }
        else if (c == 5) { auto v = p.heap.sortedDesc(); if (v.empty()) cout << "Empty.\n"; for (auto& e : v) printRisk(p.store.find(e.id)->r); }
        else if (c == 6) { int lo = askInt("Min score: "), hi = askInt("Max score: "); for (auto& k : p.avl.rangeQuery(lo, hi)) printRisk(p.store.find(k.id)->r); }
        else if (c == 7) { string id = ask("Risk ID: "); int L = askInt("New likelihood: "), I = askInt("New impact: "); cout << (p.updateRisk(id, L, I, err) ? "Updated.\n" : "Rejected: " + err + "\n"); }
        else if (c == 8) { string a = ask("Trigger risk ID: "), b = ask("Consequence risk ID: "); double pr = 0; try { pr = stod(ask("Probability (0-1]: ")); } catch (...) {}
            if (!p.store.find(a) || !p.store.find(b)) cout << "Both risks must exist.\n"; else if (!p.graph.addEdge(a, b, pr)) cout << "Invalid link.\n"; else { cout << "Link added.\n"; showLoops(p); } }
        else if (c == 9) showPropagation(p, ask("Risk ID: "));
        else if (c == 10) { string a = ask("From: "), b = ask("To: "); showPath(p, a, b); }
        else if (c == 11) showPlan(p, askInt("Budget (whole units): "));
        else if (c == 12) { loadSample(p); cout << "Sample data loaded.\n"; }
        else if (c == 13) cout << (p.removeRisk(ask("Risk ID: ")) ? "Removed.\n" : "Not found.\n");
        else if (c == 14) showLoops(p);
        else cout << "Invalid choice.\n";
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "--test")) return runTests();
    if (argc > 1 && !strcmp(argv[1], "--demo")) { demo(); return 0; }
    menu(); return 0;
}
