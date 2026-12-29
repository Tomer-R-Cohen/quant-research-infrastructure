#include "market_replay.hpp"
#include "itch_decoder.hpp"
#include "market_entities.hpp"
#include "order_book.hpp"
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// what should a markey replay tool should allow you to do?
// to test strategies across any time, to show you market state at any certain point
// what is market state? simply all order books at point time t

void MarketReply::init_market_replay(ifstream &file) {
	TotalView_ITCH_Decoder decoder;
	OrderBook current_book;

	size_t i = 0;

	while (file.peek() != std::char_traits<char>::eof()) {

		try {
			auto payload = decoder.decode_BinaryFILE(file);

			current_book.book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);
			if (i % 1000000 == 0) {
				timestamps.push_back(current_book);
			}

			i++;
		} catch (const std::exception &e) {
			std::cerr << "Stopped at message: " << i << '\n';
			std::cerr << e.what() << '\n';
			break;
		}
	}
}

OrderBook market_state(uint64_t timestamp, vector<string> /*securities*/) {}