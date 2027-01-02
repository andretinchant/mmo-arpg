#include "../Source/CaisAmbar/CaisVisualPose.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Porto;
using namespace CaisVisual;
int main(){
 Game g;g.startRoute(true);g.p={16,7};auto& e=g.enemies[0];
 assert(g.routeGuardActive());
 assert(octopus(g,0.).kind==PoseKind::Approach);
 g.phase=Phase::Guard;g.phaseTime=.2;
 auto a=octopus(g,0.);assert(a.kind==PoseKind::Guard&&a.platePitch<0&&a.armPitch>0);
 g.shield=.22;auto blocked=octopus(g,0.);assert(blocked.bodyHeight<a.bodyHeight&&blocked.platePitch<a.platePitch);g.shield=0;
 g.phase=Phase::Tell;e.wind=g.signal();auto tell0=octopus(g,0.);
 e.wind=g.signal()*.1;auto tell1=octopus(g,0.);
 assert(tell0.kind==PoseKind::Tell&&tell1.armPitch>tell0.armPitch&&tell1.bodyPitch<tell0.bodyPitch);
 g.phase=Phase::Recover;e.wind=0;g.opening=1.32;g.lineImpact=.14;
 assert(octopus(g,0.).kind==PoseKind::Impact);
 g.lineImpact=0;auto recover=octopus(g,0.);
 assert(recover.kind==PoseKind::Recover&&recover.bodyHeight<a.bodyHeight&&recover.platePitch>a.platePitch);
 // A competing legacy combat or leash cancellation must read as closed, not exposed.
 g.enemies[5].p={18.5,7};assert(!g.routeGuardActive());
 assert(octopus(g,0.).kind==PoseKind::Paused&&octopus(g,0.).platePitch<0);
 g.enemies[5].p={23,6};g.p={8,7};assert(octopus(g,0.).kind==PoseKind::Paused);
 // Corpse is derived from health, never an input or an extra entity. Reset hides it.
 e.hp=0;assert(octopus(g,0.).kind==PoseKind::Dead&&octopus(g,0.).corpse);
 g.floor=1;g.travel=.3;assert(octopus(g,0.).corpse);
 g.startRoute(g.routeTrial);assert(!octopus(g,0.).corpse);
 g.startRoute(false);assert(octopus(g,0.).kind==PoseKind::Idle);
 g.enemies[0].wind=.2;assert(octopus(g,0.).kind==PoseKind::LegacyTell);
 g.enemies[0].hp=0;assert(octopus(g,0.).corpse);
 g.start(2,Trial::GuardCycle);assert(!octopus(g,0.).corpse);
 g.phase=Phase::Guard;assert(octopus(g,0.).kind==PoseKind::Guard);
 g.enemies[0].hp=0;assert(!octopus(g,0.).corpse);
 // Pure visual projection: no mutations and bounded parameters at all clocks.
 g.startRoute(true);g.p={16,7};
 const auto hp=g.enemies[0].hp;const auto p=g.p;const auto time=g.timer;
 for(int i=0;i<100;++i){
  auto pose=octopus(g,i*.1);assert(std::abs(pose.armWave)<=12&&std::abs(pose.bodyHeight)<=24);
  auto step=stride(true,false,i*.1);assert(std::abs(step.left)<=24&&step.left==-step.right&&step.bob>=0);
  assert(stride(false,false,i*.1).left==0);
  assert(stride(true,true,i*.1).bob==-16);
 }
 assert(g.enemies[0].hp==hp&&g.p.x==p.x&&g.p.y==p.y&&g.timer==time);
 std::cout<<"Poses visuais H/G/A, concha, impacto, cadáver e reinicio OK\n";
}

