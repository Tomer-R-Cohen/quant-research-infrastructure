#include "portfolio.hpp"
#include <cstdint>
#include <stdexcept>

uint64_t Portfolio::get_capital() const { return capital; }

void Portfolio::add_capital(uint64_t amount) { capital += amount; }

void Portfolio::remove_capital(uint64_t amount) {
	if (amount > capital)
		throw std::invalid_argument("Invalid amount: cannot exceed capital \n");

	capital -= amount;
}

void Portfolio::buy(const string &symbol, uint64_t shares, uint64_t price) {
	uint64_t total_price = shares * price;
	if (total_price > capital)
		throw std::invalid_argument("Invalid amount: cannot exceed capital \n");

	holdings[symbol] += shares;
	capital -= total_price;
}

void Portfolio::sell(const string &symbol, uint64_t shares, uint64_t price) {
	auto it = holdings.find(symbol);

	if (it == holdings.end() || it->second < shares)
		throw std::invalid_argument("Insufficient holdings");

	it->second -= shares;

	if (it->second == 0)
		holdings.erase(it);

	capital += shares * price;
}

uint64_t Portfolio::get_shares(const std::string &symbol) const {
	auto it = holdings.find(symbol);
	return it == holdings.end() ? 0 : it->second;
}

uint64_t Portfolio::get_holdings_value(const unordered_map<string, uint64_t> &values) const {
	uint64_t total_value{};

	for (const auto &[symbol, value] : values) {
		if (holdings.contains(symbol)) {
			total_value += holdings.at(symbol) * value;
		}
	}
	return total_value;
}
