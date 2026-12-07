#include "dataset_audit.hpp"
#include "staged_output.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
int run(const std::vector<std::filesystem::path>& args)
{
    try
    {
        std::filesystem::path database,report,json;
        std::uint64_t maxRows=0;
        for(std::size_t i=1;i<args.size();++i)
        {
            // All option names are ASCII. Keep FILE arguments as native paths
            // (UTF-16 on Windows) so international dataset paths round-trip.
            const std::string option=args[i].string();
            if(option=="--help" || option=="-h")
            {
                std::cout<<"sum3_audit --db FILE.db [--report FILE.txt] [--json FILE.json] [--max-rows N]\n"
                    "Full, streaming, read-only exact-arithmetic dataset audit by default.\n"
                    "--max-rows N audits only the FIRST N observations; this is not exhaustive.\n"
                    "Exits 2 if malformed rows, wrong K, inconsistent fields or scan order are found.\n"
                    "Ratio-domain and Z-rounding differences are separately reported.\n";
                return 0;
            }
            if(i+1>=args.size()) throw std::invalid_argument("Missing argument for "+option);
            const auto value=args[++i];
            if(option=="--db")database=value;
            else if(option=="--report")report=value;
            else if(option=="--json")json=value;
            else if(option=="--max-rows")
            {
                const std::string text=value.string();
                if(text.empty() || text.find_first_not_of("0123456789")!=std::string::npos)
                    throw std::invalid_argument("--max-rows must be a positive integer");
                maxRows=std::stoull(text);
                if(maxRows==0)throw std::invalid_argument("--max-rows must be positive");
            }
            else throw std::invalid_argument("Unknown argument: "+option);
        }
        if(database.empty())throw std::invalid_argument("--db FILE.db required");
        if(!report.empty() && !json.empty() && report==json)
            throw std::invalid_argument("Audit text and JSON must use distinct destinations");
        if(!report.empty() && std::filesystem::exists(report))
            throw std::invalid_argument("Refusing to overwrite existing text audit report");
        if(!json.empty() && std::filesystem::exists(json))
            throw std::invalid_argument("Refusing to overwrite existing JSON audit report");
        std::cerr<<"Inspecting SQLite observations read-only...\n";
        const auto summary=sum3::audit::inspect(database,maxRows);
        const auto readable=sum3::audit::textReport(summary,database);
        std::cout<<readable;
        // Stage every requested artifact before exposing the published paths.
        // The two formats are written as complete, independently no-clobber
        // files. A multi-file publish cannot be power-failure atomic, but an
        // ordinary write error never truncates an existing scientific report.
        std::unique_ptr<sum3::io::StagedOutput> textStage, jsonStage;
        if(!report.empty()) textStage=std::make_unique<sum3::io::StagedOutput>(report);
        if(!json.empty()) jsonStage=std::make_unique<sum3::io::StagedOutput>(json);
        const auto writeStage=[](const sum3::io::StagedOutput& staged,
                                 const std::string& contents)
        {
            std::ofstream out(staged.temporaryPath(),std::ios::binary|std::ios::trunc);
            if(!out)throw std::runtime_error("Unable to write temporary audit report");
            out.write(contents.data(),static_cast<std::streamsize>(contents.size()));
            out.flush();
            if(!out)throw std::runtime_error("Incomplete audit report write");
            out.close();
            if(!out)throw std::runtime_error("Audit report could not be closed");
        };
        if(textStage)writeStage(*textStage,readable);
        if(jsonStage)writeStage(*jsonStage,sum3::audit::jsonReport(summary,database));
        // Publish JSON first; remove our newly published JSON if publishing
        // the text report then fails (for example, a competing output owner).
        bool jsonPublished=false;
        try
        {
            if(jsonStage)
            {
                jsonStage->publish();
                jsonPublished=true;
            }
            if(textStage)textStage->publish();
        }
        catch(...)
        {
            if(jsonPublished && textStage)
            {
                std::error_code error;
                std::filesystem::remove(json,error);
            }
            throw;
        }
        return summary.malformed || summary.incorrectK || summary.incorrectStoredRatio ||
               summary.incorrectKpm || !summary.scanMetadataConsistent ||
               summary.scanSequenceMismatches ? 2 : 0;
    }
    catch(const std::exception& error)
    {
        std::cerr<<"Audit error: "<<error.what()<<'\n';
        return 1;
    }
}
}

#ifdef _WIN32
int wmain(int argc,wchar_t** argv)
#else
int main(int argc,char** argv)
#endif
{
    std::vector<std::filesystem::path> arguments;
    arguments.reserve(static_cast<std::size_t>(argc));
    for(int i=0;i<argc;++i)arguments.emplace_back(argv[i]);
    return run(arguments);
}
