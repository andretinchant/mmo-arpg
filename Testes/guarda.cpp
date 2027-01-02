#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Porto;

namespace {
constexpr double dt=1./120;
constexpr double exact=.125;
Game fixture(Phase phase){
 Game g;g.start(2,Trial::GuardCycle);auto& e=g.enemies[0];
 e.p={8,21};e.cool=0;g.p={8,19};g.phase=phase;g.lockLine(e);
 if(phase==Phase::Guard)g.phaseTime=exact;
 if(phase==Phase::Tell){e.wind=exact;e.aim=g.p;g.attempts=1;}
 if(phase==Phase::Recover)g.opening=exact;
 return g;
}
Input attack(){Input i;i.attack=true;return i;}
void geometry(){
 const P o{4,4},f{1,0};const double length=8,width=.75;
 for(P p:{P{4,4},P{12,4},P{8,4.75},P{8,3.25}})assert(inLine(p,o,f,length,width));
 for(P p:{P{3.999,4},P{12.001,4},P{8,4.751},P{8,3.249}})assert(!inLine(p,o,f,length,width));
 // Diagonal, and a target physically behind the locked heading.
 const P d{.6,.8};
 assert(inLine(o+d*4,o,d,length,width));
 assert(!inLine(o-d,o,d,length,width));
 assert(!inLine(o+P{-d.y,d.x}*2+d*4,o,d,length,width));
}
void cycle(){
 Game a=fixture(Phase::Approach);
 a.tick(exact,{});assert(a.phase==Phase::Guard&&a.phaseTime==a.trialConfig.guard);
 Game g=fixture(Phase::Guard);auto& e=g.enemies[0];
 g.tick(exact/2,attack());assert(g.phase==Phase::Guard&&g.phaseTime==exact/2&&g.blocks==1&&e.hp==80);
 g.tick(exact/2,{});assert(g.phase==Phase::Tell&&e.wind==g.signal()&&g.attempts==1);
 const P origin=g.lockedOrigin, facing=g.lockedFacing;
 g.p={10,21};g.swing=0;g.tick(exact/2,attack());
 assert(g.blocks==2&&e.hp==80&&g.phase==Phase::Tell&&e.wind>0);
 assert(g.lockedOrigin.x==origin.x&&g.lockedOrigin.y==origin.y&&g.lockedFacing.x==facing.x&&g.lockedFacing.y==facing.y);
 // A rede não cancela o golpe comprometido.
 Input net;net.net=true;g.tick(exact/2,net);
 assert(e.wind>0&&e.net>0&&g.phase==Phase::Tell);
 g.tick(e.wind,{});
 assert(g.phase==Phase::Recover&&g.hp==100&&g.avoided==1&&g.opening==g.recoveryDuration());
 g.swing=0;g.tick(exact/2,attack());
 assert(e.hp==60&&g.opening==0&&g.phase==Phase::Approach&&g.freeze>0&&e.cool==g.trialConfig.afterHit);
 g.tick(exact/2,attack());assert(e.hp==60);
}
void impact(){
 for(int type=0;type<5;++type){
  Game g=fixture(Phase::Tell);
  // 0 frente; 1 lateral; 2 atrás; 3 recuo insuficiente; 4 fora do alcance.
  g.p=type==0?P{8,19}:type==1?P{10,19}:type==2?P{8,23}:type==3?P{8,15}:P{8,12.5};
  assert(Game::valid(g.p,2));
  g.tick(exact/2,{});assert(g.phase==Phase::Tell&&g.hp==100&&g.avoided==0);
  g.tick(exact/2,{});bool hit=type==0||type==3;
  assert(g.phase==Phase::Recover&&g.hp==(hit?75:100)&&g.avoided==(hit?0:1)&&g.opening==g.recoveryDuration()&&g.lineImpact>0);
  int hp=g.hp;g.tick(exact/2,{});assert(g.hp==hp&&g.phase==Phase::Recover);g.tick(.125,{});assert(g.lineImpact==0&&g.hp==hp);
 }
 for(double inv:{exact/2,exact,exact*1.5}){
  Game g=fixture(Phase::Tell);g.inv=inv;g.tick(exact/2,{});g.tick(exact/2,{});
  assert(g.hp==(inv<=exact?75:100));
 }
 // Esquiva acionada no tique do impacto protege mesmo permanecendo na linha.
 Game g=fixture(Phase::Tell);g.enemies[0].wind=exact/2;Input roll;roll.roll=true;roll.move={0,-1};
 g.tick(exact/2,roll);assert(g.hp==100&&g.avoided==1&&g.lineThreat(g.p));
}
void rangeAndReset(){
 Game g=fixture(Phase::Approach);g.p={8,12};
 double before=(g.enemies[0].p-g.p).len();g.tick(dt,{});
 assert(g.phase==Phase::Approach&&(g.enemies[0].p-g.p).len()<before);
 g=fixture(Phase::Recover);g.p={8,17};g.tick(exact/2,attack());
 assert(g.enemies[0].hp==80&&g.blocks==0&&g.opening==exact/2);
 g.tick(exact/2,{});assert(g.phase==Phase::Approach&&g.opening==0);
 g=fixture(Phase::Tell);g.hp=75;g.shield=1;g.inv=.5;g.lineImpact=.1;g.trialConfig.lineLength=5;g.start(2,Trial::GuardCycle);
 assert(g.hp==100&&g.phase==Phase::Approach&&g.attempts==0&&g.shield==0&&g.inv==0&&g.lineImpact==0&&g.trialConfig.lineLength==8);
 g.start(2);assert(g.trial==Trial::Baseline&&!g.guardCycle()&&!g.lineWarning()&&g.phase==Phase::Approach);
 g.start(0,Trial::GuardCycle);assert(g.trial==Trial::Baseline&&g.tier==0&&g.floor==0&&g.enemies.back().hp==300);
}
void isolatedFactors(){
 Game a,b;a.start(2);b.start(2,Trial::ShortPause);
 for(Game* g:{&a,&b}){g->p={8,19};g->opening=1;g->enemies[0].cool=1.5;g->tick(exact/2,attack());}
 assert(a.enemies[0].hp==b.enemies[0].hp&&a.enemies[0].hp==60);
 assert(a.enemies[0].cool>1&&b.enemies[0].cool==b.trialConfig.afterHit);
 // D somente: mesma sequência baseline, mas a estocada compromete uma faixa frontal.
 a.start(2);b.start(2,Trial::Line);
 for(Game* g:{&a,&b}){auto& e=g->enemies[0];e.p={8,21};e.cool=0;g->p={8,19};g->tick(dt,{});assert(e.wind>0&&!g->sweep);g->p={8,15};g->tick(e.wind,{});}
 assert(a.hp==100&&b.hp==75);
}
P safeDirection(const Game& g,P move){
 if(Game::valid(g.p+move.unit()*.6,2))return move;
 const P side{-move.y,move.x};
 return Game::valid(g.p+side.unit()*.6,2)?side:side*-1;
}
enum class Strategy { Still,Retreat,Read,RetreatFar };
struct Result{bool won;int hp,avoided,blocks;double time,closed,farSafe;};
Result simulate(int tier,Trial trial,Strategy strategy){
 Game g;g.start(tier,trial);double closed=0,farSafe=0;
 for(int n=0;n<120*90&&!g.won&&g.hp>0;++n){
  const auto& e=g.enemies[0];const P v=g.p-e.p;Input in;
  in.attack=true;
  if(strategy!=Strategy::Still){
   if(e.wind>0){
    const double elapsed=g.signal()-e.wind;
    if(elapsed>=.25){
     if(strategy==Strategy::Retreat||strategy==Strategy::RetreatFar){if(v.len()<(strategy==Strategy::Retreat?4.6:8.4))in.move=safeDirection(g,v);}
     else if(g.lineWarning()){
      if(g.lineThreat(g.p)){
       const P sid{-g.lockedFacing.y,g.lockedFacing.x};
       const P delta=g.p-g.lockedOrigin;const double offset=dot(delta,sid);
       in.move=safeDirection(g,offset>=0?sid:sid*-1);
      }
     }else if(g.sweep){if(v.len()<3.7)in.move=safeDirection(g,v);}
     else if((g.p-e.aim).len()<1.9){
      const P f=e.aim-e.p;
      in.move=safeDirection(g,{-f.y,f.x});
     }
    }
   }else if(g.opening>0||(!g.guardCycle()&&e.cool<=0)||(g.guardCycle()&&g.phase==Phase::Approach)){
    if(v.len()>2.)in.move=v*-1;
   }
  }
  if(!e.wind&&g.opening==0&&((g.guardCycle()&&g.phase==Phase::Guard)||e.cool>0))closed+=dt;
  if(e.wind>0&&!g.danger(g.p))farSafe+=dt;
  g.tick(dt,in);
 }
 return {g.won,g.hp,g.avoided,g.blocks,g.timer,closed,farSafe};
}
void comparison(){
 std::cout<<"ritmo modo estrategia venceu HP evitados bloqueios tempo guarda preparoSeguro\n";
 for(int tier:{1,2,3})for(Trial trial:{Trial::Baseline,Trial::ShortPause,Trial::Line,Trial::GuardCycle})for(Strategy strategy:{Strategy::Still,Strategy::Retreat,Strategy::Read,Strategy::RetreatFar}){
  const auto r=simulate(tier,trial,strategy);
  std::cout<<tier<<" "<<int(trial)<<" "<<int(strategy)<<" "<<r.won<<" "<<r.hp<<" "<<r.avoided<<" "<<r.blocks<<" "<<r.time<<" "<<r.closed<<" "<<r.farSafe<<"\n";
  if(trial==Trial::GuardCycle&&strategy==Strategy::Read)assert(r.won&&r.hp==100);
  if(trial==Trial::GuardCycle&&strategy==Strategy::Still)assert(!r.won);
  if(trial==Trial::GuardCycle&&strategy==Strategy::Retreat)assert(!r.won||r.hp<100);
 }
}
}
int main(){geometry();cycle();impact();rangeAndReset();isolatedFactors();comparison();std::cout<<"Guarda: casos deterministas e comparacoes OK\n";}
