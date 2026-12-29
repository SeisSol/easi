// Checks that several threads may evaluate one model at once: each evaluates chunks of the points,
// which gives the values of one call for all points.
#include "easi/ResultAdapter.h"
#include "easi/YAMLParser.h"
#include "easitest.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr unsigned NumPoints = 20000;
constexpr unsigned ChunkSize = 64;
constexpr unsigned NumThreads = 8;

const std::vector<std::string> Parameters = {
    "mu_d", "mu_s", "d_c", "cohesion", "forced_rupture_time", "s_xx", "s_xy", "s_yy", "plastCo"};

easi::Query pointsOf(unsigned first, unsigned count) {
  easi::Query query(count, 3);
  for (unsigned i = 0; i < count; ++i) {
    const unsigned point = first + i;
    query.x(i, 0) = 805840.0 + 7.0 * (point % 1009);
    query.x(i, 1) = 351890.0 - 11.0 * (point % 997);
    query.x(i, 2) = -3.0 * (point % 10007);
    query.group(i) = 1;
  }
  return query;
}

void evaluate(easi::Component& model, unsigned first, unsigned count, std::vector<double>& values) {
  easi::ArraysAdapter<> adapter;
  for (std::size_t p = 0; p < Parameters.size(); ++p) {
    adapter.addBindingPoint(Parameters[p], values.data() + p * NumPoints + first);
  }
  auto query = pointsOf(first, count);
  model.evaluate(query, adapter);
}

} // namespace

int main(int argc, char** argv) {
  assert(argc == 2);

  easi::YAMLParser parser(3);
  const auto model = std::unique_ptr<easi::Component>(parser.parse(argv[1]));

  std::vector<double> expected(Parameters.size() * NumPoints);
  evaluate(*model, 0, NumPoints, expected);

  std::vector<double> values(Parameters.size() * NumPoints);
  std::atomic<unsigned> next{0};
  std::vector<std::thread> threads;
  for (unsigned thread = 0; thread < NumThreads; ++thread) {
    threads.emplace_back([&]() {
      for (unsigned first = next.fetch_add(ChunkSize); first < NumPoints;
           first = next.fetch_add(ChunkSize)) {
        evaluate(*model, first, std::min(ChunkSize, NumPoints - first), values);
      }
    });
  }
  for (auto& thread : threads) {
    thread.join();
  }

  // up to rounding: LuaJIT may compute a point in its interpreter or in compiled code
  unsigned wrong = 0;
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (!(std::fabs(values[i] - expected[i]) <= 1e-12 * std::fabs(expected[i]))) {
      ++wrong;
    }
  }
  if (wrong > 0) {
    std::cerr << wrong << " of " << values.size() << " values differ." << std::endl;
  }
  return wrong > 0 ? 1 : 0;
}
