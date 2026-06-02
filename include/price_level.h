#pragma once

#include "order.h"
#include <deque>
#include <cstdint>

namespace hft {

// Represents all resting orders at a single price level (FIFO queue).
class PriceLevel {
public:
    explicit PriceLevel(uint64_t price) : price_(price), total_quantity_(0) {}

    uint64_t price()          const { return price_; }
    uint32_t totalQuantity()  const { return total_quantity_; }
    size_t   orderCount()     const { return orders_.size(); }
    bool     empty()          const { return orders_.empty(); }

    void addOrder(const Order& order) {
        orders_.push_back(order);
        total_quantity_ += order.quantity;
    }

    // Peek at the front (oldest) order
    Order& front() { return orders_.front(); }
    const Order& front() const { return orders_.front(); }

    // Remove the front order
    void popFront() {
        if (!orders_.empty()) {
            total_quantity_ -= orders_.front().quantity;
            orders_.pop_front();
        }
    }

    // Reduce the quantity of the front order (partial fill)
    void reduceFrontQuantity(uint32_t filled) {
        if (!orders_.empty()) {
            orders_.front().quantity -= filled;
            total_quantity_ -= filled;
        }
    }

    // Remove a specific order by ID (for cancellations)
    bool removeOrder(uint64_t order_id) {
        for (auto it = orders_.begin(); it != orders_.end(); ++it) {
            if (it->id == order_id) {
                total_quantity_ -= it->quantity;
                orders_.erase(it);
                return true;
            }
        }
        return false;
    }

    const std::deque<Order>& orders() const { return orders_; }

private:
    uint64_t price_;
    uint32_t total_quantity_;
    std::deque<Order> orders_;
};

} // namespace hft
