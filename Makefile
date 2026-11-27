CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
risk_platform: main.cpp risk.h hash_store.h risk_heap.h risk_graph.h avl_index.h mitigation_dp.h
	$(CXX) $(CXXFLAGS) -o $@ main.cpp
test: risk_platform
	./risk_platform --test
demo: risk_platform
	./risk_platform --demo
clean:
	rm -f risk_platform
