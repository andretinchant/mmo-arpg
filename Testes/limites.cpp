#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <iostream>

using namespace Porto;

namespace {
constexpr double antesDoImpacto = .125; // Exatamente representável em binário.
constexpr double passo = .0625;

// Estado imediatamente anterior ao impacto; a origem em x=2*r mantém
// a distância exatamente igual a r quando o jogador está sobre a borda.
Game varredura(int ritmo, double distancia) {
 Game g;
 g.start(ritmo);
 g.sweep=true;
 auto& e=g.enemies[0];
 e.p={2*g.radius(),21};
 e.aim=e.p;
 e.wind=antesDoImpacto;
 g.p={e.p.x-distancia,e.p.y};
 assert(Game::valid(g.p,g.floor));
 return g;
}

void bordas(int ritmo) {
 const double raio=varredura(ritmo,0).radius();
 constexpr double margem=.001;
 for(double distancia:{raio-margem,raio,raio+margem}) {
  Game g=varredura(ritmo,distancia);
  const double alcance=(g.p-g.enemies[0].aim).len();
  // Confirma que o caso de igualdade não foi deslocado pelo arredondamento.
  assert(distancia==raio?alcance==raio:
         distancia<raio?alcance<raio:alcance>raio);
  g.tick(passo,{});
  assert(g.enemies[0].wind==passo&&g.hp==100&&g.avoided==0&&g.opening==0);
  g.tick(passo,{});
  assert(g.enemies[0].wind==0);
  if(distancia<=raio) {
   assert(g.hp==75&&g.avoided==0&&g.opening==0);
  } else {
   assert(g.hp==100&&g.avoided==1&&g.opening>0);
  }
  // O impacto é único: não causa dano nem concede resposta pela segunda vez.
  const int hp=g.hp, evitados=g.avoided;
  g.tick(passo,{});
  assert(g.hp==hp&&g.avoided==evitados);
 }
}

void invulnerabilidade(int ritmo) {
 for(double inv:{antesDoImpacto-passo,antesDoImpacto,antesDoImpacto+passo}) {
  Game g=varredura(ritmo,2);
  g.inv=inv;
  g.tick(passo,{});
  assert(g.hp==100&&g.avoided==0);
  g.tick(passo,{});
  assert(g.enemies[0].wind==0);
  // O contador é atualizado antes da resolução do golpe: zero não protege.
  if(inv<=antesDoImpacto) {
   assert(g.hp==75&&g.avoided==0&&g.opening==0);
  } else {
   assert(g.hp==100&&g.avoided==1&&g.opening>0);
  }
 }
}

void bloqueioNaoInterrompe(int ritmo) {
 for(bool varre:{false,true}) {
  Game g=varredura(ritmo,2);
  auto& e=g.enemies[0];
  g.sweep=varre;
  if(!varre)e.aim=g.p;
  Input golpe;
  golpe.attack=true;
  const int vidaInimigo=e.hp;
  const P mira=e.aim;
  g.tick(passo,golpe);
  assert(g.blocks==1&&g.shield>0&&g.swing>0);
  assert(e.hp==vidaInimigo&&e.stun==0&&g.opening==0);
  assert(e.wind==passo&&e.aim.x==mira.x&&e.aim.y==mira.y);
  assert(g.hp==100&&g.avoided==0);
  g.tick(passo,{});
  assert(g.blocks==1&&e.wind==0&&e.hp==vidaInimigo);
  assert(g.hp==75&&g.avoided==0&&g.opening==0);
 }
}
}

int main() {
 for(int ritmo:{1,2,3}) {
  bordas(ritmo);
  invulnerabilidade(ritmo);
  bloqueioNaoInterrompe(ritmo);
  std::cout<<"Limites ritmo "<<ritmo<<": 8 cenarios OK\n";
 }
}
