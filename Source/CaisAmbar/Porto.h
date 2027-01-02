#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include "ExtracaoCais.h"

namespace Porto {
struct P {
 double x=0,y=0;
 P operator+(P b) const{return {x+b.x,y+b.y};}
 P operator-(P b) const{return {x-b.x,y-b.y};}
 P operator*(double k) const{return {x*k,y*k};}
 double len() const{return std::sqrt(x*x+y*y);}
 P unit() const{return (*this)*(1/std::max(.001,len()));}
};
struct Rect {
 double l,b,r,t;
 int floor;
 bool has(P p,double pad=0)const{return p.x>=l-pad&&p.x<=r+pad&&p.y>=b-pad&&p.y<=t+pad;}
 P center() const{return {(l+r)/2,(b+t)/2};}
};
inline constexpr Rect decks[]={
 {0,0,14,13,0},{14,4,34,10,0},{34,0,48,16,0},
 {34,12,48,26,1},{20,20,34,26,1},{20,4,27,20,1},
 {0,10,16,28,2}
};
inline constexpr P east{41,14},west{7,11.8},coil{23.5,7},seal{8,25};
struct Guard {
 P p;
 int floor,hp,full;
 double wind=0,cool=.65,stun=0,net=0,hit=0;
 P aim{};
 bool boss()const{return full>100;}
};
struct Input {
 P move{};
 bool use=false,attack=false,roll=false,net=false,pull=false;
};
enum class Action {None,Up,Down,Locked,Take,Jump,Close,Clear,Dispatch};
// Hipóteses isoladas do ensaio, não regras do mapa nem do futuro combate em rede.
enum class Trial {Baseline,ShortPause,Line,GuardCycle};
enum class Phase {Approach,Guard,Tell,Recover};
struct TrialConfig {
 double guard=.55, lineLength=8.0, lineHalfWidth=.85, afterHit=.54;
};
inline double dot(P a,P b){return a.x*b.x+a.y*b.y;}
inline bool inLine(P p,P origin,P facing,double length,double halfWidth){
 const P v=p-origin;
 const double along=dot(v,facing), side=v.x*facing.y-v.y*facing.x;
 return along>=0&&along<=length&&std::abs(side)<=halfWidth;
}
// Único encontro contextual opt-in: primeiro polvo, no corredor inferior.
// O perímetro é uma hipótese do ensaio, não uma nova barreira de navegação.
inline constexpr P routeGuardOrigin{18,7};
inline constexpr double routeGuardLeash=8.;
struct Game {
 P p{6,5},dir{1,0},dashDir{};
 int floor=0,dest=0,hp=100,kills=0;
 double height=0,travel=0,duration=0,swing=0,dash=0,rollCD=0,netCD=0,pullCD=0,inv=0,hurt=0,wave=0,freeze=0;
 int tier=0,attempts=0,avoided=0,blocks=0;
 double timer=0,opening=0,shield=0;
 bool sweep=false,routeTrial=false;
 Trial trial=Trial::Baseline;
 Phase phase=Phase::Approach;
 TrialConfig trialConfig{};
 P lockedOrigin{},lockedFacing{0,-1};
 double phaseTime=0,lineImpact=0;
 bool guardCycle()const{return tier&&trial==Trial::GuardCycle;}
 bool routeGuardVisible()const{
  return !tier&&routeTrial&&floor==0&&travel<=0&&hp>0&&!won&&enemies[0].hp>0;
 }
 static bool routeGuardInside(P where){return (where-routeGuardOrigin).len()<=routeGuardLeash;}
 bool routeGuardActive()const{
  if(!routeGuardVisible()||!routeGuardInside(p))return false;
  // Não comprometer outro golpe direcional quando um encontro legado está próximo/atacando.
  for(size_t i=1;i<enemies.size();++i){
   const auto& e=enemies[i];
   if(e.floor==floor&&e.hp>0&&(e.wind>0||(p-e.p).len()<3.2))return false;
  }
  return true;
 }
 // A concha deve ficar visível também quando a arbitragem pausa o alvo.
 bool routeGuardProtected()const{
  return routeGuardVisible()&&(!routeGuardActive()||phase!=Phase::Recover||opening<=0);
 }
 bool guardEncounter()const{return guardCycle()||routeGuardActive();}
 bool lineWarning()const{return (guardEncounter()||(tier&&trial==Trial::Line&&!sweep))&&enemies[0].wind>0;}
 bool lineThreat(P where)const{return inLine(where,lockedOrigin,lockedFacing,trialConfig.lineLength,trialConfig.lineHalfWidth);}
 bool danger(P where)const{return lineWarning()?lineThreat(where):(where-enemies[0].aim).len()<=radius();}
 double recoveryDuration()const{return tier==1?1.65:(tier==2||routeTrial)?1.32:1.12;}
 void lockLine(Guard& e){
  lockedOrigin=e.p;
  const P v=p-e.p;
  if(v.len()>.001)lockedFacing=v.unit();
 }
 double signal()const{return (tier==1?1.45:(tier==2||routeTrial)?1.05:.78)+(sweep?.15:0.);}
 double radius()const{return sweep?3.4:1.65;}
 void start(int level,Trial mode=Trial::Baseline){
  // O saldo desta sessão local sobrevive ao reinício de uma incursão, não ao processo.
  const auto estoqueAnterior=estoque;const auto configAnterior=extracao.config;
  *this=Game{};estoque=estoqueAnterior;extracao.config=configAnterior;
  tier=level;
  trial=level?mode:Trial::Baseline;
  if(!tier)return;
  floor=2;height=12;p={8,15};dir={0,1};
  for(auto& e:enemies)e.hp=0;
  enemies[0]=Guard{{8,21},2,80,80};
 }
 void startRoute(bool experiment,bool enableExtraction=false){start(0);routeTrial=experiment;extracaoHabilitada=enableExtraction;}
 bool module=false,won=false,drop=false;
 std::array<Guard,7> enemies{{
  {{18,7},0,60,60},{{36,6},0,80,80},{{44,9},0,60,60},
  {{38,22},1,80,80},{{24,17},1,80,80},{{23,6},0,60,60},{{8,22},2,300,300}
 }};
 // No cliente jogável, extração sempre habilitada no percurso; os testes do
 // combate antigos ainda podem isolar o trajeto até o fechamento original.
 bool extracaoHabilitada=false;
 ExtracaoCais extracao{};
 EstoqueLocalGuilda estoque{};
 P postoColetor{},posColetor{},corpoDoChefe{};
 Guard ameaca{{},2,0,0};
 std::array<Guard*,8> alvos(){
  return {&enemies[0],&enemies[1],&enemies[2],&enemies[3],&enemies[4],&enemies[5],&enemies[6],&ameaca};
 }
 static constexpr double raioInteracao=2.;
 static constexpr P postoAlternativo{5,22};
 static bool postoDespachoSeguro(P candidato){
  // No piso 2, o elevador oeste e a eclusa competem pela mesma tecla E.
  // Separar os círculos completos de interação, não apenas seus centros.
  constexpr double separacao=2*raioInteracao+.1;
  return valid(candidato,2)&&(candidato-west).len()>separacao&&(candidato-seal).len()>separacao;
 }
 void abrirExtracao(){
  if(!extracaoHabilitada||tier||won||hp<=0||enemies.back().hp>0||extracao.fase!=FaseExtracao::Inativa)return;
  corpoDoChefe=enemies.back().p;
  // Primeiro tentar um posto próximo ao corpo, inclusive opções diagonais e
  // distâncias maiores quando ele cair ao lado de um elevador, saída ou borda.
  postoColetor=postoAlternativo;
  bool achou=false;
  for(double distancia:{2.4,3.4,4.8}){
   for(P dirPosto:{P{-1,0},P{1,0},P{0,-1},P{0,1},P{-1,-1},P{1,-1},P{-1,1},P{1,1}}){
    const P candidato=corpoDoChefe+dirPosto.unit()*distancia;
    if(postoDespachoSeguro(candidato)){postoColetor=candidato;achou=true;break;}
   }
   if(achou)break;
  }
  // O fallback fixo também obedece ao mesmo predicado, verificado no teste.
  posColetor=postoColetor;extracao.abrir();
 }
 void fecharExtracao(){
  if(!extracao.fechar(estoque))return;
  ameaca.hp=0;
  if(hp>0)won=true;
 }
 // A ameaça usa a mesma vida, rede, empurrão, martelo e interrupção dos demais
 // alvos; sua IA procura o coletor, não cria uma segunda mecânica de ataque.
 void avancarExtracao(double dt){
  if(!extracao.aberta())return;
  if(extracao.tempoEsgotado(dt)){fecharExtracao();return;}
  if(!extracao.trabalhando())return;
  if(extracao.coletor==ColetorEstado::EmCaminho){
   const P d=corpoDoChefe-posColetor;
   if(d.len()<=.52)extracao.chegar();
   else move(posColetor,d.unit()*std::min(d.len(),dt*extracao.config.velocidadeColetor),2);
  }
  if(ameaca.hp<=0){
   extracao.respawnRestante=std::max(0.,extracao.respawnRestante-dt);
   if(extracao.respawnRestante<=0){
    P spawn=postoColetor;bool achou=false;
    for(P delta:{P{4.4,0},P{-4.4,0},P{0,-4.4},P{0,4.4}}){
     const P candidato=posColetor+delta;
     if(valid(candidato,2)){spawn=candidato;achou=true;break;}
    }
    if(achou){
     ameaca=Guard{spawn,2,extracao.config.vidaAmeaca,extracao.config.vidaAmeaca};
     extracao.respawnRestante=extracao.config.novoRespawn;
    }
   }
  }else{
   auto decay=[dt](double& t){t=std::max(0.,t-dt);};
   for(double* t:{&ameaca.hit,&ameaca.cool,&ameaca.stun,&ameaca.net})decay(*t);
   const P v=posColetor-ameaca.p;
   if(ameaca.stun<=0){
    if(ameaca.wind>0){
     decay(ameaca.wind);
     if(ameaca.wind<=0){
      if((posColetor-ameaca.aim).len()<1.55)extracao.ferir(extracao.config.danoAmeaca);
      ameaca.cool=extracao.config.recargaAmeaca;
     }
    }else if(v.len()<1.65&&ameaca.cool==0){
     ameaca.aim=posColetor;ameaca.wind=extracao.config.preparoAmeaca;
    }else if(v.len()>1.45&&ameaca.net<=0){
     move(ameaca.p,v.unit()*(dt*extracao.config.velocidadeAmeaca),2);
    }
   }
  }
  // Morte antes da confirmação impede concluir e não permite novo despacho.
  if(extracao.coletor==ColetorEstado::Coletando)extracao.coletar(dt);
  if(!extracao.trabalhando())ameaca.hp=0;
 }
 static bool valid(P u,int f){
  for(P d: {P{.32,.32},P{-.32,.32},P{.32,-.32},P{-.32,-.32}}){
   bool ok=false;
   for(auto a:decks) if(a.floor==f&&a.has(u+d)) ok=true;
   if(!ok)return false;
  }
  return true;
 }
 static void move(P& u,P d,int f){
  if(valid({u.x+d.x,u.y},f))u.x+=d.x;
  if(valid({u.x,u.y+d.y},f))u.y+=d.y;
 }
 bool nearPoint(P u)const{return (p-u).len()<raioInteracao;}
 Action action()const{
  if(tier||travel>0||won||hp<=0)return Action::None;
  if(floor!=2&&nearPoint(east))return floor?Action::Down:Action::Up;
  if(floor!=1&&nearPoint(west))return floor?Action::Down:(module?Action::Up:Action::Locked);
  if(floor==1&&nearPoint(coil))return module?Action::Jump:Action::Take;
  if(floor==2&&nearPoint(seal))return enemies.back().hp>0?Action::Clear:Action::Close;
  if(floor==2&&extracao.podeDespachar()&&nearPoint(postoColetor))return Action::Dispatch;
  return Action::None;
 }
 P goal()const{
  if(floor==2){
   if(extracao.podeDespachar())return postoColetor;
   if(extracao.trabalhando())return posColetor;
   return seal;
  }
  if(floor==1)return p.y<19&&p.x>33?P{40,23}:(p.x>27?P{24,23}:coil);
  if(module)return p.x>34?P{36,7}:(p.x>14?P{10,7}:west);
  return p.x<14?P{16,7}:(p.x<34?P{38,7}:east);
 }
 void strike(Guard& g,int damage,P push){
  g.hp-=damage; if(g.hp<=0)++kills;
  g.hit=.16;g.stun=g.boss()?.09:.28;
  if(!g.boss())g.wind=0;
  move(g.p,push*(g.boss()?.18:1),floor);
 }
 // Training encounter: a landed attack costs the guard its opportunity to expose itself.
 void duel(double dt,Input in){
  timer+=dt;
  auto& e=enemies[0];
  for(double* t:{&e.cool,&e.hit,&e.net,&opening,&shield})*t=std::max(0.,*t-dt);
  if(in.move.len()>.05)dir=in.move.unit();
  if(in.roll&&rollCD==0){dash=.19;rollCD=1.1;inv=.32;dashDir=dir;}
  move(p,dash>0?dashDir*(dt*16):in.move.unit()*(dt*5.7),floor);
  P v=p-e.p;
  if(in.net&&netCD==0&&v.len()<9){e.net=1.65;netCD=4;}
  if(in.attack&&swing==0&&dash==0){
   swing=.38;
   if(v.len()<=2.7){
    dir=(e.p-p).unit();
    if(opening>0){
     opening=0;strike(e,20,dir*.55);freeze=.055;
     if(trial==Trial::ShortPause)e.cool=std::min(e.cool,trialConfig.afterHit);
     if(e.hp<=0){won=true;return;}
    }else{++blocks;shield=.22;}
   }
  }
  if(e.wind>0){
   e.wind=std::max(0.,e.wind-dt);
   if(e.wind==0){
    if(inv<=0&&(trial==Trial::Line&&!sweep?lineThreat(p):(p-e.aim).len()<=radius())){
     hp=std::max(0,hp-25);hurt=.25;inv=.42;move(p,v.unit()*.9,2);
    }else{++avoided;opening=tier==1?1.65:tier==2?1.32:1.12;}
    e.cool=opening+.54;
   }
  }else if(e.cool==0&&v.len()<2.48){
   sweep=(attempts++%2)==1;e.aim=sweep?e.p:p;e.wind=signal();
   if(trial==Trial::Line&&!sweep)lockLine(e);
  }else if(e.cool==0&&e.net==0&&v.len()>=2.48){
   move(e.p,v.unit()*(dt*3.4),2);
  }
 }
 // Guarda explícita -> mira travada -> impacto em linha -> cansaço.
 // Uma resposta válida termina a recuperação; o ataque bloqueado jamais cancela a preparação.
 void guardedDuel(double dt,Input in){
  timer+=dt;
  lineImpact=std::max(0.,lineImpact-dt);
  auto& e=enemies[0];
  for(double* t:{&e.cool,&e.hit,&e.net,&opening,&shield})*t=std::max(0.,*t-dt);
  if(in.move.len()>.05)dir=in.move.unit();
  if(in.roll&&rollCD==0){dash=.19;rollCD=1.1;inv=.32;dashDir=dir;}
  move(p,dash>0?dashDir*(dt*16):in.move.unit()*(dt*5.7),floor);
  const P v=p-e.p;
  if(in.net&&netCD==0&&v.len()<9){e.net=1.65;netCD=4;}
  if(in.attack&&swing==0&&dash==0){
   swing=.38;
   if(v.len()<=2.7){
    dir=(e.p-p).unit();
    if(phase==Phase::Recover&&opening>0){
     opening=0;strike(e,20,dir*.55);freeze=.055;
     phase=Phase::Approach;phaseTime=0;e.cool=trialConfig.afterHit;
     if(e.hp<=0)won=true;
     return;
    }
    ++blocks;shield=.22;
   }
  }
  advanceGuardCycle(e,dt,25,.25,.42,.9,3.4);
 }
 // Compartilha somente a máquina de estados de G; dano/velocidade/impacto seguem o contexto.
 void advanceGuardCycle(Guard& e,double dt,int damage,double hitHurt,double immunity,double push,double speed){
  const P v=p-e.p;
  switch(phase){
   case Phase::Approach:
    if(e.cool>0)break;
    if(v.len()<2.48){phase=Phase::Guard;phaseTime=trialConfig.guard;}
    else if(e.net==0)move(e.p,v.unit()*(dt*speed),floor);
    break;
   case Phase::Guard:
    phaseTime=std::max(0.,phaseTime-dt);
    if(phaseTime==0){
     phase=Phase::Tell;lockLine(e);e.aim=p;e.wind=signal();++attempts;
    }
    break;
   case Phase::Tell:
    e.wind=std::max(0.,e.wind-dt);
    if(e.wind==0){
     if(inv<=0&&lineThreat(p)){
      hp=std::max(0,hp-damage);hurt=hitHurt;inv=immunity;move(p,v.unit()*push,floor);
     }else ++avoided;
     lineImpact=.14; // pulso visual, não prolonga a janela de dano.
     phase=Phase::Recover;opening=recoveryDuration();
    }
    break;
   case Phase::Recover:
    if(opening<=0){phase=Phase::Approach;phaseTime=0;e.cool=0;}
    break;
  }
 }
 bool routeGuardOwns(const Guard& e)const{return !tier&&routeTrial&& &e==&enemies[0];}
 void clearRouteGuard(){
  if(!routeTrial||tier)return;
  auto& e=enemies[0];
  e.wind=0;e.cool=.65;
  phase=Phase::Approach;opening=shield=lineImpact=phaseTime=0;
  lockedOrigin={};lockedFacing={0,-1};
 }
 bool routeGuardExposed(){
  if(!routeGuardActive())return false;
  if(phase==Phase::Recover&&opening>0)return true;
  ++blocks;shield=.22;return false;
 }
 void routeGuardResponse(Guard& e,int damage,P push){
  strike(e,damage,push);
  opening=shield=phaseTime=0;phase=Phase::Approach;e.cool=trialConfig.afterHit;
  if(e.hp<=0)clearRouteGuard();
 }
 void tick(double dt,Input in){
  if(won)return;
  if(hp<=0){if(extracao.aberta())fecharExtracao();return;}
  abrirExtracao();avancarExtracao(dt);
  if(won)return;
  if(freeze>0){freeze-=dt;return;}
  auto decay=[dt](double& v){v=std::max(0.,v-dt);};
  for(double* v:{&swing,&dash,&rollCD,&netCD,&pullCD,&inv,&hurt,&wave})decay(*v);
  if(tier){if(guardCycle())guardedDuel(dt,in);else duel(dt,in);return;}
  if(travel>0){
   if(routeTrial)clearRouteGuard();
   decay(travel);
   double a=1-travel/duration;
   height=6*(floor+(dest-floor)*(drop?a*a:a*a*(3-2*a)));
   if(travel==0){
    floor=dest; inv=.65;
    if(drop){wave=.45;for(auto& g:enemies)if(g.floor==floor&&g.hp>0&&(g.p-p).len()<5)strike(g,90,(g.p-p).unit());}
    drop=false;
   }
   return;
  }
  if(in.use){
   Action a=action();
   if(a==Action::Close){if(extracao.aberta())fecharExtracao();else won=true;return;}
   if(a==Action::Dispatch)extracao.despachar();
   if(a==Action::Take){module=true;hp=100;wave=.45;}
   if(a==Action::Jump||a==Action::Up||a==Action::Down){
    drop=a==Action::Jump;
    if(drop)p=coil;
    else p=nearPoint(east)?east:west;
    dest=(drop||floor)?0:(nearPoint(east)?1:2);
    travel=duration=drop?.48:(1+.35*std::abs(dest-floor));
    dash=0;if(routeTrial)clearRouteGuard();return;
   }
  }
  if(in.move.len()>.05)dir=in.move.unit();
  if(in.roll&&rollCD==0){dash=.19;rollCD=1.1;inv=.32;dashDir=dir;}
  move(p,dash>0?dashDir*(dt*16):in.move.unit()*(dt*5.7),floor);
  if(routeTrial){
   for(double* t:{&opening,&shield,&lineImpact})decay(*t);
   if(!routeGuardActive())clearRouteGuard();
   else timer+=dt;
  }
  Guard* closest=nullptr;double best=9;
  for(auto* alvo:alvos()){auto& g=*alvo;if(g.floor==floor&&g.hp>0&&(g.p-p).len()<best){closest=&g;best=(g.p-p).len();}}
  if(in.net&&netCD==0&&closest){closest->net=3;netCD=4;dir=(closest->p-p).unit();}
  if(in.pull&&module&&pullCD==0){
   wave=.4;pullCD=3;
   for(auto* alvo:alvos()){auto& g=*alvo;if(g.floor==floor&&g.hp>0&&g.net>0&&(g.p-p).len()<9){
    // A rede permanece útil. O puxão não quebra a concha nem desloca a mira comprometida;
    // se exposto, mantém o dano/movimento legados e consome a oportunidade uma vez.
    const bool own=routeGuardOwns(g);
    if(!own||routeGuardExposed()){
     P v=(p-g.p).unit();move(g.p,v*std::max(0.,(p-g.p).len()-1.4),floor);
     if(own)routeGuardResponse(g,55,{});else strike(g,55,{});
    }
    g.net=0;
   }}
  }
  if(in.attack&&swing==0&&dash==0){
   swing=.38;
   if(closest&&best<3.2)dir=(closest->p-p).unit();
   for(auto* alvo:alvos()){auto& g=*alvo;if(g.floor==floor&&g.hp>0){
    P d=g.p-p;
    if(d.len()<(g.boss()?3.3:2.7)&&d.x*dir.x+d.y*dir.y>-.2){
     if(routeGuardOwns(g)){
      if(routeGuardExposed()){routeGuardResponse(g,25,d.unit()*.55);freeze=.045;}
     }else{strike(g,25,d.unit()*.55);freeze=.045;}
    }
   }}
  }
  for(auto& g:enemies){
   if(g.hp<=0)continue;
   decay(g.hit);decay(g.cool);decay(g.stun);decay(g.net);
   if(routeGuardOwns(g)){
    if(!routeGuardActive()){clearRouteGuard();continue;}
    if(g.stun==0)advanceGuardCycle(g,dt,12,.27,.65,.8,2.35);
    if(hp<=0)clearRouteGuard();
    continue;
   }
   if(g.floor!=floor){g.wind=0;continue;}
   if(g.stun>0)continue;
   P v=p-g.p;
   if(g.wind>0){
    decay(g.wind);
    if(g.wind==0){
     if(inv==0&&(p-g.aim).len()<(g.boss()?2.8:1.55)){
      hp=std::max(0,hp-(g.boss()?24:12));hurt=.27;inv=.65;move(p,v.unit()*.8,floor);
     }
     g.cool=g.boss()?.62:1.;
    }
   }else if(v.len()<(g.boss()?3.:1.9)&&g.cool==0){
    g.wind=g.boss()?.86:.65;g.aim=p;
   }else if(v.len()>1.45&&v.len()<(g.boss()?17.:8.)&&g.net==0){
    // Só no recorte opt-in, o vizinho ainda não engajado espera a vez de aproximar.
    // Um ataque legado já comprometido ou a curta distância tem prioridade.
    if(routeGuardActive())continue;
    move(g.p,v.unit()*(dt*(g.boss()?3.1:2.35)),floor);
   }
  }
  // Outro ataque pode iniciar ou o jogador pode sair do perímetro no impacto.
  if(routeTrial&&!routeGuardActive())clearRouteGuard();
  abrirExtracao();
  if(hp<=0&&extracao.aberta())fecharExtracao();
 }
};
}
