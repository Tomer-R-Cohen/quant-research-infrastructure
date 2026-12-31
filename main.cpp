#include "itch_decoder.hpp"
#include "market_replay.hpp"
#include "order_book.hpp"
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iostream>

int main() {
	std::cerr << "Entered main\n";
	OrderBook book;
	ItchDecoder decoder;

	auto file = std::ifstream("data/07302019.NASDAQ_ITCH50", std::ios::binary);
	size_t i = 0;

	std::cerr << "Decoding file: \n";
	while (i < 1000) {
		auto payload = decoder.decode_BinaryFILE(file);
		book.book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);
		i++;
	}
	std::cerr << "Printing symbols\n";
	for (const auto &[key, value] : book.locate_to_symbol) {
		std::cout << key << ": " << value << '\n';
	}
}

// int main() {
// 	std::cerr << "Entered main\n";
// 	auto replay = std::make_unique<MarketReplay>();

// 	auto start = std::chrono::steady_clock::now();

// 	replay->replay_feed("data/07302019.NASDAQ_ITCH50");

// 	auto end = std::chrono::steady_clock::now();

// 	std::cout << "Checkpoint generation: " << std::chrono::duration<double>(end - start).count()
// 			  << " seconds\n";

// 	// 10:30 AM in nanoseconds since midnight
// 	uint64_t timestamp = (10 * 3600ULL + 30 * 60ULL) * 1000000000ULL;

// 	start = std::chrono::steady_clock::now();

// 	replay->seek_state(timestamp, {});
// 	auto state = replay->get_state();

// 	end = std::chrono::steady_clock::now();

// 	std::cout << "State retrieval: " << std::chrono::duration<double>(end - start).count()
// 			  << " seconds\n";

// 	auto feed = state.book.get_feed();

// 	std::cout << "Active securities: " << feed.size() << '\n';

// 	return 0;
// }