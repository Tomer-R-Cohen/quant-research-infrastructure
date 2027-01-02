#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

using namespace std;

class Portfolio {
  private:
	uint64_t capital{};
	unordered_map<string, uint64_t> holdings;

  public:
	uint64_t get_capital() const;
	uint64_t get_shares(const std::string &symbol) const;
	uint64_t get_holdings_value(const unordered_map<string, uint64_t> &values) const;

	void add_capital(uint64_t amount);
	void remove_capital(uint64_t amount);

	void buy(const string &symbol, uint64_t shares, uint64_t price);
	void sell(const string &symbol, uint64_t shares, uint64_t price);
};