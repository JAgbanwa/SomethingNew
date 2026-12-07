// GPU-independent, self-contained offline HTML field report. Read-only input.
#include "data.hpp"
#include "research_views.hpp"
#include "research_export.hpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc,char** argv)
{
    try
    {
        std::filesystem::path db="data/examine.db";
        std::filesystem::path output="sum3_field_report.html";
        sum3::Settings settings;
        for(int i=1;i<argc;++i)
        {
            const std::string arg=argv[i];
            if(arg=="--help" || arg=="-h")
            {
                std::cout << "sum3_report [--db SOURCE.db] [--output REPORT.html]"
                             " [--sample-stride N]\n"
                             "Read-only SQLite to standalone interactive-tooltip HTML."
                             " Large datasets need RAM unless sampled.\n"
                             "Sampled reports are explicitly labelled incomplete.\n";
                return 0;
            }
            if(i+1==argc)throw std::invalid_argument("Missing argument for "+arg);
            const std::string value=argv[++i];
            if(arg=="--db")db=value;
            else if(arg=="--output")output=value;
            else if(arg=="--sample-stride")
            {
                std::size_t parsed=0;
                settings.sampleStride=std::stoull(value,&parsed);
                if(parsed!=value.size())throw std::invalid_argument("Invalid sampling stride");
            }
            else throw std::invalid_argument("Unknown argument "+arg);
        }
        if(db.empty() || output.empty())throw std::invalid_argument("Input and output paths required");
        if(std::filesystem::exists(output))
            throw std::invalid_argument("Output exists; choose another name to avoid overwriting research evidence");
        if(output.has_parent_path())std::filesystem::create_directories(output.parent_path());
        const auto dataset=sum3::loadDataset(db,settings);
        const auto atlas=sum3::research::makeAtlas(dataset);
        sum3::research::exportResearchReport(dataset,atlas,output);
        std::cout<<"Report: "<<output<<"\n"
                 <<"Loaded records: "<<atlas.total
                 <<" / display stride: "<<dataset.sampleStride<<"\n"
                 <<"This report describes observed records, not all integer solutions.\n";
        return 0;
    }
    catch(const std::exception& error)
    {
        std::cerr<<"Report error: "<<error.what()<<'\n';
        return 1;
    }
}
