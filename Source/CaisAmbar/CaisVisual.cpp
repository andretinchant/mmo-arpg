#include "Cais.h"
#include "CaisVisualPose.h"
#include "Components/SceneComponent.h"

namespace CaisVisualDetail {
FVector VisualAt(Porto::P p,double h=0){return {p.y*100,p.x*100,h*100};}
constexpr auto VGraphite=TEXT("28313D"), VIron=TEXT("4A535A"), VEdge=TEXT("8A938D");
constexpr auto VDark=TEXT("22262B"), VAmber=TEXT("E5A43A"), VCopper=TEXT("A46432");
constexpr auto VSkin=TEXT("AF7250"), VHair=TEXT("362B29"), VCloth=TEXT("66584D");
constexpr auto VIvory=TEXT("DCCBB0"), VPearl=TEXT("F4E4C7"), VCoral=TEXT("A64A3C");
constexpr auto VMoss=TEXT("739A86"), VShellShadow=TEXT("957D69");
}

void ACaisPawn::BuildEngineerVisual(USceneComponent* Root){
 using namespace CaisVisualDetail;
 Hero=Group(Root);
 // Broad shoulders, narrow waist, reinforced boots: distinct heavy-engineer profile.
 EngineerTorso=Group(Hero);
 Part(EngineerTorso,1,{0,0,76},{66,61,42},VGraphite);
 Part(EngineerTorso,1,{0,0,109},{67,94,68},VIron);
 Part(EngineerTorso,0,{34,0,113},{14,66,45},VGraphite);
 Part(EngineerTorso,0,{42,0,110},{7,21,23},VAmber);
 Part(EngineerTorso,0,{0,0,81},{67,70,14},VDark);
 Part(EngineerTorso,0,{30,0,81},{15,22,12},VCopper);
 for(int S:{-1,1}){
  Part(EngineerTorso,1,{0,S*49.,119},{58,51,46},VGraphite);
  Part(EngineerTorso,1,{5,S*50.,129},{50,48,23},VIron);
  Part(EngineerTorso,0,{29,S*49.,124},{9,16,16},VAmber);
  Part(EngineerTorso,0,{3,S*38.,76},{26,22,30},VCloth,FRotator(0,S*10.,0));
  Part(EngineerTorso,0,{-26,S*31.,112},{40,33,66},VGraphite);
  Part(EngineerTorso,0,{-44,S*31.,113},{8,13,41},VCopper);
  Part(EngineerTorso,2,{-43,S*34.,153},{16,16,36},VIron,FRotator(35,0,0));
 }
 Part(EngineerTorso,2,{5,0,144},{28,31,22},VGraphite);
 Part(EngineerTorso,1,{8,0,161},{47,48,54},VSkin);
 Part(EngineerTorso,1,{-2,0,177},{51,53,28},VHair);
 Part(EngineerTorso,1,{-18,0,158},{33,43,44},VHair);
 // Braid visible from above as overlapping dark links; subtle metal clasp.
 for(int J=0;J<5;++J)Part(EngineerTorso,1,{-23.-J*8.,-3.+J*5.,168.-J*12.},{19,19,23},VHair,FRotator(-20,35,0));
 Part(EngineerTorso,0,{-63,22,110},{14,15,9},VCopper);
 for(int S:{-1,1}){
  Part(EngineerTorso,1,{9,S*24.,157},{13,7,16},VSkin);
  Part(EngineerTorso,2,{10,S*27.,152},{8,6,10},VAmber,FRotator(0,0,90));
  Part(EngineerTorso,0,{30,S*10.,165},{4,9,4},VDark);
 }
 // Visor is not a helmet: exposed face and head stay distinct against the shoulders.
 Part(EngineerTorso,0,{31,0,174},{7,31,8},VGraphite);
 Part(EngineerTorso,0,{35,0,174},{3,25,5},VAmber);

 for(int I=0;I<2;++I){
  const double S=I?1.:-1.;
  auto* Leg=EngineerLegs[I]=Group(Hero);Leg->SetRelativeLocation({0,S*21.,73});
  Part(Leg,1,{0,0,-18},{40,35,43},VGraphite);
  Part(Leg,1,{7,0,-39},{40,35,30},VIron);
  Part(Leg,0,{25,0,-39},{8,18,12},VAmber);
  Part(Leg,1,{-4,0,-57},{37,33,31},VGraphite);
  Part(Leg,0,{11,0,-68},{55,36,17},VDark);
  Part(Leg,0,{32,0,-67},{12,34,12},VIron);
 }
 auto* Left=Group(EngineerTorso);Left->SetRelativeLocation({7,-49,111});
 Part(Left,1,{0,0,-22},{34,35,48},VGraphite,FRotator(12,0,-15));
 Part(Left,0,{13,-8,-44},{50,42,39},VIron,FRotator(0,0,-15));
 Part(Left,0,{39,-8,-44},{8,29,12},VAmber);
 Part(Left,1,{23,-5,-65},{26,26,27},VDark);
 auto* Right=Group(EngineerTorso);Right->SetRelativeLocation({5,49,111});
 Part(Right,1,{2,0,-18},{34,35,42},VGraphite);
 Part(Right,1,{14,-6,-36},{37,30,33},VIron);
 Part(Right,1,{19,-15,-48},{27,26,26},VDark);
 // Hammer's existing swing joint remains the only source of its direction.
 Hammer=Group(Hero);Hammer->SetRelativeLocation({24,34,64});
 Part(Hammer,2,{64,0,0},{16,16,136},VIron,FRotator(90,0,0));
 for(int J=0;J<5;++J)Part(Hammer,2,{12.+J*13.,0,0},{20,20,7},VDark,FRotator(90,0,0));
 Part(Hammer,0,{134,0,0},{67,97,63},VGraphite);
 Part(Hammer,0,{134,0,0},{54,105,48},VIron);
 for(int S:{-1,1}){
  Part(Hammer,0,{134,S*55.,0},{63,9,60},VEdge);
  Part(Hammer,0,{168,S*26.,0},{5,35,32},VCopper);
 }
 Part(Hammer,0,{170,0,0},{5,23,23},VAmber);
 Part(Hammer,0,{130,0,33},{38,50,5},VCopper);
 for(int J:{-1,1})Part(Hammer,0,{130+J*12.,0,37},{8,34,4},VAmber,FRotator(0,35,0));
}

