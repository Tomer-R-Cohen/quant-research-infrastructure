#include "market_replay.hpp"
#include "itch_decoder.hpp"
#include "order_book.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace std;
using namespace chrono;

// Load the recording and generate checkpoints for the selected securities
void MarketReplay::replay_feed(const std::string &path, std::vector<std::string> securities) {
	file.close();
	file.clear();
	checkpoints.clear();
	file.open(path, std::ios::binary);
	if (!file.is_open())
		throw runtime_error("Failed to open file.");

	selected_symbols = std::move(securities);

	auto book = std::make_unique<OrderBook>();
	size_t i = 0;

	while (file.peek() != std::char_traits<char>::eof()) {
		try {
			const auto &payload = decoder.decode_BinaryFILE(file);
			book->book_feed(payload.type, payload.stock_locate, payload.payload, selected_symbols);

			// Save state every 10 million messages.
			if (i % 10000000 == 0) {
				checkpoints.emplace_back(*book, payload.timestamp, file.tellg());
			}
			i++;

		} catch (const std::exception &e) {
			std::cerr << "Stopped at message: " << i << '\n';
			std::cerr << e.what() << '\n';
			break;
		}
	}

	if (checkpoints.empty())
		throw runtime_error("Couldn't load checkpoints");

	current_state.book = checkpoints[0].book;
	current_state.timestamp = checkpoints[0].timestamp;
	file.clear();
	file.seekg(checkpoints[0].offset);
}

// Restore the closest checkpoint and replay up to the requested timestamp
void MarketReplay::seek_state(uint64_t timestamp, vector<string> /*securities*/) {
	if (checkpoints.empty() || timestamp < checkpoints.front().timestamp)
		throw out_of_range("Timestamp out of range");

	size_t i = 0;

	while (i + 1 < checkpoints.size() && checkpoints[i + 1].timestamp <= timestamp) {
		i++;
	}

	OrderBook closest = checkpoints[i].book;

	file.clear();
	file.seekg(checkpoints[i].offset);

	while (file.peek() != char_traits<char>::eof()) {
		auto prev_offset = file.tellg();
		const auto &payload = decoder.decode_BinaryFILE(file);

		if (payload.timestamp > timestamp) {
			file.seekg(prev_offset);
			break;
		}

		closest.book_feed(payload.type, payload.stock_locate, payload.payload, selected_symbols);
	}

	current_state.book = std::move(closest);
	current_state.timestamp = timestamp;
}

CurrentState MarketReplay::get_state(std::vector<std::string> /*securities*/) {
	return current_state;
}

// Advance by one message
void MarketReplay::next() {
	if (file.peek() == char_traits<char>::eof())
		throw runtime_error("Cannot advance to the next message.");

	const auto &payload = decoder.decode_BinaryFILE(file);
	current_state.book.book_feed(payload.type, payload.stock_locate, payload.payload,
								 selected_symbols);
	current_state.timestamp = payload.timestamp;
	notify_subscribers(payload.stock_locate);
}

// Playback worker thread
void MarketReplay::playback(double speed) {
	auto begin = steady_clock::now();
	const auto initial_timestamp = nanoseconds(current_state.timestamp);

	while (true) {
		unique_lock<mutex> lock(playback_mutex);

		if (stop_requested || file.peek() == char_traits<char>::eof())
			return;

		auto payload = decoder.decode_BinaryFILE(file);
		auto payload_time = nanoseconds(payload.timestamp);
		auto wait_time = payload_time - initial_timestamp;

		while (playback_cv.wait_until(lock, begin + wait_time / speed,
									  [this]() { return is_paused || stop_requested; })) {
			if (stop_requested)
				return;

			auto pause_begin = steady_clock::now();
			playback_cv.wait(lock, [this]() { return !is_paused || stop_requested; });

			if (stop_requested)
				return;

			begin += steady_clock::now() - pause_begin;
		}

		current_state.book.book_feed(payload.type, payload.stock_locate, payload.payload,
									 selected_symbols);
		current_state.timestamp = payload.timestamp;
		notify_subscribers(payload.stock_locate);
	}
}

void MarketReplay::play(double speed) {
	if (speed <= 0)
		throw invalid_argument("Playback speed must be positive");

	if (!playback_thread.joinable())
		playback_thread = std::thread(&MarketReplay::playback, this, speed);

	{
		lock_guard<mutex> lock(playback_mutex);
		is_paused = false;
	}

	playback_cv.notify_one();
}

void MarketReplay::pause() {
	{
		lock_guard<mutex> lock(playback_mutex);
		is_paused = true;
	}

	playback_cv.notify_one();
}

void MarketReplay::subscribe(uint16_t locate, Callback callback) {
	subscribers[locate].push_back(std::move(callback));
}

void MarketReplay::notify_subscribers(uint16_t locate) {
	auto it = subscribers.find(locate);

	if (it == subscribers.end())
		return;

	const auto &security = current_state.book.get_security(locate);

	for (const auto &callback : it->second) {
		callback(security);
	}
}

MarketReplay::~MarketReplay() {
	{
		lock_guard<mutex> lock(playback_mutex);
		stop_requested = true;
	}

	playback_cv.notify_one();

	if (playback_thread.joinable())
		playback_thread.join();
}
