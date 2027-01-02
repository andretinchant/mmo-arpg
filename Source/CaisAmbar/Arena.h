#pragma once
#include "Porto.h"
#include <cstdint>
#include <vector>

// Duelo de Porto.h para 1 a 4 jogadores, separado em passos que uma autoridade pode executar.
// Com um jogador, o resultado é igual ao de Porto::Game em modo de duelo (ver Testes/rede.cpp).
// Não depende da engine, do transporte nem de contas. Os parâmetros da luta são os de Porto.h.
namespace Arena {
using Porto::P;
inline constexpr int MaxJogadores=4;
inline constexpr int Andar=2;

// Tudo o que um jogador pode pedir. Posição, dano e vitória não fazem parte do formato.
struct Comando {
 uint32_t seq=0;   // ordem do comando no cliente
 uint32_t visto=0; // último tique da autoridade que estava na tela
 P mover{};
 bool atacar=false,esquivar=false,rede=false;
};

struct Heroi {
 P p{},dir{0,1},dashDir{};
 int hp=100,recebidos=0;
 double swing=0,dash=0,rollCD=0,netCD=0,inv=0,hurt=0,freeze=0;
 P distancia{}; // do inimigo até o herói no último passo
 bool vivo()const{return hp>0;}
};

// Movimento e recargas dependem só do herói. O cliente usa este mesmo passo para prever.
// Devolve falso quando o passo foi consumido pela pausa de impacto.
inline bool mover(Heroi& h,double dt,const Comando& c){
 if(h.freeze>0){h.freeze-=dt;return false;}
 for(double* v:{&h.swing,&h.dash,&h.rollCD,&h.netCD,&h.inv,&h.hurt})*v=std::max(0.,*v-dt);
 if(c.mover.len()>.05)h.dir=c.mover.unit();
 if(c.esquivar&&h.rollCD==0){h.dash=.19;h.rollCD=1.1;h.inv=.32;h.dashDir=h.dir;}
 Porto::Game::move(h.p,h.dash>0?h.dashDir*(dt*16):c.mover.unit()*(dt*5.7),Andar);
 return true;
}

struct Golpe {P origem{},mira{};bool varre=false;uint32_t tique=0;};

struct Luta {
 int ritmo=1,alvo=0,golpes=0,evitados=0,bloqueios=0;
 std::vector<Heroi> herois;
 Porto::Guard e{{8,21},2,80,80};
 double abertura=0,escudo=0,pausa=0,tempo=0;
 bool varre=false,venceu=false;

 Luta(int ritmoInicial,int jogadores):ritmo(ritmoInicial){
  const double x[MaxJogadores]={8,6.5,9.5,11};
  for(int i=0;i<jogadores;i++){herois.emplace_back();herois.back().p={x[i],15};}
 }
 double sinal()const{return (ritmo==1?1.45:ritmo==2?1.05:.78)+(varre?.15:0.);}
 double raio()const{return varre?3.4:1.65;}
 double tempoAberto()const{return ritmo==1?1.65:ritmo==2?1.32:1.12;}
 bool perdida()const{for(auto& h:herois)if(h.vivo())return false;return true;}
 bool encerrada()const{return venceu||perdida();}

 // 1. Relógios do inimigo. Chamar uma vez por tique, antes dos heróis.
 // Devolve falso se o inimigo está na pausa de impacto e não deve agir neste tique.
 bool relogios(double dt){
  if(pausa>0){pausa-=dt;return false;}
  tempo+=dt;
  for(double* t:{&e.cool,&e.hit,&e.net,&abertura,&escudo})*t=std::max(0.,*t-dt);
  return true;
 }
 // 2. Um comando de um herói.
 void heroi(int i,double dt,const Comando& c){
  Heroi& h=herois[size_t(i)];
  if(!h.vivo()||venceu||!mover(h,dt,c))return;
  const P v=h.distancia=h.p-e.p;
  if(c.rede&&h.netCD==0&&v.len()<9){e.net=1.65;h.netCD=4;}
  if(c.atacar&&h.swing==0&&h.dash==0){
   h.swing=.38;
   if(v.len()<=2.7){
    h.dir=(e.p-h.p).unit();
    if(abertura>0){
     abertura=0;e.hp-=20;e.hit=.16;e.wind=0;
     Porto::Game::move(e.p,h.dir*.55,Andar);
     h.freeze=pausa=.055;
     if(e.hp<=0)venceu=true;
    }else{++bloqueios;escudo=.22;}
   }
  }
 }
 // 3. Decisão do inimigo. Devolve verdadeiro no tique em que um golpe chega ao fim.
 bool inimigo(double dt,Golpe& g){
  if(encerrada())return false;
  if(e.wind>0){
   e.wind=std::max(0.,e.wind-dt);
   if(e.wind>0)return false;
   g={e.p,e.aim,varre,0};
   return true;
  }
  if(e.cool>0)return false;
  alvo=maisProximo();
  const Heroi& h=herois[size_t(alvo)];
  const P v=h.distancia;
  if(v.len()<2.48){
   varre=(golpes++%2)==1;e.aim=varre?e.p:h.p;e.wind=sinal();
  }else if(e.net==0)Porto::Game::move(e.p,v.unit()*(dt*3.4),Andar);
  return false;
 }
 // 4. Resultado do golpe para um herói, depois para o inimigo.
 bool atinge(int i,const Golpe& g){
  Heroi& h=herois[size_t(i)];
  if(!h.vivo()||h.inv>0||(h.p-g.mira).len()>(g.varre?3.4:1.65))return false;
  h.hp=std::max(0,h.hp-25);h.hurt=.25;h.inv=.42;++h.recebidos;
  Porto::Game::move(h.p,h.distancia.unit()*.9,Andar);
  return true;
 }
 void conclui(bool acertou){
  if(!acertou){++evitados;abertura=tempoAberto();}
  e.cool=abertura+.54;
 }
 int maisProximo()const{
  int melhor=0;double d=1e9;
  for(size_t i=0;i<herois.size();i++)if(herois[i].vivo()&&herois[i].distancia.len()<d){d=herois[i].distancia.len();melhor=int(i);}
  return melhor;
 }
};
}
