// mitigation_dp.h - Module 5: 0/1 knapsack mitigation planner (dynamic programming)
#pragma once
#include <string>
#include <vector>
#include <algorithm>

struct Action { std::string id; int cost; int benefit; };
struct Plan { std::vector<std::string> chosen; int totalCost = 0, totalBenefit = 0; };

// dp[i][w] = best benefit using first i actions with budget w. O(nB) time and space.
inline Plan planDP(const std::vector<Action>& a, int B) {
    int n = (int)a.size(); Plan p;
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(B + 1, 0));
    for (int i = 1; i <= n; ++i) for (int w = 0; w <= B; ++w) {
        dp[i][w] = dp[i - 1][w];
        if (a[i - 1].cost <= w) dp[i][w] = std::max(dp[i][w], dp[i - 1][w - a[i - 1].cost] + a[i - 1].benefit);
    }
    for (int i = n, w = B; i >= 1; --i) if (dp[i][w] != dp[i - 1][w]) { p.chosen.push_back(a[i - 1].id); w -= a[i - 1].cost; p.totalCost += a[i - 1].cost; }
    std::reverse(p.chosen.begin(), p.chosen.end()); p.totalBenefit = dp[n][B]; return p;
}
// Greedy by benefit/cost, for comparison only (not always optimal)
inline Plan planGreedy(std::vector<Action> a, int B) {
    std::sort(a.begin(), a.end(), [](const Action& x, const Action& y) { return (double)x.benefit * y.cost > (double)y.benefit * x.cost; });
    Plan p; for (auto& x : a) if (p.totalCost + x.cost <= B) { p.chosen.push_back(x.id); p.totalCost += x.cost; p.totalBenefit += x.benefit; }
    return p;
}
