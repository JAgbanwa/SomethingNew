#include "dataset_audit.hpp"
#include "scanner_core.hpp"
#include "sha256.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sum3::audit
{
namespace
{
struct Connection
{
    sqlite3* handle = nullptr;
    ~Connection() { if(handle) sqlite3_close(handle); }
};
struct Query
{
    sqlite3_stmt* handle = nullptr;
    ~Query() { if(handle) sqlite3_finalize(handle); }
};

std::string cell(sqlite3_stmt* stmt, int column)
{
    const auto* p=sqlite3_column_text(stmt,column);
    return p ? reinterpret_cast<const char*>(p) : std::string{};
}

std::uint64_t queryCount(sqlite3* db)
{
    Query query;
    if(sqlite3_prepare_v2(db,"SELECT COUNT(*) FROM scannedrange",-1,&query.handle,nullptr)!=SQLITE_OK ||
       sqlite3_step(query.handle)!=SQLITE_ROW)
        throw std::runtime_error("Cannot count scannedrange observations");
    return std::stoull(cell(query.handle,0));
}

std::string normalizeInteger(std::string_view value)
{
    if(value.empty()) throw std::invalid_argument("missing decimal integer");
    const bool negative=value.front()=='-';
    if(negative || value.front()=='+') value.remove_prefix(1);
    if(value.empty()) throw std::invalid_argument("sign without digits");
    if(value.find_first_not_of("0123456789")!=std::string_view::npos)
        throw std::invalid_argument("non-decimal integer characters");
    const auto first=value.find_first_not_of('0');
    if(first==std::string_view::npos) return "0";
    return (negative ? "-" : "") + std::string(value.substr(first));
}

struct Signed
{
    scan::UInt256 magnitude{};
    bool negative=false;
    std::string decimal() const
    {
        return (negative && magnitude.compare(scan::UInt256{}) ? "-" : "")+
            magnitude.decimal();
    }
};

Signed add(const Signed& a, const Signed& b)
{
    if(a.negative==b.negative)
        return {scan::UInt256::add(a.magnitude,b.magnitude),a.negative};
    const auto compare=a.magnitude.compare(b.magnitude);
    if(compare==0) return {};
    return compare>0 ? Signed{scan::UInt256::subtract(a.magnitude,b.magnitude),a.negative}
                     : Signed{scan::UInt256::subtract(b.magnitude,a.magnitude),b.negative};
}

Signed negate(Signed x)
{
    if(x.magnitude.compare(scan::UInt256{})) x.negative=!x.negative;
    return x;
}

struct Coordinate
{
    std::uint64_t magnitude=0;
    bool negative=false;
};
Coordinate parseCoordinate(const std::string& input)
{
    const auto normalized=normalizeInteger(input);
    const bool negative=normalized.front()=='-';
    const std::string_view digits=negative ? std::string_view(normalized).substr(1)
                                           : std::string_view(normalized);
    const auto value=std::stoull(std::string(digits));
    // Scanned coordinates are signed 64-bit; do not silently truncate an
    // oversized value before performing a purported exact verification.
    const auto max=std::uint64_t(std::numeric_limits<std::int64_t>::max());
    if(value>max+std::uint64_t(negative))
        throw std::out_of_range("coordinate outside signed 64-bit range");
    return {value,negative && value!=0};
}

Signed signedValue(Coordinate v, bool cube)
{
    return {cube ? scan::UInt256::cube(v.magnitude) : scan::UInt256::from64(v.magnitude),
            v.negative};
}

void record(Summary& summary,std::int64_t rowId,const char* kind,
            const std::string& detail)
{
    // Reserve space for EVERY category. A large population of rounding
    // differences must not hide the first genuine K-identity discrepancy.
    if(summary.examples.size()>=40)return;
    const auto existing=std::count_if(summary.examples.begin(),summary.examples.end(),
        [kind](const Finding& issue){return issue.kind==kind;});
    if(existing<5)summary.examples.push_back({rowId,kind,detail});
}

std::string utf8Path(const std::filesystem::path& path)
{
    const auto text=path.u8string();
    return std::string(reinterpret_cast<const char*>(text.data()),text.size());
}

std::string escapeJson(const std::string& input)
{
    std::ostringstream out;
    for(char value:input)
    {
        const auto c=static_cast<unsigned char>(value);
        switch(c)
        {
            case '"': out<<"\\\""; break;
            case '\\': out<<"\\\\"; break;
            case '\n': out<<"\\n"; break;
            case '\r': out<<"\\r"; break;
            case '\t': out<<"\\t"; break;
            default:
                if(c<32) out<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')
                           <<unsigned(c)<<std::dec<<std::setfill(' ');
                else out<<static_cast<char>(c);
        }
    }
    return out.str();
}

bool hasColumn(sqlite3* db,const std::string& name)
{
    Query query;
    if(sqlite3_prepare_v2(db,"PRAGMA table_info(scannedrange)",-1,&query.handle,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Cannot read database schema");
    for(int code;(code=sqlite3_step(query.handle))==SQLITE_ROW;)
    {
        if(cell(query.handle,1)==name) return true;
    }
    return false;
}

std::uint64_t unsignedDecimal(const std::string& value)
{
    if(value.empty() || value.find_first_not_of("0123456789")!=std::string::npos)
        throw std::invalid_argument("Invalid nonnegative scan metadata field");
    return std::stoull(value);
}
void checkpoint(sqlite3* db,Summary& summary)
{
    // Distinguish an absent historical table from a damaged v8 metadata row.
    Query detect;
    if(sqlite3_prepare_v2(db,
        "SELECT name FROM sqlite_master WHERE type='table' AND name='scan_info'",
        -1,&detect.handle,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Could not inspect database metadata schema");
    if(sqlite3_step(detect.handle)!=SQLITE_ROW)
    {
        summary.checkpointStatus="not available (legacy or external dataset)";
        return;
    }
    summary.scanMetadataPresent=true;
    try
    {
        Query query;
        if(sqlite3_prepare_v2(db,
            "SELECT start_x,start_y,x_steps,y_steps,branch_checks,rejected_by_ratio,"
            "saved_rows,finished_x,status,method,schema_version FROM scan_info",
            -1,&query.handle,nullptr)!=SQLITE_OK)
        {
            // The v5/v6 scanner used an eight-column scan_info table. It is
            // meaningful provenance, but not a validated v8 row checkpoint.
            Query old;
            if(sqlite3_prepare_v2(db,
                "SELECT start_x,start_y,x_steps,y_steps,branch_checks,"
                "saved_rows,status,method FROM scan_info",
                -1,&old.handle,nullptr)!=SQLITE_OK)
                throw std::runtime_error("scan_info table has unsupported schema");
            if(sqlite3_step(old.handle)!=SQLITE_ROW)
                throw std::runtime_error("legacy scan_info has no metadata row");
            summary.scanMetadataLegacy=true;
            summary.scanStartX=cell(old.handle,0);
            summary.scanStartY=cell(old.handle,1);
            const auto startX=unsignedDecimal(summary.scanStartX);
            const auto startY=unsignedDecimal(summary.scanStartY);
            summary.scanXSteps=unsignedDecimal(cell(old.handle,2));
            summary.scanYSteps=unsignedDecimal(cell(old.handle,3));
            summary.scanBranchChecks=unsignedDecimal(cell(old.handle,4));
            summary.scanSaved=unsignedDecimal(cell(old.handle,5));
            summary.checkpointStatus=cell(old.handle,6);
            summary.scanMethod=cell(old.handle,7);
            if(sqlite3_step(old.handle)!=SQLITE_DONE)
                throw std::runtime_error("legacy scan_info has multiple metadata rows");
            const auto max=static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
            if(startX==0 || startY==0 || startX>max || startY>max ||
               summary.scanXSteps==0 || summary.scanXSteps>10000 ||
               summary.scanYSteps==0 || summary.scanYSteps>10000 ||
               summary.scanXSteps*summary.scanYSteps>10000000 ||
               startX>max-(summary.scanXSteps-1) ||
               startY>max-(summary.scanYSteps-1) ||
               summary.scanBranchChecks>2*summary.scanXSteps*summary.scanYSteps ||
               summary.scanSaved>summary.scanBranchChecks ||
               summary.scanSaved!=summary.totalRows ||
               summary.scanMethod.empty() ||
               (summary.checkpointStatus!="completed" &&
                summary.checkpointStatus!="cancelled" &&
                summary.checkpointStatus!="running") ||
               (summary.checkpointStatus=="completed" &&
                summary.scanBranchChecks!=2*summary.scanXSteps*summary.scanYSteps))
                throw std::runtime_error("legacy scan_info bounds, counters, method or row count disagree");
            summary.scanRejected=summary.scanBranchChecks-summary.scanSaved;
            // A legacy file has no authenticated finished-X checkpoint; never
            // infer a safe resume position from its saved record count.
            return;
        }
        if(sqlite3_step(query.handle)!=SQLITE_ROW)
            throw std::runtime_error("scan_info table has no checkpoint row");
        summary.scanStartX=cell(query.handle,0);
        summary.scanStartY=cell(query.handle,1);
        const auto startX=unsignedDecimal(summary.scanStartX);
        const auto startY=unsignedDecimal(summary.scanStartY);
        summary.scanXSteps=unsignedDecimal(cell(query.handle,2));
        summary.scanYSteps=unsignedDecimal(cell(query.handle,3));
        summary.scanBranchChecks=unsignedDecimal(cell(query.handle,4));
        summary.scanRejected=unsignedDecimal(cell(query.handle,5));
        summary.scanSaved=unsignedDecimal(cell(query.handle,6));
        summary.scanFinishedX=unsignedDecimal(cell(query.handle,7));
        summary.checkpointStatus=cell(query.handle,8);
        summary.scanMethod=cell(query.handle,9);
        summary.scanSchemaVersion=unsignedDecimal(cell(query.handle,10));
        if(sqlite3_step(query.handle)!=SQLITE_DONE)
            throw std::runtime_error("scan_info contains multiple checkpoint rows");
        // The previous GMP nearest-root scanner used this same schema/grid.
        // Its checkpoint remains auditable but must NEVER be resumed by the
        // new CalculateZTest implementation. Resume enforcement is in storage.
        static constexpr const char* historicalNearestMethod =
            "GMP exact signed cubes; independent nearest integer Z; symmetric +/- branches; strict x^3<2y^3; Y=startY+j";
        summary.scanMethodHistorical = summary.scanMethod == historicalNearestMethod;
        const bool recognizedMethod = summary.scanMethod == scan::methodGmpSymmetric ||
                                      summary.scanMethod == scan::methodPottusLoopSymmetric ||
                                      summary.scanMethodHistorical;
        const auto max=static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if(startX==0 || startY==0 || startX>max || startY>max ||
           summary.scanXSteps==0 || summary.scanXSteps>10000 ||
           summary.scanYSteps==0 || summary.scanYSteps>10000 ||
           summary.scanXSteps*summary.scanYSteps>10000000 ||
           startX>max-(summary.scanXSteps-1) ||
           startY>max-(summary.scanYSteps-1) ||
           summary.scanFinishedX>summary.scanXSteps ||
           summary.scanBranchChecks!=2*summary.scanFinishedX*summary.scanYSteps ||
           summary.scanRejected>summary.scanBranchChecks ||
           summary.scanSaved!=summary.scanBranchChecks-summary.scanRejected ||
           summary.scanSaved!=summary.totalRows ||
           !recognizedMethod || summary.scanSchemaVersion!=8 ||
           (summary.checkpointStatus!="completed" &&
            summary.checkpointStatus!="running" && summary.checkpointStatus!="cancelled") ||
           (summary.checkpointStatus=="completed" &&
            summary.scanFinishedX!=summary.scanXSteps) ||
           (summary.checkpointStatus!="completed" &&
            summary.scanFinishedX==summary.scanXSteps))
            throw std::runtime_error("scan_info counts, status, bounds, method or row count disagree");
    }
    catch(const std::exception& error)
    {
        summary.scanMetadataConsistent=false;
        summary.scanMetadataIssue=error.what();
        if(summary.checkpointStatus=="not available")
            summary.checkpointStatus="invalid metadata";
    }
}
// The GMP symmetric scanner emits pairs in a fully specified order:
// ascending X row, ascending Y column, then +-- and -++ at the SAME Y.
// Regenerate only the expected (X,Y) stream; Z/K are independently checked
// from each actual stored row above. No unbounded set or per-row cache.
class ExpectedScanRows
{
public:
    explicit ExpectedScanRows(const Summary& summary)
        : startX_(std::stoull(summary.scanStartX)),
          startY_(std::stoull(summary.scanStartY)),
          finishedX_(summary.scanFinishedX), ySteps_(summary.scanYSteps)
    {
    }

    std::optional<std::pair<std::string,std::string>> next()
    {
        while(xRow_<finishedX_)
        {
            const std::uint64_t x=startX_+xRow_;
            const std::uint64_t y=startY_+yColumn_;
            const bool firstBranch=branch_==0;
            if(++branch_==2)
            {
                branch_=0;
                if(++yColumn_==ySteps_)
                {
                    yColumn_=0;
                    ++xRow_;
                }
            }
            if(firstBranch)
            {
                if(scan::allowedRatio(x,y))
                    return std::pair{std::to_string(x),"-"+std::to_string(y)};
            }
            else if(scan::allowedRatio(x,y))
            {
                return std::pair{"-"+std::to_string(x),std::to_string(y)};
            }
        }
        return std::nullopt;
    }
private:
    std::uint64_t startX_=0,startY_=0,finishedX_=0,ySteps_=0;
    std::uint64_t xRow_=0,yColumn_=0;
    int branch_=0;
};
}

Summary inspect(const std::filesystem::path& database,std::uint64_t maxRows)
{
    if(database.empty() || !std::filesystem::is_regular_file(database))
        throw std::invalid_argument("Select an existing SQLite database");
    const auto path=database.u8string();
    Connection connection;
    if(sqlite3_open_v2(reinterpret_cast<const char*>(path.c_str()),
                       &connection.handle,SQLITE_OPEN_READONLY,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Cannot open SQLite dataset read-only");
    Summary summary;
    // Hold ONE consistent SQLite read snapshot across quick_check, counts,
    // checkpoint and streamed records even if another process is scanning.
    if(sqlite3_exec(connection.handle,"BEGIN",nullptr,nullptr,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Unable to begin consistent read snapshot");
    {
        Query quick;
        if(sqlite3_prepare_v2(connection.handle,"PRAGMA quick_check",-1,
                              &quick.handle,nullptr)!=SQLITE_OK)
            throw std::runtime_error("SQLite quick_check could not be prepared");
        std::string diagnostics;
        int code=SQLITE_DONE;
        while((code=sqlite3_step(quick.handle))==SQLITE_ROW)
        {
            if(!diagnostics.empty()) diagnostics+="; ";
            diagnostics+=cell(quick.handle,0);
            if(diagnostics.size()>2048) break;
        }
        if(code!=SQLITE_DONE && code!=SQLITE_ROW)
            throw std::runtime_error("SQLite quick_check failed to execute");
        summary.sqliteIntegrityResult=diagnostics;
        summary.sqliteIntegrityOk=diagnostics=="ok";
    }
    if(!summary.sqliteIntegrityOk)
        throw std::runtime_error("SQLite structural check failed: "+summary.sqliteIntegrityResult);
    summary.totalRows=queryCount(connection.handle);
    summary.kpmColumnPresent=hasColumn(connection.handle,"KPM");
    checkpoint(connection.handle,summary);
    std::unique_ptr<ExpectedScanRows> expected;
    if(summary.scanMetadataPresent && !summary.scanMetadataLegacy &&
       summary.scanMetadataConsistent)
    {
        expected=std::make_unique<ExpectedScanRows>(summary);
        summary.scanSequenceChecked=true;
    }
    Query query;
    const std::string sql=std::string("SELECT rowid,X,Y,Z,K,XYRatio,")+
        (summary.kpmColumnPresent?"KPM":"NULL")+
        " FROM scannedrange ORDER BY rowid";
    if(sqlite3_prepare_v2(connection.handle,sql.c_str(),-1,&query.handle,nullptr)!=SQLITE_OK)
        throw std::runtime_error(std::string("Missing required scannedrange columns: ")+
                                 sqlite3_errmsg(connection.handle));
    crypto::Sha256 digest;
    digest.update("Sum3AuditLogicalRowsV1");
    // The digest is of all inspected observations, not the SQLite pages.
    // In a bounded scan the same digest is only a prefix fingerprint.
    int code=SQLITE_DONE;
    while((maxRows==0 || summary.inspected<maxRows) &&
          (code=sqlite3_step(query.handle))==SQLITE_ROW)
    {
        const std::int64_t rowId=std::stoll(cell(query.handle,0));
        ++summary.inspected;
        digest.addUnsigned(static_cast<std::uint64_t>(rowId));
        for(int field=1;field<=4;++field)digest.addString(cell(query.handle,field));
        // X/Y ratio is a SQLite REAL. Hash its IEEE-754 binary64 value,
        // not SQLite's version-dependent text formatting of that float.
        digest.addUnsigned(std::bit_cast<std::uint64_t>(
            sqlite3_column_double(query.handle,5)));
        // Missing KPM has a distinct framing tag from an empty stored field.
        digest.addUnsigned(summary.kpmColumnPresent?1:0);
        if(summary.kpmColumnPresent)digest.addString(cell(query.handle,6));
        const auto expectedPair=expected ? expected->next() : std::nullopt;
        if(expected && !expectedPair)
        {
            ++summary.scanSequenceMismatches;
            record(summary,rowId,"scan sequence","Unexpected extra observation beyond scan grid");
        }
        try
        {
            const auto x=parseCoordinate(cell(query.handle,1));
            const auto y=parseCoordinate(cell(query.handle,2));
            const auto z=parseCoordinate(cell(query.handle,3));
            if(expectedPair && (((x.negative ? "-" : "")+std::to_string(x.magnitude))!=expectedPair->first ||
                                ((y.negative ? "-" : "")+std::to_string(y.magnitude))!=expectedPair->second))
            {
                ++summary.scanSequenceMismatches;
                record(summary,rowId,"scan sequence","Stored X/Y differs from the expected scan position or branch");
            }
            const auto actualK=normalizeInteger(cell(query.handle,4));
            const auto originalRatio=cell(query.handle,5);
            if(originalRatio.empty()) throw std::invalid_argument("XYRatio is NULL");
            const auto ratio=sqlite3_column_double(query.handle,5);
            if(!std::isfinite(ratio)) throw std::invalid_argument("XYRatio is non-finite");

            const auto xySum=add(signedValue(x,true),signedValue(y,true));
            const auto computedK=add(xySum,signedValue(z,true)).decimal();
            if(computedK!=actualK)
            {
                ++summary.incorrectK;
                record(summary,rowId,"K identity",
                    "stored K="+actualK+", exact X^3+Y^3+Z^3="+computedK);
            }
            const bool validSign=x.negative!=y.negative && x.magnitude && y.magnitude;
            const bool validRange=validSign && scan::allowedRatio(x.magnitude,y.magnitude);
            if(!validRange)
            {
                ++summary.invalidRatioDomain;
                record(summary,rowId,"ratio domain","Outside strict -cbrt(2)<X/Y<-1");
            }
            if(y.magnitude)
            {
                const double expected=(x.negative==y.negative ? 1.0 : -1.0)*
                    static_cast<double>(x.magnitude)/static_cast<double>(y.magnitude);
                if(std::abs(ratio-expected)> 16.0*std::numeric_limits<double>::epsilon()*
                   std::max(1.0,std::abs(expected)))
                {
                    ++summary.incorrectStoredRatio;
                    record(summary,rowId,"XYRatio","Stored ratio is inconsistent with X/Y");
                }
            }
            else
            {
                ++summary.incorrectStoredRatio;
                record(summary,rowId,"XYRatio","Y is zero; X/Y is undefined");
            }
            if(summary.kpmColumnPresent)
            {
                const auto kpm=normalizeInteger(cell(query.handle,6));
                const auto expected=add(signedValue(x,false),signedValue(y,false)).decimal();
                if(kpm!=expected)
                {
                    ++summary.incorrectKpm;
                    record(summary,rowId,"X+Y","Stored KPM="+kpm+", expected="+expected);
                }
            }
            else ++summary.missingKpm;

            // Legacy nearest-root comparison is retained so the old
            // example audit/oracle remains reproducible. The Pottus rule
            // has its OWN counter; a valid historical row may differ from
            // either method without violating its exact cubic identity.
            if(validRange)
            {
                const std::string expectedPottus = scan::calculateZPottus(
                    cell(query.handle,1),cell(query.handle,2));
                if (normalizeInteger(cell(query.handle,3)) != expectedPottus)
                {
                    ++summary.differentPottusRoot;
                    record(summary,rowId,"Pottus Z selection",
                           "stored Z="+cell(query.handle,3)+", CalculateZTest Z="+expectedPottus);
                }
                const Signed required=negate(xySum);
                const auto root=scan::nearestCubeRoot(required.magnitude);
                if(z.magnitude!=root || (root && z.negative!=required.negative))
                {
                    ++summary.differentNearestRoot;
                    record(summary,rowId,"Z rounding",
                        "stored Z="+cell(query.handle,3)+", nearest Z="+
                        Signed{scan::UInt256::from64(root),required.negative}.decimal());
                }
            }
        }
        catch(const std::exception& error)
        {
            ++summary.malformed;
            record(summary,rowId,"malformed record",error.what());
        }
    }
    if(code!=SQLITE_DONE && (maxRows==0 || summary.inspected<maxRows))
        throw std::runtime_error(std::string("Dataset read failed: ")+
                                 sqlite3_errmsg(connection.handle));
    summary.complete=summary.inspected==summary.totalRows;
    if(expected && summary.complete)
    {
        // A scan with missing observations can keep a plausible saved row
        // count if another row was duplicated. Reconcile exhaustion too.
        if(expected->next())
        {
            ++summary.scanSequenceMismatches;
            record(summary,0,"scan sequence","Expected scan observations are missing");
        }
        summary.scanSequenceComplete=summary.scanSequenceMismatches==0;
    }
    summary.logicalRowsSha256=digest.hexDigest();
    return summary;
}

std::string textReport(const Summary& result,const std::filesystem::path& database)
{
    std::ostringstream out;
    out<<"SUMOF3CUBES | SCIENTIFIC DATASET AUDIT\n"
       <<"=====================================\n"
       <<"Database: "<<utf8Path(database)<<"\n"
       <<"Mode: "<<(result.complete?"FULL DATASET":"BOUNDED PREFIX - NOT EXHAUSTIVE")<<"\n"
       <<"SQLite quick_check: "<<result.sqliteIntegrityResult<<"\n"
       <<"Scanner status: "<<result.checkpointStatus<<"\n"
       <<"Scanner method: "<<(result.scanMethodHistorical ?
             "historical GMP nearest-root (AUDIT ONLY; unsafe to resume)" :
             "current or unspecified")<<"\n"
       <<"Scanner metadata: "<<(result.scanMetadataPresent?
          (result.scanMetadataConsistent?
              (result.scanMetadataLegacy?"consistent (legacy format; not resumable)":"consistent"):
              "INCONSISTENT"):
          "not available (historical dataset)")<<"\n"
       <<"Version-8 scan sequence: "<<(result.scanSequenceChecked?
          (result.complete?
              (result.scanSequenceComplete ?
                  (result.checkpointStatus=="completed" ? "VERIFIED" :
                      "VERIFIED SAVED PREFIX (scan not completed)") :
                  "MISMATCH"):
              "INSPECTED PREFIX ONLY - NOT EXHAUSTIVE"):
          "not applicable")<<"\n"
       <<"Scan sequence mismatches: "<<result.scanSequenceMismatches<<"\n"
       <<"Rows in database: "<<result.totalRows<<"\n"
       <<"Rows inspected: "<<result.inspected<<"\n"
       <<"Logical row SHA-256 ("<<(result.complete?"whole dataset":"audited prefix")<<"): "
       <<result.logicalRowsSha256<<"\n\n"
       <<"Exact X^3 + Y^3 + Z^3 != stored K: "<<result.incorrectK<<"\n"
       <<"Malformed/unsupported records: "<<result.malformed<<"\n"
       <<"Outside CURRENT strict signed ratio domain: "<<result.invalidRatioDomain<<"\n"
       <<"Stored XYRatio mismatches: "<<result.incorrectStoredRatio<<"\n"
       <<"Stored KPM (X+Y) mismatches: "<<result.incorrectKpm<<"\n"
       <<"KPM field: "<<(result.kpmColumnPresent?"present":"absent (optional legacy field)")<<"\n"
       <<"Different Z from current Pottus CalculateZTest ceiling root: "<<result.differentPottusRoot<<"\n"
       <<"Different Z from legacy nearest-root method (historical diagnostic): "<<result.differentNearestRoot<<"\n\n"
       <<"IMPORTANT: A matching cube identity certifies a checked record's arithmetic,\n"
       <<"not the completeness of any search or the mathematical validity of\n"
       <<"visual structures. Historical Z rounding methods may differ.\n"
       <<"Historical ratio gates may also differ from the current exact gate.\n"
       <<"The scan's original exact row range and provenance are not inferred\n"
       <<"from the viewer's normalized visual coordinates.\n";
    if(result.scanMetadataPresent)
    {
        out<<"\nSCAN PROVENANCE\n"
           <<"Start magnitudes |X| / |Y|: "<<result.scanStartX<<" / "<<result.scanStartY<<"\n"
           <<"Dimensions (X steps x Y steps): "<<result.scanXSteps<<" x "<<result.scanYSteps<<"\n"
           <<"Finished X rows: "<<(result.scanMetadataLegacy?"not recorded":
                 std::to_string(result.scanFinishedX))<<"\n"
           <<"Candidate branch checks: "<<result.scanBranchChecks<<"\n"
           <<"Rejected by ratio: "<<result.scanRejected<<"\n"
           <<"Stored rows in checkpoint: "<<result.scanSaved<<"\n"
           <<"Scan schema version: "<<(result.scanMetadataLegacy?"legacy/no checkpoint":
                 std::to_string(result.scanSchemaVersion))<<"\n"
           <<"Declared mathematical method: "<<result.scanMethod<<"\n";
        if(!result.scanMetadataConsistent)
            out<<"Checkpoint WARNING: "<<result.scanMetadataIssue<<"\n";
    }
    if(!result.examples.empty())
    {
        out<<"\nFIRST "<<result.examples.size()<<" EXAMPLES (up to 5 per category)\n";
        for(const auto& issue:result.examples)
            out<<"rowid "<<issue.rowId<<" | "<<issue.kind<<" | "<<issue.detail<<"\n";
    }
    return out.str();
}

std::string jsonReport(const Summary& result,const std::filesystem::path& database)
{
    std::ostringstream out;
    out<<"{\n  \"schema\": \"sum3-dataset-audit-v1\",\n"
       <<"  \"database\": \""<<escapeJson(utf8Path(database))<<"\",\n"
       <<"  \"complete\": "<<(result.complete?"true":"false")<<",\n"
       <<"  \"sqliteQuickCheck\": \""<<escapeJson(result.sqliteIntegrityResult)<<"\",\n"
       <<"  \"scanStatus\": \""<<escapeJson(result.checkpointStatus)<<"\",\n"
       <<"  \"scanMetadataPresent\": "<<(result.scanMetadataPresent?"true":"false")<<",\n"
       <<"  \"scanMetadataLegacy\": "<<(result.scanMetadataLegacy?"true":"false")<<",\n"
       <<"  \"scanMetadataConsistent\": "<<(result.scanMetadataConsistent?"true":"false")<<",\n"
       <<"  \"scanSequenceChecked\": "<<(result.scanSequenceChecked?"true":"false")<<",\n"
       <<"  \"scanSequenceComplete\": "<<(result.scanSequenceComplete?"true":"false")<<",\n"
       <<"  \"scanSequenceMismatches\": "<<result.scanSequenceMismatches<<",\n"
       <<"  \"scanMetadataIssue\": \""<<escapeJson(result.scanMetadataIssue)<<"\",\n"
       <<"  \"scanMethodHistorical\": "<<(result.scanMethodHistorical?"true":"false")<<",\n"
       <<"  \"scanInfo\": ";
    if(!result.scanMetadataPresent)out<<"null";
    else out<<R"({"startX":")"<<escapeJson(result.scanStartX)
            <<R"(","startY":")"<<escapeJson(result.scanStartY)
            <<R"(","xSteps":)"<<result.scanXSteps
            <<R"(,"ySteps":)"<<result.scanYSteps
            <<R"(,"finishedX":)";
    if(result.scanMetadataPresent)
    {
        if(result.scanMetadataLegacy)out<<"null";
        else out<<result.scanFinishedX;
    }
    if(result.scanMetadataPresent)out
            <<R"(,"branchChecks":)"<<result.scanBranchChecks
            <<R"(,"rejectedByRatio":)"<<result.scanRejected
            <<R"(,"savedRows":)"<<result.scanSaved
            <<R"(,"schemaVersion":)";
    if(result.scanMetadataPresent)
    {
        if(result.scanMetadataLegacy)out<<"null";
        else out<<result.scanSchemaVersion;
    }
    if(result.scanMetadataPresent)out
            <<R"(,"method":")"<<escapeJson(result.scanMethod)<<R"("})";
    out<<",\n"
       <<"  \"totalRows\": "<<result.totalRows<<",\n"
       <<"  \"inspectedRows\": "<<result.inspected<<",\n"
       <<"  \"logicalRowsSha256\": \""<<result.logicalRowsSha256<<"\",\n"
       <<"  \"logicalDigestFormat\": \"Sum3AuditLogicalRowsV1: rowid be64; X,Y,Z,K utf8 length+bytes; XYRatio IEEE754 be64; KPM flag+optional utf8 length+bytes\",\n"
       <<"  \"incorrectCubicIdentities\": "<<result.incorrectK<<",\n"
       <<"  \"malformedRows\": "<<result.malformed<<",\n"
       <<"  \"outsideRatioDomain\": "<<result.invalidRatioDomain<<",\n"
       <<"  \"storedRatioMismatches\": "<<result.incorrectStoredRatio<<",\n"
       <<"  \"kpmColumnPresent\": "<<(result.kpmColumnPresent?"true":"false")<<",\n"
       <<"  \"kpmMismatches\": "<<result.incorrectKpm<<",\n"
       <<"  \"missingKpmRows\": "<<result.missingKpm<<",\n"
       <<"  \"differentNearestRoot\": "<<result.differentNearestRoot<<",\n"
       <<"  \"differentPottusRoot\": "<<result.differentPottusRoot<<",\n"
       <<"  \"examples\": [";
    for(std::size_t i=0;i<result.examples.size();++i)
    {
        const auto& item=result.examples[i];
        out<<(i?",":"")<<"\n    {\"rowid\": "<<item.rowId<<", \"kind\": \""
           <<escapeJson(item.kind)<<"\", \"detail\": \""
           <<escapeJson(item.detail)<<"\"}";
    }
    out<<"\n  ]\n}\n";
    return out.str();
}
}
