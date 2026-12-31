#pragma once

#include "order_book.hpp"
#include <cstdint>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

struct Checkpoint {
	OrderBook book;
	uint64_t timestamp;
	std::streampos offset;
};

class MarketReply {
	private:
	std::ifstream file;

	std::vector<Checkpoint> checkpoints;

	public:
	void replay_feed(const std::string &path);

	std::unique_ptr<OrderBook> get_state(uint64_t timestamp,
										 std::vector<std::string> /*securities*/);

	void play(uint64_t timestamp);

	void pause();
};