#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;
using namespace atranium;
namespace {
    constexpr const char* labels[]={"HPF","Low","Low Mid","High Mid","High","LPF"};
    NormalisableRange<float> frequencyRange(int k) {
        const float lo=k==5?4000.0f:20.0f, hi=k==0?400.0f:k==5?22000.0f:20000.0f;
        NormalisableRange<float> r(lo,hi,0.1f);
        r.setSkewForCentre(std::sqrt(lo*hi)); return r;
    }
}
String MetalEQProcessor::bandID(int bank,int band,const char* suffix) { return String(bank==0?"a":"b")+String(band)+"_"+suffix; }
AudioProcessorValueTreeState::ParameterLayout MetalEQProcessor::layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    Shape def;
    for(int b=0;b<2;++b)for(int k=0;k<6;++k) {
        const String name=String(b==0?"A ":"B ")+labels[k]+" ";
        auto x=def.bands[(size_t)k];
        l.add(std::make_unique<AudioParameterBool>(ParameterID{bandID(b,k,"on"),1},name+"Enable",x.enabled));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{bandID(b,k,"freq"),1},name+"Frequency",frequencyRange(k),(float)x.hz));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{bandID(b,k,"gain"),1},name+"Gain",NormalisableRange<float>(-18,18,.1f),(float)x.db));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{bandID(b,k,"q"),1},name+"Q",NormalisableRange<float>(.25f,8,.01f),(float)x.q));
    }
    auto f=[&](const char* id,const char* name,float lo,float hi,float step,float init) {
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,NormalisableRange<float>(lo,hi,step),init));
    };
    f("input","Input Gain",-24,24,.1f,0);f("output","Output Gain",-24,24,.1f,0);
    f("intensity","Intensity",0,150,1,100);f("smartAmount","Smart EQ Strength",0,100,1,60);
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"autoGain",1},"Auto Gain",false));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass",1},"Bypass",false));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"mode",1},"Stereo Mode",StringArray{"Linked","Left / Right","Mid / Side"},0));
    return l;
}
MetalEQProcessor::MetalEQProcessor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)),
    params(*this,nullptr,"ATRANIUM_METAL_EQ_STATE",layout()) {
    for(int b=0;b<2;++b)for(int k=0;k<6;++k){
        auto& v=raw[b][k];v.on=params.getRawParameterValue(bandID(b,k,"on"));v.hz=params.getRawParameterValue(bandID(b,k,"freq"));
        v.gain=params.getRawParameterValue(bandID(b,k,"gain"));v.q=params.getRawParameterValue(bandID(b,k,"q"));
    }
    input=params.getRawParameterValue("input");output=params.getRawParameterValue("output");intensity=params.getRawParameterValue("intensity");
    autoGain=params.getRawParameterValue("autoGain");bypass=params.getRawParameterValue("bypass");mode=params.getRawParameterValue("mode");smartAmount=params.getRawParameterValue("smartAmount");
    refreshTarget(-1);
    for(int i=0;i<2;++i){inPeak[i].store(0);outPeak[i].store(0);}
}
Settings MetalEQProcessor::settings() const {
    Settings s;
    for(int b=0;b<2;++b)for(int k=0;k<6;++k){ auto& v=raw[b][k];s.shape[b].bands[k]={v.on->load()>.5f,v.hz->load(),v.gain->load(),v.q->load()};}
    s.inputDb=input->load();s.outputDb=output->load();s.intensity=intensity->load();
    s.autoGain=autoGain->load()>.5f;s.bypass=bypass->load()>.5f;s.mode=Mode(std::clamp((int)mode->load(),0,2));return s;
}
void MetalEQProcessor::prepareToPlay(double sr,int) {
    runningRate.store(sr);engine.prepare(sr,settings());fifo.reset();smartState.store(0);smartProgress.store(0);
    for(int i=0;i<2;++i){inPeak[i].store(0);outPeak[i].store(0);}
}
bool MetalEQProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();
    return in==out&&(in==AudioChannelSet::mono()||in==AudioChannelSet::stereo());
}
void MetalEQProcessor::accumulatePeak(std::atomic<float>& p,float v) {
    float old=p.load(std::memory_order_relaxed);while(v>old&&!p.compare_exchange_weak(old,v,std::memory_order_relaxed)){}
}
template<class T> void MetalEQProcessor::process(AudioBuffer<T>& b){
    ScopedNoDenormals noDenormals;
    int n=b.getNumSamples(),nc=std::min(getTotalNumInputChannels(),b.getNumChannels());
    for(int k=nc;k<b.getNumChannels();++k)b.clear(k,0,n);
    if(nc<1||n<1)return;
    auto s=settings();
    if(smartState.load()==1) {
        analyser.start(runningRate.load());for(int k=0;k<4;++k)workingTarget.expected[k]=expected[k].load();
        smartProgress.store(0);smartState.store(2);
    }
    const bool collect=smartState.load()==2;
    const auto* l=b.getReadPointer(0);const auto* r=nc>1?b.getReadPointer(1):nullptr;
    int start1=0,size1=0,start2=0,size2=0;
    fifo.prepareToWrite(n,start1,size1,start2,size2);
    float peaks[2]={0,0};
    for(int i=0;i<n;++i){
        float a=(float)l[i],c=r?(float)r[i]:0;
        if(!std::isfinite(a))a=0;
        if(!std::isfinite(c))c=0;
        peaks[0]=std::max(peaks[0],std::abs(a));peaks[1]=std::max(peaks[1],std::abs(c));
        float x=r&&std::abs(c)>std::abs(a)?c:a;
        if(i<size1)spectrum[(size_t)(start1+i)]=x;
        else if(i<size1+size2)spectrum[(size_t)(start2+i-size1)]=x;
        if(collect){
            float sample=x;
            if(r&&s.mode==Mode::LeftRight)sample=smartBank.load()==0?a:c;
            else if(r&&s.mode==Mode::MidSide)sample=(a+(smartBank.load()==0?c:-c))*.70710678f;
            analyser.push(sample);
        }
    }
    fifo.finishedWrite(size1+size2);
    for(int k=0;k<2;++k)accumulatePeak(inPeak[k],peaks[k]);
    if(collect){
        smartProgress.store((float)analyser.count/(float)std::max<int64_t>(1,analyser.limit));
        if(analyser.count>=analyser.limit && smartState.load()==2){
            if(!analyser.valid())smartState.store(4);
            else {auto adj=analyser.adjustments(workingTarget,smartAmount->load()*.01);for(int k=0;k<4;++k)smartResults[k].store((float)adj[k]);smartState.store(3);}
        }
    }
    engine.update(s);engine.process<T>(b.getWritePointer(0),nc>1?b.getWritePointer(1):nullptr,n);
    for(int k=0;k<nc;++k)accumulatePeak(outPeak[k],b.getMagnitude(k,0,n));
}
void MetalEQProcessor::processBlock(AudioBuffer<float>& b,MidiBuffer& m){m.clear();process(b);}
void MetalEQProcessor::processBlock(AudioBuffer<double>& b,MidiBuffer& m){m.clear();process(b);}
int MetalEQProcessor::pullSpectrum(float* dest,int cap){
    int s1,n1,s2,n2;fifo.prepareToRead(cap,s1,n1,s2,n2);
    std::copy_n(spectrum.data()+s1,n1,dest);std::copy_n(spectrum.data()+s2,n2,dest+n1);
    fifo.finishedRead(n1+n2);return n1+n2;
}
void MetalEQProcessor::setValue(const String& id,float v) {
    if(auto* p=params.getParameter(id)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(p->getNormalisableRange().snapToLegalValue(v)));p->endChangeGesture();}
}
void MetalEQProcessor::refreshTarget(int i) {
    const auto& p=factoryPresets();SmartProfile ref;if(i>=0&&i<(int)p.size())ref=p[(size_t)i].smart;
    for(int k=0;k<4;++k)expected[k].store((float)ref.expected[k]);
}
void MetalEQProcessor::loadPreset(int i){
    const auto& p=factoryPresets();if(i<0||i>=(int)p.size())return;const auto& x=p[(size_t)i];
    clearSmart();
    for(int b=0;b<2;++b)for(int k=0;k<6;++k){auto v=x.shape.bands[k];
        setValue(bandID(b,k,"on"),v.enabled?1.f:0.f);setValue(bandID(b,k,"freq"),(float)v.hz);
        setValue(bandID(b,k,"gain"),(float)v.db);setValue(bandID(b,k,"q"),(float)v.q);
    }
    setValue("intensity",(float)x.intensity);setValue("autoGain",x.autoGain?1.f:0.f);
    preset.store(i);params.state.setProperty("presetIndex",i,nullptr);refreshTarget(i);
}
void MetalEQProcessor::requestSmart(int bank){int state=smartState.load();if(state==1||state==2)return;smartBank.store(bank);smartProgress.store(0);smartState.store(1);}
bool MetalEQProcessor::applySmart(){
    if(smartState.load()!=3)return false;
    int bank=std::clamp(smartBank.load(),0,1);bool linked=mode->load()<.5f;
    int from=linked?0:bank,to=linked?1:bank;
    for(int b=from;b<=to;++b)for(int k=0;k<4;++k)
        setValue(bandID(b,k+1,"gain"),std::clamp(raw[b][k+1].gain->load()+smartResults[k].load(),-18.f,18.f));
    smartState.store(0);return true;
}
void MetalEQProcessor::restoreTree(const ValueTree& t){
    if(!t.isValid()||!t.hasType(params.state.getType()))return;
    clearSmart();params.replaceState(t.createCopy());int i=(int)t.getProperty("presetIndex",-1);
    if(i<0||i>=(int)factoryPresets().size())i=-1;
    preset.store(i);refreshTarget(i);
}
void MetalEQProcessor::saveCompare(int slot){compare[slot]=params.copyState();}
void MetalEQProcessor::recallCompare(int slot){restoreTree(compare[slot]);}
void MetalEQProcessor::getStateInformation(MemoryBlock& d){if(auto xml=params.copyState().createXml())copyXmlToBinary(*xml,d);}
void MetalEQProcessor::setStateInformation(const void* d,int n){if(auto x=getXmlFromBinary(d,n))restoreTree(ValueTree::fromXml(*x));}
AudioProcessorEditor* MetalEQProcessor::createEditor(){return new MetalEQEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new MetalEQProcessor();}
