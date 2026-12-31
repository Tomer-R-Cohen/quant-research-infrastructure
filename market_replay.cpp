#include "market_replay.hpp"
#include "itch_decoder.hpp"
#include "order_book.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Market replay is a tool that recieves a nasdaq binary file for a trading day and
// provides a convinent way to replay it as the user wishes for, skip to any timestamp,
// change speeds of streaming, focus on individual or a set of stocks.
//

void MarketReply::replay_feed(const std::string &path) {
	TotalView_ITCH_Decoder decoder;
	auto current_book = std::make_unique<OrderBook>();
	file.open(path, std::ios::binary);
	size_t i = 0;

	while (file.peek() != std::char_traits<char>::eof()) {
		try {
			auto payload = decoder.decode_BinaryFILE(file);

			current_book->book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);
			if (i % 10000000 == 0) {
				checkpoints.emplace_back(*current_book, decoder.get_timestamp(), file.tellg());
			}
			i++;

		} catch (const std::exception &e) {
			std::cerr << "Stopped at message: " << i << '\n';
			std::cerr << e.what() << '\n';
			break;
		}
	}
}

// find closest timestamp and decode until reaching the required time
std::unique_ptr<OrderBook> MarketReply::get_state(uint64_t timestamp,
												  vector<string> /*securities*/) {
	TotalView_ITCH_Decoder decoder;
	auto closest = std::make_unique<OrderBook>();

	if (checkpoints.empty() || timestamp < checkpoints.begin()->timestamp) {
		throw std::out_of_range("Timestamp out of range");
	}

	size_t i = 0;

	while (i + 1 < checkpoints.size() && checkpoints[i + 1].timestamp <= timestamp) {
		i++;
	}

	*closest = checkpoints[i].book;

	file.clear();
	file.seekg(checkpoints[i].offset);

	while (file.peek() != std::char_traits<char>::eof()) {
		try {
			auto payload = decoder.decode_BinaryFILE(file);
			if (decoder.get_timestamp() > timestamp)
				break;
			closest->book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);

		} catch (const std::exception &e) {
			std::cerr << "Stopped at message: " << i << '\n';
			std::cerr << e.what() << '\n';
			break;
		}
	}
	return closest;
}

// Simulate a live sequence from a trading day
void play() {}