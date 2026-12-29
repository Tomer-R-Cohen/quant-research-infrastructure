#include "itch_decoder.hpp"
#include "order_book.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>

int main() {
	std::ifstream file("data/07302019.NASDAQ_ITCH50", std::ios::binary);

	if (!file.is_open()) {
		std::cout << "Couldn't open file.\n";
		return 1;
	}

	TotalView_ITCH_Decoder decoder;
	auto book = std::make_unique<order_book>();

	auto start = std::chrono::steady_clock::now();

	size_t i = 0;

	while (file.peek() != std::char_traits<char>::eof()) {
		try {
			auto payload = decoder.decode_BinaryFILE(file);

			book->book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);

			i++;
		} catch (const std::exception &e) {
			std::cerr << "Stopped at message: " << i << '\n';
			std::cerr << e.what() << '\n';
			break;
		}
	}

	auto end = std::chrono::steady_clock::now();
	std::chrono::duration<double> elapsed = end - start;

	std::cout << "Messages processed: " << i << '\n';
	std::cout << "Elapsed time: " << elapsed.count() << " seconds\n";
	std::cout << "Messages/sec: " << i / elapsed.count() << '\n';

	// Retrieve reconstructed order books
	auto feed = book->get_feed();

	std::cout << "Active securities: " << feed.size() << '\n';

	// Print the first 5 securities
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