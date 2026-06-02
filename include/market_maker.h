#pragma once

#include "matching_engine.h"
#include <cstdint>
#include <vector>


namespace hft {

struct MarketMakerStats {
  int64_t inventory;
  double realized_pnl;
  double unrealized_pnl;
  double total_pnl;
  uint64_t total_trades;
  uint64_t total_quotes;
  uint64_t total_cancels;
};

class MarketMaker {
public:
  MarketMaker(MatchingEngine &engine, uint32_t spread_ticks = 4,
              uint32_t order_size = 10, int32_t max_inventory = 100,
              double skew_factor = 0.5);

  // Called each simulation tick — places/replaces quotes
  std::vector<Trade> onTick(uint64_t tick, uint64_t reference_mid);

  // Get current stats
  MarketMakerStats getStats() const;

  // Print summary
  void printSummary() const;

private:
  void cancelStaleQuotes();
  void recordFills(const std::vector<Trade> &trades, Side quote_side);

  MatchingEngine &engine_;

  // Parameters
  uint32_t spread_ticks_;
  uint32_t order_size_;
  int32_t max_inventory_;
  double skew_factor_;

  // State
  int64_t inventory_;
  double realized_pnl_;
  double avg_entry_price_;      // weighted average entry (in ticks)
  uint64_t next_order_id_base_; // MM uses IDs starting from a high range

  // Active quote IDs
  uint64_t active_bid_id_;
  uint64_t active_ask_id_;

  // Counters
  uint64_t total_trades_;
  uint64_t total_quotes_;
  uint64_t total_cancels_;
};

} // namespace hft