void ACaisPawn::BuildFirstOctopusVisual(USceneComponent* N){
 using namespace CaisVisualDetail;
 OctopusTorso=Group(N);
 Part(OctopusTorso,1,{0,0,80},{112,111,103},VCoral);
 Part(OctopusTorso,1,{-6,0,113},{123,112,62},VShellShadow);
 Part(OctopusTorso,1,{-8,0,130},{114,105,40},VIvory);
 Part(OctopusTorso,1,{-13,0,143},{66,72,21},VPearl);
 for(int S:{-1,1}){
  Part(OctopusTorso,1,{47,S*24.,100},{33,28,29},TEXT("743B33"));
  Part(OctopusTorso,1,{58,S*24.,103},{15,21,19},VAmber);
  Part(OctopusTorso,1,{66,S*24.,104},{6,10,13},VDark);
 }
 Part(OctopusTorso,1,{48,0,76},{41,38,20},TEXT("743B33"));
 for(int J=0;J<6;++J){
  auto* Plate=OctopusPlates[J]=Group(OctopusTorso);
  Plate->SetRelativeLocationAndRotation({0,0,111},FRotator(0,J*60.,0));
  Part(Plate,1,{42,0,0},{81,51,28},VShellShadow,FRotator(-12,0,0));
  Part(Plate,1,{43,0,8},{79,47,26},VIvory,FRotator(-12,0,0));
  Part(Plate,1,{58,0,20},{43,35,11},VPearl,FRotator(-12,0,0));
 }
 for(int J=0;J<8;++J){
  auto* Arm=OctopusArms[J]=Group(N);
  Part(Arm,1,{48,0,0},{99,34,38},VCoral);
  Part(Arm,1,{36,0,6},{46,31,24},TEXT("D47750"));
  auto* Tip=OctopusTips[J]=Group(Arm);Tip->SetRelativeLocation({84,0,0});
  Part(Tip,1,{29,0,0},{71,25,25},VCoral);
  Part(Tip,1,{65,0,1},{30,17,17},TEXT("C16D4B"));
  for(int K=0;K<3;++K)Part(Tip,1,{K*19.+8,0,-10},{12,16,7},VIvory);
 }
 // Visual-only corpse, separate hierarchy: no moving arms, eyes, net or active cue.
 CorpseCue=Group(GetRootComponent());
 Part(CorpseCue,1,{0,0,24},{133,119,47},TEXT("68524A"));
 Part(CorpseCue,1,{-8,0,42},{122,100,32},VShellShadow);
 Part(CorpseCue,1,{-10,0,54},{107,90,21},TEXT("BDAA91"));
 for(int J=0;J<8;++J){
  auto* Limp=Group(CorpseCue);Limp->SetRelativeRotation(FRotator(0,J*45.+(J%2?9:-8),0));
  Part(Limp,1,{57,0,11},{106,30,20},TEXT("77534A"));
  Part(Limp,1,{104,J%2?17.:-17.,9},{52,21,15},TEXT("68524A"),FRotator(0,J%2?26:-26,0));
 }
 CorpseCue->SetVisibility(false,true);
}

