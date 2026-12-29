#include "itch_decoder.hpp"
#include "itch_protocol.hpp"
#include <stdexcept>

// Read and decode a single ITCH message
std::vector<uint64_t> TotalView_ITCH_Decoder::decode_BinaryFILE(std::ifstream &file) {
	char temp;

	payload_length = 0;
	index = 0;

	// Read message length
	for (uint16_t i{}; i < 2; i++) {
		if (!file.read(&temp, 1))
			throw std::runtime_error("Cannot read message length");

		payload_length = (payload_length << 8) | static_cast<unsigned char>(temp);
	}

	if (payload_length < 11 || payload_length > buffer.size()) {
		throw std::runtime_error("Invalid payload length");
	}

	// Load payload
	if (!file.read(buffer.data(), payload_length))
		throw std::runtime_error("Incomplete payload");

	type = read_integer(1);
	stock_locate = read_integer(2);
	tracking_num = read_integer(2);
	timestamp = read_integer(6);

	return decode_payload(type, payload_length - 11);
}

// Getters
uint8_t TotalView_ITCH_Decoder::get_type() const { return type; }

uint16_t TotalView_ITCH_Decoder::get_stock_locate() const { return stock_locate; }

uint64_t TotalView_ITCH_Decoder::get_timestamp() const { return timestamp; }

// Decode big-endian integer
uint64_t TotalView_ITCH_Decoder::read_integer(uint16_t length) {
	uint64_t final{};

	for (uint16_t i{}; i < length; i++) {
		final = (final << 8) | static_cast<unsigned char>(buffer[index + i]);
	}

	index += length;
	return final;
}

// Decode individual payload fields
std::vector<uint64_t> TotalView_ITCH_Decoder::decode_payload(uint8_t format, uint16_t length) {
	std::vector<uint64_t> fields{};
	uint64_t partition = itch::partitions.at(format);

	while (length) {
		uint8_t field_len = (partition & 0x7) + 1;

		if (field_len > length) {
			throw std::runtime_error("Invalid field length");
		}

		fields.push_back(read_integer(field_len));

		partition >>= 4;
		length -= field_len;
	}

	return fields;
}