#include "data.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <gmpxx.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace sum3
{
namespace
{
struct Connection
{
    sqlite3* db = nullptr;
    ~Connection() { if (db) sqlite3_close(db); }
};
struct Statement
{
    sqlite3_stmt* stmt = nullptr;
    ~Statement() { if (stmt) sqlite3_finalize(stmt); }
};

// The historic Python reader uses int(str(v).strip()) and float(str(v).strip()).
// Keep these conversions isolated from the verified scientific data loader.
std::string columnText(sqlite3_stmt* statement, int column)
{
    const auto* value = sqlite3_column_text(statement, column);
    if (!value) throw std::invalid_argument("NULL legacy field");
    return reinterpret_cast<const char*>(value);
}
std::string trim(const std::string& s)
{
    const auto start = s.find_first_not_of(" \t\n\r\v\f");
    if (start == std::string::npos) throw std::invalid_argument("empty legacy field");
    const auto end = s.find_last_not_of(" \t\n\r\v\f");
    return s.substr(start,end-start+1);
}
mpz_class pythonInteger(const std::string& value)
{
    const auto s = trim(value);
    std::size_t offset = (s[0] == '+' || s[0] == '-') ? 1 : 0;
    if (offset == s.size()) throw std::invalid_argument("invalid legacy integer");
    for (std::size_t i = offset; i < s.size(); ++i)
    {
        if (s[i] < '0' || s[i] > '9')
            throw std::invalid_argument("invalid legacy integer");
    }
    mpz_class n;
    if (mpz_set_str(n.get_mpz_t(), s.c_str(), 10) != 0)
        throw std::invalid_argument("invalid legacy integer");
    return n;
}
double pythonFloat(const std::string& value)
{
    const auto s = trim(value);
    char* end = nullptr;
    const double n = std::strtod(s.c_str(), &end);
    if (end == s.c_str() || *end != '\0')
        throw std::invalid_argument("invalid legacy float");
    return n;
}
std::uint8_t colorByte(double n)
{
    return static_cast<std::uint8_t>(std::lround(std::clamp(n,0.0,1.0)*255.0));
}
void extendBounds(Bounds& bounds,const PointVertex& point,bool first)
{
    const float xyz[3]{point.x,point.y,point.z};
    for (int i=0;i<3;++i)
    {
        if (first) bounds.minimum[i]=bounds.maximum[i]=xyz[i];
        else
        {
            bounds.minimum[i]=std::min(bounds.minimum[i],xyz[i]);
            bounds.maximum[i]=std::max(bounds.maximum[i],xyz[i]);
        }
    }
}
struct MagnitudeLess
{
    bool operator()(const std::string& a,const std::string& b) const
    {
        return a.size()<b.size() || (a.size()==b.size() && a<b);
    }
};
struct LegacyRow
{
    std::string x,y,z,k,absX,absY,absZ,absK;
    double ratio=0.0, signedK=0.0, absKFloat=0.0, absZFloat=0.0;
    bool firstBranch=false;
};
struct SliceRange
{
    std::size_t index=0;
    double minRatio=std::numeric_limits<double>::infinity();
    double maxRatio=-std::numeric_limits<double>::infinity();
};

// np.percentile(values, 99) defaults to linear interpolation at (N-1)*0.99.
// This is deliberately a float64 percentile, unlike the exact GMP scientific
// p99; retaining this lossy behaviour is the point of the comparison branch.
double originalPythonPercentile99(std::vector<double>& values)
{
    std::sort(values.begin(),values.end());
    const double index=double(values.size()-1)*0.99;
    const std::size_t low=static_cast<std::size_t>(std::floor(index));
    const std::size_t high=static_cast<std::size_t>(std::ceil(index));
    const double fraction=index-double(low);
    return values[low]*(1.0-fraction)+values[high]*fraction;
}
}

Dataset loadLegacyPythonDataset(const std::filesystem::path& databasePath,
                                std::size_t maxPoints)
{
    // This branch reproduces the original 3dlatticeplot_3.py DATA CONVERSION.
    // It is an intentionally unverified baseline, not a substitute scanner,
    // source database auditor, or source-code modification to the reference.
    if (maxPoints==0 || maxPoints>30'000'000)
        throw std::invalid_argument("Legacy Original maxPoints must be 1..30000000");
    Connection connection;
    const auto utf8=databasePath.u8string();
    if (sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()),
                        &connection.db,SQLITE_OPEN_READONLY,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Legacy Original: cannot open database read-only");
    Statement statement;
    // Kept verbatim in semantics, including SQLite ABS(X) float sorting and Y
    // TEXT ordering. The scientific branch intentionally corrects both.
    constexpr const char* sql=
        "SELECT XYRatio, K, X, Y, Z FROM scannedrange "
        "WHERE XYRatio IS NOT NULL AND K IS NOT NULL AND X IS NOT NULL "
        "AND Y IS NOT NULL AND Z IS NOT NULL "
        "ORDER BY ABS(X) ASC, Y ASC LIMIT ?";
    if (sqlite3_prepare_v2(connection.db,sql,-1,&statement.stmt,nullptr)!=SQLITE_OK ||
        sqlite3_bind_int64(statement.stmt,1,static_cast<sqlite3_int64>(maxPoints))!=SQLITE_OK)
        throw std::runtime_error("Legacy Original: SQL query failed");

    std::vector<LegacyRow> valid;
    Dataset result;
    result.viewBranch=ViewBranch::LegacyPython;
    result.verticalMapping=VerticalMapping::LegacyPythonMirroredK;
    result.cubicIdentityChecksEnabled=false;
    result.sampleStride=1;
    result.xyWidth=300.0;
    result.sliceSpacing=3.0;
    std::vector<double> absKs;
    while (true)
    {
        const int status=sqlite3_step(statement.stmt);
        if (status==SQLITE_DONE) break;
        if (status!=SQLITE_ROW)
            throw std::runtime_error("Legacy Original: SQLite read failed");
        try
        {
            // sqlite3_column_text(REAL) formats with too few significant
            // digits for a lossless float64 round-trip. Python sqlite3 instead
            // returns the binary64 value directly; this is essential to
            // reproduce its exact historical local-ratio projection.
            const int ratioType=sqlite3_column_type(statement.stmt,0);
            const double ratio=(ratioType==SQLITE_FLOAT || ratioType==SQLITE_INTEGER)
                ? sqlite3_column_double(statement.stmt,0)
                : pythonFloat(columnText(statement.stmt,0));
            const mpz_class k=pythonInteger(columnText(statement.stmt,1));
            const mpz_class x=pythonInteger(columnText(statement.stmt,2));
            const mpz_class y=pythonInteger(columnText(statement.stmt,3));
            const mpz_class z=pythonInteger(columnText(statement.stmt,4));
            ++result.loadedRows;
            if (!((x>0 && y<0) || (x<0 && y>0))) continue;
            const mpz_class absX=abs(x), absY=abs(y), absZ=abs(z), absK=abs(k);
            const double asFloat=absK.get_d();
            const double asZFloat=absZ.get_d();
            if (!std::isfinite(ratio) || !std::isfinite(asFloat) ||
                !std::isfinite(asZFloat))
                throw std::runtime_error("Legacy Original: Python float64 conversion overflows");
            LegacyRow row;
            row.x=x.get_str(); row.y=y.get_str(); row.z=z.get_str(); row.k=k.get_str();
            row.absX=absX.get_str(); row.absY=absY.get_str();
            row.absZ=absZ.get_str(); row.absK=absK.get_str();
            row.firstBranch=x>0;
            row.ratio=ratio;
            row.signedK=row.firstBranch ? k.get_d() : -k.get_d();
            row.absKFloat=asFloat;
            row.absZFloat=asZFloat;
            valid.push_back(std::move(row));
            absKs.push_back(asFloat);
        }
        catch (const std::invalid_argument&)
        {
            // The historical load_rows() uses `except Exception: pass` for
            // malformed conversion. Deliberately retain that baseline defect.
            ++result.skippedRows;
        }
    }
    if (valid.empty()) throw std::runtime_error("Legacy Original: no sign-aligned points");
    const double maxAbsK=*std::max_element(absKs.begin(),absKs.end());
    // Original EXCLUDE_ABOVE_MAX_K_PERCENT=1.00. Keep this comparison in
    // float64, including its rounding and edge behaviour.
    std::erase_if(valid,[&](const LegacyRow& row){return row.absKFloat>maxAbsK;});
    if (valid.empty()) throw std::runtime_error("Legacy Original: K filter removed all points");
    result.maximumAbsK=maxAbsK;
    result.referenceRows=valid.size();
    std::map<std::string,SliceRange,MagnitudeLess> slices;
    std::vector<double> signedKs;
    signedKs.reserve(valid.size());
    double zMin=std::numeric_limits<double>::infinity();
    double zMax=-std::numeric_limits<double>::infinity();
    for (const auto& row:valid)
    {
        auto& s=slices[row.absX];
        s.minRatio=std::min(s.minRatio,row.ratio);
        s.maxRatio=std::max(s.maxRatio,row.ratio);
        signedKs.push_back(std::fabs(row.signedK));
        zMin=std::min(zMin,row.absZFloat);
        zMax=std::max(zMax,row.absZFloat);
    }
    result.kLimit=originalPythonPercentile99(signedKs);
    if (result.kLimit==0.0)result.kLimit=1.0;
    if (!std::isfinite(result.kLimit) || result.kLimit<=0.0)
        throw std::runtime_error("Legacy Original: float64 K percentile is not finite");
    result.sliceCount=slices.size();
    std::size_t sliceIndex=0;
    for (auto& [key,s]:slices){(void)key;s.index=sliceIndex++;}
    const double zSpan=(zMax-zMin)==0.0 ? 1.0 : (zMax-zMin);
    result.vertices.reserve(valid.size());
    result.metadata.reserve(valid.size());
    for (const auto& row:valid)
    {
        const auto& s=slices.at(row.absX);
        // These operations follow build_3d_points() in the immutable Python
        // baseline; unlike the scientific method they use stored float XYRatio.
        const double center=(s.minRatio+s.maxRatio)*0.5;
        double span=s.maxRatio-s.minRatio;
        if (std::fabs(span)<1e-18)span=1e-18;
        const double px=((row.ratio-center)/span)*300.0;
        const double py=double(s.index)*3.0;
        const double pz=(std::clamp(row.signedK,-result.kLimit,result.kLimit)/
                         result.kLimit)*180.0;
        if (!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(pz))
            throw std::runtime_error("Legacy Original: unrepresentable float64 plot coordinate");
        const double colourT=(row.absZFloat-zMin)/zSpan;
        const bool redHighlight=mpz_class(row.k)<1000; // SIGNED K, as in Python
        PointVertex v{static_cast<float>(px),static_cast<float>(pz),
                      static_cast<float>(-py),0,0,0,0};
        if (!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))
            throw std::runtime_error("Legacy Original: unrepresentable float32 GPU coordinate");
        if (redHighlight)
        {
            v.r=255;v.g=0;v.b=0;v.a=255;
            ++result.highlightedCount;
        }
        else
        {
            v.r=colorByte(colourT);v.g=colorByte(0.25);
            v.b=colorByte(1.0-colourT);v.a=colorByte(0.75);
        }
        extendBounds(result.bounds,v,result.vertices.empty());
        result.vertices.push_back(v);
        PointInfo info;
        info.x=row.x;info.y=row.y;info.z=row.z;info.k=row.k;
        info.absK=row.absK;info.absX=row.absX;info.absY=row.absY;info.absZ=row.absZ;
        info.mirroredK=row.firstBranch?row.k:mpz_class(-mpz_class(row.k)).get_str();
        info.xyRatio=row.ratio;
        mpq_class exactRatio(mpz_class(row.x),mpz_class(row.y));
        exactRatio.canonicalize();
        info.xyRatioExact=exactRatio.get_str();
        info.branch=row.firstBranch?"(+,-,-) [Python XY signs]":"(-,+,+) [Python XY signs]";
        info.verticalMapping=VerticalMapping::LegacyPythonMirroredK;
        info.sliceIndex=s.index;
        info.localRatio01=(row.ratio-center)/span+0.5;
        info.plotX=px;info.plotY=py;info.plotZ=pz;
        result.metadata.push_back(std::move(info));
    }
    result.bounds.minimum[1]=std::min(result.bounds.minimum[1],0.0f);
    result.bounds.maximum[1]=std::max(result.bounds.maximum[1],0.0f);
    return result;
}
}
