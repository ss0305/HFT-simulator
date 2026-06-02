# Contributing to HFT Simulation

Thanks for your interest in contributing! Here's how to get started.

## Getting Started

1. **Fork & clone** the repository
2. **Build** the project:
   ```bash
   cmake -B build
   cmake --build build
   ```
3. **Run tests** to verify everything works:
   ```bash
   cd build && ctest --output-on-failure
   ```

## Code Style

- **C++17** standard — use modern features (`std::optional`, structured bindings, `constexpr`, etc.)
- **Naming**: `snake_case` for variables/functions, `PascalCase` for classes/structs, `UPPER_CASE` for constants
- **Header guards**: Use `#pragma once`
- **Formatting**: Keep lines under 100 characters where practical
- **Comments**: Document *why*, not *what* — the code should speak for itself

## Making Changes

1. Create a feature branch: `git checkout -b feature/your-feature`
2. Make your changes with clear, focused commits
3. Ensure all existing tests pass and add tests for new functionality
4. Open a Pull Request describing what you changed and why

## What to Contribute

- Additional trading strategies (e.g., momentum, mean-reversion)
- Performance benchmarks and latency profiling
- More sophisticated noise trader models
- Visualization / analytics tooling
- Documentation improvements

## Reporting Issues

Open an issue with:
- Steps to reproduce
- Expected vs. actual behavior
- Your OS and compiler version
