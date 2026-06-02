#include "matching_engine.h"
#include <algorithm>

namespace hft {

MatchingEngine::MatchingEngine()
    : next_trade_id_(1), trade_count_(0), trade_volume_(0) {}

std::vector<Trade> MatchingEngine::submitOrder(Order order) {
  if (order.type == OrderType::Cancel) {
    cancelOrder(order.id);
    return {};
  }

  std::vector<Trade> trades;

  if (order.side == Side::Buy) {
    trades = matchBuy(order);
  } else {
    trades = matchSell(order);
  }

  // If limit order has residual quantity, rest it on the book
  if (order.quantity > 0 && order.type == OrderType::Limit) {
    book_.addOrder(order);
  }

  return trades;
}

bool MatchingEngine::cancelOrder(uint64_t order_id) {
  return book_.cancelOrder(order_id);
}

std::vector<Trade> MatchingEngine::matchBuy(Order &order) {
  std::vector<Trade> trades;
  auto &asks = book_.asks();

  while (order.quantity > 0 && !asks.empty()) {
    auto it = asks.begin();
    auto &level = it->second;

    // For limit orders, check price constraint
    if (order.type == OrderType::Limit && it->first > order.price) {
      break; // no more matchable asks
    }

    while (order.quantity > 0 && !level.empty()) {
      auto &resting = level.front();
      uint32_t fill_qty = std::min(order.quantity, resting.quantity);

      trades.push_back(createTrade(order.id, resting.id, resting.price,
                                   fill_qty, order.timestamp, Side::Buy));

      order.quantity -= fill_qty;
      trade_count_++;
      trade_volume_ += fill_qty;

      if (fill_qty == resting.quantity) {
        // Full fill of resting order
        book_.orderIndex().erase(resting.id);
        level.popFront();
      } else {
        // Partial fill of resting order
        level.reduceFrontQuantity(fill_qty);
      }
    }

    if (level.empty()) {
      asks.erase(it);
    }
  }

  return trades;
}

std::vector<Trade> MatchingEngine::matchSell(Order &order) {
  std::vector<Trade> trades;
  auto &bids = book_.bids();

  while (order.quantity > 0 && !bids.empty()) {
    auto it = bids.begin(); // highest bid
    auto &level = it->second;

    // For limit orders, check price constraint
    if (order.type == OrderType::Limit && it->first < order.price) {
      break; // no more matchable bids
    }

    while (order.quantity > 0 && !level.empty()) {
      auto &resting = level.front();
      uint32_t fill_qty = std::min(order.quantity, resting.quantity);

      trades.push_back(createTrade(resting.id, order.id, resting.price,
                                   fill_qty, order.timestamp, Side::Sell));

      order.quantity -= fill_qty;
      trade_count_++;
      trade_volume_ += fill_qty;

      if (fill_qty == resting.quantity) {
        book_.orderIndex().erase(resting.id);
        level.popFront();
      } else {
        level.reduceFrontQuantity(fill_qty);
      }
    }

    if (level.empty()) {
      bids.erase(it);
    }
  }

  return trades;
}

Trade MatchingEngine::createTrade(uint64_t buy_id, uint64_t sell_id,
                                  uint64_t price, uint32_t qty,
                                  uint64_t timestamp, Side aggressor) {
  return Trade{next_trade_id_++, buy_id,   sell_id, price, qty,
               timestamp,        aggressor};
}

} // namespace hft
