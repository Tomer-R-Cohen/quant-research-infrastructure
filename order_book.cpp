#include "order_book.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

void OrderBook::book_feed(uint8_t type, uint16_t locate, const array<uint64_t, 18> &payload) {
	switch (type) {
	case 'A':
	case 'F':
		order_add(locate, payload[0], payload[1], payload[2], payload[4]);
		break;

	case 'E':
	case 'C':
		order_executed(locate, payload[0], payload[1]);
		break;

	case 'X':
		order_cancel(locate, payload[0], payload[1]);
		break;

	case 'D':
		order_delete(locate, payload[0]);
		break;

	case 'U':
		order_replace(locate, payload[0], payload[1], payload[2], payload[3]);
		break;

	case 'R':
		add_symbol(locate, payload[0]);
		break;

	default:
		break;
	}
}

vector<reference_wrapper<const Security>>
OrderBook::get_feed(const vector<uint16_t> &stocks) const {
	vector<reference_wrapper<const Security>> feed;

	if (stocks.empty()) {
		for (const auto &security : securities) {
			if (!security.bidBook.empty() || !security.askBook.empty()) {
				feed.push_back(cref(security));
			}
		}
	} else {
		for (auto locate : stocks) {
			feed.push_back(cref(securities[locate]));
		}
	}

	return feed;
}

// Add Order
void OrderBook::order_add(uint16_t locate, uint64_t reference, uint8_t indicator, uint32_t shares,
						  uint32_t price, uint32_t /*attribution*/) {
	Order order{locate, indicator, price, shares};

	auto &security = securities[locate];
	auto &bid_book = security.bidBook;
	auto &ask_book = security.askBook;

	orders.insert({reference, order});

	if (indicator == 'B') {
		insert_price(price, shares, bid_book);
		security.bids[price] += shares;
	} else {
		insert_price(price, shares, ask_book);
		security.asks[price] += shares;
	}
}

// Order Executed
void OrderBook::order_executed(uint16_t locate, uint64_t reference, uint32_t shares,
							   uint32_t /*price*/) {
	auto &order = orders.at(reference);
	auto &security = securities[locate];

	auto &book = order.type == 'B' ? security.bidBook : security.askBook;

	auto &levels = order.type == 'B' ? security.bids : security.asks;

	remove_price(order.price, shares, book);

	levels.at(order.price) -= shares;

	if (levels.at(order.price) == 0) {
		levels.erase(order.price);
	}

	order.remaining_shares -= shares;

	if (order.remaining_shares == 0) {
		orders.erase(reference);
	}
}

// Order Cancel
void OrderBook::order_cancel(uint16_t locate, uint64_t reference, uint32_t canceled_shares) {
	auto &order = orders.at(reference);
	auto &security = securities[locate];

	auto &book = order.type == 'B' ? security.bidBook : security.askBook;

	auto &levels = order.type == 'B' ? security.bids : security.asks;

	remove_price(order.price, canceled_shares, book);

	levels.at(order.price) -= canceled_shares;

	if (levels.at(order.price) == 0) {
		levels.erase(order.price);
	}

	order.remaining_shares -= canceled_shares;

	if (order.remaining_shares == 0) {
		orders.erase(reference);
	}
}

// Order Delete
void OrderBook::order_delete(uint16_t locate, uint64_t reference) {
	auto &order = orders.at(reference);
	auto &security = securities[locate];

	auto &book = order.type == 'B' ? security.bidBook : security.askBook;

	auto &levels = order.type == 'B' ? security.bids : security.asks;

	remove_price(order.price, order.remaining_shares, book);

	levels.at(order.price) -= order.remaining_shares;

	if (levels.at(order.price) == 0) {
		levels.erase(order.price);
	}

	orders.erase(reference);
}

// Order Replace
void OrderBook::order_replace(uint16_t locate, uint64_t old_ref, uint64_t new_ref, uint32_t shares,
							  uint32_t price) {
	auto order = orders.at(old_ref);

	order_delete(order.locate, old_ref);
	order_add(locate, new_ref, order.type, shares, price);
}

// Insert price level
void OrderBook::insert_price(uint32_t price, uint32_t shares, vector<PriceLevel> &book) {
	if (book.empty()) {
		book.push_back({price, shares});
		return;
	}

	if (price > book.back().price) {
		book.push_back({price, shares});
		return;
	}

	size_t left{}, middle{}, right = book.size() - 1;

	while (left < right) {
		middle = left + (right - left) / 2;

		if (price <= book[middle].price) {
			right = middle;
		} else {
			left = middle + 1;
		}
	}

	if (book[left].price == price) {
		book[left].shares += shares;
	} else {
		book.insert(book.begin() + left, {price, shares});
	}
}

// Remove price level
void OrderBook::remove_price(uint32_t price, uint32_t shares, vector<PriceLevel> &book) {
	size_t left{}, middle{}, right = book.size() - 1;

	while (left < right) {
		middle = left + (right - left) / 2;

		if (price <= book[middle].price) {
			right = middle;
		} else {
			left = middle + 1;
		}
	}

	book[left].shares -= shares;

	if (book[left].shares == 0) {
		book.erase(book.begin() + left);
	}
}

// Add symbol to map
void OrderBook::add_symbol(uint16_t locate, uint64_t security) {
	std::string symbol;
	uint16_t temp{};

	// convert decoded int to string
	for (size_t i = 0; i < sizeof(security); i++) {
		temp = (security & 0xFFFF000000000000ULL) >> 56;
		if (temp != ' ') {
			symbol += temp;
		}
		security <<= 8;
	}
	if (!locate_to_symbol.contains(locate))
		locate_to_symbol.insert({locate, symbol});
}