#pragma once

#include <cstdint>
#include <string>
#include <chrono>

namespace hft {

enum class Side : uint8_t { Buy, Sell };
enum class OrderType : uint8_t { Limit, Market, Cancel };

struct Order {
    uint64_t    id;
    Side        side;
    OrderType   type;
    uint64_t    price;      // price in ticks (1 tick = $0.01)
    uint32_t    quantity;
    uint64_t    timestamp;  // nanosecond timestamp

    Order() = default;
    Order(uint64_t id, Side side, OrderType type, uint64_t price,
          uint32_t quantity, uint64_t timestamp)
        : id(id), side(side), type(type), price(price),
          quantity(quantity), timestamp(timestamp) {}
};

struct Trade {
    uint64_t    trade_id;
    uint64_t    buy_order_id;
    uint64_t    sell_order_id;
    uint64_t    price;
    uint32_t    quantity;
    uint64_t    timestamp;
    Side        aggressor;  // which side initiated the trade
};

// Utility: convert tick price to human-readable string
inline std::string priceToString(uint64_t ticks) {
    uint64_t dollars = ticks / 100;
    uint64_t cents   = ticks % 100;
    return std::to_string(dollars) + "." + (cents < 10 ? "0" : "") + std::to_string(cents);
}

} // namespace hft
