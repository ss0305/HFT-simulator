#pragma once

#include "market_maker.h"
#include "matching_engine.h"
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

namespace hft {

struct SimulationConfig {
  uint64_t num_ticks = 500;
  uint64_t initial_price = 10000; // $100.00 in ticks
  uint32_t volatility = 10;       // price move std dev in ticks
  uint32_t mm_spread = 4;         // market maker spread in ticks
  uint32_t mm_order_size = 10;
  int32_t mm_max_inventory = 100;
  double mm_skew_factor = 0.5;
  double noise_trade_prob = 0.6; // probability of noise trader each tick
  uint32_t noise_min_qty = 1;
  uint32_t noise_max_qty = 20;
  uint64_t random_seed = 42;
  bool verbose = true; // print each tick
  int print_depth = 5; // book depth to print
};

class Simulator {
public:
  explicit Simulator(const SimulationConfig &config);

  void run();
  void printFinalReport() const;

private:
  Order generateNoiseOrder(uint64_t tick);
  uint64_t nextOrderId();

  SimulationConfig config_;
  MatchingEngine engine_;
  std::unique_ptr<MarketMaker> market_maker_;
  std::mt19937_64 rng_;
  uint64_t current_mid_;
  uint64_t next_order_id_;

  // Collected data
  std::vector<Trade> all_trades_;
  uint64_t noise_orders_sent_;
};

} // namespace hft
