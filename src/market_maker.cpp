#include "market_maker.h"
#include <cmath>
#include <iomanip>
#include <iostream>


namespace hft {

MarketMaker::MarketMaker(MatchingEngine &engine, uint32_t spread_ticks,
                         uint32_t order_size, int32_t max_inventory,
                         double skew_factor)
    : engine_(engine), spread_ticks_(spread_ticks), order_size_(order_size),
      max_inventory_(max_inventory), skew_factor_(skew_factor), inventory_(0),
      realized_pnl_(0.0), avg_entry_price_(0.0), next_order_id_base_(1000000),
      active_bid_id_(0), active_ask_id_(0), total_trades_(0), total_quotes_(0),
      total_cancels_(0) {}

std::vector<Trade> MarketMaker::onTick(uint64_t tick, uint64_t reference_mid) {
  std::vector<Trade> all_trades;

  cancelStaleQuotes();

  double inventory_skew = skew_factor_ * (double)inventory_;
  int64_t skew_ticks = (int64_t)std::round(inventory_skew);

  uint64_t half_spread = spread_ticks_ / 2;
  int64_t bid_price =
      (int64_t)reference_mid - (int64_t)half_spread - skew_ticks;
  int64_t ask_price =
      (int64_t)reference_mid + (int64_t)half_spread - skew_ticks;

  if (bid_price < 1)
    bid_price = 1;
  if (ask_price <= bid_price)
    ask_price = bid_price + 1;

  if (inventory_ < max_inventory_) {
    active_bid_id_ = next_order_id_base_++;
    Order bid_order(active_bid_id_, Side::Buy, OrderType::Limit,
                    (uint64_t)bid_price, order_size_, tick);
    auto trades = engine_.submitOrder(bid_order);
    if (!trades.empty()) {
      recordFills(trades, Side::Buy);
      all_trades.insert(all_trades.end(), trades.begin(), trades.end());
    }
    total_quotes_++;
  }

  if (inventory_ > -max_inventory_) {
    active_ask_id_ = next_order_id_base_++;
    Order ask_order(active_ask_id_, Side::Sell, OrderType::Limit,
                    (uint64_t)ask_price, order_size_, tick);
    auto trades = engine_.submitOrder(ask_order);
    if (!trades.empty()) {
      recordFills(trades, Side::Sell);
      all_trades.insert(all_trades.end(), trades.begin(), trades.end());
    }
    total_quotes_++;
  }

  return all_trades;
}

void MarketMaker::cancelStaleQuotes() {
  if (active_bid_id_ != 0) {
    if (engine_.cancelOrder(active_bid_id_))
      total_cancels_++;
    active_bid_id_ = 0;
  }
  if (active_ask_id_ != 0) {
    if (engine_.cancelOrder(active_ask_id_))
      total_cancels_++;
    active_ask_id_ = 0;
  }
}

void MarketMaker::recordFills(const std::vector<Trade> &trades,
                              Side quote_side) {
  for (size_t i = 0; i < trades.size(); ++i) {
    const auto &trade = trades[i];
    total_trades_++;
    double fill_price = (double)trade.price;
    int32_t fill_qty = (int32_t)trade.quantity;

    if (quote_side == Side::Buy) {
      if (inventory_ >= 0) {
        double total_cost =
            avg_entry_price_ * (double)inventory_ + fill_price * fill_qty;
        inventory_ += fill_qty;
        avg_entry_price_ = total_cost / (double)inventory_;
      } else {
        realized_pnl_ += (avg_entry_price_ - fill_price) * fill_qty;
        inventory_ += fill_qty;
        if (inventory_ == 0)
          avg_entry_price_ = 0.0;
        else if (inventory_ > 0)
          avg_entry_price_ = fill_price;
      }
    } else {
      if (inventory_ <= 0) {
        double total_cost =
            avg_entry_price_ * (double)(-inventory_) + fill_price * fill_qty;
        inventory_ -= fill_qty;
        avg_entry_price_ = total_cost / (double)(-inventory_);
      } else {
        realized_pnl_ += (fill_price - avg_entry_price_) * fill_qty;
        inventory_ -= fill_qty;
        if (inventory_ == 0)
          avg_entry_price_ = 0.0;
        else if (inventory_ < 0)
          avg_entry_price_ = fill_price;
      }
    }
  }
}

MarketMakerStats MarketMaker::getStats() const {
  double unrealized = 0.0;
  if (inventory_ != 0 && engine_.book().hasBid() && engine_.book().hasAsk()) {
    double mid = (double)engine_.book().getMidPrice();
    if (inventory_ > 0) {
      unrealized = (mid - avg_entry_price_) * (double)inventory_;
    } else {
      unrealized = (avg_entry_price_ - mid) * (double)(-inventory_);
    }
  }
  return {inventory_,         realized_pnl_ / 100.0,
          unrealized / 100.0, (realized_pnl_ + unrealized) / 100.0,
          total_trades_,      total_quotes_,
          total_cancels_};
}

void MarketMaker::printSummary() const {
  auto stats = getStats();

  std::cout << "\n";
  std::cout
      << "  "
         "\033[1;35m+==============================================+\033[0m\n";
  std::cout << "  \033[1;35m|\033[0m     \033[1;37m>> MARKET MAKER PERFORMANCE "
               "<<\033[0m           \033[1;35m|\033[0m\n";
  std::cout
      << "  "
         "\033[1;35m+==============================================+\033[0m\n";

  std::cout << "  \033[1;35m|\033[0m  Inventory        : "
            << (stats.inventory >= 0 ? "\033[32m" : "\033[31m") << std::setw(10)
            << stats.inventory
            << "\033[0m                 \033[1;35m|\033[0m\n";

  std::cout << "  \033[1;35m|\033[0m  Realized P&L     : "
            << (stats.realized_pnl >= 0 ? "\033[32m$" : "\033[31m-$")
            << std::fixed << std::setprecision(2) << std::setw(9)
            << std::abs(stats.realized_pnl)
            << "\033[0m                 \033[1;35m|\033[0m\n";

  std::cout << "  \033[1;35m|\033[0m  Unrealized P&L   : "
            << (stats.unrealized_pnl >= 0 ? "\033[32m$" : "\033[31m-$")
            << std::fixed << std::setprecision(2) << std::setw(9)
            << std::abs(stats.unrealized_pnl)
            << "\033[0m                 \033[1;35m|\033[0m\n";

  std::cout << "  \033[1;35m|\033[0m  \033[1;37mTotal P&L\033[0m         : "
            << (stats.total_pnl >= 0 ? "\033[1;32m$" : "\033[1;31m-$")
            << std::fixed << std::setprecision(2) << std::setw(9)
            << std::abs(stats.total_pnl)
            << "\033[0m                 \033[1;35m|\033[0m\n";

  std::cout
      << "  "
         "\033[1;35m+==============================================+\033[0m\n";
  std::cout << "  \033[1;35m|\033[0m  Total Trades     : "
            << "\033[37m" << std::setw(10) << stats.total_trades
            << "\033[0m                 \033[1;35m|\033[0m\n";
  std::cout << "  \033[1;35m|\033[0m  Quotes Placed    : "
            << "\033[37m" << std::setw(10) << stats.total_quotes
            << "\033[0m                 \033[1;35m|\033[0m\n";
  std::cout << "  \033[1;35m|\033[0m  Quotes Cancelled : "
            << "\033[37m" << std::setw(10) << stats.total_cancels
            << "\033[0m                 \033[1;35m|\033[0m\n";
  std::cout
      << "  "
         "\033[1;35m+==============================================+\033[0m\n";
}

} // namespace hft
