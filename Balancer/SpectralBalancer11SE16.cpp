#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Processor.h"
#include "Engine.h"
using namespace gmpi;
template<class Core> class SpectralBalancer16 final : public Processor {
    AudioInPin inL;
    AudioOutPin outL;
    AudioInPin inR;
    AudioOutPin outR;
    FloatInPin slope, amount, smooth, attack, release, boost, cut, low, high, link, hold, trim, tame, recover, globalMix, threshold, protect, contour;
    Core engine;
public:
    SpectralBalancer16() {
        setSubProcess(&SpectralBalancer16::subProcess);
    }
    ReturnCode open(api::IUnknown* phost) override {
        const auto result=Processor::open(phost);
        if(result!=ReturnCode::Ok)return result;
        engine.prepare(float(host->getSampleRate()));
        host->setLatency(Core::latency);
        return result;
    }
    void onGraphStart() override {
        Processor::onGraphStart();
        engine.prepare(float(host->getSampleRate()));
        onSetPins();
    }
    void onSetPins() override {
        outL.setStreaming(true);
        outR.setStreaming(true);
        setSleep(false);
        setSubProcess(&SpectralBalancer16::subProcess);
    }
    void subProcess(int n) {
        auto* il=getBuffer(inL); auto* ol=getBuffer(outL);
        auto* ir=getBuffer(inR); auto* orr=getBuffer(outR);
        const spectral::Settings settings{slope, amount, smooth, attack, release, boost, cut, low, high, link, hold, trim, tame, recover, globalMix, threshold, protect, contour}; 
        for(int i=0;i<n;++i)
            engine.process(il[i],ir[i],ol[i],orr[i],settings);
    }
};
namespace { auto registration=Register<SpectralBalancer16<spectral::Engine>>::withXml(R"XML(<Plugin id="Pandocrator SpectralBalancer16_v11" name="Adaptive Spectral Balancer 1.1 [GMPI16]" category="Pandocrator DSP"><Audio>
<Pin id="0" name="Audio In L" direction="in" datatype="float" rate="audio" />
<Pin id="1" name="Audio Out L" direction="out" datatype="float" rate="audio" />
<Pin id="2" name="Audio In R" direction="in" datatype="float" rate="audio" />
<Pin id="3" name="Audio Out R" direction="out" datatype="float" rate="audio" />
<Pin id="4" name="Slope dB/oct" datatype="float" direction="in" default="-4.5" />
<Pin id="5" name="Amount %" datatype="float" direction="in" default="65" />
<Pin id="6" name="Smoothing oct" datatype="float" direction="in" default="0.5" />
<Pin id="7" name="Attack ms" datatype="float" direction="in" default="120" />
<Pin id="8" name="Release ms" datatype="float" direction="in" default="650" />
<Pin id="9" name="Max Boost dB" datatype="float" direction="in" default="6" />
<Pin id="10" name="Max Cut dB" datatype="float" direction="in" default="9" />
<Pin id="11" name="Low Hz" datatype="float" direction="in" default="60" />
<Pin id="12" name="High Hz" datatype="float" direction="in" default="16000" />
<Pin id="13" name="Stereo Link %" datatype="float" direction="in" default="100" />
<Pin id="14" name="Freeze 0-1" datatype="float" direction="in" default="0" />
<Pin id="15" name="Trim dB" datatype="float" direction="in" default="0" />
<Pin id="16" name="Peak Reduction %" datatype="float" direction="in" default="80" />
<Pin id="17" name="Detail Lift %" datatype="float" direction="in" default="45" />
<Pin id="18" name="Target Mix %" datatype="float" direction="in" default="0" />
<Pin id="19" name="Contrast Threshold dB" datatype="float" direction="in" default="3" />
<Pin id="20" name="Transient Protect %" datatype="float" direction="in" default="70" />
<Pin id="21" name="Bass Contour dB" datatype="float" direction="in" default="0" />
</Audio></Plugin>)XML"); }
namespace { auto fastRegistration=Register<SpectralBalancer16<spectral::FastEngine>>::withXml(R"XML(<Plugin id="Pandocrator SpectralBalancer16_fast_v11" name="Adaptive Spectral Balancer Fast 1.1 [GMPI16]" category="Pandocrator DSP"><Audio>
<Pin id="0" name="Audio In L" direction="in" datatype="float" rate="audio" />
<Pin id="1" name="Audio Out L" direction="out" datatype="float" rate="audio" />
<Pin id="2" name="Audio In R" direction="in" datatype="float" rate="audio" />
<Pin id="3" name="Audio Out R" direction="out" datatype="float" rate="audio" />
<Pin id="4" name="Slope dB/oct" datatype="float" direction="in" default="-4.5" />
<Pin id="5" name="Amount %" datatype="float" direction="in" default="65" />
<Pin id="6" name="Smoothing oct" datatype="float" direction="in" default="0.5" />
<Pin id="7" name="Attack ms" datatype="float" direction="in" default="120" />
<Pin id="8" name="Release ms" datatype="float" direction="in" default="650" />
<Pin id="9" name="Max Boost dB" datatype="float" direction="in" default="6" />
<Pin id="10" name="Max Cut dB" datatype="float" direction="in" default="9" />
<Pin id="11" name="Low Hz" datatype="float" direction="in" default="60" />
<Pin id="12" name="High Hz" datatype="float" direction="in" default="16000" />
<Pin id="13" name="Stereo Link %" datatype="float" direction="in" default="100" />
<Pin id="14" name="Freeze 0-1" datatype="float" direction="in" default="0" />
<Pin id="15" name="Trim dB" datatype="float" direction="in" default="0" />
<Pin id="16" name="Peak Reduction %" datatype="float" direction="in" default="80" />
<Pin id="17" name="Detail Lift %" datatype="float" direction="in" default="45" />
<Pin id="18" name="Target Mix %" datatype="float" direction="in" default="0" />
<Pin id="19" name="Contrast Threshold dB" datatype="float" direction="in" default="3" />
<Pin id="20" name="Transient Protect %" datatype="float" direction="in" default="70" />
<Pin id="21" name="Bass Contour dB" datatype="float" direction="in" default="0" />
</Audio></Plugin>)XML"); }
