#include "dummyconfig.h"

#include <sstream>

#include <ModuleException.h>
#include <strings/miscstring.h>
#include <strings/string2array.h>

DummyConfig::cProjectionInfo::cProjectionInfo() :
    fCenter(0.0f),
    bCorrectTilt(false),
    dose_roi(4,0)
{}
DummyConfig::DummyConfig(std::string name, std::string path) :
    ConfigBase(name,path)
{

}

DummyConfig& DummyConfig::operator=(const DummyConfig& other)
{
    if (this != &other) {
        ConfigBase::operator=(other);
        ProjectionInfo = other.ProjectionInfo;
    }
    return *this;
}

std::string DummyConfig::WriteXML()
{
    std::ostringstream str;
    str<<"<dummyconfig>\n";
    str<<"    <projections>\n";
    str<<"        <center>"<<ProjectionInfo.fCenter<<"</center>\n";
    str<<"        <correcttilt>"<<(ProjectionInfo.bCorrectTilt ? "true" : "false")<<"</correcttilt>\n";
    str<<"        <doseroi>"<<ProjectionInfo.dose_roi[0]<<" "<<ProjectionInfo.dose_roi[1]<<" "
                            <<ProjectionInfo.dose_roi[2]<<" "<<ProjectionInfo.dose_roi[3]<<"</doseroi>\n";
    str<<"    </projections>\n";
    str<<"</dummyconfig>\n";

    return str.str();
}

void DummyConfig::ParseArgv(std::vector<std::string> &args)
{
    std::string group;
    std::string var;
    std::string value;

    // The first three arguments are the program name, -f and the configuration file (as ConfigBase::ParseArgv)
    for (auto it=args.begin()+3; it!=args.end(); ++it) {
        try {
            EvalArg(*it,group,var,value);
        }
        catch (ModuleException &) {
            continue;
        }

        if (group=="projections") {
            if (var=="center")      ProjectionInfo.fCenter      = std::stof(value);
            if (var=="correcttilt") ProjectionInfo.bCorrectTilt = kipl::strings::string2bool(value);
            if (var=="doseroi")     kipl::strings::String2Array(value,ProjectionInfo.dose_roi,4);
        }
    }
}
