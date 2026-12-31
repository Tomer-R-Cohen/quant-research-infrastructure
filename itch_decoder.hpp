#pragma once

#include <array>
#include <cstdint>
#include <fstream>

struct DecodedMessage {
	uint8_t type;
	uint16_t stock_locate;
	uint64_t timestamp;
	std::array<uint64_t, 18> payload;
};

class ItchDecoder {
  private:
	std::array<char, 64> buffer;

	uint8_t index{};
	DecodedMessage decoded_message;

	uint64_t read_integer(uint16_t length);

	void decode_payload(uint8_t format, uint16_t length);

  public:
	const DecodedMessage &decode_BinaryFILE(std::ifstream &file);
};