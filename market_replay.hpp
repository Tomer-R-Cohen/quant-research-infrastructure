#pragma once

#include "itch_decoder.hpp"
#include "order_book.hpp"
#include <condition_variable>
#include <cstdint>
#include <fstream>
#include <iosfwd>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Checkpoint {
	OrderBook book;
	uint64_t timestamp;
	std::streampos offset;
};

struct CurrentState {
	OrderBook book;
	uint64_t timestamp;
};

class MarketReplay {
  private:
	ItchDecoder decoder;
	std::ifstream file;

	std::vector<Checkpoint> checkpoints;
	CurrentState current_state;

	std::thread playback_thread;
	std::mutex playback_mutex;
	std::condition_variable playback_cv;
	bool is_paused{false};

	bool stop_requested{false};

  public:
	~MarketReplay();

	void replay_feed(const std::string &path, std::vector<std::string> securities = {});

	void seek_state(uint64_t timestamp, std::vector<std::string> securities = {});

	void playback(double speed = 1.0);

	void play(double speed = 1.0);

	void pause();

	void prev();

	void next();

	CurrentState get_state(std::vector<std::string> securities = {});
};