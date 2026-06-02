#  HFT Simulation Engine

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/std/the-standard)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![Build](https://img.shields.io/badge/build-CMake-orange.svg)](CMakeLists.txt)

A high-performance **limit order book (LOB) simulator** with a price-time priority **matching engine** and an inventory-aware **market-making algorithm**, built in modern C++17 with zero external dependencies.

---

## Features

| Component | Description |
|---|---|
| **Limit Order Book** | Two-sided book with `std::map`-based price levels and O(1) cancel via order index |
| **Matching Engine** | Price-time priority matching for limit, market, and cancel orders |
| **Market Maker** | Symmetric quoting with inventory skew to manage directional risk |
| **Simulator** | Random-walk mid-price model with configurable noise traders |
| **CLI Dashboard** | Colored terminal output with order book snapshots, trade tape, and P&L report |
| **Test Suite** | 10 unit tests covering matching, cancellation, sweeps, FIFO priority, and edge cases |

---

## Architecture

```
┌──────────────┐    Orders    ┌─────────────────┐    Trades    ┌──────────────┐
│  Noise       │─────────────▶│  Matching        │────────────▶│  Trade Tape  │
│  Traders     │              │  Engine          │             └──────────────┘
└──────────────┘              │  ┌─────────────┐ │
                              │  │ Order Book  │ │
┌──────────────┐    Quotes    │  │ ┌─────────┐ │ │
│  Market      │─────────────▶│  │ │ Bids    │ │ │
│  Maker       │◀─ mid price ─│  │ │ Asks    │ │ │
└──────────────┘              │  │ └─────────┘ │ │
                              │  └─────────────┘ │
                              └─────────────────┘
```

---

## How It Works

### Order Book (`OrderBook` / `PriceLevel`)
- **Bids** stored in a `std::map<uint64_t, PriceLevel, std::greater<>>` (highest price first)
- **Asks** stored in a `std::map<uint64_t, PriceLevel>` (lowest price first)
- Each `PriceLevel` is a FIFO `std::deque<Order>` — orders at the same price fill in arrival order
- An `unordered_map<order_id, OrderLocation>` enables **O(1) order lookup** for cancellations

### Matching Engine (`MatchingEngine`)
- Implements **price-time priority** — the standard exchange-grade matching algorithm
- Supports **limit orders** (rest on the book if unmatched), **market orders** (sweep the book), and **cancels**
- Incoming aggressive orders walk the opposite side of the book, consuming liquidity level by level

### Market Maker (`MarketMaker`)
- Quotes symmetric **bid/ask** around a reference mid-price each tick
- Applies an **inventory skew** — shifts both quotes to incentivize trades that reduce position risk
- Disables one side when inventory exceeds the configurable maximum
- Tracks **realized P&L** (closed positions) and **unrealized P&L** (mark-to-market)

### Simulation Loop (`Simulator`)
- Drives a **random-walk mid-price** with configurable volatility
- Generates **noise trader orders** (70% limit / 30% market) at a tunable probability per tick
- Each tick: mid-price walks → noise order → market maker re-quotes → record trades

---

## Project Structure

```
hft_simulation/
├── include/
│   ├── order.h              # Order and Trade structs, price utilities
│   ├── price_level.h        # FIFO queue of orders at a single price
│   ├── order_book.h         # Two-sided limit order book
│   ├── matching_engine.h    # Price-time priority matching engine
│   ├── market_maker.h       # Inventory-aware market maker
│   └── simulator.h          # Simulation driver and config
├── src/
│   ├── main.cpp             # CLI entry point with argument parsing
│   ├── order_book.cpp       # Order book display (colored terminal UI)
│   ├── matching_engine.cpp  # Core matching logic
│   ├── market_maker.cpp     # Quoting strategy and P&L tracking
│   └── simulator.cpp        # Simulation loop and reporting
├── tests/
│   └── test_order_book.cpp  # 10 unit tests
├── CMakeLists.txt           # Build system (CMake 3.16+)
├── .gitignore
├── LICENSE                  # MIT License
├── CONTRIBUTING.md
└── README.md
```

---

## Build

### Linux / macOS

```bash
cmake -B build
cmake --build build
```

### Windows (MinGW)

```bash
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

### Windows (MSVC)

```bash
cmake -B build
cmake --build build --config Release
```

---

## Run

```bash
# Default simulation (500 ticks)
./build/hft_sim

# Custom parameters
./build/hft_sim --ticks 1000 --spread 6 --volatility 15 --seed 123

# Quiet mode (only final report)
./build/hft_sim --ticks 2000 --quiet
```

### Command-Line Options

| Flag | Default | Description |
|---|---|---|
| `--ticks N` | 500 | Number of simulation ticks |
| `--price N` | 10000 | Initial mid price in ticks ($100.00) |
| `--spread N` | 4 | Market maker spread in ticks |
| `--volatility N` | 10 | Price volatility (std dev in ticks) |
| `--mm-size N` | 10 | Market maker order size |
| `--mm-max-inv N` | 100 | Max inventory before disabling one side |
| `--skew F` | 0.5 | Inventory skew factor |
| `--noise-prob F` | 0.6 | Noise-trader probability per tick |
| `--seed N` | 42 | Random seed for reproducibility |
| `--quiet` | false | Suppress per-tick snapshots |
| `--depth N` | 5 | Book levels to display |

---

## Test

```bash
# Run directly
./build/hft_tests

# Or via CTest
cd build && ctest --output-on-failure
```

All 10 tests cover:
- Order insertion and best bid/ask verification
- Full and partial order fills
- Order cancellation
- Market order execution
- Market maker quoting cycle
- Spread and mid-price calculations
- Multi-level book sweeps
- Price-time (FIFO) priority verification
- Empty book edge cases

---

## Sample Output

```
  +==================================================+
  |  >> HIGH-FREQUENCY TRADING SIMULATION <<         |
  +==================================================+
  |  Ticks       :      500                          |
  |  Init Price  :   100.00                          |
  |  Volatility  :       10 ticks                    |
  |  MM Spread   :        4 ticks                    |
  +==================================================+

  --- Tick      1 --- Mid: 100.00 --- Trades so far: 0 ---

  +======================================+
  |        ORDER BOOK SNAPSHOT           |
  +==============+==========+============+
  |  Side        |  Price   |  Qty       |
  +==============+==========+============+
  |  ASK         | 100.02   |     10     | ##########
  |  --- spread: 0.04  ---              |
  |  BID         |  99.98   |     10     | ##########
  +==============+==========+============+

  +==============================================+
  |       SIMULATION SUMMARY                     |
  +==============================================+
  |  Total Ticks         :      500              |
  |  Noise Orders Sent   :      295              |
  |  Total Trades        :      187              |
  |  Total Volume        :     1842              |
  |  Final Mid Price     :   100.43              |
  |  Final Spread        :     0.04              |
  |  Resting Orders      :       84              |
  +==============================================+

  +==============================================+
  |     >> MARKET MAKER PERFORMANCE <<           |
  +==============================================+
  |  Inventory        :         -3               |
  |  Realized P&L     :     $12.50               |
  |  Unrealized P&L   :      $0.83               |
  |  Total P&L        :     $13.33               |
  +==============================================+
  |  Total Trades     :         72               |
  |  Quotes Placed    :       1000               |
  |  Quotes Cancelled :        928               |
  +==============================================+
```

---

## Design Decisions

- **Integer tick prices** — All prices stored as `uint64_t` ticks (1 tick = $0.01) to eliminate floating-point comparison issues, mirroring how real exchanges represent prices
- **Price-time priority** — Standard exchange-grade matching semantics (FIFO within each price level)
- **Inventory-skewed quoting** — Market maker shifts both quotes to reduce directional exposure, a core technique in real-world market making (Avellaneda-Stoikov style)
- **RAII resource management** — `std::unique_ptr` for owned objects, no manual memory management
- **Zero dependencies** — Pure C++17 standard library only; builds anywhere with a modern compiler

---

## Concepts Demonstrated

This project showcases understanding of:

- **Market Microstructure** — Limit order books, bid-ask spreads, price formation, aggressive vs. passive orders
- **Low-Latency Data Structures** — `std::map` for sorted price levels, `std::deque` for FIFO queues, `unordered_map` for O(1) lookups
- **Matching Engine Design** — Price-time priority, partial fills, multi-level sweeps, order lifecycle management
- **Quantitative Trading** — Market making strategy, inventory risk management, P&L decomposition (realized vs. unrealized)
- **Modern C++17** — Smart pointers, structured data types, `enum class`, RAII, `constexpr`, standard library algorithms
- **Software Engineering** — Clean separation of concerns, comprehensive test suite, CMake build system, cross-platform compatibility

---

## License

This project is licensed under the [MIT License](LICENSE).
