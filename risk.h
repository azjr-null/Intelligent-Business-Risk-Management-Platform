// risk.h - risk record shared by all modules
#pragma once
#include <string>
struct Risk {
    std::string id, category, description, owner, status = "Open", date; // date: YYYY-MM-DD
    int likelihood = 1, impact = 1, score = 1;   // score = likelihood * impact (1..25)
    int cost = 0, benefit = 0;                   // mitigation cost / score reduction (Module 5)
};
