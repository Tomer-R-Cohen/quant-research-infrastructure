#include "itch_decoder.hpp"
#include "itch_protocol.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>

// Read and decode a single ITCH message
const DecodedMessage &ItchDecoder::decode_BinaryFILE(std::ifstream &file) {
	// find payload length
	uint16_t temp;
	index = 0;

	if (!file.read(reinterpret_cast<char *>(&temp), sizeof(temp)))
		throw std::runtime_error("Cannot read message length");

	uint16_t payload_length = ((temp & 0xFF00) >> 8) | ((temp & 0xFF) << 8);

	// Read message length
	if (payload_length < 11 || payload_length > buffer.size())
		throw std::runtime_error("Invalid payload length");

	// Load payload
	if (!file.read(buffer.data(), payload_length))
		throw std::runtime_error("Incomplete payload");

	decoded_message.type = read_integer(1);
	decoded_message.stock_locate = read_integer(2);
	index += 2;
	decoded_message.timestamp = read_integer(6);

	decode_payload(decoded_message.type, payload_length - 11);

	return decoded_message;
}

// Decode big-endian integer
uint64_t ItchDecoder::read_integer(uint16_t length) {
	uint64_t final{};

	for (uint16_t i{}; i < length; i++) {
		final = (final << 8) | static_cast<unsigned char>(buffer[index + i]);
	}

	index += length;
	return final;
}

// Decode individual payload fields
void ItchDecoder::decode_payload(uint8_t format, uint16_t length) {
	uint64_t partition = itch::partitions.at(format);

	size_t i = 0;
	while (length) {
		auto field_len = (partition & 0x7) + 1;
		if (field_len > length)
			throw std::runtime_error("Invalid field length");

		decoded_message.payload.at(i) = read_integer(field_len);
		partition >>= 4;
		length -= field_len;
		i++;
	}
}