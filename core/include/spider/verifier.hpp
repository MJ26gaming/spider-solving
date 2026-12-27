// Independent solution verifier. By design this shares NO code with either engine:
// it takes text, does its own parsing, and tracks cards by physical location.
#pragma once
#include <string>
#include <string_view>
namespace spider {
struct Verdict { bool ok = false; int moves = 0; int completed = 0; std::string error; };
Verdict verifySolution(std::string_view deck208, std::string_view solution);
}
