#pragma once

#include <cstdint>
#include <unordered_map>

struct PriceLevel {
	uint32_t price;
	uint64_t shares;
};

struct Security {
	std::unordered_map<uint32_t, uint64_t> bids;
	std::unordered_map<uint32_t, uint64_t> asks;

	std::vector<PriceLevel> bidBook;
	std::vector<PriceLevel> askBook;
};

struct Order {
	uint16_t locate;
	uint8_t type;
	uint32_t price;
	uint32_t remaining_shares;
};
