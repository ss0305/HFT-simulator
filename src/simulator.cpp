#include "simulator.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace hft {

Simulator::Simulator(const SimulationConfig &config)
    : config_(config), rng_(config.random_seed),
      current_mid_(config.initial_price), next_order_id_(1),
      noise_orders_sent_(0) {
  market_maker_ = std::make_unique<MarketMaker>(
      engine_, config.mm_spread, config.mm_order_size, config.mm_max_inventory,
      config.mm_skew_factor);
}

uint64_t Simulator::nextOrderId() { return next_order_id_++; }

Order Simulator::generateNoiseOrder(uint64_t tick) {
  std::uniform_real_distribution<double> side_dist(0.0, 1.0);
  std::uniform_int_distribution<uint32_t> qty_dist(config_.noise_min_qty,
                                                   config_.noise_max_qty);
  std::normal_distribution<double> price_offset_dist(
      0.0, (double)config_.volatility * 0.5);

  Side side = (side_dist(rng_) < 0.5) ? Side::Buy : Side::Sell;
  uint32_t qty = qty_dist(rng_);

  std::uniform_real_distribution<double> type_dist(0.0, 1.0);
  bool is_market = type_dist(rng_) < 0.30;

  if (is_market) {
    return Order(nextOrderId(), side, OrderType::Market, 0, qty, tick);
  } else {
    int64_t offset = (int64_t)std::round(price_offset_dist(rng_));
    int64_t price;
    if (side == Side::Buy) {
      price = (int64_t)current_mid_ - std::abs(offset);
    } else {
      price = (int64_t)current_mid_ + std::abs(offset);
    }
    if (price < 1)
      price = 1;
    return Order(nextOrderId(), side, OrderType::Limit, (uint64_t)price, qty,
                 tick);
  }
}

void Simulator::run() {
  std::cout << "\n";
  std::cout << "  "
               "\033[1;36m+==================================================+"
               "\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  \033[1;37m>> HIGH-FREQUENCY TRADING "
               "SIMULATION <<\033[0m         \033[1;36m|\033[0m\n";
  std::cout << "  "
               "\033[1;36m+==================================================+"
               "\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  Ticks       : \033[33m" << std::setw(8)
            << config_.num_ticks
            << "\033[0m                         \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  Init Price  : \033[33m" << std::setw(8)
            << priceToString(config_.initial_price)
            << "\033[0m                         \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  Volatility  : \033[33m" << std::setw(8)
            << config_.volatility
            << "\033[0m ticks                    \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  MM Spread   : \033[33m" << std::setw(8)
            << config_.mm_spread
            << "\033[0m ticks                    \033[1;36m|\033[0m\n";
  std::cout << "  "
               "\033[1;36m+==================================================+"
               "\033[0m\n\n";

  std::normal_distribution<double> mid_walk(0.0,
                                            (double)config_.volatility * 0.1);
  std::uniform_real_distribution<double> noise_prob(0.0, 1.0);

  for (uint64_t tick = 1; tick <= config_.num_ticks; ++tick) {
    int64_t mid_delta = (int64_t)std::round(mid_walk(rng_));
    int64_t new_mid = (int64_t)current_mid_ + mid_delta;
    if (new_mid < 100)
      new_mid = 100;
    current_mid_ = (uint64_t)new_mid;

    if (noise_prob(rng_) < config_.noise_trade_prob) {
      Order noise = generateNoiseOrder(tick);
      auto trades = engine_.submitOrder(noise);
      all_trades_.insert(all_trades_.end(), trades.begin(), trades.end());
      noise_orders_sent_++;
    }

    auto mm_trades = market_maker_->onTick(tick, current_mid_);
    all_trades_.insert(all_trades_.end(), mm_trades.begin(), mm_trades.end());

    if (config_.verbose &&
        (tick % std::max((uint64_t)1, config_.num_ticks / 10) == 0 ||
         tick == 1)) {
      std::cout << "  \033[1;33m--- Tick " << std::setw(6) << tick
                << " --- Mid: " << priceToString(current_mid_)
                << " --- Trades so far: " << all_trades_.size()
                << " ---\033[0m";
      engine_.book().printBook(config_.print_depth);
    }
  }

  // Trade tape
  std::cout << "\n  "
               "\033[1;36m+===================================================="
               "==========+\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m                  \033[1;37m TRADE TAPE "
               "(last 15) \033[0m                       \033[1;36m|\033[0m\n";
  std::cout << "  "
               "\033[1;36m+========+============+============+=======+========="
               "==========+\033[0m\n";
  std::cout
      << "  \033[1;36m|\033[0m  \033[1;37mID\033[0m    \033[1;36m|\033[0m  "
         "\033[1;37mBuyer\033[0m     \033[1;36m|\033[0m  "
         "\033[1;37mSeller\033[0m    \033[1;36m|\033[0m \033[1;37mPrice\033[0m "
         "\033[1;36m|\033[0m \033[1;37mQty\033[0m   \033[1;37mAggressor\033[0m "
         "  \033[1;36m|\033[0m\n";
  std::cout << "  "
               "\033[1;36m+========+============+============+=======+========="
               "==========+\033[0m\n";

  size_t start = all_trades_.size() > 15 ? all_trades_.size() - 15 : 0;
  for (size_t i = start; i < all_trades_.size(); ++i) {
    const auto &t = all_trades_[i];
    const char *agg = (t.aggressor == Side::Buy) ? "\033[32mBUY \033[0m"
                                                 : "\033[31mSELL\033[0m";
    std::cout << "  \033[1;36m|\033[0m " << std::setw(6) << t.trade_id << " "
              << "\033[1;36m|\033[0m " << std::setw(10) << t.buy_order_id << " "
              << "\033[1;36m|\033[0m " << std::setw(10) << t.sell_order_id
              << " "
              << "\033[1;36m|\033[0m " << std::setw(5) << priceToString(t.price)
              << " "
              << "\033[1;36m|\033[0m " << std::setw(5) << t.quantity << " "
              << agg << "        \033[1;36m|\033[0m\n";
  }
  std::cout << "  "
               "\033[1;36m+========+============+============+=======+========="
               "==========+\033[0m\n";
}

