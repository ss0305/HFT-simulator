#pragma once

#include "order_book.h"
#include <cstdint>
#include <vector>


namespace hft {

class MatchingEngine {
public:
  MatchingEngine();

  // Submit an order — returns any resulting trades
  std::vector<Trade> submitOrder(Order order);

  // Cancel an existing order
  bool cancelOrder(uint64_t order_id);

  // Access the order book
  OrderBook &book() { return book_; }
  const OrderBook &book() const { return book_; }

  // Statistics
  uint64_t totalTradeCount() const { return trade_count_; }
  uint64_t totalTradeVolume() const { return trade_volume_; }

private:
  std::vector<Trade> matchBuy(Order &order);
  std::vector<Trade> matchSell(Order &order);
  Trade createTrade(uint64_t buy_id, uint64_t sell_id, uint64_t price,
                    uint32_t qty, uint64_t timestamp, Side aggressor);

  OrderBook book_;
  uint64_t next_trade_id_;
  uint64_t trade_count_;
  uint64_t trade_volume_;
};

} // namespace hft
