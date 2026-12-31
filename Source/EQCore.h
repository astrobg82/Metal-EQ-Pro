#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace atranium {
constexpr double pi = 3.14159265358979323846;
constexpr size_t numBands = 6;
enum class Kind { HighPass, LowShelf, Peak, HighShelf, LowPass };
constexpr std::array<Kind, numBands> kinds {Kind::HighPass, Kind::LowShelf, Kind::Peak, Kind::Peak, Kind::HighShelf, Kind::LowPass};
enum class Mode { Linked = 0, LeftRight = 1, MidSide = 2 };
inline double dbToGain(double db) { return std::pow(10.0, db/20.0); }
inline double gainToDb(double gain) { return 20.0 * std::log10(std::max(1.0e-12,gain)); }
inline double bounded(double v, double lo, double hi, double fallback) {
    return std::isfinite(v) ? std::clamp(v,lo,hi) : fallback;
}
struct Band { bool enabled=true; double hz=1000.0, db=0.0, q=0.707; };
struct Shape {
    std::array<Band,numBands> bands {{
        {false,30,0,.707}, {true,100,0,.707}, {true,350,0,1.0},
        {true,3000,0,1.0}, {true,8000,0,.707}, {false,18000,0,.707}
    }};
};
struct Settings {
    std::array<Shape,2> shape {};
    double inputDb=0., outputDb=0., intensity=100.;
    bool autoGain=false, bypass=false;
    Mode mode=Mode::Linked;
};
struct Coeff { double b0=1,b1=0,b2=0,a1=0,a2=0; };
inline Coeff coefficients(Kind kind, Band band, double fs, double intensity=1.0) {
    fs=bounded(fs,8000,384000,48000);
    const double f=bounded(band.hz,10,fs*.475,1000);
    const double g=bounded(band.db,-18,18,0)*bounded(intensity,0,1.5,1);
    const double q=bounded(band.q,.25,8,.707);
    const double w=2*pi*f/fs, c=std::cos(w), s=std::sin(w), alpha=s/(2*q), A=std::pow(10.,g/40.);
    double b0=1,b1=0,b2=0,a0=1,a1=0,a2=0;
    switch(kind) {
        case Kind::HighPass:
            b0=(1+c)/2; b1=-(1+c); b2=b0; a0=1+alpha; a1=-2*c; a2=1-alpha; break;
        case Kind::LowPass:
            b0=(1-c)/2; b1=1-c; b2=b0; a0=1+alpha; a1=-2*c; a2=1-alpha; break;
        case Kind::Peak:
            b0=1+alpha*A; b1=-2*c; b2=1-alpha*A; a0=1+alpha/A; a1=-2*c; a2=1-alpha/A; break;
        case Kind::LowShelf: {
            const double k=std::sqrt(2*A)*s;
            b0=A*((A+1)-(A-1)*c+k); b1=2*A*((A-1)-(A+1)*c); b2=A*((A+1)-(A-1)*c-k);
            a0=(A+1)+(A-1)*c+k; a1=-2*((A-1)+(A+1)*c); a2=(A+1)+(A-1)*c-k; break;
        }
        case Kind::HighShelf: {
            const double k=std::sqrt(2*A)*s;
            b0=A*((A+1)+(A-1)*c+k); b1=-2*A*((A-1)+(A+1)*c); b2=A*((A+1)+(A-1)*c-k);
            a0=(A+1)-(A-1)*c+k; a1=2*((A-1)-(A+1)*c); a2=(A+1)-(A-1)*c-k; break;
        }
    }
    return {b0/a0,b1/a0,b2/a0,a1/a0,a2/a0};
}
inline std::complex<double> transfer(Coeff c,double hz,double fs) {
    auto z=std::polar(1.0,-2*pi*hz/fs), z2=z*z;
    return (c.b0+c.b1*z+c.b2*z2)/(1.0+c.a1*z+c.a2*z2);
}
inline double responseDb(const Shape& shape,double hz,double fs,double amount=100) {
    std::complex<double> h{1,0};
    const double strength=bounded(amount,0,150,100)*.01;
    for(size_t i=0;i<numBands;++i){
        if(!shape.bands[i].enabled)continue;
        const auto k=kinds[i];
        auto b=transfer(coefficients(k,shape.bands[i],fs,strength),hz,fs);
        if(k==Kind::HighPass||k==Kind::LowPass) {
            double wet=std::min(1.0,strength);
            b=1.0+wet*(b-1.0);
        }
        h*=b;
    }
    return gainToDb(std::abs(h));
}
// Transposed direct form II, interpolated coefficients and bypass wetness.
// All working memory lives in the processor object; no audio-thread allocations.
struct Biquad {
    Coeff c{},t{},step{}; double z1=0,z2=0,wet=0,targetWet=0,dWet=0;
    int remain=0;
    void reset(){z1=z2=0;remain=0;c=t;wet=targetWet;}
    void setup(Coeff next,double nextWet,int samples) {
        bool unchanged=std::abs(next.b0-t.b0)+std::abs(next.b1-t.b1)+std::abs(next.b2-t.b2)
            +std::abs(next.a1-t.a1)+std::abs(next.a2-t.a2)+std::abs(nextWet-targetWet)<1e-10;
        if(unchanged) return;
        t=next;targetWet=nextWet;
        if(samples<=0){c=t;wet=targetWet;remain=0;return;}
        remain=samples; double v=1.0/samples;
        step={(t.b0-c.b0)*v,(t.b1-c.b1)*v,(t.b2-c.b2)*v,(t.a1-c.a1)*v,(t.a2-c.a2)*v};dWet=(targetWet-wet)*v;
    }
    double run(double x) {
        if(remain>0){c.b0+=step.b0;c.b1+=step.b1;c.b2+=step.b2;c.a1+=step.a1;c.a2+=step.a2;wet+=dWet;
            if(--remain==0){c=t;wet=targetWet;}}
        auto y=c.b0*x+z1;z1=c.b1*x-c.a1*y+z2;z2=c.b2*x-c.a2*y;
        if(!std::isfinite(y)||!std::isfinite(z1)||!std::isfinite(z2)){z1=z2=0;return x;}
        // Flush very small denormals without touching ordinary audio.
        if(std::abs(z1)<1e-28)z1=0;
        if(std::abs(z2)<1e-28)z2=0;
        return x+wet*(y-x);
    }
};
class Engine {
public:
    double sampleRate=48000.;
    void prepare(double sr,const Settings& s) {
        sampleRate=bounded(sr,8000,384000,48000);
        settings=s; mode=s.mode; pre=post=autoLevel=1.0;bypassWet=s.bypass?0:1;
        inEnergy=outEnergy=0; for(auto &bank:filters)for(auto &f:bank)f=Biquad{};
        update(s,0); pre=targetPre;post=targetPost;
        for(auto &bank:filters)for(auto &f:bank)f.reset();
    }
    void update(const Settings& next,int ramp=96) {
        if(next.mode!=mode){mode=next.mode;for(auto& bank:filters)for(auto& f:bank)f.reset();}
        settings=next;
        targetPre=dbToGain(bounded(next.inputDb,-24,24,0));targetPost=dbToGain(bounded(next.outputDb,-24,24,0));
        const double strength=bounded(next.intensity,0,150,100)*.01;
        for(size_t ch=0;ch<2;++ch)for(size_t k=0;k<numBands;++k){
            const auto b=next.shape[(mode==Mode::Linked?0:ch)].bands[k];
            const bool cutoff=k==0||k==5;
            const double wet=b.enabled?(cutoff?std::min(1.,strength):1.0):0.0;
            filters[ch][k].setup(coefficients(kinds[k],b,sampleRate,strength),wet,ramp);
        }
    }
    template<class T> void process(T* left,T* right,int n) {
        const double ramp=1-std::exp(-1/(sampleRate*.008)), env=1-std::exp(-1/(sampleRate*.38));
        const double ag=1-std::exp(-1/(sampleRate*1.1)), root=.7071067811865475244;
        for(int i=0;i<n;++i){
            double dl=std::isfinite(double(left[i]))?double(left[i]):0.0,dr=right?(std::isfinite(double(right[i]))?double(right[i]):0.):0.;
            pre+=ramp*(targetPre-pre);post+=ramp*(targetPost-post);bypassWet+=ramp*((settings.bypass?0:1)-bypassWet);
            double l=dl*pre,r=dr*pre;
            if(right&&mode==Mode::MidSide){double m=(l+r)*root,s=(l-r)*root;l=m;r=s;}
            for(auto &f:filters[0])l=f.run(l);
            if(right)for(auto &f:filters[1])r=f.run(r);
            if(right&&mode==Mode::MidSide){double ll=(l+r)*root,rr=(l-r)*root;l=ll;r=rr;}
            double ei=(dl*dl+dr*dr)*pre*pre/(right?2:1),eo=(l*l+r*r)/(right?2:1);
            inEnergy+=env*(ei-inEnergy);outEnergy+=env*(eo-outEnergy);
            double target=1;
            if(settings.autoGain&&inEnergy>1e-8&&outEnergy>1e-10)
              target=std::clamp(std::sqrt(inEnergy/outEnergy),dbToGain(-6),dbToGain(6));
            autoLevel+=ag*(target-autoLevel);
            // Auto gain compensates EQ only, output trim remains deliberate.
            l*=autoLevel*post;r*=autoLevel*post;
            left[i]=static_cast<T>(dl+bypassWet*(l-dl));
            if(right)right[i]=static_cast<T>(dr+bypassWet*(r-dr));
        }
    }
private:
    Settings settings{}; Mode mode=Mode::Linked;
    std::array<std::array<Biquad,numBands>,2> filters{};
    double pre=1,post=1,targetPre=1,targetPost=1,autoLevel=1,inEnergy=0,outEnergy=0,bypassWet=1;
};
// Instrument-aware analysis: four broad RMS bands; apply bounded corrections
// against a preset reference profile. This is a starting point, not mix automation.
struct SmartProfile { std::array<double,4> expected{{-3,-9,-12,-18}}; };
struct SmartAnalyser {
    int64_t count=0,limit=0;
    double sr=48000, wide=0; std::array<double,4> energy{};
    std::array<Biquad,4> banks{};
    void start(double fs,double seconds=3.0) {
        sr=fs;count=0;limit=static_cast<int64_t>(fs*seconds);wide=0;energy.fill(0);
        std::array<double,4> freqs{{90,350,2500,8000}};
        for(size_t i=0;i<4;++i){
            double w=2*pi*std::clamp(freqs[i],10.,fs*.475)/fs,c=std::cos(w),a=std::sin(w)/(2*.65);
            banks[i]=Biquad{};banks[i].setup({a/(1+a),0,-a/(1+a),-2*c/(1+a),(1-a)/(1+a)},1,0);
        }
    }
    void push(float x) {
        if(count>=limit)return;
        if(!std::isfinite(x))x=0;
        wide+=double(x)*x;for(size_t i=0;i<4;++i){auto y=banks[i].run(x);energy[i]+=y*y;}++count;
    }
    bool valid()const{return count>0&&wide/count>1e-7;}
    std::array<double,4> adjustments(const SmartProfile& target,double amount=1)const{
       std::array<double,4> out{};
       if(!valid())return out;
       for(size_t i=0;i<4;++i){
           auto observed=10*std::log10(std::max(energy[i]/wide,1e-10));
           out[i]=std::clamp((target.expected[i]-observed)*.32,-3.,3.)*bounded(amount,0,1,1);
       }
       return out;
    }
};
} // namespace atranium
