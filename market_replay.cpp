#include "market_replay.hpp"
#include "itch_decoder.hpp"
#include "order_book.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std;
using namespace chrono;

// Market replay is a tool that recieves a nasdaq binary file for a trading day and
// provides a convinent way to replay it as the user wishes for, skip to any timestamp,
// change speeds of streaming, focus on individual or a set of stocks.

// Inital checkpoints loading
void MarketReplay::replay_feed(const std::string &path) {
	// handle the file
	file.close();
	file.clear();
	checkpoints.clear();
	file.open(path, std::ios::binary);
	if (!file.is_open())
		throw runtime_error("Failed to open file.");

	auto book = std::make_unique<OrderBook>();
	size_t i = 0;

	while (file.peek() != std::char_traits<char>::eof()) {
		try {
			// decode and update book
			auto payload = decoder.decode_BinaryFILE(file);
			book->book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);

			// save state every 10 million messages
			if (i % 10000000 == 0) {
				checkpoints.emplace_back(*book, decoder.get_timestamp(), file.tellg());
			}
			i++;

		} catch (const std::exception &e) {
			std::cerr << "Stopped at message: " << i << '\n';
			std::cerr << e.what() << '\n';
			break;
		}
	}
	// init default state to first checkpoint
	if (checkpoints.empty())
		throw runtime_error("Couldn't load checkpoints");

	current_state.book = checkpoints[0].book;
	current_state.timestamp = checkpoints[0].timestamp;
	file.clear();
	file.seekg(checkpoints[0].offset);
}

// find closest timestamp and decode until reaching the required time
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
		auto payload = decoder.decode_BinaryFILE(file);

		if (decoder.get_timestamp() > timestamp) {
			file.seekg(prev_offset);
			break;
		}

		closest.book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);
	}

	current_state.book = std::move(closest);
	current_state.timestamp = timestamp;
}

// Get current state of market
CurrentState MarketReplay::get_state(std::vector<std::string> /*securities*/) {
	return current_state;
}

// Advance state by one payload
void MarketReplay::next() {
	if (file.peek() == char_traits<char>::eof())
		throw runtime_error("Cannot advance to the next message. ");

	// decode and update current book and timestamp
	auto payload = decoder.decode_BinaryFILE(file);
	current_state.book.book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);
	current_state.timestamp = decoder.get_timestamp();
}

// Main thread for the market replay
void MarketReplay::playback(double speed) {
	auto begin = steady_clock::now();
	const auto initial_timestamp = nanoseconds(current_state.timestamp);

	while (true) {
		unique_lock<mutex> lock(playback_mutex);

		if (stop_requested || file.peek() == char_traits<char>::eof())
			return;

		auto payload = decoder.decode_BinaryFILE(file);
		auto payload_time = nanoseconds(decoder.get_timestamp());
		auto wait_time = payload_time - initial_timestamp;

		// Wait until the message is due, unless interrupted
		while (playback_cv.wait_until(lock, begin + wait_time / speed,
									  [this]() { return is_paused || stop_requested; })) {
			if (stop_requested)
				return;

			auto pause_begin = steady_clock::now();

			playback_cv.wait(lock, [this]() { return !is_paused || stop_requested; });

			if (stop_requested)
				return;

			// Compensate for time spent paused
			begin += steady_clock::now() - pause_begin;
		}

		current_state.book.book_feed(decoder.get_type(), decoder.get_stock_locate(), payload);

		current_state.timestamp = decoder.get_timestamp();
	}
}

// Continues the live feed from the current point of time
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

// Stops the live feed from the current point of time
void MarketReplay::pause() {
	{
		lock_guard<mutex> lock(playback_mutex);
		is_paused = true;
	}

	playback_cv.notify_one();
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