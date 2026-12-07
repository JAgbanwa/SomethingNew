#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>

namespace sum3::crypto
{
// Standalone FIPS 180-4 SHA-256. A logical-row digest makes a result
// comparable across SQLite page layouts, VACUUMs and WAL checkpoints.
class Sha256
{
public:
    void update(const void* input,std::size_t count)
    {
        const auto* bytes=static_cast<const std::uint8_t*>(input);
        totalBytes+=count;
        for(std::size_t i=0;i<count;++i)
        {
            block[buffered++]=bytes[i];
            if(buffered==block.size())
            {
                compress(block.data());
                buffered=0;
            }
        }
    }
    void update(std::string_view text) { update(text.data(),text.size()); }

    void addUnsigned(std::uint64_t value)
    {
        std::array<std::uint8_t,8> bytes{};
        for(int i=7;i>=0;--i)
        {
            bytes[static_cast<std::size_t>(i)]=static_cast<std::uint8_t>(value);
            value>>=8;
        }
        update(bytes.data(),bytes.size());
    }
    void addString(const std::string& value)
    {
        addUnsigned(value.size());
        update(value);
    }
    std::string hexDigest() const
    {
        Sha256 copy=*this;
        const std::uint64_t bitLength=copy.totalBytes*8;
        const std::uint8_t start=0x80,zero=0;
        copy.update(&start,1);
        while(copy.buffered!=56)copy.update(&zero,1);
        copy.addUnsigned(bitLength);
        std::ostringstream out;
        for(auto word:copy.words)
            out<<std::hex<<std::setfill('0')<<std::setw(8)<<word;
        return out.str();
    }
private:
    static constexpr std::array<std::uint32_t,64> constants={
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,
        0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,
        0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,
        0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,
        0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,
        0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,
        0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,
        0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,
        0xc67178f2};
    std::array<std::uint32_t,8> words={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::array<std::uint8_t,64> block{};
    std::size_t buffered=0;
    std::uint64_t totalBytes=0;

    static std::uint32_t rotr(std::uint32_t x,int n)
    {
        return (x>>n)|(x<<(32-n));
    }
    void compress(const std::uint8_t* data)
    {
        std::array<std::uint32_t,64> w{};
        for(std::size_t i=0;i<16;++i)
        {
            const auto n=i*4;
            w[i]=(std::uint32_t(data[n])<<24)|(std::uint32_t(data[n+1])<<16)|
                 (std::uint32_t(data[n+2])<<8)|data[n+3];
        }
        for(std::size_t i=16;i<64;++i)
        {
            const auto a=rotr(w[i-15],7)^rotr(w[i-15],18)^(w[i-15]>>3);
            const auto b=rotr(w[i-2],17)^rotr(w[i-2],19)^(w[i-2]>>10);
            w[i]=w[i-16]+a+w[i-7]+b;
        }
        auto [a,b,c,d,e,f,g,h]=std::tuple{words[0],words[1],words[2],words[3],
                                          words[4],words[5],words[6],words[7]};
        for(std::size_t i=0;i<64;++i)
        {
            const auto s1=rotr(e,6)^rotr(e,11)^rotr(e,25);
            const auto choice=(e&f)^(~e&g);
            const auto temp1=h+s1+choice+constants[i]+w[i];
            const auto s0=rotr(a,2)^rotr(a,13)^rotr(a,22);
            const auto majority=(a&b)^(a&c)^(b&c);
            const auto temp2=s0+majority;
            h=g;g=f;f=e;e=d+temp1;d=c;c=b;b=a;a=temp1+temp2;
        }
        words[0]+=a;words[1]+=b;words[2]+=c;words[3]+=d;
        words[4]+=e;words[5]+=f;words[6]+=g;words[7]+=h;
    }
};
}
