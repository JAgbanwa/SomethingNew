#include "dataset_audit.hpp"
#include "scanner_storage.hpp"
#include "sha256.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
void expect(bool value,const char* message)
{
    if(!value)throw std::runtime_error(message);
}
void mutate(const std::filesystem::path& path,const char* sql)
{
    sqlite3* raw=nullptr;
    const auto utf8=path.u8string();
    if(sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()),&raw,
                      SQLITE_OPEN_READWRITE,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Could not open audit fixture for mutation");
    const auto status=sqlite3_exec(raw,sql,nullptr,nullptr,nullptr);
    sqlite3_close(raw);
    expect(status==SQLITE_OK,"fixture mutation failed");
}
}

int main(int argc,char** argv)
{
    if(argc!=3)throw std::runtime_error("Expected build directory and legacy DB");
    sum3::crypto::Sha256 shaEmpty;
    expect(shaEmpty.hexDigest()==
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "SHA-256 empty known answer");
    sum3::crypto::Sha256 shaAbc;
    shaAbc.update("abc");
    expect(shaAbc.hexDigest()==
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "SHA-256 abc known answer");
    const auto temp=std::filesystem::path(argv[1])/"test_audit_fixture.db";
    std::filesystem::remove(temp);
    try
    {
        const auto generated=sum3::scan::writeDatabase({3334456000ULL,3313345000ULL,4,6},temp);
        expect(generated.produced==48,"unexpected fixture sample size");
        const auto clean=sum3::audit::inspect(temp);
        expect(clean.totalRows==48 && clean.inspected==48 && clean.complete,"full audit counts");
        expect(clean.sqliteIntegrityOk && clean.kpmColumnPresent,"SQLite integrity and KPM present");
        expect(clean.logicalRowsSha256.size()==64,"logical audit digest has 64 hex chars");
        expect(clean.checkpointStatus=="completed","scan provenance status");
        expect(clean.scanMetadataPresent && clean.scanMetadataConsistent,
               "scan metadata consistency validated");
        expect(clean.scanSequenceChecked && clean.scanSequenceComplete &&
               clean.scanSequenceMismatches==0,"verified exact v8 row order and coverage");
        expect(clean.scanBranchChecks==48 && clean.scanSaved==48 &&
               clean.scanStartX=="3334456000" && clean.scanStartY=="3313345000",
               "exact scan origin and branch counters retained");
        expect(clean.incorrectK==0 && clean.malformed==0 && clean.invalidRatioDomain==0 &&
               clean.incorrectStoredRatio==0 && clean.incorrectKpm==0 &&
               clean.differentPottusRoot==0,"exact scanner fixture parity");
        const auto bounded=sum3::audit::inspect(temp,3);
        expect(bounded.inspected==3 && !bounded.complete,"bounded audit is explicitly incomplete");
        expect(bounded.scanSequenceChecked && !bounded.scanSequenceComplete &&
               bounded.scanSequenceMismatches==0,"bounded order verifies only a prefix");
        // Swap two rowids: every cubic identity, ratio and metadata counter
        // remains correct, but deterministic provenance must catch the swap.
        mutate(temp,"UPDATE scannedrange SET rowid=-2 WHERE rowid=2;"
                    "UPDATE scannedrange SET rowid=2 WHERE rowid=1;"
                    "UPDATE scannedrange SET rowid=1 WHERE rowid=-2");
        const auto reordered=sum3::audit::inspect(temp);
        expect(reordered.incorrectK==0 && reordered.malformed==0 &&
               reordered.scanMetadataConsistent &&
               reordered.scanSequenceMismatches>=2 && !reordered.scanSequenceComplete,
               "detect plausible but incorrect original scan order");
        mutate(temp,"UPDATE scannedrange SET rowid=-2 WHERE rowid=1;"
                    "UPDATE scannedrange SET rowid=1 WHERE rowid=2;"
                    "UPDATE scannedrange SET rowid=2 WHERE rowid=-2");
        expect(sum3::audit::inspect(temp).scanSequenceComplete,
               "restoring row order restores scan provenance verification");
        expect(sum3::audit::jsonReport(clean,temp).find("\"complete\": true")!=std::string::npos,
               "JSON completeness flag");
        mutate(temp,"UPDATE scannedrange SET K='-9999' WHERE rowid=1");
        const auto corruptK=sum3::audit::inspect(temp);
        expect(corruptK.incorrectK==1 && corruptK.malformed==0,"detect forged K");
        mutate(temp,"UPDATE scannedrange SET XYRatio=-1.1, KPM='-999' WHERE rowid=2");
        const auto corruptColumns=sum3::audit::inspect(temp);
        expect(corruptColumns.incorrectStoredRatio==1 && corruptColumns.incorrectKpm==1,
               "detect forged stored ratio and KPM separately");
        mutate(temp,"UPDATE scannedrange SET X='INVALID' WHERE rowid=3");
        const auto invalid=sum3::audit::inspect(temp);
        expect(invalid.malformed==1,"detect malformed source coordinate");
        mutate(temp,"UPDATE scannedrange SET X='5',Y='-4',Z='-2',K='53',KPM='1',XYRatio=-1.25 WHERE rowid=4");
        const auto rounded=sum3::audit::inspect(temp);
        expect(rounded.differentPottusRoot>=1,"detect alternative Pottus Z behavior");
        // SQLite permits negative rowids. They must be valid observations,
        // not a parsing error or a silently discarded source record.
        mutate(temp,"UPDATE scannedrange SET rowid=-7 WHERE rowid=48");
        const auto negativeRowId=sum3::audit::inspect(temp);
        expect(negativeRowId.inspected==48,"negative rowid is audited");
        expect(negativeRowId.malformed==1,"negative rowid does not add a malformed row");
        mutate(temp,"UPDATE scan_info SET saved_rows=saved_rows+1");
        const auto badCheckpoint=sum3::audit::inspect(temp);
        expect(badCheckpoint.scanMetadataPresent && !badCheckpoint.scanMetadataConsistent,
               "detect mismatch between recorded scan progress and source rows");
        std::filesystem::remove(temp);
        // Historical database lacks scan_info. It must be audited rather than
        // rejected for having no v8 provenance/checkpoint schema.
        const auto legacy=sum3::audit::inspect(argv[2],100);
        expect(legacy.inspected==100 && !legacy.complete,"legacy bounded audit");
        expect(legacy.checkpointStatus.find("legacy")!=std::string::npos,"legacy status");
        std::cout<<"Streaming scientific audit and corruption fixtures passed\n";
        return 0;
    }
    catch(...)
    {
        std::filesystem::remove(temp);
        throw;
    }
}
