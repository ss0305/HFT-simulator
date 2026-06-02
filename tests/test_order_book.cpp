#include "market_maker.h"
#include "matching_engine.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>

using namespace hft;

static int tests_passed = 0;
static int tests_failed = 0;

void run_test(const char *name, void (*fn)()) {
  try {
    fn();
    std::cout << "  \033[32m[PASS]\033[0m  " << name << "\n";
    tests_passed++;
  } catch (const std::exception &e) {
    std::cout << "  \033[31m[FAIL]\033[0m  " << name << " -- " << e.what()
              << "\n";
    tests_failed++;
  } catch (...) {
    std::cout << "  \033[31m[FAIL]\033[0m  " << name
              << " -- unknown exception\n";
    tests_failed++;
  }
}

#define ASSERT_EQ(a, b)                                                        \
  do {                                                                         \
    if ((a) != (b)) {                                                          \
      throw std::runtime_error(std::string("Assertion failed: ") + #a +        \
                               " == " + #b + " (got " + std::to_string(a) +    \
                               " vs " + std::to_string(b) + ")");              \
    }                                                                          \
  } while (0)

#define ASSERT_TRUE(x)                                                         \
  do {                                                                         \
    if (!(x)) {                                                                \
      throw std::runtime_error(std::string("Assertion failed: ") + #x);        \
    }                                                                          \
  } while (0)

// ============================================================
// Test 1: Add buy/sell limit orders -> verify best bid/ask
// ============================================================
void test_add_orders() {
  MatchingEngine engine;

  engine.submitOrder(Order(1, Side::Buy, OrderType::Limit, 9950, 10, 1));
  engine.submitOrder(Order(2, Side::Buy, OrderType::Limit, 9980, 5, 2));
  engine.submitOrder(Order(3, Side::Sell, OrderType::Limit, 10020, 8, 3));
  engine.submitOrder(Order(4, Side::Sell, OrderType::Limit, 10050, 12, 4));

  ASSERT_TRUE(engine.book().hasBid());
  ASSERT_TRUE(engine.book().hasAsk());
  ASSERT_EQ(engine.book().getBestBid(), (uint64_t)9980);
  ASSERT_EQ(engine.book().getBestAsk(), (uint64_t)10020);
  ASSERT_EQ(engine.book().getBestBidQty(), (uint32_t)5);
  ASSERT_EQ(engine.book().getBestAskQty(), (uint32_t)8);
}

// ============================================================
// Test 2: Crossing buy eats resting ask -> produces trade
// ============================================================
void test_matching_full_fill() {
  MatchingEngine engine;

  engine.submitOrder(Order(1, Side::Sell, OrderType::Limit, 10000, 10, 1));
  auto trades =
      engine.submitOrder(Order(2, Side::Buy, OrderType::Limit, 10000, 10, 2));

  ASSERT_EQ(trades.size(), (size_t)1);
  ASSERT_EQ(trades[0].price, (uint64_t)10000);
  ASSERT_EQ(trades[0].quantity, (uint32_t)10);
  ASSERT_EQ(trades[0].buy_order_id, (uint64_t)2);
  ASSERT_EQ(trades[0].sell_order_id, (uint64_t)1);
  ASSERT_TRUE(!engine.book().hasAsk());
}

// ============================================================
// Test 3: Partial fill -- large buy vs small ask
// ============================================================
void test_partial_fill() {
  MatchingEngine engine;

  engine.submitOrder(Order(1, Side::Sell, OrderType::Limit, 10000, 5, 1));
  auto trades =
      engine.submitOrder(Order(2, Side::Buy, OrderType::Limit, 10000, 20, 2));

  ASSERT_EQ(trades.size(), (size_t)1);
  ASSERT_EQ(trades[0].quantity, (uint32_t)5);
  ASSERT_TRUE(!engine.book().hasAsk());
  ASSERT_TRUE(engine.book().hasBid());
  ASSERT_EQ(engine.book().getBestBid(), (uint64_t)10000);
  ASSERT_EQ(engine.book().getBestBidQty(), (uint32_t)15);
}

// ============================================================
// Test 4: Cancel order -> verify removal
// ============================================================
void test_cancel_order() {
  MatchingEngine engine;

  engine.submitOrder(Order(1, Side::Buy, OrderType::Limit, 9950, 10, 1));
  engine.submitOrder(Order(2, Side::Buy, OrderType::Limit, 9980, 5, 2));

  ASSERT_EQ(engine.book().getBestBid(), (uint64_t)9980);

  bool cancelled = engine.cancelOrder(2);
  ASSERT_TRUE(cancelled);
  ASSERT_EQ(engine.book().getBestBid(), (uint64_t)9950);

  bool cancelled2 = engine.cancelOrder(999);
  ASSERT_TRUE(!cancelled2);
}

// ============================================================
// Test 5: Market order -> fills against resting book
// ============================================================
void test_market_order() {
  MatchingEngine engine;

  engine.submitOrder(Order(1, Side::Sell, OrderType::Limit, 10000, 5, 1));
  engine.submitOrder(Order(2, Side::Sell, OrderType::Limit, 10010, 10, 2));
  engine.submitOrder(Order(3, Side::Sell, OrderType::Limit, 10020, 8, 3));

  auto trades =
      engine.submitOrder(Order(4, Side::Buy, OrderType::Market, 0, 12, 4));

  ASSERT_EQ(trades.size(), (size_t)2);
  ASSERT_EQ(trades[0].price, (uint64_t)10000);
  ASSERT_EQ(trades[0].quantity, (uint32_t)5);
  ASSERT_EQ(trades[1].price, (uint64_t)10010);
  ASSERT_EQ(trades[1].quantity, (uint32_t)7);
  ASSERT_EQ(engine.book().getBestAsk(), (uint64_t)10010);
  ASSERT_EQ(engine.book().getBestAskQty(), (uint32_t)3);
}

// ============================================================
// Test 6: Market maker quoting cycle
// ============================================================
void test_market_maker_quotes() {
  MatchingEngine engine;
  MarketMaker mm(engine, 4, 10, 100, 0.5);

  uint64_t mid = 10000;
  mm.onTick(1, mid);

  ASSERT_TRUE(engine.book().hasBid());
  ASSERT_TRUE(engine.book().hasAsk());
  ASSERT_EQ(engine.book().getBestBid(), (uint64_t)9998);
  ASSERT_EQ(engine.book().getBestAsk(), (uint64_t)10002);

  auto stats = mm.getStats();
  ASSERT_EQ(stats.total_quotes, (uint64_t)2);
  ASSERT_EQ(stats.inventory, (int64_t)0);
}

// ============================================================
// Test 7: Spread and mid-price calculations
// ============================================================
void test_spread_and_mid_price() {
  MatchingEngine engine;

  engine.submitOrder(Order(1, Side::Buy, OrderType::Limit, 9900, 10, 1));
  engine.submitOrder(Order(2, Side::Sell, OrderType::Limit, 10100, 10, 2));

  ASSERT_EQ(engine.book().getSpread(), (uint64_t)200);
  ASSERT_EQ(engine.book().getMidPrice(), (uint64_t)10000);

  // Tighten the spread
  engine.submitOrder(Order(3, Side::Buy, OrderType::Limit, 9990, 5, 3));
  engine.submitOrder(Order(4, Side::Sell, OrderType::Limit, 10010, 5, 4));

  ASSERT_EQ(engine.book().getSpread(), (uint64_t)20);
  ASSERT_EQ(engine.book().getMidPrice(), (uint64_t)10000);
}

// ============================================================
// Test 8: Market order sweeps multiple price levels
// ============================================================
void test_multi_level_sweep() {
  MatchingEngine engine;

  engine.submitOrder(Order(1, Side::Sell, OrderType::Limit, 10000, 5, 1));
  engine.submitOrder(Order(2, Side::Sell, OrderType::Limit, 10010, 5, 2));
  engine.submitOrder(Order(3, Side::Sell, OrderType::Limit, 10020, 5, 3));

  // Market buy for 13 units should sweep 3 levels
  auto trades =
      engine.submitOrder(Order(4, Side::Buy, OrderType::Market, 0, 13, 4));

  ASSERT_EQ(trades.size(), (size_t)3);
  ASSERT_EQ(trades[0].price, (uint64_t)10000);
  ASSERT_EQ(trades[0].quantity, (uint32_t)5);
  ASSERT_EQ(trades[1].price, (uint64_t)10010);
  ASSERT_EQ(trades[1].quantity, (uint32_t)5);
  ASSERT_EQ(trades[2].price, (uint64_t)10020);
  ASSERT_EQ(trades[2].quantity, (uint32_t)3);

  // 2 units should remain at 10020
  ASSERT_EQ(engine.book().getBestAsk(), (uint64_t)10020);
  ASSERT_EQ(engine.book().getBestAskQty(), (uint32_t)2);
}

// ============================================================
// Test 9: Price-time priority (FIFO at same price)
// ============================================================
void test_price_time_priority() {
  MatchingEngine engine;

  // Two sells at same price — order 1 arrived first
  engine.submitOrder(Order(1, Side::Sell, OrderType::Limit, 10000, 10, 100));
  engine.submitOrder(Order(2, Side::Sell, OrderType::Limit, 10000, 10, 200));

  // Buy 10 should fill against order 1 (earlier timestamp)
  auto trades =
      engine.submitOrder(Order(3, Side::Buy, OrderType::Limit, 10000, 10, 300));

  ASSERT_EQ(trades.size(), (size_t)1);
  ASSERT_EQ(trades[0].sell_order_id, (uint64_t)1); // first-in fills first
  ASSERT_EQ(trades[0].quantity, (uint32_t)10);

  // Order 2 should still be resting
  ASSERT_TRUE(engine.book().hasAsk());
  ASSERT_EQ(engine.book().getBestAskQty(), (uint32_t)10);
}

// ============================================================
// Test 10: Empty book edge cases (no crash)
// ============================================================
void test_empty_book_behavior() {
  MatchingEngine engine;

  ASSERT_TRUE(!engine.book().hasBid());
  ASSERT_TRUE(!engine.book().hasAsk());
  ASSERT_EQ(engine.book().getSpread(), (uint64_t)0);
  ASSERT_EQ(engine.book().getMidPrice(), (uint64_t)0);
  ASSERT_EQ(engine.book().totalOrders(), (size_t)0);

  // Market order on empty book — should produce no trades, no crash
  auto trades =
      engine.submitOrder(Order(1, Side::Buy, OrderType::Market, 0, 10, 1));
  ASSERT_EQ(trades.size(), (size_t)0);

  // Cancel non-existent order — should return false, no crash
  ASSERT_TRUE(!engine.cancelOrder(999));
}

int main() {
  std::cout
      << "\n  \033[1;36m========================================\033[0m\n";
  std::cout << "  \033[1;37m   HFT Simulation -- Test Suite\033[0m\n";
  std::cout
      << "  \033[1;36m========================================\033[0m\n\n";

  run_test("test_add_orders", test_add_orders);
  run_test("test_matching_full_fill", test_matching_full_fill);
  run_test("test_partial_fill", test_partial_fill);
  run_test("test_cancel_order", test_cancel_order);
  run_test("test_market_order", test_market_order);
  run_test("test_market_maker_quotes", test_market_maker_quotes);
  run_test("test_spread_and_mid_price", test_spread_and_mid_price);
  run_test("test_multi_level_sweep", test_multi_level_sweep);
  run_test("test_price_time_priority", test_price_time_priority);
  run_test("test_empty_book_behavior", test_empty_book_behavior);

  std::cout
      << "\n  \033[1;36m========================================\033[0m\n";
  std::cout << "  \033[1;37m   Results: "
            << "\033[32m" << tests_passed << " passed\033[0m, "
            << "\033[31m" << tests_failed << " failed\033[0m\n";
  std::cout
      << "  \033[1;36m========================================\033[0m\n\n";

  return tests_failed > 0 ? 1 : 0;
}
