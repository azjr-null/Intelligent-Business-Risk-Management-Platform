# Intelligent Business Risk Management Platform

BTech CSE · Data Structures and Algorithm-II (BCSE0401) · PBL Final Project · SDG 8
Author: Syed Azzaman Abbas Rizvi (Roll No. 2501331530275) · Faculty: Mr. Adnan Naseem

A modular C++17 console application that records, scores, prioritises and tracks business risks.

| Module | File | Data structure / algorithm | Key complexity |
|---|---|---|---|
| 1 | `hash_store.h` | Chained hash table (by Risk ID) + category index | O(1) average lookup |
| 2 | `risk_heap.h` | Array max-heap with position tracking, heap sort | O(log n) insert/extract/update |
| 3 | `risk_graph.h` | Weighted adjacency-list graph: DFS, BFS, Kahn topological order / loop detection, Dijkstra (weight −ln p) | O(V+E); O((V+E) log V) |
| 4 | `avl_index.h` | AVL tree keyed by (score, id), range queries | O(log n), range O(log n + k) |
| 5 | `mitigation_dp.h` | 0/1 knapsack (DP) vs greedy for mitigation budgets | O(nB) |

`main.cpp` is the menu-driven controller and test suite. Risk score = Likelihood × Impact (1–25; ≥15 critical).

## Build and run
```bash
make              # builds ./risk_platform
./risk_platform          # interactive menu (option 12 loads sample data)
./risk_platform --demo   # scripted walkthrough
./risk_platform --test   # test cases TC-01..TC-05
```
Requires g++ with C++17 support.
