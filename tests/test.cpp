#include "../Balancer/Engine.h"
#include <random>
#include <iostream>
#include <vector>
#include <cstdlib>
using namespace spectral;
static Engine e;
void check(bool ok){if(!ok) std::abort();}
int main(){
    std::mt19937 rng(456);
    auto noise=[](std::mt19937& gen){return (float(gen()>>8)/8388608.f-1.f)*.17320508f;};
    for(int sr:{44100,48000,88200,96000}){
        e.prepare(float(sr)); Settings s; s.amount=0;
        float a,b,err=0;
        std::vector<float> x(50000);
        for(int i=0;i<50000;i++){
            x[i]=noise(rng);
            e.process(x[i],-x[i],a,b,s);
            float ref=i>=4096?x[i-4096]:0;
            err=std::max({err,std::abs(a-ref),std::abs(b+ref)});
        }
        check(err<1e-5f);
        std::cout<<sr<<" bypass max error "<<err<<std::endl;
        for(float slope:{0.f,-3.f,-4.5f,-6.f}){
            e.prepare(float(sr)); s.global=100; s.amount=100; s.boost=s.cut=24; s.slope=slope;
            s.low=120; s.high=14000; s.attack=s.release=250; s.smooth=1;
            double power[5]{};
            // Estimate mean spectral power via equal-width DFT samples at octave centers.
            std::complex<double> z[5]{},phase[5],step[5];
            for(int j=0;j<5;j++){
                step[j]=std::polar(1.,6.283185307179586*std::round(400.*(1<<j)*4096/sr)/4096);
                phase[j]=1;
            }
            for(int i=0;i<4096*240;i++){
                float x0=noise(rng);
                e.process(x0,x0,a,b,s); check(std::isfinite(a)&&a==b);
                for(int j=0;j<5;j++){
                    z[j]+=double(a)*phase[j]; phase[j]*=step[j];
                    if(i%4096==4095){
                        if(i>=4096*80) power[j]+=std::norm(z[j]);
                        z[j]=0;
                    }
                }
            }
            double fit=0;
            for(int j=0;j<5;j++) fit+=(j-2)*std::log10(power[j]);
            std::cout<<sr<<" target "<<slope<<" observed "<<fit<<std::endl;
            check(std::abs(fit-slope)<.65);
        }
    }
}
