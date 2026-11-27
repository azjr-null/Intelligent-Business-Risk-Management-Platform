// risk_graph.h - Module 3: directed weighted dependency graph (adjacency list)
#pragma once
#include <string>
#include <vector>
#include <map>
#include <queue>
#include <cmath>
#include <limits>
#include <algorithm>

struct PathResult { bool found = false; std::vector<std::string> path; double probability = 0; };

class RiskGraph {
    std::map<std::string, int> idx; std::vector<std::string> names;
    std::vector<std::vector<std::pair<int, double>>> adj;     // (to, probability)
public:
    int addVertex(const std::string& id) {
        auto it = idx.find(id); if (it != idx.end()) return it->second;
        int v = (int)names.size(); idx[id] = v; names.push_back(id); adj.emplace_back(); return v;
    }
    bool addEdge(const std::string& from, const std::string& to, double p) {
        if (p <= 0 || p > 1 || from == to) return false;
        int u = addVertex(from), v = addVertex(to);
        for (auto& e : adj[u]) if (e.first == v) { e.second = p; return true; }
        adj[u].push_back({v, p}); return true;
    }
    bool has(const std::string& id) const { return idx.count(id) > 0; }
    size_t vertices() const { return names.size(); }

    // DFS (explicit stack + visited): every risk that can eventually be affected. O(V+E)
    std::vector<std::string> affectedBy(const std::string& src) const {
        std::vector<std::string> out; auto it = idx.find(src); if (it == idx.end()) return out;
        std::vector<char> seen(names.size(), 0); std::vector<int> st{it->second}; seen[it->second] = 1;
        while (!st.empty()) {
            int u = st.back(); st.pop_back();
            if (u != it->second) out.push_back(names[u]);
            for (auto& e : adj[u]) if (!seen[e.first]) { seen[e.first] = 1; st.push_back(e.first); }
        }
        std::sort(out.begin(), out.end()); return out;
    }
    // BFS: (risk, hops from source). O(V+E)
    std::vector<std::pair<std::string, int>> levels(const std::string& src) const {
        std::vector<std::pair<std::string, int>> out; auto it = idx.find(src); if (it == idx.end()) return out;
        std::vector<int> d(names.size(), -1); std::queue<int> q; d[it->second] = 0; q.push(it->second);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            if (u != it->second) out.push_back({names[u], d[u]});
            for (auto& e : adj[u]) if (d[e.first] < 0) { d[e.first] = d[u] + 1; q.push(e.first); }
        }
        return out;
    }
    // Kahn's algorithm: order (triggers before consequences); acyclic=false if a feedback loop exists. O(V+E)
    bool topoOrder(std::vector<std::string>& order, std::vector<std::string>* loopMembers = nullptr) const {
        std::vector<int> in(names.size(), 0); for (auto& a : adj) for (auto& e : a) ++in[e.first];
        std::queue<int> q; for (size_t i = 0; i < names.size(); ++i) if (!in[i]) q.push((int)i);
        order.clear();
        while (!q.empty()) { int u = q.front(); q.pop(); order.push_back(names[u]); for (auto& e : adj[u]) if (--in[e.first] == 0) q.push(e.first); }
        if (loopMembers) { loopMembers->clear(); for (size_t i = 0; i < names.size(); ++i) if (in[i] > 0) loopMembers->push_back(names[i]); }
        return order.size() == names.size();
    }
    // Dijkstra with weight -ln(p): shortest path = most probable path. O((V+E) log V)
    PathResult mostLikelyPath(const std::string& src, const std::string& dst) const {
        PathResult res; auto a = idx.find(src), b = idx.find(dst); if (a == idx.end() || b == idx.end()) return res;
        const double INF = std::numeric_limits<double>::infinity();
        std::vector<double> dist(names.size(), INF); std::vector<int> par(names.size(), -1);
        typedef std::pair<double, int> QE; std::priority_queue<QE, std::vector<QE>, std::greater<QE>> pq;
        dist[a->second] = 0; pq.push({0, a->second});
        while (!pq.empty()) {
            QE t = pq.top(); pq.pop(); int u = t.second; if (t.first > dist[u]) continue;
            for (auto& e : adj[u]) { double nd = dist[u] - std::log(e.second); if (nd < dist[e.first]) { dist[e.first] = nd; par[e.first] = u; pq.push({nd, e.first}); } }
        }
        if (dist[b->second] == INF) return res;
        res.found = true; res.probability = std::exp(-dist[b->second]);
        for (int v = b->second; v != -1; v = par[v]) res.path.push_back(names[v]);
        std::reverse(res.path.begin(), res.path.end()); return res;
    }
};
