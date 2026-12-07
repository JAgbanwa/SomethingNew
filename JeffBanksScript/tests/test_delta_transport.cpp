#include "delta_transport.hpp"
#include "low_k_emphasis.hpp"
#include "delta_transport_export.hpp"
#include <filesystem>
#include <fstream>
#include <string>

#include <iostream>
#include <stdexcept>

int runTests(int argc, char** argv)
{
    if (argc != 2)
        throw std::invalid_argument("Expected a project-local test output directory");
    using namespace sum3;
    using namespace sum3::visual;
    const std::string x = "99999999999999999999999999";
    const std::string nextX = "100000000000000000000000000";
    if (decimalIncrement(x) != nextX ||
        magnitudePlusSmall("100000000000000000000000000", -1) != x ||
        magnitudePlusSmall("0", -1) != "" ||
        magnitudePlusSmall("0", 3) != "3" ||
        magnitudePlusSmall("1000", -3) != "997")
        throw std::runtime_error("exact arbitrary-size decimal neighbors");

    Dataset d;
    d.vertices = {
        {0,  1, 0, 140, 10, 10, 255},
        {0, -1, 0,  10, 10,140, 255},
        {1,  2, 0, 140, 10, 10, 255},
        {1, -2, 0,  10, 10,140, 255},
        {2,  3, 0, 140, 10, 10, 255},
        {2, -3, 0,  10, 10,140, 255}
    };
    auto make = [](const std::string& absX, const std::string& absY,
                   const std::string& absZ, bool positive, const std::string& k)
    {
        PointInfo p;
        p.absX=absX;
        p.absY=absY;
        p.absZ=absZ;
        p.y=positive?"-"+absY:absY;
        p.z=positive?"-"+absZ:absZ;
        p.branch=positive?"(+,-,-)":"(-,+,+)";
        p.k=k;
        p.absK=k[0]=='-'?k.substr(1):k;
        return p;
    };
    d.metadata = {
        make(x,"10","7",true,"-10"),
        make(x,"10","7",false,"10"),
        make(nextX,"11","7",true,"25"),
        make(nextX,"11","7",false,"-25"),
        make(nextX,"13","8",true,"999"),
        make(nextX,"13","8",false,"-999")
    };
    const auto nearest = makeDeltaTransports(d);
    if (nearest.matched != 2 || nearest.changedKSign != 2 ||
        nearest.deltaHistogram.at({1,0}) != 2 || nearest.lines.size() != 4 ||
        nearest.lines[0].g != 205)
        throw std::runtime_error("nearest adjacent-|X| observed links and zero crossings");
    // Use the CTest build directory; never write this test artifact to AppData.
    const auto report=std::filesystem::path(argv[1])/"sum3_test_transports.csv";
    std::error_code ignored;
    std::filesystem::remove(report,ignored);
    exportDeltaTransportsCsv(d,nearest,report);
    // Windows cannot reliably delete a file while this input stream remains open.
    {
        std::ifstream exported(report);
        if (!exported)
            throw std::runtime_error("cannot reopen transport CSV for validation");
        std::string line;
        std::string last;
        while(std::getline(exported,line)) last=line;
        if(last.find("1,1,0,1") == std::string::npos)
            throw std::runtime_error("export must preserve exact source and delta/K signs");
    }
    bool refusedClobber=false;
    try { exportDeltaTransportsCsv(d,nearest,report); }
    catch(const std::invalid_argument&) { refusedClobber=true; }
    if(!refusedClobber) throw std::runtime_error("CSV must never replace existing output");
    std::filesystem::remove(report);
    TransportOptions exact;
    exact.exactDelta=true;
    const auto farther=makeDeltaTransports(d,exact);
    if (farther.matched != 2 || farther.deltaHistogram.at({3,1}) != 2 ||
        farther.changedKSign != 2)
        throw std::runtime_error("exact +3,+1 magnitude transport");
    auto globals=d.vertices;
    globals[4].x=42;
    if (makeDeltaTransports(d,exact,&globals).lines[1].x != 42 ||
        d.vertices[4].x != 2)
        throw std::runtime_error("global transport vertices must not mutate source");
    d.metadata[2].absX="100000000000000000000000001";
    d.metadata[3].absX="100000000000000000000000001";
    d.metadata[4].absX="100000000000000000000000001";
    d.metadata[5].absX="100000000000000000000000001";
    if (makeDeltaTransports(d).matched != 0)
        throw std::runtime_error("must not connect non-adjacent slices");
    d.metadata[4].absK="1000";
    if (makeLowKEmphasis(d).size() != 5)
        throw std::runtime_error("strict |K|<1000 filter");
    if (magnitudeBelow("1000","1000") || !magnitudeBelow("999","1000"))
        throw std::runtime_error("integer threshold boundary");
    std::cout << "delta transport and low-K overlay tests: passed\n";
    return 0;
}

// Report the actual assertion/filesystem failure instead of MSVC terminating with
// STATUS_STACK_BUFFER_OVERRUN/FAST_FAIL (0xc0000409) on an uncaught exception.
int main(int argc, char** argv)
{
    try
    {
        return runTests(argc, argv);
    }
    catch (const std::exception& error)
    {
        std::cerr << "delta transport regression failed: " << error.what() << '\n';
        return 1;
    }
}
