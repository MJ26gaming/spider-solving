#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include "spider/card.hpp"
namespace spider {
using Deck = std::array<Card, 104>;
inline constexpr std::string_view kGeneratorVersion = "sha256ctr-fy-v1";
inline constexpr std::string_view kRulesetVersion = "spider4-strict-v1";
std::array<std::uint8_t, 32> sha256(std::string_view);
// Deterministic unbiased shuffle; see docs/rules_and_format.md for the exact specification.
Deck generateDeck(std::string_view dataset, std::uint64_t index);
// Deal family of plspider (Microsoft FreeCell LCG, two decks), relabelled to standard columns.
Deck plspiderDeck(std::uint32_t game);
std::string deckText(const Deck&);
Deck parseDeck(std::string_view);  // validates two complete 52-card decks
Position initialPosition(const Deck&);
}  // namespace spider
