#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "mp_sdk_audio.h"
#include "../../Balancer/Engine.h"
using namespace gmpi;
class SpectralBalancer11SEM final : public MpBase2 {
    using Core=spectral::Engine;
    AudioInPin inL;
    AudioOutPin outL;
    AudioInPin inR;
    AudioOutPin outR;
    FloatInPin slope, amount, smooth, attack, release, boost, cut, low, high, link, hold, trim, tame, recover, globalMix, threshold, protect, contour;
    Core engine;
public:
    SpectralBalancer11SEM() {
        initializePin(inL);
        initializePin(outL);
        initializePin(inR);
        initializePin(outR);
        initializePin(slope);
        initializePin(amount);
        initializePin(smooth);
        initializePin(attack);
        initializePin(release);
        initializePin(boost);
        initializePin(cut);
        initializePin(low);
        initializePin(high);
        initializePin(link);
        initializePin(hold);
        initializePin(trim);
        initializePin(tame);
        initializePin(recover);
        initializePin(globalMix);
        initializePin(threshold);
        initializePin(protect);
        initializePin(contour);
        setSubProcess(&SpectralBalancer11SEM::subProcess);
    }
    int32_t MP_STDCALL open() override {
        const auto result=MpBase2::open();
        if(result!=gmpi::MP_OK)return result;
        engine.prepare(float(getSampleRate()));
        host.SetLatency(Core::latency);
        return result;
    }
    void onGraphStart() override {
        MpBase2::onGraphStart();
        engine.prepare(float(getSampleRate()));
        onSetPins();
    }
    void onSetPins() override {
        outL.setStreaming(true);
        outR.setStreaming(true);
        setSleep(false);
        setSubProcess(&SpectralBalancer11SEM::subProcess);
    }
    void subProcess(int n) {
        auto* il=getBuffer(inL); auto* ol=getBuffer(outL);
        auto* ir=getBuffer(inR); auto* orr=getBuffer(outR);
        const spectral::Settings settings{slope, amount, smooth, attack, release, boost, cut, low, high, link, hold, trim, tame, recover, globalMix, threshold, protect, contour}; 
        for(int i=0;i<n;++i)
            engine.process(il[i],ir[i],ol[i],orr[i],settings);
    }
};
namespace { auto registration=Register<SpectralBalancer11SEM>::withId(L"Pandocrator SpectralBalancer11SEM"); }
