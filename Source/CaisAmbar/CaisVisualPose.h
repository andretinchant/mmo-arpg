#pragma once
#include "Porto.h"

// Presentation only. Visual amplitudes are not combat dimensions, hitboxes or timing.
namespace CaisVisual {
enum class PoseKind {Idle,Approach,Guard,Tell,Impact,Recover,Paused,LegacyTell,Dead};
struct OctopusPose {
 PoseKind kind=PoseKind::Idle;
 double bodyHeight=0,bodyPitch=0,platePitch=0,armPitch=0,tipPitch=0,armWave=0;
 bool corpse=false;
};
inline OctopusPose octopus(const Porto::Game& g,double clock){
 const auto& e=g.enemies[0];
 if(e.hp<=0)return {PoseKind::Dead,0,0,0,0,0,0,!g.tier};
 const double wave=std::sin(clock*6.);
 if(g.routeGuardVisible()&&!g.routeGuardActive())return {PoseKind::Paused,-8,0,-42,28,-42,0,false};
 if(g.guardEncounter()){
  if(g.lineImpact>0)return {PoseKind::Impact,-4,12,12,-12,-15,0,false};
  switch(g.phase){
   case Porto::Phase::Approach:return {PoseKind::Approach,4*wave,0,6,7,-18,12,false};
   case Porto::Phase::Guard:{
    const double block=std::clamp(g.shield/.22,0.,1.);
    return {PoseKind::Guard,-10.-5.*block,0,-45.-5.*block,37.+7.*block,-48,0,false};
   }
   case Porto::Phase::Tell:{
    const double progress=std::clamp(1.-e.wind/g.signal(),0.,1.);
    return {PoseKind::Tell,5.+progress*14.,-9.-progress*14.,15.,48.+progress*16.,-52,0,false};
   }
   case Porto::Phase::Recover:return {PoseKind::Recover,-24,13,27,-8,-7,0,false};
  }
 }
 if(e.wind>0)return {PoseKind::LegacyTell,9,-15,9,31,-32,0,false};
 return {PoseKind::Idle,3*wave,0,0,4,-15,8,false};
}
struct Stride {double left=0,right=0,bob=0;};
inline Stride stride(bool moving,bool rolling,double clock){
 if(rolling)return {-20,24,-16};
 if(!moving)return {};
 const double wave=std::sin(clock*12.);
 return {wave*24.,-wave*24.,3.*std::abs(wave)};
}
}

