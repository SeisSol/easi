// The grid points of the example grid have different distances, and those of
// the second dimension descend:
//   x = 0, 1, 1.5, 3, 7, 8, 12
//   y = 4, 2, 1.5, -2, -10
// The values are linear in x and in y, so the interpolation has to reproduce
// them everywhere in the grid:
//   rho = 100 + 2 x + 3 y,  mu = 50 - x + 4 y,  lambda = 10 + x y
#include "easitest.h"

#include <asagi.h>
#include <mpi.h>

int main(int argc, char** argv) {
  assert(argc == 2);

#ifndef ASAGI_HAS_COORDINATES
  // This ASAGI places all grid points at the same distances. CTest takes the
  // exit code for a skipped test.
  return 77;
#endif

  MPI_Init(&argc, &argv);

  std::vector<std::pair<int, std::array<double, 3>>> points;
  for (int i = 0; i <= 48; ++i) {
    for (int k = 0; k <= 56; ++k) {
      points.push_back({1, {0.25 * i, -10.0 + 0.25 * k, 0.0}});
    }
  }
  easi::Query query = createQuery<3>(points);
  auto material = elasticModel(argv[1], query);

  for (std::size_t n = 0; n < points.size(); ++n) {
    const double x = points[n].second[0];
    const double y = points[n].second[1];
    // The grid holds single precision numbers.
    assert(equal(material[n].rho, 100.0 + 2.0 * x + 3.0 * y, 1e-4));
    assert(equal(material[n].mu, 50.0 - x + 4.0 * y, 1e-4));
    assert(equal(material[n].lambda, 10.0 + x * y, 1e-4));
  }

  MPI_Finalize();

  return 0;
}
