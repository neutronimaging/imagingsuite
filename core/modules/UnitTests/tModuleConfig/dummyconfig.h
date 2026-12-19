#ifndef DUMMYCONFIG_H
#define DUMMYCONFIG_H

#include <list>
#include <string>
#include <vector>

#include <ConfigBase.h>

/// Minimal ConfigBase implementation for testing ConfigBase itself, without an application framework.
/// It writes and parses three projection parameters in the same form as ReconConfig (ReconFramework), so that
/// ConfigBase::ConfigChanged and ConfigBase::GetCommandLinePars can be tested with it.
class DummyConfig : public ConfigBase
{
public:
    using ConfigBase::operator=;
    // Protected in ConfigBase; public here so the GoogleTest cases can reach them (the Qt Test class was a friend).
    using ConfigBase::m_sName;
    using ConfigBase::m_sApplicationPath;
    using ConfigBase::EvalArg;

    DummyConfig(const DummyConfig &other) : ConfigBase(other) {ProjectionInfo = other.ProjectionInfo;}
    DummyConfig(std::string name="DummyConfig", std::string path="");
    DummyConfig& operator=(const DummyConfig& other);

    /// One parameter per line, as ReconConfig: <dummyconfig>, <projections>, <center>, <correcttilt>, <doseroi>.
    std::string WriteXML() override;

    std::string SanitySlicesCheck() override {return "";}

    void ParseConfig(xmlTextReaderPtr /*reader*/, std::string /*sName*/) override {}

    std::string SanityMessage(bool /*mess*/) override {return "";}

    void ParseProcessChain(xmlTextReaderPtr /*reader*/) override {}

    class cProjectionInfo {
        public:
            cProjectionInfo();

            float fCenter;

            bool bCorrectTilt;

            std::vector<int> dose_roi;
    };

    cProjectionInfo ProjectionInfo;

protected:
    /// The projections group of the command line (projections:center, correcttilt, doseroi), as ReconConfig.
    void ParseArgv(std::vector<std::string> &args) override;
};

#endif // DUMMYCONFIG_H
