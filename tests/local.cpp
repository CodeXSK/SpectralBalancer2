#include "../Balancer/Engine.h"
#include <iostream>
#include <cstdlib>
using namespace spectral;
void require(bool v){if(!v)std::abort();}
template<class E> void measure(int sr,int anomaly,int mode){
    static E e;
    e.prepare(float(sr));
    Settings s;
    s.amount=100; s.tame=mode!=0?0:100; s.recover=mode!=1?0:100;
    s.attack=60; s.release=160; s.boost=8;
    double ref=0,result=0,tail=0;
    const int n=E::latency;
    double tone[4096]{};
    for(int j=-7;j<=7;++j){
        int bin=int(std::round(n/32.*std::exp2(j/6.)));
        for(int i=0;i<n;++i)
            tone[i]+=.01*(j?1:std::pow(10.,anomaly/20.))*std::sin(6.283185307179586*bin*i/n);
    }
    for(int i=0;i<sr*2+3*n;i++){
        float x=i<sr*2?float(tone[i%n]):0.f,a,b;
        e.process(x,x,a,b,s);require(a==b&&std::isfinite(a));
        if(i>=sr*2-4*n&&i<sr*2){
            double carrier=std::sin(6.283185307179586*i/32.);
            ref+=x*carrier;result+=a*carrier;
        }
        if(i>=sr*2+2*n)tail=std::max(tail,std::abs(double(a)));
    }
    double gain=20*std::log10(std::abs(result/ref));
    std::cout<<n<<" "<<sr<<" anomaly "<<anomaly<<" mode "<<mode<<" gain "<<gain<<" tail "<<tail<<std::endl;
    require(tail<1e-8);
    if(anomaly==-70 || mode==2)require(std::abs(gain)<.2);
    else require(anomaly>0?gain<-2:gain>1);
}
int main(){
    for(int sr:{44100,48000,88200,96000}){
        for(int a:{12,-12,-70}){
            measure<Engine>(sr,a,a>0?0:1);
            measure<FastEngine>(sr,a,a>0?0:1);
        }
    }
    measure<Engine>(48000,12,2);
}
