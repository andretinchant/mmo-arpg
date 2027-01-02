#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <iostream>
using namespace Porto;
namespace {
constexpr double dt=1./120.;
Input usar(){Input i;i.use=true;return i;}
Input atacar(){Input i;i.attack=true;return i;}
void passos(Game& g,double segundos,Input i={}){
 for(int n=0;n<int(segundos/dt);++n){g.tick(dt,i);i.use=false;i.roll=false;i.net=false;i.pull=false;}
}
void chefeFixture(Game& g){
 // Exercita o golpe final real, sem depender do caminho completo em todos os casos.
 g.startRoute(true,true);g.module=true;g.floor=2;g.height=12;g.p={8,21};g.dir={0,1};
 g.enemies.back().hp=25;g.enemies.back().p={8,22};
 g.tick(dt,atacar());assert(g.enemies.back().hp<=0&&g.extracao.aberta()&&!g.won);
 assert(g.extracao.podeDespachar()&&g.estoque.tentaculos==0&&Game::valid(g.postoColetor,2));
 assert(Game::postoDespachoSeguro(g.postoColetor));
}
void despachar(Game& g){
 g.p=g.postoColetor;g.freeze=0;
 assert(g.action()==Action::Dispatch);
 g.tick(dt,usar());assert(g.extracao.trabalhando()&&!g.extracao.podeDespachar());
}
void retornar(Game& g){
 g.p=seal;g.freeze=0;
 assert(g.action()==Action::Close);
 g.tick(dt,usar());assert(g.won&&g.extracao.fase==FaseExtracao::Fechada);
}
void postoSemConflito(){
 assert(Game::postoDespachoSeguro(Game::postoAlternativo));
 auto verificar=[](P corpo){
  Game g;g.startRoute(true,true);g.floor=2;g.height=12;g.enemies.back().hp=0;g.enemies.back().p=corpo;
  g.abrirExtracao();assert(g.extracao.podeDespachar()&&Game::postoDespachoSeguro(g.postoColetor));
  // O ponto e qualquer ponto caminhável dentro do seu raio de E não
  // disparam Down/Close. O E na eclusa permanece acessível separadamente.
  g.p=g.postoColetor;assert(g.action()==Action::Dispatch);
  for(P d:{P{1,0},P{-1,0},P{0,1},P{0,-1},P{1,1},P{-1,-1},P{1,-1},P{-1,1}}){
   const P p=g.postoColetor+d.unit()*(Game::raioInteracao-.01);
   if(Game::valid(p,2)){g.p=p;assert(g.action()==Action::Dispatch);}
  }
  g.p=west;assert(g.action()==Action::Down);g.p=seal;assert(g.action()==Action::Close);
 };
 // Regressão reproduzida: o candidato à esquerda do chefe terminava no elevador.
 verificar({9.4,11.8});
 for(P corpo:{P{8,25},P{7,11.8},P{.4,10.4},P{15.6,27.6},P{15.5,10.5},P{.5,27.5},P{8,22}})verificar(corpo);
 int casos=0;
 for(int x=0;x<=160;++x)for(int y=100;y<=280;++y){
  P corpo{double(x)/10,double(y)/10};
  if(Game::valid(corpo,2)){verificar(corpo);++casos;}
 }
 std::cout<<"Despacho separado do elevador/eclusa: "<<casos<<" posicoes validas e bordas da interacao OK\n";
}
void casos(){
 Game g;g.startRoute(true,true);
 passos(g,1);assert(!g.extracao.aberta()&&!g.extracao.podeDespachar());
 chefeFixture(g);retornar(g);assert(g.estoque.tentaculos==0&&!g.extracao.entregue);
 g.fecharExtracao();passos(g,1,usar());assert(g.estoque.tentaculos==0);
 chefeFixture(g);despachar(g);retornar(g);assert(!g.extracao.confirmado&&g.estoque.tentaculos==0);
 chefeFixture(g);despachar(g);
 // Sem proteger: o respawn avança e mata o trabalhador antes do resultado.
 passos(g,20);
 assert(g.extracao.coletor==ColetorEstado::Morto&&!g.extracao.confirmado&&!g.extracao.podeDespachar());
 g.p=g.postoColetor;g.freeze=0;g.tick(dt,usar());
 assert(g.extracao.coletor==ColetorEstado::Morto&&!g.extracao.podeDespachar());
 retornar(g);assert(g.estoque.tentaculos==0);
 // Tempo fechado automaticamente e sem contratação opcional.
 chefeFixture(g);passos(g,42);assert(g.won&&g.estoque.tentaculos==0);
 // Isolamento de encontros: o modo duelo não abre extração, nem ao morrer seu alvo.
 g.start(1);g.enemies[0].hp=0;g.tick(dt,{});assert(!g.extracao.aberta());
 std::cout<<"Extração: saída sem despacho/sem confirmação, morte, não reentrada e timeout OK\n";
}
void proteger(Game& g,int fps){
 const int sub=int(std::ceil(90./fps));const double step=1./(fps*sub);
 auto frame=[&](Input i){
  for(int k=0;k<sub;k++){g.tick(step,i);i.use=i.roll=i.net=i.pull=false;}
  assert(g.hp>0);
 };
 int timeout=fps*35;bool viuRespawn=false, viuAtaque=false;int killsAntes=g.kills;
 while(g.extracao.trabalhando()&&timeout-->0){
  Input c=atacar();
  if(g.ameaca.hp>0){
   viuRespawn=true;
   if(g.ameaca.wind>0)viuAtaque=true;
   const P d=g.ameaca.p-g.p;
   if(d.len()>2.)c.move=d;
   c.net=true;c.pull=true;
  }else{
   const P d=g.posColetor-g.p;
   if(d.len()>1.3)c.move=d;
  }
  frame(c);assert(Game::valid(g.p,g.floor));assert(Game::valid(g.posColetor,2));
 }
 assert(timeout>0&&viuRespawn&&g.kills>killsAntes);
 assert(g.extracao.confirmado&&g.extracao.coletor==ColetorEstado::Confirmado&&!g.extracao.trabalhando());
 assert(!g.extracao.entregue&&g.estoque.tentaculos==0&&g.ameaca.hp==0);
 (void)viuAtaque; // Proteger cedo pode evitar que o respawn termine a preparação.
}
void rotaNova(int fps,bool H){
 // Percurso real H: mesmos comandos da UI, sem teleportar personagem nem golpear estado diretamente.
 Game g;g.startRoute(H,true);
 const int sub=int(std::ceil(90./fps));const double step=1./(fps*sub);
 auto frame=[&](Input c){
  for(int k=0;k<sub;k++){g.tick(step,c);c.use=c.roll=c.net=c.pull=false;assert(Game::valid(g.p,g.floor));}
  assert(g.hp>0);
 };
 auto go=[&](P target){int t=fps*35;while((g.p-target).len()>.17){assert(--t);frame({target-g.p,false,true,false,true,true});}};
 auto use=[&](Action a){assert(g.action()==a);frame(usar());while(g.travel>0)frame({});};
 go(west);use(Action::Locked);go({8,7});
 int t=fps*40;
 while(H&&g.enemies[0].hp>0){
  assert(--t);const auto& e=g.enemies[0];const P v=g.p-e.p;Input c=atacar();
  if(g.phase==Phase::Tell&&g.signal()-e.wind>=.25&&g.lineThreat(g.p)){
   P side{-g.lockedFacing.y,g.lockedFacing.x};if(!Game::valid(g.p+side*.6,0))side=side*-1;c.move=side;
  }else if((g.phase==Phase::Approach||g.phase==Phase::Recover)&&v.len()>2.)c.move=v*-1;
  frame(c);
 }
 go({41,7});go(east);use(Action::Up);go({41,23});go({23.5,23});go(coil);use(Action::Take);use(Action::Jump);
 go({7,7});go(west);use(Action::Up);go({8,21});
 for(int n=0;n<fps*7;++n)frame({{},false,true,false,true,true});
 assert(g.extracao.aberta()&&g.enemies.back().hp<=0&&g.extracao.podeDespachar());
 go(g.postoColetor);use(Action::Dispatch);proteger(g,fps);
 go(seal);use(Action::Close);
 assert(g.won&&g.extracao.entregue&&g.estoque.tentaculos==1);
 g.fecharExtracao();g.tick(step,usar());assert(g.estoque.tentaculos==1);
 g.startRoute(true,true);assert(g.estoque.tentaculos==1&&!g.extracao.confirmado&&!g.extracao.entregue);
 std::cout<<fps<<" FPS "<<(H?"H":"A")<<": rota real -> chefe -> NPC -> defesa -> tentáculo entregue uma vez OK\n";
}
}
int main(){
 postoSemConflito();
 casos();
 for(int fps:{24,60,144})rotaNova(fps,true);
 rotaNova(60,false);
 // Confirmação antes do fim automático é reconciliada exatamente uma vez.
 Game timeout;chefeFixture(timeout);despachar(timeout);proteger(timeout,60);
 passos(timeout,45);assert(timeout.won&&timeout.estoque.tentaculos==1&&timeout.extracao.entregue);
 timeout.fecharExtracao();assert(timeout.estoque.tentaculos==1);
 Game abandonado;chefeFixture(abandonado);despachar(abandonado);proteger(abandonado,60);
 abandonado.startRoute(true,true);assert(abandonado.estoque.tentaculos==0&&!abandonado.extracao.confirmado);
 std::cout<<"Timeout confirmado entrega; reinício experimental sem retorno não credita OK\n";
 // Identidade da entrega por ocorrência e nova execução; teste de domínio local.
 EstoqueLocalGuilda saldo;
 ExtracaoCais x;x.abrir();assert(x.despachar());x.chegar();x.coletar(x.config.coleta);
 assert(x.confirmado&&saldo.tentaculos==0&&x.fechar(saldo)&&saldo.tentaculos==1&&!x.fechar(saldo));
 x=ExtracaoCais{};x.abrir();assert(x.despachar());x.chegar();x.coletar(x.config.coleta);
 assert(x.fechar(saldo)&&saldo.tentaculos==2);
 std::cout<<"Entrega tipada por execução; saldo local preservado apenas em sessão OK\n";
}
