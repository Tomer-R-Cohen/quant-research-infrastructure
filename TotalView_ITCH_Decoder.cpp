#include "itch_protocol.hpp"
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <variant>
#include <vector>

// The ITCH decoder recieves a stream of bytes while each field is streamed in big endian format
// BinaryFile is a file which format starts with the length of the message, represented in the
// first two bytes, followed by the payload. The decoder copies into the memory and perform the
// decoding.

class TotalView_ITCH_Decoder {
	uint16_t payload_length{};
	uint8_t type{};
	uint16_t stock_locate{}, tracking_num{};
	uint64_t timestamp{};
	std::array<char, 51> buffer; // max payload is 2 bytes for length + 49 for fields
	uint16_t index{};

	public:
	std::vector<std::variant<uint64_t, std::string>> decode_BinaryFILE(std::ifstream &file) {
		char temp;

		// loads and swaps the first two bytes to get the length of the payload
		for (uint16_t i{}; i < 2; i++) {
			file.read(&temp, 1);
			payload_length = (payload_length << 8) | static_cast<unsigned char>(temp);
		}

		if (payload_length < 11 || payload_length > buffer.size()) {
			throw std::runtime_error("Invalid payload length");
		}

		// preload payload to the stack
		file.read(buffer.data(), payload_length);

		type = read_integer(1);
		stock_locate = read_integer(2);
		tracking_num = read_integer(2);
		timestamp = read_integer(6);

		return decode_payload(type, payload_length - 11);
	}

	private:
	// concats n bytes recieved as big endian
	uint64_t read_integer(uint16_t length) {
		uint64_t final{};

		for (uint16_t i{}; i < length; i++) {
			final = (final << 8) | static_cast<unsigned char>(buffer[index + i]);
		}
		index += length;

		return final;
	}

	std::vector<std::variant<uint64_t, std::string>> decode_payload(uint8_t format,
																	uint16_t length) {
		std::vector<std::variant<uint64_t, std::string>> fields{};
		uint64_t partition = itch::partitions.at(format);
		uint8_t field_len{};
		uint64_t field{};

		while (length) {

			// decoding info is described with a 4 bit int, msb represents the type
			// and last 3 describe the length in bytes
			field_len = (partition & 0x7) + 1;

			if (field_len > length) {
				throw std::runtime_error("Invalid field length");
			}

			// Decode the field
			field = read_integer(field_len);
			if (partition & 0x8) {
				fields.push_back(decode_alpha(field, field_len));
			} else {
				fields.push_back(field);
			}

			partition >>= 4; // continue to next 4 bits
			length -= field_len;
		}
		index = {};
		return fields;
	}

	std::string decode_alpha(uint64_t field, uint8_t length) {
		std::string final{};
		for (uint8_t i{}; i < length; i++) {
			final += static_cast<char>(field & 0xFF);
			field >>= 8;
		}
		reverse(final.begin(), final.end());
		return final;
	}
};

int main() {

	std::ifstream f("07302019.NASDAQ_ITCH50", std::ios::binary | std::ios::in);

	if (!f.is_open()) {
		std::cout << "Couldn't open file.";
		return 1;
	}

	TotalView_ITCH_Decoder decoder;

	int i{};
	auto start = std::chrono::steady_clock::now();

	while (i < 1000000) {
		auto decoded = decoder.decode_BinaryFILE(f);

		// std::cout << "Message type: " << static_cast<char>(decoder.type)
		// 		  << " | Stock locate: " << decoder.stock_locate
		// 		  << " | Tracking number: " << decoder.tracking_num
		// 		  << " | Timestamp: " << decoder.timestamp << " | Payload: ";

		// for (const auto &field : decoded) {
		// 	std::visit([](const auto &value) { std::cout << value << " "; }, field);
		// }
		// std::cout << '\n';
		i++;
	}
	auto end = std::chrono::steady_clock::now();

	std::chrono::duration<double> elapsed = end - start;
	std::cout << "Elapsed time: " << elapsed.count() << " seconds\n";
	std::cout << "Average per minute: " << float(i) / elapsed.count() * 60.0 << "\n";

	return 0;
}