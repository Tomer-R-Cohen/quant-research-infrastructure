#include "market_replay.hpp"
#include <chrono>
#include <iostream>

int main() {
	MarketReply replay;

	auto start = std::chrono::steady_clock::now();

	replay.replay_feed("data/07302019.NASDAQ_ITCH50");

	auto end = std::chrono::steady_clock::now();

	std::cout << "Checkpoint generation: " << std::chrono::duration<double>(end - start).count()
			  << " seconds\n";

	// 10:30 AM in nanoseconds since midnight
	uint64_t timestamp = (10 * 3600ULL + 30 * 60ULL) * 1000000000ULL;

	start = std::chrono::steady_clock::now();

	auto book = replay.get_state(timestamp, {});

	end = std::chrono::steady_clock::now();

	std::cout << "State retrieval: " << std::chrono::duration<double>(end - start).count()
			  << " seconds\n";

	auto feed = book->get_feed();

	std::cout << "Active securities: " << feed.size() << '\n';

	for (size_t j = 0; j < feed.size() && j < 5; j++) {
		const auto &security = feed[j].get();

		std::cout << "\nSecurity " << j << '\n';

		std::cout << "BIDS:\n";
		for (auto it = security.bidBook.rbegin(); it != security.bidBook.rend(); ++it) {
			std::cout << it->price / 10000.0 << " | " << it->shares << '\n';
		}

		std::cout << "ASKS:\n";
		for (const auto &level : security.askBook) {
			std::cout << level.price / 10000.0 << " | " << level.shares << '\n';
		}
	}

	return 0;
}