void Simulator::printFinalReport() const {
  std::cout << "\n";
  std::cout
      << "  "
         "\033[1;36m+==============================================+\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m       \033[1;37m SIMULATION SUMMARY "
               "\033[0m                   \033[1;36m|\033[0m\n";
  std::cout
      << "  "
         "\033[1;36m+==============================================+\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  Total Ticks         : \033[37m"
            << std::setw(8) << config_.num_ticks
            << "\033[0m               \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  Noise Orders Sent   : \033[37m"
            << std::setw(8) << noise_orders_sent_
            << "\033[0m               \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  Total Trades        : \033[37m"
            << std::setw(8) << all_trades_.size()
            << "\033[0m               \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m  Total Volume        : \033[37m"
            << std::setw(8) << engine_.totalTradeVolume()
            << "\033[0m               \033[1;36m|\033[0m\n";

  if (engine_.book().hasBid() && engine_.book().hasAsk()) {
    std::cout << "  \033[1;36m|\033[0m  Final Mid Price     : \033[33m"
              << std::setw(8) << priceToString(engine_.book().getMidPrice())
              << "\033[0m               \033[1;36m|\033[0m\n";
    std::cout << "  \033[1;36m|\033[0m  Final Spread        : \033[33m"
              << std::setw(8) << priceToString(engine_.book().getSpread())
              << "\033[0m               \033[1;36m|\033[0m\n";
  }

  std::cout << "  \033[1;36m|\033[0m  Resting Orders      : \033[37m"
            << std::setw(8) << engine_.book().totalOrders()
            << "\033[0m               \033[1;36m|\033[0m\n";
  std::cout
      << "  "
         "\033[1;36m+==============================================+\033[0m\n";

  market_maker_->printSummary();

  std::cout << "\n  \033[1;33m--- Final Order Book ---\033[0m";
  engine_.book().printBook(config_.print_depth);
}

} // namespace hft
