#pragma once

#include <string>
#include <string_view>

namespace sum3::presentation
{
// UI copy is intentionally limited to data labels and concise notifications.
// Mathematical interpretation belongs in the manual and interactive reports.
inline constexpr const char* viewName(int view)
{
    switch(view)
    {
        case 0:return "Point cloud";
        case 1:return "K flow";
        case 2:return "Density";
        case 3:return "Slice atlas";
        case 4:return "Absolute K map";
        case 5:return "Branch comparison";
        default:return "Visualization";
    }
}
inline constexpr const char* paletteName(int palette)
{
    switch(palette)
    {
        case 0:return "Scientific";
        case 1:return "Aurora";
        case 2:return "K spectrum";
        case 3:return "Slices";
        case 4:return "Branches";
        case 5:return "Log absolute K";
        default:return "Scientific";
    }
}
inline bool begins(std::string_view value,std::string_view prefix)
{
    return value.substr(0,prefix.size())==prefix;
}
// The calculation and action layer still carries diagnostic detail; only the
// viewport-facing notice is shortened, with no raw marketing/help narration.
inline std::string notice(std::string_view value)
{
    if(begins(value,"CANNOT LOCATE MANUAL") || begins(value,"USER_MANUAL") ||
       begins(value,"WINDOWS COULD NOT OPEN USER_MANUAL"))return "Unable to open user manual";
    if(begins(value,"SCANNER EXE") || begins(value,"CANNOT LOCATE SCANNER") ||
       begins(value,"COULD NOT LAUNCH SCANNER"))return "Unable to launch scanner";
    if(begins(value,"NO SAMPLE"))return "No point selected";
    if(begins(value,"NO OBSERVATIONS"))return "No observations in this region";
    if(begins(value,"EXACT SAMPLE"))return "Metadata copied";
    if(begins(value,"BITMAP VIEWPORT"))return "Image saved";
    if(begins(value,"SLICE STATISTICS"))return "CSV exported";
    if(begins(value,"OFFLINE SCIENTIFIC REPORT"))return "Report exported";
    if(begins(value,"CAMERA BOOKMARK") && value.find("EMPTY")!=std::string_view::npos)
        return "Camera bookmark is empty";
    if(begins(value,"CAMERA POSITION"))return "Camera bookmark updated";
    if(begins(value,"SELECTION CLEARED"))return "Selection cleared";
    if(begins(value,"REGION OPENED"))return "Region selected";
    if(begins(value,"K=0 REFERENCE"))return "K=0 cancellation plane visible";
    if(begins(value,"K=0 PLANE HIDDEN"))return "K=0 cancellation plane hidden";
    if(begins(value,"NEAR K=0 HIGHLIGHTS OFF"))return "Near-plane highlights off";
    if(value.find("% OF P99 |K|")!=std::string_view::npos)
        return std::string(value);
    if(begins(value,"SCAN LABORATORY OPENED"))return "Scanner opened";
    return {};
}
}
