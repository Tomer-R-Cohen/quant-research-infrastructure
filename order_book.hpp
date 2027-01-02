#pragma once

#include "market_entities.hpp"
#include <bitset>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

class OrderBook {
  private:
	std::vector<Security> securities = std::vector<Security>(65536);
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

	void add_symbol(uint16_t locate, uint64_t security);

  public:
	void book_feed(uint8_t type, uint16_t locate, const std::array<uint64_t, 18> &payload,
				   const std::vector<std::string> &symbols);

	unordered_map<uint16_t, string> locate_to_symbol;
	unordered_map<string, uint16_t> symbol_to_locate;
	bitset<65536> selected_locates;

	std::vector<std::reference_wrapper<const Security>>
	get_feed(const std::vector<uint16_t> &stocks = {}) const;
	const Security &get_security(uint16_t locate) const;
	uint16_t get_locate(const std::string &symbol) const;
};