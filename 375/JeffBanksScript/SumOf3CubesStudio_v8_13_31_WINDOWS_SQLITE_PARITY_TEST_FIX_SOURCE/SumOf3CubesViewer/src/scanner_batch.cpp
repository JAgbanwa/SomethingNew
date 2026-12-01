// Scriptable companion to the native Windows scanner interface.
#include "scanner_storage.hpp"
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

int main(int argc,char** argv)
{
    try
    {
        sum3::scan::Options options;
        std::filesystem::path output;
        bool resume=false;
        bool explicitOptions=false;
        for(int i=1;i<argc;++i)
        {
            const std::string option=argv[i];
            if(option=="--help" || option=="-h")
            {
                std::cout<<"sum3_scan_batch --x START_X --y START_Y --x-steps 1000 --y-steps 1000 --output file.db\n"
                    "2,000,000 signed-branch checks per default 1000 x 1000 scan.\n"
                    "Valid signed XYRatio: -cbrt(2) < X/Y < -1 (strict).\n"
                    "Creates a NEW file; refuses to overwrite previous science.\n"
                    "Root method: --root-method gmp-exact (default) or legacy-original\n"
                    "Legacy Original uses the supplied C++ Pottus loop with exact GMP seed.\n"
                    "Resume a v8 checkpoint: sum3_scan_batch --resume FILE.db\n";
                return 0;
            }
            if(i+1==argc) throw std::invalid_argument("missing value for "+option);
            const std::string value=argv[++i];
            if(option=="--resume") {output=value;resume=true;}
            else if(option=="--root-method")
            {
                if(value=="gmp-exact") options.rootMethod=sum3::scan::RootMethod::ExactGmpCeiling;
                else if(value=="legacy-original" || value=="pottus-loop") options.rootMethod=sum3::scan::RootMethod::PottusOriginalLoop;
                else throw std::invalid_argument("Root method must be gmp-exact or legacy-original (old alias pottus-loop)");
                explicitOptions=true;
            }
            else if(option=="--x") {options.startX=std::stoull(value);explicitOptions=true;}
            else if(option=="--y") {options.startY=std::stoull(value);explicitOptions=true;}
            else if(option=="--x-steps" || option=="--y-steps")
            {
                const auto count=std::stoull(value);
                if(count>std::numeric_limits<std::uint32_t>::max())
                    throw std::invalid_argument("scan dimensions exceed 32 bits");
                explicitOptions=true;
                if(option=="--x-steps")options.xSteps=static_cast<std::uint32_t>(count);
                else options.ySteps=static_cast<std::uint32_t>(count);
            }
            else if(option=="--output")output=value;
            else throw std::invalid_argument("unknown argument "+option);
        }
        if(output.empty()) throw std::invalid_argument("--output or --resume SQLite path required");
        if(resume)
        {
            if(explicitOptions) throw std::invalid_argument(
                "Resume uses exact X/Y/dimensions stored in database; do not override them");
            const auto checkpoint=sum3::scan::readCheckpoint(output);
            if(!checkpoint)throw std::runtime_error("Selected file has no v8 checkpoint");
            options=checkpoint->options;
            std::cerr<<"Recovering scan from committed X row "<<
                checkpoint->stats.finishedX<<" of "<<options.xSteps<<"\n";
        }
        else std::cerr<<"Scanning X="<<options.startX<<" Y="<<options.startY
                      <<" across "<<options.xSteps<<" x "<<options.ySteps
                      <<" XY pairs, root method="<<(options.rootMethod==sum3::scan::RootMethod::ExactGmpCeiling
                          ? "gmp-exact" : "legacy-original")<<"\n";
        const auto report=[&options](const sum3::scan::Stats& s)
        {
            if(s.finishedX%100==0 || s.finishedX==options.xSteps)
                std::cerr<<s.finishedX<<"/"<<options.xSteps
                         <<" rows; "<<s.candidateBranches<<" branches; "
                         <<s.produced<<" stored\n";
        };
        const auto stats=resume?sum3::scan::resumeDatabase(output,report):
            sum3::scan::writeDatabase(options,output,report);
        std::cout<<"RESULT status="<<(stats.cancelled?"cancelled":"completed")
                 <<" branchChecks="<<stats.candidateBranches
                 <<" stored="<<stats.produced<<" output="<<output.string()<<"\n";
        return 0;
    }
    catch(const std::exception& error)
    {
        std::cerr<<"Scan error: "<<error.what()<<'\n';
        return 1;
    }
}
