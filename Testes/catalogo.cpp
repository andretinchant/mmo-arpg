// As fichas do banco de dados (catalogo/fichas) repetem números do jogo. Aqui cada um é medido jogando as regras de Porto.h.
// Se este teste falhar, o jogo mudou e a ficha não, ou o contrário: a mensagem diz qual ficha abrir.
#include "../Source/CaisAmbar/Porto.h"
#include "../Source/CaisAmbar/Catalogo.h"
#include <cstdio>
#include <functional>
#include <set>
#include <string>
using namespace Porto;

namespace {
int falhas=0;
std::set<std::string> vistos;
void confere(const char* ficha,const char* chave,double menor,double maior,double margem){
 vistos.insert(std::string(ficha)+"/"+chave);
 const auto* n=Catalogo::numero(ficha,chave);
 if(n&&std::abs(n->menor-menor)<=margem&&std::abs(n->maior-maior)<=margem)return;
 ++falhas;
 if(!n)std::printf("catalogo/fichas/%s.json: falta \"%s\"\n",ficha,chave);
 else std::printf("catalogo/fichas/%s.json: \"%s\" diz %g a %g, o jogo faz %g a %g\n",ficha,chave,n->menor,n->maior,menor,maior);
}
void confere(const char* ficha,const char* chave,double medido,double margem=1e-9){confere(ficha,chave,medido,medido,margem);}

constexpr double dt=1./960,Tempo=2*dt; // margem para tempos contados em passos
// Maior valor entre a e b em que "vale" ainda é verdade.
double limite(double a,double b,const std::function<bool(double)>& vale){
 for(int i=0;i<50;i++){const double m=(a+b)/2;(vale(m)?a:b)=m;}
 return a;
}
// O percurso com um só inimigo vivo, parado e sem atacar.
Game palco(int inimigo,P jogador){
 Game g;g.floor=g.enemies[size_t(inimigo)].floor;g.p=jogador;
 for(size_t i=0;i<g.enemies.size();i++){auto& e=g.enemies[i];if(int(i)!=inimigo)e.hp=0;e.cool=1e3;e.net=1e3;}
 return g;
}
// Conta quanto tempo leva até "fim", com o jogo andando em passos curtos.
double cronometro(Game& g,const std::function<bool()>& fim,Input in={}){
 double t=0;while(!fim()&&t<60){g.tick(dt,in);t+=dt;}return t;
}

constexpr int Comum=0,Chefe=6; // posições em Porto::Game::enemies
constexpr P Livre{23.5,5.2};   // ponto do cais com espaço para os lados

void engenheira(){
 Game g=palco(Comum,Livre);confere("engenheira","vida",g.hp);
 const P a=g.p;for(int i=0;i<960;i++)g.tick(dt,{{1,0}});
 confere("engenheira","velocidade",(g.p-a).len(),.01);

 Input bate;bate.attack=true;
 auto dano=[&](int quem,double d){Game h=palco(quem,quem==Chefe?P{8,16}:Livre);auto& e=h.enemies[size_t(quem)];e.p=h.p+P{0,d};h.dir={0,1};const int antes=e.hp;h.tick(dt,bate);return antes-e.hp;};
 confere("martelo","dano",dano(Comum,1));
 confere("martelo","alcance",limite(.5,6,[&](double d){return dano(Comum,d)>0;}),1e-6);
 confere("martelo","alcance-guardiao",limite(.5,6,[&](double d){return dano(Chefe,d)>0;}),1e-6);
 g=palco(Comum,Livre);g.enemies[Comum].hp=0;g.tick(dt,bate);
 confere("martelo","intervalo",cronometro(g,[&]{return g.swing==0;}),Tempo);

 Input rola;rola.roll=true;rola.move={1,0};
 g=palco(Comum,Livre);const P b=g.p;g.tick(dt,rola);
 confere("esquiva","protecao",g.inv);confere("esquiva","recarga",g.rollCD);
 cronometro(g,[&]{return g.dash==0;},{{1,0}});
 confere("esquiva","distancia",(g.p-b).len(),.1); // a ficha arredonda

 Input rede;rede.net=true;
 auto presa=[&](double d){Game h=palco(Comum,{2,5});auto& e=h.enemies[Comum];e.net=0;e.p={2+d,5};h.tick(dt,rede);return e.net;};
 confere("rede-do-drone","alcance",limite(1,12,[&](double d){return presa(d)>1;}),1e-6);
 g=palco(Comum,{2,5});g.enemies[Comum].net=0;g.enemies[Comum].p={6,5};g.tick(dt,rede);
 confere("rede-do-drone","recarga",g.netCD);
 confere("rede-do-drone","duracao",cronometro(g,[&]{return g.enemies[Comum].net==0;}),Tempo);

 Input puxa;puxa.pull=true;
 auto puxada=[&](double d,bool modulo,bool naRede){Game h=palco(Comum,{2,5});h.module=modulo;auto& e=h.enemies[Comum];e.net=naRede?1:0;e.p={2+d,5};const int antes=e.hp;h.tick(dt,puxa);return antes-e.hp;};
 confere("puxao-magnetico","dano",puxada(4,true,true));
 confere("puxao-magnetico","alcance",limite(1,12,[&](double d){return puxada(d,true,true)>0;}),1e-6);
 if(puxada(4,false,true)||puxada(4,true,false)){++falhas;std::puts("puxao-magnetico.json: o texto diz que precisa do indutor e da rede");}
 g=palco(Comum,{2,5});g.module=true;g.tick(dt,puxa);confere("puxao-magnetico","recarga",g.pullCD);
}

void indutorEQueda(){
 Input usa;usa.use=true;
 Game g=palco(Comum,coil);g.floor=1;g.hp=10;g.tick(dt,usa);
 confere("indutor","cura",g.hp);
 if(!g.module){++falhas;std::puts("indutor.json: o módulo não foi pego na passarela");}
 auto queda=[&](double d){Game h=palco(Comum,coil);h.floor=1;h.height=6;h.module=true;auto& e=h.enemies[Comum];e.hp=e.full=500;e.p=coil+P{d,0};h.tick(dt,usa);cronometro(h,[&]{return h.travel==0;});return h;};
 const Game caiu=queda(1);
 confere("ataque-de-queda","dano",500-caiu.enemies[Comum].hp);
 confere("ataque-de-queda","distancia",6-caiu.height);
 confere("ataque-de-queda","area",limite(.5,9,[&](double d){return queda(d).enemies[Comum].hp<500;}),1e-6);
}

void criatura(const char* ficha,int quem,P jogador,P lado){
 auto perto=[&](double d){Game g=palco(quem,jogador);auto& e=g.enemies[size_t(quem)];e.cool=e.net=0;e.p=jogador+lado*d;return g;};
 Game g=perto(1);auto& e=g.enemies[size_t(quem)];
 g.tick(dt,{});confere(ficha,"aviso",e.wind);
 cronometro(g,[&]{return g.hp<100;});confere(ficha,"dano",100-g.hp);
 confere(ficha,"area",limite(.1,6,[&](double d){Game h=perto(1);auto& k=h.enemies[size_t(quem)];h.tick(dt,{});h.p=k.aim-lado*d;k.wind=dt/2;h.tick(dt,{});return h.hp<100;}),1e-6);
 auto anda=[&](double d){Game h=perto(d);const P a=h.enemies[size_t(quem)].p;h.tick(dt,{});return (h.enemies[size_t(quem)].p-a).len()/dt;};
 confere(ficha,"velocidade",anda(4),1e-6);
 // Medido sem paredes: só a decisão de andar interessa, então o inimigo fica no lugar e o jogador se afasta.
 confere(ficha,"percepcao",limite(4,30,[&](double d){Game h=perto(3.5);auto& k=h.enemies[size_t(quem)];h.p=k.p-lado*d;const P a=k.p;h.tick(dt,{});return (k.p-a).len()>0;}),1e-6);
 // O texto diz quem é interrompido.
 Game h=perto(1);h.tick(dt,{});Input bate;bate.attack=true;h.tick(dt,bate);
 if((h.enemies[size_t(quem)].wind==0)!=(quem==Comum)){++falhas;std::printf("%s.json: o texto sobre interromper o golpe não bate com o jogo\n",ficha);}
}
void criaturas(){
 const Game g;if(g.routeTrial){++falhas;std::puts("as fichas descrevem o percurso padrão, mas o encontro H está ligado por padrão");}
 int menor=1000,maior=0,andar[3]{};
 for(const auto& e:g.enemies){++andar[e.floor];if(!e.boss()){menor=std::min(menor,e.hp);maior=std::max(maior,e.hp);}}
 confere("guerreiro-polvo","vida",menor,maior,0);confere("guardiao-da-eclusa","vida",g.enemies[Chefe].hp);
 confere("cais","inimigos",andar[0]);confere("passarela","inimigos",andar[1]);confere("eclusa","inimigos",andar[2]);
 confere("cais-de-ambar","inimigos",double(g.enemies.size()));
 criatura("guerreiro-polvo",Comum,{23.5,5.2},{1,0});
 criatura("guardiao-da-eclusa",Chefe,{8,16},{0,1});
}
void lugares(){
 Input usa;usa.use=true;
 auto viagem=[&](P de,bool modulo){Game g=palco(Comum,de);g.module=modulo;g.tick(dt,usa);const double d=g.duration;cronometro(g,[&]{return g.travel==0;});return std::pair{g,d};};
 const auto [l,tl]=viagem(east,false);const auto [o,to]=viagem(west,true);const auto [semForca,ts]=viagem(west,false);
 confere("elevador-leste","viagem",tl);confere("elevador-oeste","viagem",to);
 confere("cais","altura",Game{}.height);confere("passarela","altura",l.height);confere("eclusa","altura",o.height);
 if(l.floor!=1||o.floor!=2||semForca.floor!=0||ts!=0){++falhas;std::puts("elevadores: o texto das fichas não bate com o percurso");}
}
}
int main(){
 engenheira();indutorEQueda();criaturas();lugares();
 // Número novo em ficha precisa de medida aqui.
 int total=0;
 for(const auto& n:Catalogo::Numeros){++total;if(!vistos.count(std::string(n.ficha)+"/"+std::string(n.chave))){++falhas;std::printf("catalogo/fichas/%s.json: \"%s\" não é medido em Testes/catalogo.cpp\n",std::string(n.ficha).c_str(),std::string(n.chave).c_str());}}
 if(falhas){std::printf("Catalogo: %d diferenca(s)\n",falhas);return 1;}
 std::printf("Catalogo %s: %d numeros iguais aos do jogo\n",std::string(Catalogo::Versao).c_str(),total);
}