void ACaisPawn::BuildVisualProps(USceneComponent* Low){
 using namespace CaisVisualDetail;
 // Small noninteractive props out of the main fight lane. No hitboxes, pickup or loot.
 auto* Shelf=Group(Low);Shelf->SetRelativeLocation(VisualAt({12.7,11.6}));
 Part(Shelf,0,{0,0,49},{68,84,98},VGraphite);
 for(double Z:{10.,43.,78.})Part(Shelf,0,{0,0,Z},{77,89,7},VIron);
 for(int S:{-1,1})Part(Shelf,0,{27,S*36.,48},{8,8,100},VEdge);
 for(int J=0;J<3;++J){
  Part(Shelf,0,{10,J*25.-25,58},{31,21,24},VCloth);
  Part(Shelf,0,{25,J*25.-25,59},{4,13,7},VCopper);
 }
 // Calcium shell and algae beside the causeway, below the route boundary.
 auto* Shell=Group(Low);Shell->SetRelativeLocation(VisualAt({17.7,3.35},-.32));
 Part(Shell,2,{0,0,3},{128,134,29},VMoss);
 for(int J=0;J<3;++J){
  Part(Shell,1,{J*5.,0,20.+J*19.},{129.-J*19,141.-J*19,38.},VShellShadow);
  Part(Shell,1,{J*5.,0,28.+J*19.},{124.-J*19,136.-J*19,35.},VIvory);
  Part(Shell,1,{J*5.,0,37.+J*19.},{98.-J*18,111.-J*18,22.},VPearl);
 }
 for(int J=0;J<5;++J)Part(Shell,1,{-42.+J*18.,-56.,24.},{11,14,47.+(J%2)*18.},VCoral,FRotator(14.*J-25,0,0));
 auto* Vein=Group(Low);Vein->SetRelativeLocation(VisualAt({21.5,10.65},-.31));
 Part(Vein,1,{0,0,8},{114,113,52},VShellShadow);
 Part(Vein,1,{15,15,18},{78,72,48},TEXT("536563"));
 for(int J=0;J<5;++J){
  const double Y=J*18.-36.;
  Part(Vein,0,{J%2?13.:-14.,Y,35.+J*3.},{20,22,56.+J*8.},TEXT("527E71"),FRotator(J*9.-15,31.*J,14.));
  Part(Vein,0,{J%2?13.:-14.,Y,61.+J*7.},{17,17,17},VMoss,FRotator(35,31.*J,45));
 }
 // Inlaid industrial strips, muted brass rivets; never imitate combat telegraphs.
 for(int J=0;J<8;++J)for(int S:{-1,1}){
  const Porto::P pos{14.9+J*1.15,7.+S*2.65};
  Part(Low,0,VisualAt(pos,.015),{41,103,3},VGraphite);
  for(int K:{-1,1})Part(Low,2,VisualAt(pos+Porto::P{K*.39,0},.035),{6,6,3},VCopper);
 }
}

void ACaisPawn::RefreshEngineerVisual(float Dt){
 using namespace CaisVisualDetail;
 const bool moving=Dt>0&&LastVisualFloor==G.floor&&G.travel<=0&&(G.p-LastVisualP).len()>.005;
 const auto pose=CaisVisual::stride(moving,G.dash>0,Clock);
 EngineerTorso->SetRelativeLocation({0,0,pose.bob});
 EngineerLegs[0]->SetRelativeRotation(FRotator(pose.left,0,0));
 EngineerLegs[1]->SetRelativeRotation(FRotator(pose.right,0,0));
 LastVisualP=G.p;LastVisualFloor=G.floor;
}

void ACaisPawn::RefreshFirstOctopusVisual(bool Visible){
 using namespace CaisVisualDetail;
 const auto pose=CaisVisual::octopus(G,Clock);
 OctopusTorso->SetRelativeLocation({0,0,pose.bodyHeight});
 OctopusTorso->SetRelativeRotation(FRotator(pose.bodyPitch,0,0));
 for(int J=0;J<6;++J)OctopusPlates[J]->SetRelativeRotation(FRotator(pose.platePitch,J*60.,0));
 for(int J=0;J<8;++J){
  const double Wave=std::sin(Clock*8.+J*.9)*pose.armWave;
  auto* Arm=OctopusArms[J];
  Arm->SetRelativeLocation({0,0,34});
  Arm->SetRelativeRotation(FRotator(pose.armPitch+Wave,J*45.,0));
  OctopusTips[J]->SetRelativeRotation(FRotator(pose.tipPitch-Wave*.7,Wave*.2,0));
 }
 CorpseCue->SetVisibility(pose.corpse&&Visible,true);
 CorpseCue->SetRelativeLocation(VisualAt(G.enemies[0].p,G.enemies[0].floor*6.+.03));
}

