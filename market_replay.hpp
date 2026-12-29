#pragma once

#include "market_entities.hpp"
#include "order_book.hpp"
#include <array>
#include <cstdint>
#include <fstream>
#include <vector>

#define SECURITIES 65536

class MarketReply {
  private:
	uint64_t current_timestamp{};

	std::vector<OrderBook> timestamps;
	OrderBook current_state;

  public:
	void init_market_replay(std::ifstream &file);
};