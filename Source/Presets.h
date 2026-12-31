#pragma once
#include "EQCore.h"
#include <string>
#include <vector>

namespace atranium {
struct Preset { std::string category, name; Shape shape; SmartProfile smart; double intensity=100.; bool autoGain=true; };
inline Shape makeShape(double hp, double lowF, double lowDb, double lmF, double lmDb,double lmQ,
                       double hmF,double hmDb,double hmQ,double highF,double highDb,double lp) {
    Shape s;
    s.bands={{{hp>0,hp>0?hp:25.,0,.707},
        {true,lowF,lowDb,.707},{true,lmF,lmDb,lmQ},{true,hmF,hmDb,hmQ},
        {true,highF,highDb,.707},{lp>0,lp>0?lp:20000.,0,.707}}};
    return s;
}
inline const std::vector<Preset>& factoryPresets(){
 static const auto collection=[]{
  std::vector<Preset> p;
  auto put=[&](std::string cat,std::string name,Shape s,std::array<double,4> ref,double amount=100.){
      p.push_back({std::move(cat),std::move(name),s,{ref},amount,true});
  };
  using A=std::array<double,4>;
  const A kickRef{-2,-10,-14,-23}, snareRef{-14,-5,-6,-13}, tomRef{-4,-8,-10,-20};
  const A brightRef{-20,-14,-5,-5}, guitarRef{-15,-5,-5,-15}, bassRef{-1,-8,-14,-24};
  const A voiceRef{-17,-6,-7,-15}, mixRef{-5,-6,-7,-11};
  auto kick=[&](std::string c){
    put(c,"Fat Kick",makeShape(24,65,4,260,-3,1.0,4200,1.8,1.0,7300,0.5,15000),kickRef);
    put(c,"Punchy Kick",makeShape(30,80,2.5,320,-4,1.2,3900,3.5,1.1,8200,1,16000),kickRef);
    put(c,"Deep Kick",makeShape(23,49,4.5,230,-3,1.1,3300,1.5,1.3,8200,-.5,13500),kickRef);
    put(c,"Tight Kick",makeShape(37,71,1.5,320,-4.5,1.3,4800,3,1.1,9000,.4,15000),kickRef);
    put(c,"Clicky Kick",makeShape(36,70,1,310,-4,1.15,5400,5,1.4,9000,2,18000),kickRef);
    put(c,"Blast Beat Kick",makeShape(35,66,2,290,-4.5,1.3,4600,4.5,1.1,8800,1.2,15500),kickRef);
    put(c,"Thunder Kick",makeShape(22,57,5,200,-2.8,1.05,4000,2,1.0,9000,.5,14500),kickRef,85);
  };
  kick("Kick 1"); kick("Kick 2");
  put("Snare","Fat Snare",makeShape(75,180,3,530,-3.5,1.15,3900,2.5,1.05,9500,1.8,18000),snareRef);
  put("Snare","Punchy Snare",makeShape(90,195,2.5,420,-3.5,1.4,3200,3.5,1.1,8500,1,18000),snareRef);
  put("Snare","Big Snare",makeShape(65,155,4,450,-2.5,1.05,2300,2,1,9500,1,16000),snareRef);
  put("Snare","Bright Snare",makeShape(95,180,1.2,560,-3,1.2,4800,3,1.15,10500,2.6,19500),snareRef);
  put("Snare","Cracking Snare",makeShape(96,190,1.5,600,-3.4,1.4,4800,5,1.35,10500,1.4,18500),snareRef);
  put("Snare","Deep Snare",makeShape(65,145,4,360,-2.5,1.1,2500,1.8,1,8500,-.6,15000),snareRef);
  put("Snare","Tight Snare",makeShape(115,180,1.2,380,-4,1.35,3300,2.8,1,9000,1.2,17500),snareRef);
  put("Snare","Raw Black Metal Snare",makeShape(90,190,1,650,-3,1,2900,3.8,1.5,8500,1.8,15000),snareRef);
  // Five independently tuned starting regions, not claims about the actual SD3 sample tuning.
  const double fundamentals[5]={185,155,125,98,72};
  const double attacks[5]={4200,3900,3500,3200,2850};
  const double boxes[5]={510,455,390,330,275};
  for(int i=0;i<5;++i){
    auto f=fundamentals[i], a=attacks[i], box=boxes[i];auto cat="Tom "+std::to_string(i+1);
    put(cat,"Natural Tom "+std::to_string(i+1),makeShape(f*.37,f,1.5,box,-2,1.1,a,1.2,1,8500,0,16000),tomRef);
    put(cat,"Fat Tom "+std::to_string(i+1),makeShape(f*.27,f,3.8,box,-3.2,1.1,a,1.8,1,8000,.3,15500),tomRef);
    put(cat,"Punchy Tom "+std::to_string(i+1),makeShape(f*.34,f,2.3,box,-3.8,1.3,a,3.7,1.1,8500,.8,16000),tomRef);
    put(cat,"Deep Tom "+std::to_string(i+1),makeShape(f*.25,f*.87,4,box,-2.8,1.15,a*.84,1.3,1,7600,-1,14500),tomRef);
    put(cat,"Tight Tom "+std::to_string(i+1),makeShape(f*.44,f,1.2,box,-4.2,1.5,a*1.05,2.5,1.1,8500,.5,15500),tomRef);
    put(cat,"Resonant Tom "+std::to_string(i+1),makeShape(f*.23,f,3,box,-1.6,.95,a,1,1,8500,.3,17000),tomRef);
    put(cat,"Aggressive Tom "+std::to_string(i+1),makeShape(f*.32,f,2.7,box,-4,1.25,a*1.12,4.8,1.25,9000,1.2,17000),tomRef);
  }
  put("Toms Bus","Black Metal Toms",makeShape(38,108,2,350,-3,1.1,3600,2.8,1.1,8500,.8,17000),tomRef);
  put("Toms Bus","Toms De-Mud",makeShape(38,110,1,380,-4.5,1.15,3500,1.5,1,8500,.5,17000),tomRef);
  put("Toms Bus","Toms Attack",makeShape(40,105,1,370,-2.5,1,3800,3.8,1.15,9000,1.2,18000),tomRef);
  for(auto cat:{"Hi-Hat","Crash Cymbals","Ride"}){
    double hf=std::string(cat)=="Ride"?9200:11500;
    put(cat,"Clear",makeShape(320,240,-3,750,-2,1.1,3900,1.3,1,hf,1.4,20000),brightRef);
    put(cat,"Smooth",makeShape(230,250,-2,900,-1,1.1,6100,-2.8,1.4,10000,-1.4,18000),brightRef);
    put(cat,"Dark",makeShape(200,300,-1.8,900,-2,1.1,5100,-1.8,1.3,8800,-2.5,16000),brightRef);
    put(cat,"Metallic Definition",makeShape(280,250,-3,850,-2.5,1.1,4300,2.8,1.4,hf,1.2,19500),brightRef);
  }
  put("Overheads","Natural Overheads",makeShape(120,250,-1,650,-1.3,1,4400,1,1,10500,1,0),brightRef,75);
  put("Overheads","Spacious Overheads",makeShape(100,200,-1,600,-2,1.1,3200,.8,1,10500,2,0),brightRef);
  put("Overheads","Smooth Overheads",makeShape(95,220,-1,500,-1.5,1,5800,-2,1.5,10000,-1,18000),brightRef);
  put("Room","Dark Atmosphere",makeShape(45,150,1.5,450,-2.5,1.1,3900,-1.5,1.2,9000,-3,14000),mixRef);
  put("Room","Large Room",makeShape(42,110,2,400,-2,1.1,2600,1,1,8000,.6,18000),mixRef);
  put("Room","Tight Room",makeShape(65,120,.5,290,-3,1.3,3200,1.5,1,9000,0,17500),mixRef);
  put("Drum Bus","Powerful Drums",makeShape(25,78,2,320,-2.5,1,3200,1.8,1,10500,1.2,0),mixRef);
  put("Drum Bus","Punchy Drums",makeShape(29,85,1.8,400,-3,1.05,4000,2.2,1.1,10000,1,0),mixRef);
  put("Drum Bus","Raw Black Metal Drums",makeShape(32,72,1.4,330,-2.2,1,3400,2.4,1.1,8000,1.3,18000),mixRef);
  put("Drum Bus","Natural Drums",makeShape(22,95,.8,330,-1.1,1,3000,.8,1,9500,.6,0),mixRef,75);
  put("Drum Bus","Warm Drums",makeShape(26,95,1.5,380,-1.6,1,4700,-.6,1.1,10000,-1,0),mixRef);
  put("Rhythm Guitar","Raw Black Metal",makeShape(82,165,-2,380,-2.7,1.1,2600,3,1.1,6500,.8,10500),guitarRef);
  put("Rhythm Guitar","Fat Guitar",makeShape(65,130,1.7,290,-2.2,1.1,1750,1.8,1.1,6800,-.4,10000),guitarRef);
  put("Rhythm Guitar","Aggressive Guitar",makeShape(85,145,-1.4,430,-3,1.35,2300,4,1.2,6600,1.2,11200),guitarRef);
  put("Rhythm Guitar","Tight Guitar",makeShape(105,130,-2.7,280,-3.3,1.25,2100,2.2,1,6500,0,9500),guitarRef);
  put("Rhythm Guitar","Cold Guitar",makeShape(105,180,-2.4,550,-1.7,1.2,3300,2.8,1.2,7000,1.3,11500),guitarRef);
  put("Rhythm Guitar","Swedish Metal",makeShape(77,140,1,450,-1.7,1.1,1600,3.7,1.5,5000,1.5,11200),guitarRef);
  put("Rhythm Guitar","High Gain Clarity",makeShape(90,150,-1.7,280,-3.2,1.3,2650,2.1,1.15,8500,-1,10000),guitarRef);
  put("Lead Guitar","Singing Lead",makeShape(90,160,-.7,420,-2,1.1,2100,3,1.0,7000,.8,11500),guitarRef);
  put("Lead Guitar","Dark Lead",makeShape(75,145,1,300,-1.5,1.1,1700,1.5,1,6800,-1.7,9000),guitarRef);
  put("Lead Guitar","Cutting Lead",makeShape(105,200,-1.6,420,-2.7,1.1,2900,4.2,1.4,8000,1,12000),guitarRef);
  put("Lead Guitar","Smooth Lead",makeShape(82,160,.5,380,-1.4,1.1,4000,-1.4,1.4,7000,-1.2,10700),guitarRef);
  put("Clean Guitar","Warm Clean",makeShape(65,160,1.2,350,-1.5,1.2,2200,1.1,1,8500,.6,16000),guitarRef);
  put("Clean Guitar","Bright Clean",makeShape(82,140,-1,320,-2,1.1,3200,2,1,9000,2,18500),guitarRef);
  put("Clean Guitar","Atmospheric Clean",makeShape(75,150,-.8,420,-2,1,2500,1.3,1,10000,2.2,18500),guitarRef);
  put("Bass","Fat Bass",makeShape(28,80,3.2,250,-2,1.1,1500,1.2,1,6000,.1,9500),bassRef);
  put("Bass","Punchy Bass",makeShape(34,95,2,330,-2.8,1.1,1600,2.2,1.2,6500,.3,10500),bassRef);
  put("Bass","Growling Bass",makeShape(30,75,1.8,280,-1.5,1.1,1000,3,1.15,6500,1,12000),bassRef);
  put("Bass","Deep Bass",makeShape(25,55,3.5,200,-2.2,1.1,1300,.7,1,5500,-1,8500),bassRef);
  put("Bass","Tight Bass",makeShape(40,90,1.4,300,-3.2,1.25,1700,2,1.1,6500,.3,11000),bassRef);
  put("Bass","Distorted Bass",makeShape(35,85,1.5,450,-2.5,1.1,1900,2.9,1.2,7200,1,12000),bassRef);
  put("Extreme Vocals","Raw Screams",makeShape(105,165,-1,420,-3,1.2,2800,3,1.3,8500,1.5,18000),voiceRef);
  put("Extreme Vocals","Aggressive Screams",makeShape(115,180,-1.5,500,-3.5,1.2,3400,3.6,1.1,8700,1.4,16500),voiceRef);
  put("Extreme Vocals","Fat Growls",makeShape(70,150,2,360,-2.8,1.2,2100,2.2,1.15,7500,.4,15000),voiceRef);
  put("Extreme Vocals","Deep Growls",makeShape(65,115,2.2,350,-2.2,1.1,1900,2.2,1.2,9000,.5,14500),voiceRef);
  put("Extreme Vocals","Cutting Screams",makeShape(120,180,-2,450,-3.5,1.2,4000,3.8,1.1,8500,1.2,17500),voiceRef);
  put("Clean Vocals","Warm Vocal",makeShape(75,155,1,350,-2,1.1,2700,1.5,1,10000,1.2,0),voiceRef);
  put("Clean Vocals","Bright Vocal",makeShape(85,180,-.7,400,-2.5,1.15,3500,2.2,1,11000,2.4,0),voiceRef);
  put("Clean Vocals","Fat Vocal",makeShape(65,150,2,350,-2.8,1.1,2400,1,1,10000,.7,0),voiceRef);
  put("Clean Vocals","Clear Vocal",makeShape(92,180,-.5,450,-3,1.25,3000,2.5,1,9500,1.4,0),voiceRef);
  put("Clean Vocals","Smooth Vocal",makeShape(80,160,.7,360,-2,1.1,5700,-1.4,1.4,11500,.6,0),voiceRef);
  put("Atmospheric Vocals","Ritual Whispers",makeShape(130,220,-1.6,550,-2.8,1.1,3500,1.4,1.1,9500,-1.6,12500),voiceRef);
  put("Atmospheric Vocals","Dark Voice",makeShape(75,160,1.3,400,-2.5,1.2,2700,1.1,1,8000,-2,12500),voiceRef);
  put("Atmospheric Vocals","Ghostly Voice",makeShape(180,300,-2,650,-2.2,1.1,3900,1.9,1.2,10000,1.4,15000),voiceRef);
  put("Master Bus","Raw Black Metal Master",makeShape(23,82,.9,340,-1.1,.9,2800,.8,.9,9000,.7,0),mixRef,80);
  put("Master Bus","Dark Master",makeShape(20,100,.9,350,-.8,.9,3500,-.8,1,9300,-1,0),mixRef,75);
  put("Master Bus","Warm Analogue Master",makeShape(18,100,.8,450,-.8,.85,3000,.4,.9,11500,.6,0),mixRef,75);
  put("Master Bus","Punchy Metal Master",makeShape(23,75,1.1,280,-1.4,1,3500,.8,1,9500,.7,0),mixRef,85);
  put("Master Bus","Balanced Master",makeShape(19,90,.45,400,-.55,.9,2900,.4,.9,11000,.45,0),mixRef,70);
  put("Master Bus","Heavy Master",makeShape(22,70,1.2,300,-1.3,1,2800,.6,1.1,8500,.5,0),mixRef,75);
  return p;
 }(); return collection;
}
} // namespace atranium
