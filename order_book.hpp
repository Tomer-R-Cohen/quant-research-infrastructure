#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

class order_book {
	private:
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

	std::array<Security, 65536> securities{};
	std::unordered_map<uint64_t, Order> orders{};

	void order_add(uint16_t locate, uint64_t reference, uint8_t indicator, uint32_t shares,
				   uint32_t price, uint32_t attribution = 0);

	void order_executed(uint16_t locate, uint64_t reference, uint32_t shares, uint32_t price = 0);

	void order_cancel(uint16_t locate, uint64_t reference, uint32_t canceled_shares);

	void order_delete(uint16_t locate, uint64_t reference);

	void order_replace(uint16_t locate, uint64_t old_ref, uint64_t new_ref, uint32_t shares,
					   uint32_t price);

	void insert_price(uint32_t price, uint32_t shares, std::vector<PriceLevel> &book);

	void remove_price(uint32_t price, uint32_t shares, std::vector<PriceLevel> &book);

	public:
	void book_feed(uint8_t type, uint16_t locate, const std::vector<uint64_t> &payload);

	std::vector<std::reference_wrapper<const Security>>
	get_feed(const std::vector<uint16_t> &stocks = {}) const;
};