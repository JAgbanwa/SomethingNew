#include "cancellation_view.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

int main()
{
    sum3::Dataset dataset;
    dataset.kLimit = 1000.0;
    dataset.vertices = {
        {0.0f, 0.0f, 0.0f, 0, 0, 0, 255},
        {1.0f, 1.0f, 1.0f, 0, 0, 0, 255},
        {2.0f, -1.0f, 2.0f, 0, 0, 0, 255},
        {3.0f, -2.0f, 3.0f, 0, 0, 0, 255}
    };
    dataset.metadata.resize(4);
    dataset.metadata[0].absK = "0";
    dataset.metadata[1].absK = "10";
    dataset.metadata[2].absK = "11";
    dataset.metadata[3].absK = "500";
    const auto one = sum3::visual::makeCancellationHighlight(dataset, 1.0);
    if (one.displayedMatches != 2 || one.vertices[0].x != 0.0f ||
        one.vertices[1].x != 1.0f)
        throw std::runtime_error("1% includes K=0 and |K|=10, excludes |K|=11");
    const auto exact = sum3::visual::makeCancellationHighlight(dataset, 0.0);
    if (exact.displayedMatches != 1)
        throw std::runtime_error("0% includes only zero residual");
    const auto half = sum3::visual::makeCancellationHighlight(dataset, 50.0);
    if (half.displayedMatches != 4)
        throw std::runtime_error("50% includes boundary");
    auto globals = dataset.vertices;
    globals[1].x = -25.0f;
    const auto shifted = sum3::visual::makeCancellationHighlight(dataset, 1.0, &globals);
    if (shifted.vertices[1].x != -25.0f || dataset.vertices[1].x != 1.0f ||
        shifted.vertices[1].r != 255 || shifted.vertices[1].g != 232)
        throw std::runtime_error("global coordinates/overlay colour/no-mutation");
    // Binary64 cannot distinguish 2^53 from 2^53+1. Selection must use the
    // authoritative integer K rather than rounding both to the same double.
    sum3::Dataset large;
    large.kLimit = 9007199254740992.0;
    large.vertices = dataset.vertices;
    large.metadata.resize(4);
    large.metadata[0].absK = "9007199254740991";
    large.metadata[1].absK = "9007199254740992";
    large.metadata[2].absK = "9007199254740993";
    large.metadata[3].absK = "9007199254740994";
    const auto largeExact = sum3::visual::makeCancellationHighlight(large, 100.0);
    if (largeExact.displayedMatches != 2 || largeExact.vertices[0].x != 0.0f ||
        largeExact.vertices[1].x != 1.0f)
        throw std::runtime_error("exact K cutoff misclassified adjacent integers at 2^53");
    bool rejected = false;
    try { sum3::visual::makeCancellationHighlight(dataset, 101.0); }
    catch (const std::invalid_argument&) { rejected = true; }
    if (!rejected) throw std::runtime_error("invalid percent accepted");
    std::cout << "cancellation highlighting tests: passed\n";
}
