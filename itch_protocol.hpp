#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

namespace itch {

// Each byte msb contains the type of partition - alpha, which is a string
// and the last 3 bits which represent the length of the partition.
// During decoding stage we add 1 to the last 3 bits to adjust range from 1-8.

inline const std::unordered_map<unsigned char, uint64_t> partitions{
	{'S', 0x8},				 // System Event
	{'R', 0x8388888988388F}, // Stock Directory
	{'H', 0xB88F},			 // Stock Trading Action
	{'Y', 0x8F},			 // Reg SHO Restriction
	{'L', 0x888FB},			 // Market Participant Position
	{'V', 0x777},			 // MWCB Decline Level
	{'W', 0x8},				 // MWCB Status
	{'K', 0x383F},			 // Quoting Period Update
	{'J', 0x3333F},			 // LULD Auction Collar
	{'h', 0x88F},			 // Operational Halt
	{'A', 0x3F387},			 // Add Order - No MPID Attribution
	{'F', 0xB3F387},		 // Add Order with MPID Attribution
	{'E', 0x737},			 // Order Executed
	{'C', 0x38737},			 // Order Executed With Price
	{'X', 0x37},			 // Order Cancel
	{'D', 0x7},				 // Order Delete
	{'U', 0x3377},			 // Order Replace
	{'P', 0x73F387},		 // Trade (Non-Cross)
	{'Q', 0x873F7},			 // Cross Trade
	{'B', 0x7},				 // Broken Trade
	{'I', 0x88333F877},		 // Net Order Imbalance Indicator
	{'N', 0x8F},			 // Retail Price Improvement Indicator
	{'O', 0x3373338F}		 // Direct Listing Price Discovery
};

// An optional mapping for a formated printing of the payload
inline const std::unordered_map<unsigned char, std::string> format_strings{
	{'S', "System event | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Event code: {}"},

	{'R', "Stock directory | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Stock: {} | Market category: {} | Financial status: {} "
		  "| Round lot size: {} | Round lots only: {} | Issue classification: {} "
		  "| Issue subtype: {} | Authenticity: {} | Short sale threshold: {} "
		  "| IPO flag: {} | LULD reference price tier: {} | ETP flag: {} "
		  "| ETP leverage factor: {} | Inverse indicator: {}"},

	{'H', "Stock trading action | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Stock: {} | Trading state: {} | Reserved: {} | Reason: {}"},

	{'Y', "Reg SHO restriction | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Stock: {} | Reg SHO action: {}"},

	{'L', "Market participant position | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| MPID: {} | Stock: {} | Primary market maker: {} "
		  "| Market maker mode: {} | Market participant state: {}"},

	{'V', "MWCB decline level | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Level 1: {} | Level 2: {} | Level 3: {}"},

	{'W', "MWCB status | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Breached level: {}"},

	{'K', "Quoting period update | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Stock: {} | IPO quotation release time: {} "
		  "| IPO quotation release qualifier: {} | IPO price: {}"},

	{'J', "LULD auction collar | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Stock: {} | Auction collar reference price: {} "
		  "| Upper auction collar price: {} | Lower auction collar price: {} "
		  "| Auction collar extension: {}"},

	{'h', "Operational halt | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Stock: {} | Market code: {} | Operational halt action: {}"},

	{'A', "Add order | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Order reference number: {} | Buy/sell indicator: {} "
		  "| Shares: {} | Stock: {} | Price: {}"},

	{'F',
	 "Add order with MPID attribution | Stock locate: {} | Tracking number: {} | Timestamp: {} "
	 "| Order reference number: {} | Buy/sell indicator: {} "
	 "| Shares: {} | Stock: {} | Price: {} | Attribution: {}"},

	{'E', "Order executed | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Order reference number: {} | Executed shares: {} | Match number: {}"},

	{'C', "Order executed with price | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Order reference number: {} | Executed shares: {} | Match number: {} "
		  "| Printable: {} | Execution price: {}"},

	{'X', "Order cancel | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Order reference number: {} | Cancelled shares: {}"},

	{'D', "Order delete | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Order reference number: {}"},

	{'U', "Order replace | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Original order reference number: {} | New order reference number: {} "
		  "| Shares: {} | Price: {}"},

	{'P', "Non-cross trade | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Order reference number: {} | Buy/sell indicator: {} "
		  "| Shares: {} | Stock: {} | Price: {} | Match number: {}"},

	{'Q', "Cross trade | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Shares: {} | Stock: {} | Cross price: {} | Match number: {} "
		  "| Cross type: {}"},

	{'B', "Broken trade | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Match number: {}"},

	{'I', "Net order imbalance indicator | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Paired shares: {} | Imbalance shares: {} | Imbalance direction: {} "
		  "| Stock: {} | Far price: {} | Near price: {} | Current reference price: {} "
		  "| Cross type: {} | Price variation indicator: {}"},

	{'N', "Retail price improvement indicator | Stock locate: {} | Tracking number: {} | "
		  "Timestamp: {} "
		  "| Stock: {} | Interest flag: {}"},

	{'O', "Direct listing price discovery | Stock locate: {} | Tracking number: {} | Timestamp: {} "
		  "| Stock: {} | Open eligibility status: {} | Minimum allowable price: {} "
		  "| Maximum allowable price: {} | Near execution price: {} "
		  "| Near execution time: {} | Lower price range collar: {} "
		  "| Upper price range collar: {}"}};

} // namespace itch