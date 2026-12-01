#include "scanner_core.hpp"
#include "scanner_storage.hpp"
#include "dataset_audit.hpp"

#include <array>
#include <atomic>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <gmpxx.h>

using namespace sum3::scan;

namespace
{
void ensure(bool condition, const std::string& label)
{
    if (!condition)
        throw std::runtime_error("Pottus root toggle regression: " + label);
}

mpz_class cube(const mpz_class& number)
{
    mpz_class result;
    mpz_pow_ui(result.get_mpz_t(), number.get_mpz_t(), 3);
    return result;
}

void verifyRoot(const std::string& x, const std::string& y)
{
    const std::string exact=calculateZPottus(x,y);
    const std::string originalLoop=calculateZPottusLoop(x,y);
    ensure(exact==originalLoop,"signed root disagrees at ("+x+","+y+")");
    const mpz_class z(exact);
    const mpz_class signedSum=cube(mpz_class(x))+cube(mpz_class(y));
    ensure(signedSum+cube(z)>=0,"nonnegative K");
    ensure(signedSum+cube(z-1)<0,"minimal Z");
}

struct Digest
{
    std::uint64_t first=14695981039346656037ULL;
    std::uint64_t second=0x9e3779b97f4a7c15ULL;
    std::uint64_t count=0;

    void addByte(unsigned char c)
    {
        first=(first^c)*1099511628211ULL;
        second^=(second<<7)+(second>>3)+c+0xd6e8feb86659fd93ULL;
    }
    void add(const Sample& sample)
    {
        for (const std::string* item : {&sample.x,&sample.y,&sample.z,&sample.k,&sample.kpm})
        {
            for (unsigned char c : *item) addByte(c);
            addByte(0);
        }
        const std::uint64_t bits=std::bit_cast<std::uint64_t>(sample.xyRatio);
        for (unsigned shift=0;shift<64;shift+=8)
            addByte(static_cast<unsigned char>(bits>>shift));
        ++count;
    }
    bool operator==(const Digest& other) const = default;
};

Digest fingerprint(const Options& options, std::uint64_t expectedCount)
{
    Digest digest;
    const auto stats=generate(options,[&](const Sample& sample)
    {
        // In addition to comparing two independent implementations, every
        // emitted observation must satisfy the exact mathematical invariant.
        const mpz_class x(sample.x), y(sample.y), z(sample.z);
        const mpz_class sum=cube(x)+cube(y);
        const mpz_class k(sample.k);
        ensure(sum+cube(z)==k,"stored cubic identity");
        ensure(k>=0 && sum+cube(z-1)<0,"Pottus minimal root invariant");
        ensure((x>0 && y<0 && z<0) || (x<0 && y>0 && z>0),"branch sign triple");
        digest.add(sample);
    });
    ensure(stats.produced==expectedCount,"independent expected scan census");
    ensure(stats.produced==digest.count,"stored count matches emitted rows");
    ensure(stats.candidateBranches==2ULL*options.xSteps*options.ySteps,"branch checks");
    return digest;
}
}

int main(int argc,char** argv)
{
    ensure(std::string(methodIdentifier(RootMethod::ExactGmpCeiling))==methodGmpSymmetric,
           "previous method ID is unchanged for existing checkpoints");
    ensure(std::string(methodIdentifier(RootMethod::PottusOriginalLoop))==methodPottusLoopSymmetric,
           "original loop has its own provenance identifier");
    const std::array<std::pair<const char*,const char*>,12> edgeCases{{
        {"5","-4"},{"-5","4"},{"3","-3"},{"3","0"},{"-3","0"},
        {"-2","1"},{"2","-1"},{"0","0"},{"1","1"},{"-1","-1"},
        {"9007199254740993","-9007199254740992"},
        {"2642071652785000","-2641770614653000"}}};
    for(const auto& pair : edgeCases)
        verifyRoot(pair.first,pair.second);

    std::mt19937_64 random(0x8be32eULL);
    constexpr std::uint64_t maxCoord=9'223'372'036'854'775'807ULL;
    for(int i=0;i<5000;++i)
    {
        const auto magX=1ULL+(random()%(maxCoord-1));
        const auto magY=1ULL+(random()%(maxCoord-1));
        const auto x=(random()&1ULL?"-":"")+std::to_string(magX);
        const auto y=(random()&1ULL?"-":"")+std::to_string(magY);
        verifyRoot(x,y);
    }
    for(const auto& scan : std::array<std::pair<Options,std::uint64_t>,3>{{
        {Options{1,1,1000,1000},205508},
        {Options{1000,1000,1000,1000},564124},
        {Options{2642071652785000ULL,2641770614653000ULL,3,7},42}}})
    {
        auto exact=scan.first;
        exact.rootMethod=RootMethod::ExactGmpCeiling;
        auto loop=scan.first;
        loop.rootMethod=RootMethod::PottusOriginalLoop;
        const Digest baseline=fingerprint(exact,scan.second);
        ensure(baseline==fingerprint(loop,scan.second),"root modes must match all source rows");
    }
    if(argc>1)
    {
        const auto output=std::filesystem::path(argv[1])/"pottus_loop_checkpoint_test.db";
        std::filesystem::remove(output);
        auto options=Options{5,4,4,5};
        options.rootMethod=RootMethod::PottusOriginalLoop;
        std::atomic_bool cancel{false};
        const auto partial=writeDatabase(options,output,[&](const Stats& s)
        {
            if(s.finishedX==2) cancel.store(true);
        },&cancel);
        ensure(partial.cancelled && partial.finishedX==2,"interrupt original-loop scan");
        const auto checkpoint=readCheckpoint(output);
        ensure(checkpoint && checkpoint->options.rootMethod==RootMethod::PottusOriginalLoop,
               "database records original-loop method");
        const auto resumed=resumeDatabase(output);
        ensure(!resumed.cancelled && resumed.finishedX==4,"resume original-loop scan");
        const auto audit=sum3::audit::inspect(output);
        ensure(audit.scanMetadataConsistent && audit.scanSequenceComplete &&
               audit.scanSequenceMismatches==0 && audit.incorrectK==0 &&
               audit.differentPottusRoot==0 && audit.totalRows==resumed.produced,
               "read-only mathematical auditor accepts original-loop mode");
        std::filesystem::remove(output);
    }
    std::cout<<"Two GMP-based Pottus root modes: randomized invariants, both 1000x1000 censuses,"
             <<" large inputs, checkpoint resume, independent audit passed\n";
}
