#pragma once
#include <functional>
#include <string>

// JSON 수식 계산기 (+ - * /, 비교, 논리, min max clamp)
typedef std::function<double(const std::string&)> VarLookup;

// 오류면 runtime_error
double evalExpr(const std::string& src, const VarLookup& lookup);
