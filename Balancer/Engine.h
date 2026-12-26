#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace spectral {
struct Settings {
    float slope=-4.5f, amount=65, smooth=0.5f, attack=120, release=650;
    float boost=6, cut=9, low=60, high=16000, link=100, hold=0, trim=0;
    float tame=80, recover=45, global=0, threshold=3, protect=70, contour=0;
};
template<int N> class ProcessorCore {
    static constexpr int H=N/4, K=N/2, B=68;
    using C=std::complex<float>;
    using Bands=std::array<float,B>;
    struct Channel {
        float input[N]{}, output[N]{};
        C bins[N]{};
        float guard[K]{};
        Bands history{}, power{}, gain{}, desired{};
    } ch[2];
    C roots[K];
    int rev[N]{}, pos=0, band[K+1]{};
    float win[N], frac[K+1]{}, rate=48000, level=1;
    Bands weights{}, hz{};
    static float limit(float x,float a,float b) {
        return std::clamp(std::isfinite(x)?x:0.f,a,b);
    }
    void fft(C* a,bool inverse) const {
        for(int i=0;i<N;i++) if(i<rev[i]) std::swap(a[i],a[rev[i]]);
        for(int half=1;half<N;half*=2)
            for(int start=0;start<N;start+=2*half)
                for(int j=0;j<half;j++){
                    C w=roots[j*K/half];
                    C u=a[start+j],v=a[start+j+half]*(inverse?std::conj(w):w);
                    a[start+j]=u+v;
                    a[start+j+half]=u-v;
                }
    }
    void measure(Channel& c) {
        for(int i=0;i<N;i++) c.bins[i]=win[i]*c.input[(pos+i)%N];
        fft(c.bins,false);
        c.power.fill(0);
        for(int k=1;k<=K;k++){
            float p=std::norm(c.bins[k]);
            c.power[band[k]]+=p*(1-frac[k]);
            c.power[band[k]+1]+=p*frac[k];
        }
        // Average power per linear FFT bin, not total energy per octave.
        for(int b=0;b<B;b++) if(weights[b]>0) c.power[b]/=weights[b];
    }
    void design(int side,const Settings& s) {
        auto& c=ch[side];
        Bands db{}, mask{}, local{}, active{}, onset{};
        float peak=-200, anchor=0, count=0;
        const float slope=limit(s.slope,-9,3), link=limit(s.link,0,100)*.01f;
        const float lo=limit(s.low,10,96000), hi=limit(s.high,10,96000);
        for(int b=0;b<B;b++){
            float p=(1-link)*c.power[b]+link*.5f*(ch[0].power[b]+ch[1].power[b]);
            // Detect a sudden rise before updating the slower local reference.
            float& avg=c.history[b];
            onset[b]=limit((p/(avg+1e-18f)-2.f)/6.f,0,1);
            avg+=(p-avg)*(-std::expm1(-H/(.075f*rate)));
            if(avg<1e-24f) avg=0;
            local[b]=10*std::log10(std::max(avg,1e-20f));
            db[b]=10*std::log10(std::max(p,1e-20f));
            mask[b]=weights[b]>0?limit(6*std::log2(std::min(hz[b]/lo,hi/hz[b])),0,1):0;
            if(mask[b]>0) peak=std::max(peak,db[b]);
        }
        for(int b=0;b<B;b++){
            // Ignore deep valleys and very quiet frames when fitting the target.
            mask[b]*=limit((db[b]-peak+54)/18,0,1)*limit((db[b]+55)/15,0,1);
            active[b]=mask[b]*limit((db[b]-peak+43)/14,0,1);
            db[b]-=slope*std::log2(hz[b]/1000);
            anchor+=db[b]*mask[b];
            count+=mask[b];
        }
        anchor/=std::max(count,1e-9f);
        float radius=1+3*limit(s.smooth,0,3);
        float attack=-std::expm1(-1000.f*H/(rate*limit(s.attack,5,5000)));
        float release=-std::expm1(-1000.f*H/(rate*limit(s.release,5,5000)));
        for(int b=0;b<B;b++){
            float sum=0,w=0;
            for(int j=std::max(0,b-10);j<=std::min(B-1,b+10);j++){
                float a=mask[j]*std::max(0.f,radius-std::abs(b-j));
                sum+=a*db[j]; w+=a;
            }
            if(!(s.hold>=.5f)){
                // Fit a local reference using neighbors on both sides. A linear
                // slope in dB/oct cancels when interpolating at the center.
                float left=0,right=0,wl=0,wr=0,dl=0,dr=0;
                for(int d=1;d<=8;d++){
                    float kernel=std::max(0.f,4.f+1.5f*limit(s.smooth,0,3)-d);
                    if(b>=d){
                        float a=kernel*active[b-d];
                        left+=a*local[b-d]; dl+=a*d; wl+=a;
                    }
                    if(b+d<B){
                        float a=kernel*active[b+d];
                        right+=a*local[b+d]; dr+=a*d; wr+=a;
                    }
                }
                float correction=0;
                if(wl>.01f && wr>.01f && active[b]>0){
                    float baseline=(left*dr+right*dl)/(wl*dr+wr*dl);
                    float delta=baseline-local[b];
                    float excess=std::max(0.f,std::abs(delta)-limit(s.threshold,0,18));
                    float strength=limit(delta>0?s.recover:s.tame,0,200)*.01f;
                    float confidence=std::min(1.f,std::min(wl,wr)/2);
                    // Fade rather than amplify very deep notches.
                    if(delta>0) confidence*=limit((30-delta)/12,0,1);
                    correction=std::copysign(excess*strength,delta)*confidence*active[b]
                        *(1-onset[b]*limit(s.protect,0,100)*.01f);
                }
                float shape=limit(s.global,0,100)*.01f;
                float bass=1/(1+std::pow(hz[b]/180.f,2.f));
                float mid=std::log2(hz[b]/1200.f);
                float tone=limit(s.contour,-6,6)*(bass-.4f*std::exp(-.5f*mid*mid));
                c.desired[b]=(1-shape)*correction+mask[b]*(tone+shape*(anchor-sum/std::max(w,1e-9f)));
            }
            float target=limit(c.desired[b],-limit(s.cut,0,24),limit(s.boost,0,24))
                         *limit(s.amount,0,100)*.01f;
            float& g=c.gain[b];
            g+=(target-g)*(std::abs(target)>std::abs(g)?attack:release);
            if(std::abs(g)<1e-8f) g=0;
        }
    }
    void guardBins(const Settings& s){
        if(s.hold>=.5f) return;
        float link=limit(s.link,0,100)*.01f;
        float local=1-limit(s.global,0,100)*.01f;
        for(int side=0;side<2;side++){
            auto& c=ch[side];
            float peak=0;
            for(int k=1;k<K;k++){
                float p=(1-link)*std::norm(c.bins[k])+
                    link*.5f*(std::norm(ch[0].bins[k])+std::norm(ch[1].bins[k]));
                c.guard[k]=p;
                peak=std::max(peak,p);
            }
            // Attenuate positive correction below -38 dB, remove at -55 dB.
            float scale=1.f/(peak+1e-14f);
            for(int k=1;k<K;k++){
                float ratio=c.guard[k]*scale;
                c.guard[k]=1-local*(1-limit((ratio-3.16228e-6f)/.000155327f,0,1));
            }
        }
    }
    void synth(Channel& c) {
        Bands amp;
        for(int b=0;b<B;b++) amp[b]=std::pow(10.f,c.gain[b]*.05f);
        for(int k=1;k<K;k++){
            int b=band[k];
            float gain=amp[b]+frac[k]*(amp[b+1]-amp[b]);
            c.bins[k]*=gain>1?1+(gain-1)*c.guard[k]:gain;
            c.bins[N-k]=std::conj(c.bins[k]);
        }
        fft(c.bins,true);
        // Sum of four shifted squared periodic Hann windows = 1.5.
        for(int i=0;i<N;i++) c.output[(pos+i)%N]+=c.bins[i].real()*win[i]/(1.5f*N);
    }
public:
    static constexpr int latency=N;
    void prepare(float sr) {
        rate=limit(sr,8000,384000);
        pos=0; level=trimTarget=1; weights.fill(0);
        for(auto& c:ch) c=Channel{};
        for(int i=0;i<N;i++){
            double t=6.283185307179586*i/N;
            win[i]=float(.5-.5*std::cos(t));
            if(i<K) roots[i]=C(float(std::cos(t)),float(-std::sin(t)));
            rev[i]=(rev[i/2]>>1)+(i%2)*K;
        }
        for(int b=0;b<B;b++) hz[b]=rate/N*std::exp2(b/6.f);
        for(int k=1;k<=K;k++){
            float x=6*std::log2(float(k));
            int b=band[k]=int(x);
            frac[k]=x-b;
            weights[b]+=1-frac[k]; weights[b+1]+=frac[k];
        }
    }
    void process(float l,float r,float& ol,float& oright,const Settings& s) {
        ol=ch[0].output[pos]*level; oright=ch[1].output[pos]*level;
        ch[0].output[pos]=ch[1].output[pos]=0;
        ch[0].input[pos]=limit(l,-1e6f,1e6f);
        ch[1].input[pos]=limit(r,-1e6f,1e6f);
        pos=(pos+1)%N;
        if(pos%H==0){
            for(auto& c:ch) measure(c);
            design(0,s); design(1,s); guardBins(s);
            for(auto& c:ch) synth(c);
            trimTarget=std::pow(10.f,limit(s.trim,-24,12)*.05f);
        }
        level+=(trimTarget-level)*.002f;
    }
private:
    float trimTarget=1;
};
using Engine=ProcessorCore<4096>;
using FastEngine=ProcessorCore<1024>;
}
