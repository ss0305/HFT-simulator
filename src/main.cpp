#include "simulator.h"
#include <cstring>
#include <iostream>
#include <string>


using namespace hft;

void printUsage(const char *prog) {
  std::cout
      << "\n  \033[1;36mHFT Simulation -- Limit Order Book & Market "
         "Making\033[0m\n\n"
      << "  Usage: " << prog << " [options]\n\n"
      << "  Options:\n"
      << "    --ticks N         Number of simulation ticks      (default: "
         "500)\n"
      << "    --price N         Initial mid price in ticks      (default: "
         "10000 = $100.00)\n"
      << "    --spread N        Market maker spread in ticks    (default: 4)\n"
      << "    --volatility N    Price volatility in ticks       (default: 10)\n"
      << "    --mm-size N       Market maker order size         (default: 10)\n"
      << "    --mm-max-inv N    Market maker max inventory      (default: "
         "100)\n"
      << "    --skew F          Inventory skew factor           (default: "
         "0.5)\n"
      << "    --noise-prob F    Noise trade probability / tick  (default: "
         "0.6)\n"
      << "    --seed N          Random seed                     (default: 42)\n"
      << "    --quiet           Suppress per-tick output\n"
      << "    --depth N         Book depth to display           (default: 5)\n"
      << "    --help            Show this help\n\n";
}

int main(int argc, char *argv[]) {
  SimulationConfig config;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];

    if (arg == "--help" || arg == "-h") {
      printUsage(argv[0]);
      return 0;
    } else if (arg == "--ticks" && i + 1 < argc)
      config.num_ticks = std::stoull(argv[++i]);
    else if (arg == "--price" && i + 1 < argc)
      config.initial_price = std::stoull(argv[++i]);
    else if (arg == "--spread" && i + 1 < argc)
      config.mm_spread = std::stoul(argv[++i]);
    else if (arg == "--volatility" && i + 1 < argc)
      config.volatility = std::stoul(argv[++i]);
    else if (arg == "--mm-size" && i + 1 < argc)
      config.mm_order_size = std::stoul(argv[++i]);
    else if (arg == "--mm-max-inv" && i + 1 < argc)
      config.mm_max_inventory = std::stoi(argv[++i]);
    else if (arg == "--skew" && i + 1 < argc)
      config.mm_skew_factor = std::stod(argv[++i]);
    else if (arg == "--noise-prob" && i + 1 < argc)
      config.noise_trade_prob = std::stod(argv[++i]);
    else if (arg == "--seed" && i + 1 < argc)
      config.random_seed = std::stoull(argv[++i]);
    else if (arg == "--quiet")
      config.verbose = false;
    else if (arg == "--depth" && i + 1 < argc)
      config.print_depth = std::stoi(argv[++i]);
    else {
      std::cerr << "  \033[31mUnknown option: " << arg << "\033[0m\n";
      printUsage(argv[0]);
      return 1;
    }
  }

  Simulator sim(config);
  sim.run();
  sim.printFinalReport();

  return 0;
}
