#pragma once

#include <array>
#include <cstdint>
#include <fstream>
#include <vector>

class TotalView_ITCH_Decoder {
	private:
	uint16_t payload_length{};
	uint8_t type{};
	uint16_t stock_locate{}, tracking_num{};
	uint64_t timestamp{};
	std::array<char, 51> buffer;
	uint16_t index{};

	uint64_t read_integer(uint16_t length);

	std::vector<uint64_t> decode_payload(uint8_t format, uint16_t length);

	public:
	std::vector<uint64_t> decode_BinaryFILE(std::ifstream &file);

	uint8_t get_type() const;
	uint16_t get_stock_locate() const;
	uint64_t get_timestamp() const;
};