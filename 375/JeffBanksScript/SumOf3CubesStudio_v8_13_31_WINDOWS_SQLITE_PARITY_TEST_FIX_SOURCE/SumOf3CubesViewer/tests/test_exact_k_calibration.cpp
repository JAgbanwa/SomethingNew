#include "cancellation_view.hpp"
#include "data.hpp"
#include "exact_k_scale.hpp"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
void check(bool result, const char* message)
{
    if (!result) throw std::runtime_error(message);
}
}

int main(int argc, char** argv)
{
    if (argc != 2) throw std::invalid_argument("expected exact K calibration fixture");
    const auto file = std::filesystem::path(argv[1]);
    const auto complete = sum3::loadDataset(file);
    check(complete.metadata.size() == 2 && complete.referenceRows == 2,
          "unexpected exact-K fixture population");

    // The two *valid cubic identities* have residuals 61000000000000000-1
    // and 61000000000000000-8. A float64 p99 rounds to the larger K and
    // incorrectly includes it at 100% near-plane distance. The exact linear
    // p99 is (1*smaller + 99*larger)/100, excluding the larger record.
    check(complete.kLimitExactNumerator == "6099999999999999893" &&
          complete.kLimitExactDenominator == "100",
          "exact 99th percentile lost integer precision");
    const auto all = sum3::visual::makeCancellationHighlight(complete, 100.0);
    check(all.displayedMatches == 1,
          "float64 p99 improperly included the upper percentile observation");
    check(complete.metadata[0].absK == "60999999999999999" &&
          complete.metadata[1].absK == "60999999999999992",
          "fixture rows unexpectedly reordered");
    check(all.vertices[0].x == complete.vertices[1].x,
          "exact cutoff did not select smaller K observation");

    // Previews must use the complete reference's exact p99, not the selected
    // sample's p99. The first row alone is ABOVE that cutoff.
    sum3::Settings previewSettings;
    previewSettings.sampleStride = 2;
    previewSettings.previewLowKPerBranch = 0;
    const auto preview = sum3::loadDataset(file, previewSettings);
    check(preview.metadata.size() == 1 && preview.referenceRows == 2,
          "preview calibration lost full population");
    check(preview.kLimitExactNumerator == complete.kLimitExactNumerator &&
          preview.kLimitExactDenominator == complete.kLimitExactDenominator &&
          preview.kLimit == complete.kLimit,
          "preview and full exact percentile disagree");
    check(sum3::visual::makeCancellationHighlight(preview, 100.0).displayedMatches == 0,
          "preview upper percentile incorrectly classified as close to K=0");

    sum3::Settings excludedSettings;
    excludedSettings.excludeAboveMaxKPercent = std::nextafter(1.0, 0.0);
    const auto excluded = sum3::loadDataset(file, excludedSettings);
    check(excluded.metadata.size() == 1 &&
          excluded.metadata[0].absK == "60999999999999992",
          "fractional maximum-K exclusion did not retain the exact valid row");

    // An additional decimal-valued example reproduces a boundary that is
    // just below the double-computed threshold; old code included it.
    const mpz_class high("9007199254740892");
    const std::string boundaryK = "4503599627370447";
    const double fraction = std::nextafter(0.5, 1.0);
    const mpq_class threshold = mpq_class(high) *
        sum3::exact::nonnegativeDoubleFraction(fraction);
    check(!sum3::exact::atOrBelowFraction(boundaryK, threshold),
          "precise fractional maximum K filter boundary not enforced");
    check(double(std::stoull(boundaryK)) <= high.get_d() * fraction,
          "regression fixture does not reproduce old binary64 mistake");

    std::cout << "Exact GMP p99 / near-plane classification / max-K fraction: PASS\n";
}
