#include "order_book.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>


namespace hft {

void OrderBook::printBook(int levels) const {
  // Collect ask levels (we want to display top asks in reverse: highest on top)
  std::vector<std::pair<uint64_t, uint32_t>> ask_display;
  {
    int count = 0;
    for (auto it = asks_.begin(); it != asks_.end() && count < levels;
         ++it, ++count) {
      ask_display.push_back({it->first, it->second.totalQuantity()});
    }
  }

  // Collect bid levels
  std::vector<std::pair<uint64_t, uint32_t>> bid_display;
  {
    int count = 0;
    for (auto it = bids_.begin(); it != bids_.end() && count < levels;
         ++it, ++count) {
      bid_display.push_back({it->first, it->second.totalQuantity()});
    }
  }

  // Header
  std::cout << "\n";
  std::cout << "  \033[1;36m+======================================+\033[0m\n";
  std::cout << "  \033[1;36m|\033[0m       \033[1;37m ORDER BOOK SNAPSHOT "
               "\033[0m          \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m+==============+==========+============+\033[0m\n";
  std::cout
      << "  \033[1;36m|\033[0m  \033[1;37mSide\033[0m        "
         "\033[1;36m|\033[0m  \033[1;37mPrice\033[0m   \033[1;36m|\033[0m  "
         "\033[1;37mQty\033[0m      \033[1;36m|\033[0m\n";
  std::cout << "  \033[1;36m+==============+==========+============+\033[0m\n";

  // Print asks (reversed so highest ask is on top)
  for (int i = (int)ask_display.size() - 1; i >= 0; --i) {
    uint64_t price = ask_display[i].first;
    uint32_t qty = ask_display[i].second;
    std::string bar(std::min((int)qty, 20), '#');
    std::cout << "  \033[1;36m|\033[0m  \033[1;31mASK\033[0m         "
              << "\033[1;36m|\033[0m  \033[1;31m" << std::setw(7)
              << priceToString(price) << "\033[0m "
              << "\033[1;36m|\033[0m  \033[1;31m" << std::setw(5) << qty
              << "\033[0m     \033[1;36m|\033[0m "
              << "\033[31m" << bar << "\033[0m\n";
  }

  // Spread line
  if (hasBid() && hasAsk()) {
    std::cout << "  \033[1;36m|\033[0m  \033[1;33m--- spread: " << std::setw(5)
              << priceToString(getSpread())
              << " ---\033[0m        \033[1;36m|\033[0m\n";
  }

  // Print bids
  for (size_t i = 0; i < bid_display.size(); ++i) {
    uint64_t price = bid_display[i].first;
    uint32_t qty = bid_display[i].second;
    std::string bar(std::min((int)qty, 20), '#');
    std::cout << "  \033[1;36m|\033[0m  \033[1;32mBID\033[0m         "
              << "\033[1;36m|\033[0m  \033[1;32m" << std::setw(7)
              << priceToString(price) << "\033[0m "
              << "\033[1;36m|\033[0m  \033[1;32m" << std::setw(5) << qty
              << "\033[0m     \033[1;36m|\033[0m "
              << "\033[32m" << bar << "\033[0m\n";
  }

  std::cout << "  \033[1;36m+==============+==========+============+\033[0m\n";
}

} // namespace hft
