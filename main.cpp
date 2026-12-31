#include "market_replay.hpp"
#include <chrono>
#include <iostream>

int main() {
	std::cerr << "Entered main\n";
	auto replay = std::make_unique<MarketReplay>();

	auto start = std::chrono::steady_clock::now();

	replay->replay_feed("data/07302019.NASDAQ_ITCH50");

	auto end = std::chrono::steady_clock::now();

	std::cout << "Checkpoint generation: " << std::chrono::duration<double>(end - start).count()
			  << " seconds\n";

	// 10:30 AM in nanoseconds since midnight
	uint64_t timestamp = (10 * 3600ULL + 30 * 60ULL) * 1000000000ULL;

	start = std::chrono::steady_clock::now();

	replay->seek_state(timestamp, {});
	auto state = replay->get_state();

	end = std::chrono::steady_clock::now();

	std::cout << "State retrieval: " << std::chrono::duration<double>(end - start).count()
			  << " seconds\n";

	auto feed = state.book.get_feed();

	std::cout << "Active securities: " << feed.size() << '\n';

	return 0;
}