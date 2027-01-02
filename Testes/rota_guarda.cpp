#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <iostream>
#include <cmath>
using namespace Porto;
namespace {
constexpr double dt=1./120;
constexpr double exact=.125;
Input hit(){Input c;c.attack=true;return c;}
Game fixture(Phase phase){
 Game g;g.startRoute(true);g.phase=phase;auto& e=g.enemies[0];
 e.p=routeGuardOrigin;e.cool=0;g.p={16,7};g.lockLine(e);e.aim=g.p;
 if(phase==Phase::Guard)g.phaseTime=exact;
 if(phase==Phase::Tell){e.wind=exact;g.attempts=1;}
 if(phase==Phase::Recover)g.opening=exact;
 assert(g.routeGuardActive());return g;
}
void phaseAndImpact(){
 Game g=fixture(Phase::Approach);
 g.tick(exact,{});
 assert(g.phase==Phase::Guard&&g.phaseTime==g.trialConfig.guard&&g.enemies[0].hp==60);
 g=fixture(Phase::Guard);auto& e=g.enemies[0];
 g.tick(exact/2,hit());assert(g.phase==Phase::Guard&&g.blocks==1&&e.hp==60);
 g.tick(exact/2,{});assert(g.phase==Phase::Tell&&e.wind==1.05&&g.attempts==1);
 const P o=g.lockedOrigin,f=g.lockedFacing;g.p={16,9};
 Input c=hit();c.net=true;g.swing=0;
 g.tick(exact/2,c);assert(g.phase==Phase::Tell&&e.wind>0&&e.net>0&&e.hp==60&&g.blocks==1);
 assert(g.lockedOrigin.x==o.x&&g.lockedOrigin.y==o.y&&g.lockedFacing.x==f.x&&g.lockedFacing.y==f.y);
 g.tick(e.wind,{});
 assert(g.phase==Phase::Recover&&g.hp==100&&g.avoided==1&&g.opening==1.32&&g.lineImpact>0);
 g.p={16,7};g.swing=0;g.tick(exact/2,hit());
 assert(e.hp==35&&g.opening==0&&g.phase==Phase::Approach&&!g.won);
 // No repeat response; after hit pause is still closed.
 g.freeze=0;g.swing=0;g.tick(exact/2,hit());assert(e.hp==35&&g.blocks==2);
 // Geometry/impact inclusive lateral edge and end; route leash independently constrains encounter.
 for(P p:{P{16,7},P{16,7.85},P{16,4.5},P{19.5,7},P{10,7},P{10.1,7}}){
  g=fixture(Phase::Tell);g.p=p;assert(Game::valid(p,0)&&g.routeGuardActive());
  const bool inside=g.lineThreat(p);
  // For decimal .85 the port's comparison must agree with actual represented geometry.
  if(p.x==16&&p.y==7)assert(inside);
  if(p.x==19.5||p.y==4.5)assert(!inside);
  if(p.x==10||p.x==10.1)assert(inside);
  g.tick(exact/2,{});assert(g.hp==100&&g.phase==Phase::Tell);
  g.tick(exact/2,{});
  assert(g.hp==(inside?88:100)&&g.avoided==(inside?0:1));
  assert(g.phase==(g.routeGuardActive()?Phase::Recover:Phase::Approach));
 }
 // Independent exact side boundary (binary-exact width) and single impact.
 for(double side:{.75,.751}){
  g=fixture(Phase::Tell);g.trialConfig.lineHalfWidth=.75;g.p={16,7+side};
  g.tick(exact,{});assert(g.hp==(side==.75?88:100));
  const int hp=g.hp;g.tick(exact/2,{});assert(g.hp==hp);
 }
 for(double immunity:{exact/2,exact,exact*1.5}){
  g=fixture(Phase::Tell);g.inv=immunity;g.tick(exact/2,{});g.tick(exact/2,{});
  assert(g.hp==(immunity<=exact?88:100));
 }
 g=fixture(Phase::Tell);g.hp=12;g.tick(exact,{});
 assert(g.hp==0&&!g.won&&g.phase==Phase::Approach&&!g.lineWarning()&&!g.opening);
 const int damage=g.hp,counter=g.attempts;g.tick(1.,hit());assert(g.hp==damage&&g.attempts==counter);
}
void exitsAndIsolation(){
 Game g=fixture(Phase::Tell);auto& e=g.enemies[0];g.p={8,7};
 // Disengage beyond radius before impact, no wound or reset of prior progress.
 e.hp=35;g.kills=1;g.module=true;g.tick(exact,{});
 assert(g.hp==100&&g.kills==1&&g.module&&e.hp==35&&e.wind==0&&g.phase==Phase::Approach&&!g.lineWarning());
 g.p={16,7};g.tick(exact,{});assert(g.routeGuardActive()&&!g.opening&&e.wind==0);
 // The original neighbor is allowed to approach only after the selected encounter ends.
 g=fixture(Phase::Guard);const P near=g.enemies[5].p;
 assert((near-g.p).len()<8&&g.routeGuardActive());
 g.tick(exact/2,{});assert(g.enemies[5].p.x==near.x&&g.enemies[5].p.y==near.y);
 g.enemies[0].hp=0;Game legacy=g;legacy.routeTrial=false;
 // With the first enemy dead, all live ordinary foes move/resolve exactly like legacy.
 for(int i=0;i<300;++i){
  Input c;c.attack=(i%20==0);c.move={i<120?1.:-1.,0};
  legacy.tick(dt,c);g.tick(dt,c);
  assert(g.p.x==legacy.p.x&&g.p.y==legacy.p.y&&g.hp==legacy.hp&&g.kills==legacy.kills&&g.floor==legacy.floor&&g.module==legacy.module);
  for(size_t k=1;k<g.enemies.size();++k){
   const auto& x=g.enemies[k];const auto& y=legacy.enemies[k];
   assert(x.p.x==y.p.x&&x.p.y==y.p.y&&x.hp==y.hp&&x.wind==y.wind&&x.cool==y.cool&&x.net==y.net&&x.stun==y.stun&&x.aim.x==y.aim.x&&x.aim.y==y.aim.y);
  }
 }
 // A nearby normal enemy takes priority; guard is cleared, legacy attack still resolves.
 g=fixture(Phase::Tell);g.enemies[1].p={15,7};g.enemies[1].aim=g.p;g.enemies[1].wind=exact;
 assert(!g.routeGuardActive());g.tick(exact,{});
 assert(g.hp==88&&g.enemies[0].wind==0&&g.phase==Phase::Approach&&g.enemies[1].wind==0);
 // Leaving floor/travel clears selected encounter and preserves module, no hidden line.
 g=fixture(Phase::Tell);g.floor=1;g.height=6;g.p=coil;g.module=true;
 g.tick(exact,{});
 assert(!g.routeGuardActive()&&!g.enemies[0].wind&&g.phase==Phase::Approach&&g.module&&g.floor==1);
 // The falling attack must still work on the selected enemy as well as normal enemies.
 g.enemies[0].p=coil;g.enemies[0].hp=60;g.enemies[5].p=coil;
 const int before=g.kills;
 Input use;use.use=true;g.tick(dt,use);assert(g.travel>0);
 while(g.travel>0)g.tick(dt,{});
 assert(!g.floor&&g.enemies[0].hp<=0&&g.enemies[5].hp<=0&&g.kills==before+2&&!g.opening&&!g.lineWarning());
 // If pulled after returning with module, guard resists; recovery retains normal 55 damage.
 g=fixture(Phase::Tell);g.module=true;g.enemies[0].net=2;
 Input pull;pull.pull=true;g.tick(exact/2,pull);
 assert(g.enemies[0].hp==60&&g.phase==Phase::Tell&&g.enemies[0].net==0&&g.enemies[0].wind>0);
 g=fixture(Phase::Recover);g.module=true;g.enemies[0].net=2;g.tick(exact/2,pull);
 assert(g.enemies[0].hp==5&&g.phase==Phase::Approach&&!g.opening&&g.enemies[0].net==0);
 // Same reset operations as UI: R preserves opt-in, H toggles, T/G discard route state.
 g=fixture(Phase::Recover);g.hp=10;g.module=true;g.startRoute(g.routeTrial);
 assert(g.routeTrial&&g.hp==100&&!g.module&&g.floor==0&&!g.opening&&g.attempts==0&&g.enemies[0].hp==60);
 g.startRoute(!g.routeTrial);assert(!g.routeTrial&&!g.guardEncounter());
 g.startRoute(true);g.start(1);assert(!g.routeTrial&&g.tier==1&&g.trial==Trial::Baseline);
 g.start(2,Trial::GuardCycle);assert(!g.routeTrial&&g.guardCycle());g.start(0);
 assert(!g.routeTrial&&!g.tier&&!g.guardEncounter());
}
void cancelledCues(){
 // Repro P2: linha de um alvo que se aproximou pode atravessar o perímetro.
 Game g=fixture(Phase::Tell);auto& e=g.enemies[0];
 e.p={12,7};g.p={10,7};g.lockLine(e);e.aim=g.p;
 assert(g.routeGuardInside(g.p)&&g.routeGuardVisible()&&g.lineWarning());
 assert(g.routeGuardProtected()&&g.lineThreat({9.2875,7}));
 assert(!Game::routeGuardInside({9.2875,7}));
 Input c;c.move={-1,0};g.tick(exact,c);
 assert(std::abs(g.p.x-9.2875)<1e-8&&g.hp==100&&!g.lineWarning());
 assert(g.routeGuardVisible()&&!g.routeGuardActive()&&g.routeGuardProtected());
 assert(g.phase==Phase::Approach&&e.wind==0&&g.avoided==0);
 // P2: no damage/feedback invisível ao acertar simultaneamente o vizinho.
 g=fixture(Phase::Tell);g.enemies[5].p={18.5,7};
 assert(g.routeGuardVisible()&&g.routeGuardInside(g.p)&&!g.routeGuardActive());
 assert(g.routeGuardProtected()&&!g.lineWarning());
 g.tick(exact,hit());
 assert(g.enemies[0].hp==60&&g.enemies[5].hp==35&&g.blocks==0&&!g.shield);
 assert(g.routeGuardProtected()&&g.routeGuardVisible());
 g.enemies[5].hp=0;g.freeze=0;g.tick(exact,{});
 assert(g.routeGuardActive()&&g.routeGuardProtected());
 g.phase=Phase::Recover;g.opening=exact;
 assert(g.routeGuardActive()&&!g.routeGuardProtected());
 g.opening=0;assert(g.routeGuardProtected());
 g.enemies[0].hp=0;assert(!g.routeGuardVisible()&&!g.routeGuardProtected());
 g.startRoute(false);assert(!g.routeGuardVisible()&&!g.routeGuardProtected());
 g.start(2,Trial::GuardCycle);assert(!g.routeGuardVisible()&&!g.routeGuardProtected());
}
struct Stats {int hp,kills;double seconds;};
Stats first(bool experiment,bool read=true){
 Game g;g.startRoute(experiment);
 // Same starting context for both, no other enemy moved artificially.
 int ticks=0;
 while(g.enemies[0].hp>0&&g.hp>0&&ticks++<120*40){
  const auto& e=g.enemies[0];const P v=g.p-e.p;Input c=hit();
  if(experiment&&read&&g.phase==Phase::Tell&&g.signal()-e.wind>=.25&&g.lineThreat(g.p)){
   P side{-g.lockedFacing.y,g.lockedFacing.x};
   if(!Game::valid(g.p+side*.6,0))side=side*-1;
   c.move=side;
  }else if((!experiment||!read||g.phase==Phase::Approach||g.phase==Phase::Recover)&&v.len()>2.)c.move=v*-1;
  g.tick(dt,c);assert(Game::valid(g.p,g.floor));
 }
 assert(g.enemies[0].hp<=0&&g.hp>0&&g.kills==1&&!g.won);
 return {g.hp,g.kills,ticks*dt};
}
void fullRoute(int fps,bool experiment){
 Game g;g.startRoute(experiment);
 int sub=int(std::ceil(90./fps));double step=1./(fps*sub);
 auto frame=[&](Input c){
  for(int k=0;k<sub;k++){g.tick(step,c);c.use=c.roll=c.net=c.pull=false;assert(Game::valid(g.p,g.floor));}
  assert(g.hp>0);
 };
 auto go=[&](P target){
  int timeout=fps*30;
  while((g.p-target).len()>.17){assert(--timeout);frame({target-g.p,false,true,false,true,true});}
 };
 auto use=[&](Action a){assert(g.action()==a);frame({{},true});while(g.travel>0)frame({});};
 go(west);use(Action::Locked);go({8,7});
 if(experiment){
  int timeout=fps*40;
  while(g.enemies[0].hp>0){
   assert(--timeout);
   const auto& e=g.enemies[0];const P v=g.p-e.p;Input c=hit();
   if(g.phase==Phase::Tell&&g.signal()-e.wind>=.25&&g.lineThreat(g.p)){
    P side{-g.lockedFacing.y,g.lockedFacing.x};
    if(!Game::valid(g.p+side*.6,0))side=side*-1;
    c.move=side;
   }else if((g.phase==Phase::Approach||g.phase==Phase::Recover)&&v.len()>2.)c.move=v*-1;
   frame(c);
  }
  assert(g.kills==1&&!g.won&&!g.opening&&!g.lineWarning());
 }
 go({41,7});go(east);use(Action::Up);
 go({41,23});go({23.5,23});go(coil);use(Action::Take);assert(g.module);
 use(Action::Jump);assert(g.floor==0);
 go({7,7});go(west);use(Action::Up);
 go({8,21});
 for(int n=0;n<fps*7;n++)frame({{},false,true,false,true,true});
 go(seal);use(Action::Close);
 assert(g.won&&g.floor==2&&g.module&&g.enemies.back().hp<=0&&!g.lineWarning()&&!g.opening);
 std::cout<<fps<<" FPS "<<(experiment?"H":"A")<<" rota completa, HP "<<g.hp<<" kills "<<g.kills<<"\n";
}
}
int main(){
 phaseAndImpact();exitsAndIsolation();cancelledCues();
 const auto a=first(false),b=first(true),c=first(true,false);
 std::cout<<"Primeiro polvo (sintetico): A HP "<<a.hp<<" t "<<a.seconds<<"; H HP "<<b.hp<<" t "<<b.seconds<<"; H sem esquiva HP "<<c.hp<<" t "<<c.seconds<<"\n";
 assert(b.hp==100&&c.hp<b.hp);
 for(int fps:{24,30,60,90,144,240})for(bool variant:{false,true})fullRoute(fps,variant);
 std::cout<<"Rota contextual: fases, alcance, saida, isolamento, queda e reset OK\n";
}
