#include "../analysis/response_folding/ResponseFolding.hh"

#include <TMatrixT.h>

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

void TestResponseFolding() {
  TMatrixT<double> identity(3, 3);
  identity.UnitMatrix();
  const std::vector<double> source = {2.0, 3.0, 5.0};
  const std::vector<double> folded =
      cshine_src::ApplyResponse(identity, source);
  assert(folded == source);

  cshine_src::Spectrum spectrum;
  spectrum.energy = {1.0, 2.0, 3.0};
  spectrum.value = {10.0, 20.0, 40.0};
  assert(std::abs(cshine_src::LinearInterpolate(spectrum, 2.5) - 30.0) < 1e-12);
  assert(cshine_src::LinearInterpolate(spectrum, 0.5) == 0.0);

  const double factor =
      cshine_src::DopplerFactor(25.0, 931.494, 124.0, 124.0, 110.0);
  assert(std::abs(factor - 1.04631) < 1e-5);

  std::cout << "Response-folding synthetic tests passed." << std::endl;
}
