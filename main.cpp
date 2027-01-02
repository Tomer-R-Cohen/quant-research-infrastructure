#include "market_replay.hpp"
#include "portfolio.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace std;
using namespace chrono;

void test_portfolio() {
	Portfolio portfolio;
	constexpr uint64_t scale = 10000;

	// TEST 1: Initial state
	assert(portfolio.get_capital() == 0);
	assert(portfolio.get_shares("AAPL") == 0);

	// TEST 2: Capital management
	portfolio.add_capital(1000 * scale);
	portfolio.remove_capital(100 * scale);

	assert(portfolio.get_capital() == 900 * scale);

	// TEST 3: Buying securities
	portfolio.buy("AAPL", 5, 100 * scale);
	portfolio.buy("AMD", 2, 50 * scale);

	assert(portfolio.get_capital() == 300 * scale);
	assert(portfolio.get_shares("AAPL") == 5);
	assert(portfolio.get_shares("AMD") == 2);

	// TEST 4: Holdings valuation
	assert(portfolio.get_holdings_value({{"AAPL", 120 * scale}, {"AMD", 60 * scale}}) ==
		   720 * scale);

	// TEST 5: Partial valuation
	assert(portfolio.get_holdings_value({{"AAPL", 120 * scale}}) == 600 * scale);

	// TEST 6: Selling securities
	portfolio.sell("AAPL", 2, 120 * scale);

	assert(portfolio.get_shares("AAPL") == 3);
	assert(portfolio.get_capital() == 540 * scale);

	// TEST 7: Closing a position
	portfolio.sell("AAPL", 3, 120 * scale);

	assert(portfolio.get_shares("AAPL") == 0);
	assert(portfolio.get_capital() == 900 * scale);

	// TEST 8: Insufficient capital
	try {
		portfolio.buy("AMD", 100, 50 * scale);
		assert(false);
	} catch (const std::invalid_argument &) {
	}

	// TEST 9: Insufficient holdings
	try {
		portfolio.sell("AMD", 10, 50 * scale);
		assert(false);
	} catch (const std::invalid_argument &) {
	}

	// TEST 10: Selling an unowned security
	try {
		portfolio.sell("NVDA", 1, 100 * scale);
		assert(false);
	} catch (const std::invalid_argument &) {
	}

	// TEST 11: Excessive withdrawal
	try {
		portfolio.remove_capital(1000 * scale);
		assert(false);
	} catch (const std::invalid_argument &) {
	}

	// TEST 12: Failed operations must not modify state
	assert(portfolio.get_capital() == 900 * scale);
	assert(portfolio.get_shares("AMD") == 2);

	cout << "All portfolio tests passed\n";
}

int main() {

	test_portfolio();

	auto replay = make_unique<MarketReplay>();

	// TEST 1: Filtered checkpoint generation
	auto start = steady_clock::now();

	replay->replay_feed("data/07302019.NASDAQ_ITCH50", {"AAPL", "AMD"});

	cout << "Checkpoint generation: " << duration<double>(steady_clock::now() - start).count()
		 << " seconds\n";

	// TEST 2: Seek to 10:30 AM
	uint64_t timestamp = (10 * 3600ULL + 30 * 60ULL) * 1000000000ULL;

	start = steady_clock::now();

	replay->seek_state(timestamp, {});

	cout << "Seek time: " << duration<double>(steady_clock::now() - start).count() << " seconds\n";

	auto state = replay->get_state();
	auto feed = state.book.get_feed();

	assert(state.timestamp == timestamp);
	assert(feed.size() == 2);

	cout << "Active securities: " << feed.size() << '\n';

	// TEST 3: Print selected order books
	// for (const auto &entry : feed) {
	// 	const auto &security = entry.get();

	// 	cout << "\nBIDS:\n";
	// 	for (auto it = security.bidBook.rbegin(); it != security.bidBook.rend(); ++it) {
	// 		cout << it->price / 10000.0 << " | " << it->shares << '\n';
	// 	}

	// 	cout << "\nASKS:\n";
	// 	for (const auto &level : security.askBook) {
	// 		cout << level.price / 10000.0 << " | " << level.shares << '\n';
	// 	}
	// }

	// TEST 4: Sequential advancement
	for (size_t i = 0; i < 10000; i++)
		replay->next();

	auto new_state = replay->get_state();

	assert(new_state.timestamp >= timestamp);
	assert(new_state.book.get_feed().size() <= 2);

	// TEST 5: Seek backward
	replay->seek_state(timestamp, {});

	assert(replay->get_state().timestamp == timestamp);
	assert(replay->get_state().book.get_feed().size() == 2);

	cout << "\nAll tests passed\n";

	// TEST 6: Strategy subscriptions
	size_t aapl_calls = 0;
	size_t amd_calls = 0;
	size_t second_strategy_calls = 0;

	auto aapl = state.book.get_locate("AAPL");
	auto amd = state.book.get_locate("AMD");

	replay->subscribe(aapl, [&](const Security &) { aapl_calls++; });

	replay->subscribe(amd, [&](const Security &) { amd_calls++; });

	replay->subscribe(aapl, [&](const Security &) { second_strategy_calls++; });

	for (size_t i = 0; i < 100000; i++)
		replay->next();

	assert(aapl_calls > 0);
	assert(amd_calls > 0);
	assert(aapl_calls == second_strategy_calls);

	cout << "AAPL callbacks: " << aapl_calls << '\n';
	cout << "AMD callbacks: " << amd_calls << '\n';

	// TEST 7: Seeking should not trigger strategies
	auto previous_calls = aapl_calls + amd_calls;

	replay->seek_state(timestamp);

	assert(aapl_calls + amd_calls == previous_calls);

	cout << "Subscription tests passed\n";

	return 0;
}