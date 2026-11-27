#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

#include "monte_carlo.hpp"

volatile double sink{0.0}; // stops the compiler discarding the result

long long median_us(std::vector<long long> &t) {
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}

template <typename F> long long time_us(F &&run) {
  const auto start{std::chrono::steady_clock::now()};
  run();
  const auto end{std::chrono::steady_clock::now()};
  return std::chrono::duration_cast<std::chrono::microseconds>(end - start)
      .count();
}

int main() {
  OptionParameters parameters{100.0, 100.0, 0.2, 0.05, 1.0};
  constexpr int repeats{7};

  std::cout << "threads: " << std::thread::hardware_concurrency() << "\n\n";

  // warm-up so the first timed run is not penalised
  {
    MonteCarloPricer w{parameters, 1'000'000};
    sink = w.price();
    sink = w.multithreaded_price();
  }

  for (int n{1000}; n <= 10'000'000; n *= 10) {
    std::vector<long long> single, multi;

    for (int r{0}; r < repeats; ++r) {
      auto run_single{[&] {
        MonteCarloPricer p{parameters, n};
        sink = p.price();
      }};
      auto run_multi{[&] {
        MonteCarloPricer p{parameters, n};
        sink = p.multithreaded_price();
      }};

      // alternate which mode goes first
      if (r % 2 == 0) {
        single.push_back(time_us(run_single));
        multi.push_back(time_us(run_multi));
      } else {
        multi.push_back(time_us(run_multi));
        single.push_back(time_us(run_single));
      }
    }

    const auto s{median_us(single)};
    const auto m{median_us(multi)};

    std::cout << "paths: " << n << "  single: " << s << "us  multi: " << m
              << "us  speedup: " << static_cast<double>(s) / m << "x\n";
  }
}
