#include "../Source/EQCore.h"
#include "../Source/Presets.h"
#include <iostream>
#include <set>
#include <random>
#include <vector>
#include <stdexcept>
using namespace atranium;
void require(bool ok,const char* desc){if(!ok)throw std::runtime_error(desc);}
int main(){
 try{
 const auto& presets=factoryPresets();std::set<std::string> names;
 for(auto& p: presets)require(names.insert(p.category+"/"+p.name).second,"duplicate preset");
 require(presets.size()>=90,"preset count");
 for(int sr:{44100,48000,96000,192000}){
  for(auto& preset:presets)for(auto mode:{Mode::Linked,Mode::LeftRight,Mode::MidSide}){
   Settings s;s.shape={preset.shape,preset.shape};s.mode=mode;s.intensity=preset.intensity;s.autoGain=preset.autoGain;
   for(double hz:{25.,50.,100.,250.,500.,1000.,3000.,8000.,16000.})require(std::isfinite(responseDb(s.shape[0],hz,sr,s.intensity)),"invalid EQ response");
   for(int channels:{1,2}){
    Engine e;e.prepare(sr,s);
    std::vector<float> l(2048),r(2048);for(size_t j=0;j<l.size();++j){l[j]=float(.09*std::sin(2*pi*97*j/sr)+.05*std::sin(2*pi*3400*j/sr));r[j]=.09f*std::cos(float(2*pi*251*j/sr));}
    l[0]+=.3f;r[0]+=.2f;e.process(l.data(),channels==2?r.data():nullptr,(int)l.size());
    for(float v:l)require(std::isfinite(v)&&std::abs(v)<10,"non-finite/unstable L");
    for(float v:r)require(std::isfinite(v)&&std::abs(v)<10,"non-finite/unstable R");
   }
  }
 }
 Settings s;s.intensity=0;Engine e;e.prepare(48000,s);
 float input[8]={0,.1f,-.3f,.5f,.2f,-.04f,0,0}, stereo[8]={.5f,0,-.1f,.7f,0,.02f,.1f,-.03f};float a[8],b[8];
 for(int j=0;j<8;++j){a[j]=input[j];b[j]=stereo[j];}e.process(a,b,8);
 for(int j=0;j<8;++j){require(std::abs(a[j]-input[j])<1e-6,"0% not transparent");require(std::abs(b[j]-stereo[j])<1e-6,"stereo lost");}
 s.mode=Mode::MidSide;e.prepare(48000,s);for(int j=0;j<8;++j){a[j]=input[j];b[j]=stereo[j];}e.process(a,b,8);
 for(int j=0;j<8;++j){require(std::abs(a[j]-input[j])<1e-6&&std::abs(b[j]-stereo[j])<1e-6,"MS phase/level mismatch");}
 auto fat=makeShape(0,100,6,500,0,1,2000,0,1,9000,0,0);require(responseDb(fat,30,48000)>5,"low shelf gain");
 auto notch=makeShape(0,100,0,500,-6,1.2,2000,0,1,9000,0,0);require(std::abs(responseDb(notch,500,48000)+6)<.02,"bell gain");
 s=Settings{};s.bypass=true;s.inputDb=12;s.outputDb=-4;s.shape={fat,fat};e.prepare(48000,s);for(int j=0;j<8;++j)a[j]=input[j];e.process<float>(a,nullptr,8);for(int j=0;j<8;++j)require(a[j]==input[j],"bypass not exact");
 // Bank independence, double precision and non-flat M/S processing.
 s=Settings{};s.mode=Mode::LeftRight;s.shape[0]=fat;s.shape[1]=Shape{};e.prepare(48000,s);
 std::vector<double> dl(8192),dr(8192),ref(8192);
 for(size_t j=0;j<dl.size();++j)dl[j]=dr[j]=ref[j]=.05*std::sin(2*pi*30*j/48000);
 e.process(dl.data(),dr.data(),(int)dl.size());
 double errL=0,errR=0;for(size_t j=4096;j<dl.size();++j){errL+=std::abs(dl[j]-ref[j]);errR+=std::abs(dr[j]-ref[j]);}
 require(errL>10&&errR<1e-6,"L/R bank isolation");
 s.mode=Mode::MidSide;e.prepare(48000,s);dl=ref;dr=ref;e.process(dl.data(),dr.data(),(int)dl.size());
 for(size_t j=0;j<dl.size();++j)require(std::abs(dl[j]-dr[j])<1e-9,"MS mono image mismatch");
 for(size_t j=0;j<dl.size();++j){dl[j]=ref[j];dr[j]=-ref[j];}
 e.prepare(48000,s);e.process(dl.data(),dr.data(),(int)dl.size());
 for(size_t j=0;j<dl.size();++j)require(std::abs(dl[j]-ref[j])<1e-9&&std::abs(dr[j]+ref[j])<1e-9,"MS side bank isolation");
 s=Settings{};s.shape={fat,fat};s.shape[0].bands[0]={true,65,0,.707};s.shape[0].bands[5]={true,8000,0,.707};s.intensity=0;e.prepare(48000,s);dl=ref;e.process<double>(dl.data(),nullptr,(int)dl.size());
 for(size_t j=0;j<dl.size();++j)require(std::abs(dl[j]-ref[j])<1e-9,"zero intensity active cutoff");
 // Automate extreme but legal parameters in small blocks.
 s.intensity=150;e.prepare(48000,s);std::mt19937 rng(42);std::uniform_real_distribution<double> unif(0,1);
 for(int block=0;block<1000;++block){
  for(auto& shape:s.shape)for(auto& band:shape.bands){band.hz=20*std::pow(1000.,unif(rng));band.q=.25+7.75*unif(rng);band.db=36*unif(rng)-18;band.enabled=unif(rng)>.2;}
  e.update(s);double sig[64];for(double& v:sig)v=.0001*(unif(rng)-.5);e.process<double>(sig,nullptr,64);
  for(auto v:sig)require(std::isfinite(v)&&std::abs(v)<10,"automation stability");
 }
 SmartAnalyser sa;sa.start(48000);for(int i=0;i<144000;i++)sa.push(.1f*std::sin(float(2*pi*90*i/48000)));require(sa.valid(),"Smart analysis rejected signal");
 auto adj=sa.adjustments(presets[0].smart);for(auto v:adj)require(std::isfinite(v)&&std::abs(v)<=3,"Smart bound");
 sa.start(48000);for(int i=0;i<144000;i++)sa.push(0);require(!sa.valid(),"silence accepted");
 std::cout<<"PASS: "<<presets.size()<<" unique factory presets; 4 sample rates; mono/stereo + Linked/LR/MS; unity at 0%; bypass; response math; double precision; L/R and M/S isolation; automation; bounded Smart EQ; silence rejection.\n";
 }catch(std::exception& err){std::cerr<<"FAIL: "<<err.what()<<"\n";return 1;}
}
