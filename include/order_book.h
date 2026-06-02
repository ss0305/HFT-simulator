#pragma once

#include "price_level.h"
#include <algorithm>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace hft {

// Location of an order in the book for O(1) lookups
struct OrderLocation {
  Side side;
  uint64_t price;
};

class OrderBook {
public:
  OrderBook() = default;

  // Add a resting order to the book (already unmatched portion)
  void addOrder(const Order &order) {
    if (order.side == Side::Buy) {
      auto it = bids_.find(order.price);
      if (it == bids_.end()) {
        auto result = bids_.emplace(order.price, PriceLevel(order.price));
        result.first->second.addOrder(order);
      } else {
        it->second.addOrder(order);
      }
    } else {
      auto it = asks_.find(order.price);
      if (it == asks_.end()) {
        auto result = asks_.emplace(order.price, PriceLevel(order.price));
        result.first->second.addOrder(order);
      } else {
        it->second.addOrder(order);
      }
    }
    order_index_[order.id] = {order.side, order.price};
  }

  // Cancel an order by ID
  bool cancelOrder(uint64_t order_id) {
    auto loc_it = order_index_.find(order_id);
    if (loc_it == order_index_.end())
      return false;

    auto &loc = loc_it->second;
    bool removed = false;

    if (loc.side == Side::Buy) {
      auto it = bids_.find(loc.price);
      if (it != bids_.end()) {
        removed = it->second.removeOrder(order_id);
        if (it->second.empty())
          bids_.erase(it);
      }
    } else {
      auto it = asks_.find(loc.price);
      if (it != asks_.end()) {
        removed = it->second.removeOrder(order_id);
        if (it->second.empty())
          asks_.erase(it);
      }
    }

    if (removed)
      order_index_.erase(loc_it);
    return removed;
  }

  // Best bid / ask
  bool hasBid() const { return !bids_.empty(); }
  bool hasAsk() const { return !asks_.empty(); }

  uint64_t getBestBid() const { return bids_.begin()->first; }
  uint64_t getBestAsk() const { return asks_.begin()->first; }

  uint32_t getBestBidQty() const {
    return bids_.begin()->second.totalQuantity();
  }
  uint32_t getBestAskQty() const {
    return asks_.begin()->second.totalQuantity();
  }

  uint64_t getSpread() const {
    if (!hasBid() || !hasAsk())
      return 0;
    return getBestAsk() - getBestBid();
  }

  uint64_t getMidPrice() const {
    if (!hasBid() || !hasAsk())
      return 0;
    return (getBestBid() + getBestAsk()) / 2;
  }

  // Access internal maps (for matching engine)
  std::map<uint64_t, PriceLevel, std::greater<uint64_t>> &bids() {
    return bids_;
  }
  std::map<uint64_t, PriceLevel> &asks() { return asks_; }
  std::unordered_map<uint64_t, OrderLocation> &orderIndex() {
    return order_index_;
  }

  // Print a snapshot of the top N levels
  void printBook(int levels = 5) const;

  // Get total number of resting orders
  size_t totalOrders() const { return order_index_.size(); }

private:
  // Bids: sorted descending (highest first)
  std::map<uint64_t, PriceLevel, std::greater<uint64_t>> bids_;
  // Asks: sorted ascending (lowest first)
  std::map<uint64_t, PriceLevel> asks_;
  // Order ID -> location for O(1) cancel
  std::unordered_map<uint64_t, OrderLocation> order_index_;
};

} // namespace hft
