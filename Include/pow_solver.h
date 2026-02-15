#ifndef POW_SOLVER_H
#define POW_SOLVER_H

#include <string>
#include <utility>  // std::pair 用

std::pair<std::string, int> solve_pow(const std::string& key, int seed, const std::string& mask);

#endif // POW_SOLVER_H