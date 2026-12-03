#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

namespace Sexy {

// Calls theFunction with every index on as many threads as make sense, and waits for all of them.
template <typename TFunction>
void ParallelFor(size_t theCount, const TFunction &theFunction) {
  std::atomic<size_t> aNext = 0;
  const auto aRun = [&] {
    for (size_t i = aNext++; i < theCount; i = aNext++) {
      theFunction(i);
    }
  };

  const size_t aNumThreads = std::min<size_t>(theCount, std::max(1u, std::thread::hardware_concurrency()));
  std::vector<std::jthread> aThreads;
  for (size_t i = 1; i < aNumThreads; i++) {
    aThreads.emplace_back(aRun);
  }
  aRun();
}

} // namespace Sexy
