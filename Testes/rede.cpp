// Base online do duelo (issue #26). Sem argumentos, roda os testes. Com "tabela", mede a folga de reação.
#define _GLIBCXX_ASSERTIONS // acesso fora dos limites aborta o teste
#include "../Source/CaisAmbar/Rede.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
using namespace Rede;

namespace {
struct Sorte {
 uint32_t s;
 uint32_t operator()(){s=s*1664525u+1013904223u;return s>>16;}
 double fracao(){return (*this)()/65536.;}
};
struct Rota {int ida=0,volta=0,variacao=0;double perda=0;}; // tiques de 1/60 s e proporção de 0 a 1

// Entrega com atraso, variação e perda. A ordem de chegada pode mudar.
template<class T> struct Fio {
 std::multimap<uint32_t,T> voo;
 void envia(uint32_t agora,int atraso,const Rota& r,Sorte& s,const T& x){
  if(s.fracao()<r.perda)return;
  voo.emplace(agora+uint32_t(atraso)+(r.variacao?s()%uint32_t(r.variacao+1):0u),x);
 }
 template<class F> void entrega(uint32_t agora,F f){
  while(!voo.empty()&&voo.begin()->first<=agora){f(voo.begin()->second);voo.erase(voo.begin());}
 }
};

bool cabe(P p,P d){return Porto::Game::valid(p+d.unit()*.6,Andar);}
P desliza(P p,P d){if(cabe(p,d))return d;P l{-d.y,d.x};return cabe(p,l)?l:l*-1;}

// Jogador que só usa o que está na própria tela e demora "reacao" segundos para notar o sinal.
struct Robo {
 double reacao=.25;int lado=1;
 Comando decide(const Retrato& r,const Heroi& eu)const{
  Comando c;
  const P v=eu.p-r.inimigo;
  if(r.preparo>0){
   if(r.sinal-r.preparo<reacao)return c;
   if(r.varre){if(v.len()<3.9)c.mover=desliza(eu.p,v);}
   else if((eu.p-r.mira).len()<2.1){const P m=r.mira-r.inimigo;P l=P{-m.y,m.x}*lado;c.mover=cabe(eu.p,l)?l:l*-1;}
  }else if(r.abertura>0){c.atacar=true;if(v.len()>2)c.mover=v*-1;}
  else if(r.recarga<=0&&v.len()>2)c.mover=v*-1;
  return c;
 }
};

struct Ponta {uint32_t personagem;Cliente cliente;Fio<Pacote> sobe;Fio<Retrato> desce;};
struct Partida {
 Servidor servidor;uint32_t id=0;Sorte sorte;Rota rota;
 std::vector<std::unique_ptr<Ponta>> pontas;
 Partida(int ritmo,std::vector<uint32_t> personagens,Rota r,bool folga,uint32_t semente):sorte{semente},rota(r){
  id=servidor.cria(ritmo,personagens,folga);assert(id);
  // Sem variação nem atraso a tela mostra o retrato mais novo.
  for(uint32_t c:personagens)pontas.push_back(std::make_unique<Ponta>(Ponta{c,Cliente(id,r.variacao?r.variacao+1:0),{},{}}));
  for(auto& p:pontas){p->cliente.recebe(servidor.retrato(p->personagem).value());p->cliente.atualizaTela();}
 }
 const Instancia& luta()const{return *servidor.instancia(id);}
 template<class F> void tique(F decide){
  const uint32_t agora=luta().agora();
  for(auto& p:pontas){
   p->desce.entrega(agora,[&](const Retrato& r){p->cliente.recebe(r);});
   p->cliente.atualizaTela();
   p->sobe.envia(agora,rota.ida,rota,sorte,p->cliente.comanda(decide(*p)));
  }
  for(auto& p:pontas)p->sobe.entrega(agora,[&](const Pacote& x){servidor.recebe(p->personagem,x);});
  servidor.avanca();
  for(auto& p:pontas)p->desce.envia(luta().agora(),rota.volta,rota,sorte,servidor.retrato(p->personagem).value());
 }
};

bool em(P a,P b){return a.x==b.x&&a.y==b.y;}
// Todo o estado que o duelo de Porto.h lê ou mostra. Ficam de fora kills e stun, que ele grava e não usa,
// e os campos do percurso (travel, pullCD, wave, module, drop, dest), parados durante o duelo.
bool igual(const Porto::Game& g,const Luta& l){
 const Heroi& h=l.herois[0];const auto& e=g.enemies[0];
 return em(g.p,h.p)&&em(g.dir,h.dir)&&em(g.dashDir,h.dashDir)&&g.tier==l.ritmo&&g.sweep==l.varre&&g.hp==h.hp&&g.swing==h.swing&&g.dash==h.dash
  &&g.rollCD==h.rollCD&&g.netCD==h.netCD&&g.inv==h.inv&&g.hurt==h.hurt&&g.freeze==h.freeze&&g.timer==l.tempo
  &&g.opening==l.abertura&&g.shield==l.escudo&&g.attempts==l.golpes&&g.avoided==l.evitados&&g.blocks==l.bloqueios&&g.won==l.venceu
  &&em(e.p,l.e.p)&&em(e.aim,l.e.aim)&&e.hp==l.e.hp&&e.wind==l.e.wind&&e.cool==l.e.cool&&e.net==l.e.net&&e.hit==l.e.hit;
}
Comando aleatorio(Sorte& s,Comando c,uint32_t n,P v){
 if(n%12==0){
  const P opcoes[]={{},v,v*-1,{-v.y,v.x},{1,0},{-1,1}};
  c.mover=opcoes[s()%6];c.atacar=s()%3!=0;
 }
 c.esquivar=s()%90==0;c.rede=s()%200==0;
 return c;
}

// Um jogador, sem atraso: cada estado é igual ao de Porto.h, nas duas formas de decidir o golpe.
void igualAoDueloLocal(){
 int estados=0,vitorias=0,derrotas=0;
 for(int n=0;n<240;n++){
  Sorte s{2061u+uint32_t(n)};
  Porto::Game g;g.start(n%3+1);
  Partida a(n%3+1,{7},{},n%2==0,1);
  Comando c;
  for(uint32_t t=0;t<4000&&!g.won&&g.hp>0;t++){
   if(n%4<2)c=aleatorio(s,c,t,g.p-g.enemies[0].p);
   else c=Robo{.3,1}.decide(a.servidor.retrato(7).value(),a.luta().estado().herois[0]);
   g.tick(Dt,{c.mover,false,c.atacar,c.esquivar,c.rede,false});
   a.tique([&](Ponta&){return c;});
   assert(igual(g,a.luta().estado()));++estados;
  }
  g.won?++vitorias:++derrotas;
  assert(a.luta().estado().encerrada()==(g.won||g.hp<=0));
 }
 assert(vitorias>50&&derrotas>50);
 std::printf("Igual a Porto.h: %d estados, %d vitorias, %d derrotas\n",estados,vitorias,derrotas);
}

// Andar e esquivar longe do inimigo nunca é corrigido, com qualquer atraso e variação, enquanto não há perda além da redundância.
void previsao(){
 for(Rota r:{Rota{0,0,0,0},Rota{3,3,0,0},Rota{6,6,2,0},Rota{9,9,3,.05}}){
  Partida a(1,{7},r,true,99);Sorte s{5};Comando c;
  // O herói se afasta antes do primeiro golpe: só o movimento está em jogo.
  for(uint32_t t=0;t<60;t++)a.tique([&](Ponta&){if(t%10==0)c.mover={double(s()%3)-1,-1};c.esquivar=t%40==0;return c;});
  for(int t=0;t<20;t++)a.tique([&](Ponta&){return Comando{};});
  const auto& k=a.pontas[0]->cliente;
  assert(a.luta().estado().golpes==0&&k.heroi().p.y<12);
  assert(k.correcoes==0);
  // Parado, cliente e autoridade têm que concordar.
  assert((k.heroi().p-a.luta().estado().herois[0].p).len()<1e-9);
 }
 // Perda pesada: pode corrigir, mas volta a concordar.
 Partida a(1,{7},{6,6,2,.45},true,4);Sorte s{8};Comando c;
 for(uint32_t t=0;t<400&&!a.luta().estado().encerrada();t++)a.tique([&](Ponta&){return c=aleatorio(s,c,t,{1,0});});
 a.rota.perda=0;
 for(int t=0;t<60&&!a.luta().estado().encerrada();t++)a.tique([&](Ponta&){return Comando{};});
 if(!a.luta().estado().encerrada())assert((a.pontas[0]->cliente.heroi().p-a.luta().estado().herois[0].p).len()<1e-9);
 std::puts("Previsao: movimento livre sem correcao, e acordo depois de perda");
}

// O que um cliente adulterado consegue pedir.
void abuso(){
 Servidor s;const uint32_t id=s.cria(1,{1});const auto& a=*s.instancia(id);
 auto pacote=[&](uint32_t seq,int n,P m,uint32_t visto=0){Pacote p;p.instancia=id;for(int i=0;i<n;i++){Comando c;c.seq=seq+uint32_t(i);c.mover=m;c.visto=visto;p.comandos.push_back(c);}return p;};
 // Vetor enorme não anda mais rápido.
 const P antes=a.estado().herois[0].p;
 assert(s.recebe(1,pacote(1,1,{1e9,0})));s.avanca();
 assert(std::abs((a.estado().herois[0].p-antes).len()-5.7*Dt)<1e-9);
 // Enviar muitos comandos por tique não acelera o relógio.
 const P p0=a.estado().herois[0].p;uint32_t seq=2;const int tiques=20; // curto, para a parede não esconder o excesso
 for(int t=0;t<tiques;t++){s.recebe(1,pacote(seq,10,{0,-1}));seq+=10;s.avanca();}
 const double andou=(a.estado().herois[0].p-p0).len();
 assert(andou<=5.7*Dt*(tiques+2*Espera)+1e-9);
 // Conteúdo inválido é recusado inteiro.
 const double nan=std::numeric_limits<double>::quiet_NaN();
 assert(!s.recebe(1,pacote(seq,1,{nan,0})));
 assert(!s.recebe(1,pacote(seq,1,{0,0},a.agora()+1)));      // diz ter visto o futuro
 assert(!s.recebe(1,pacote(seq,Redundancia+1,{0,1})));
 // Parar de responder depois de esquivar não guarda a invulnerabilidade.
 Servidor q;const uint32_t j=q.cria(1,{1});Pacote e;e.instancia=j;Comando c;c.seq=1;c.mover={1,0};c.esquivar=true;e.comandos={c};
 q.recebe(1,e);q.avanca();assert(q.instancia(j)->estado().herois[0].inv>0);
 for(int t=0;t<30;t++)q.avanca();
 assert(q.instancia(j)->estado().herois[0].inv==0);
 // E a autoridade não espera para sempre a tela de quem sumiu: parado, ele é atingido.
 for(int t=0;t<60*40&&!q.instancia(j)->estado().encerrada();t++)q.avanca();
 assert(q.instancia(j)->estado().perdida());
 std::puts("Abuso: velocidade, excesso, conteudo invalido e queda de conexao contidos");
}

// Todos os campos de Luta, do inimigo (menos floor, full e stun, que o duelo não muda) e de cada herói.
bool mesmo(const Instancia& a,const Instancia& b){
 const Luta &x=a.estado(),&y=b.estado();
 if(a.agora()!=b.agora()||x.ritmo!=y.ritmo||x.alvo!=y.alvo||x.golpes!=y.golpes||x.evitados!=y.evitados||x.bloqueios!=y.bloqueios
  ||x.abertura!=y.abertura||x.escudo!=y.escudo||x.pausa!=y.pausa||x.tempo!=y.tempo||x.varre!=y.varre||x.venceu!=y.venceu
  ||!em(x.e.p,y.e.p)||!em(x.e.aim,y.e.aim)||x.e.hp!=y.e.hp||x.e.wind!=y.e.wind||x.e.cool!=y.e.cool||x.e.net!=y.e.net||x.e.hit!=y.e.hit
  ||x.herois.size()!=y.herois.size())return false;
 for(size_t i=0;i<x.herois.size();i++){
  const Heroi &h=x.herois[i],&k=y.herois[i];
  if(!em(h.p,k.p)||!em(h.dir,k.dir)||!em(h.dashDir,k.dashDir)||!em(h.distancia,k.distancia)||h.hp!=k.hp||h.recebidos!=k.recebidos
   ||h.swing!=k.swing||h.dash!=k.dash||h.rollCD!=k.rollCD||h.netCD!=k.netCD||h.inv!=k.inv||h.hurt!=k.hurt||h.freeze!=k.freeze)return false;
 }
 return true;
}
void instancias(){
 Servidor s;
 assert(!s.cria(1,{}));assert(!s.cria(1,{1,2,3,4,5}));assert(!s.cria(1,{1,1}));assert(!s.cria(4,{1}));
 const uint32_t g1=s.cria(2,{1,2,3,4}),g2=s.cria(2,{5});
 assert(g1&&g2&&g1!=g2);
 assert(!s.cria(1,{5}));assert(!s.cria(1,{6,2}));   // ninguém fica em duas lutas
 // Referência: o mesmo solo sem vizinhos e sem intrusos.
 Servidor r;const uint32_t ref=r.cria(2,{5});
 uint32_t seq=0;int recusados=0;
 for(int t=0;t<900;t++){
  Comando c;c.seq=++seq;c.mover={t%80<40?1.:-1.,0};c.atacar=t%50==0;
  Pacote p;p.comandos={c};
  p.instancia=g2;assert(s.recebe(5,p));
  recusados+=!s.recebe(1,p)+!s.recebe(99,p);          // de outra luta e de fora
  p.instancia=g1;recusados+=!s.recebe(5,p);for(uint32_t k:{1u,2u,3u,4u})assert(s.recebe(k,p));
  p.instancia=ref;r.recebe(5,p);
  s.avanca();r.avanca();
  assert(mesmo(*s.instancia(g2),*r.instancia(ref)));
 }
 assert(recusados==2700);
 // Um retrato de outra luta não entra no cliente.
 Cliente k(g2,0);k.recebe(s.retrato(1).value());k.atualizaTela();assert(k.visto().tique==0);
 // Nem quem está em outra luta, nem quem não existe, recebe o estado desta.
 assert(!s.instancia(g1)->retrato(5)&&!s.instancia(g2)->retrato(1)&&!s.instancia(g1)->retrato(99)&&!s.retrato(99));
 assert(s.retrato(5)->instancia==g2&&s.retrato(5)->outros.empty());
 assert(s.retrato(1)->instancia==g1&&s.retrato(1)->outros.size()==3);
 s.encerra(g1);assert(!s.instancia(g1)&&!s.retrato(1));assert(s.cria(1,{1,2}));
 std::puts("Instancias: limite de quatro, vinculo unico e isolamento");
}

// Risco conhecido da folga, apontado na revisão: o cliente diz que ainda não viu nada e só esquiva depois do impacto.
// O teste registra o comportamento de hoje e o seu limite. Não aprova a regra: a decisão fica para a #27.
struct Fraude {int hp;uint32_t impacto,abertura;};
Fraude esquivaTardia(bool folga){
 Servidor s;const uint32_t id=s.cria(1,{1},folga);const auto& a=*s.instancia(id);const Luta& l=a.estado();
 Fraude f{100,0,0};uint32_t seq=0;
 for(int t=0;t<600&&!f.abertura&&l.herois[0].hp==100;t++){
  Comando c;c.seq=++seq;c.visto=0;c.mover={1,0};
  if(!f.impacto)c.mover={}; else c.esquivar=true;
  Pacote p;p.instancia=id;p.comandos={c};assert(s.recebe(1,p));
  const double antes=l.e.wind;
  s.avanca();
  if(!f.impacto&&antes>0&&l.e.wind==0)f.impacto=a.agora();
  if(l.abertura>0)f.abertura=a.agora();
 }
 f.hp=l.herois[0].hp;
 return f;
}
void riscoDaFolga(){
 const Fraude direto=esquivaTardia(false),comFolga=esquivaTardia(true);
 assert(direto.impacto&&direto.hp==75&&!direto.abertura);
 assert(comFolga.impacto==direto.impacto&&comFolga.hp==100&&comFolga.abertura==comFolga.impacto+uint32_t(FolgaMaxima));
 std::printf("Risco da folga: esquiva depois do impacto (tique %u) passa com folga (abertura no %u) e falha sem ela\n",comFolga.impacto,comFolga.abertura);
}

struct Medida {bool venceu;int recebidos;double tempo;int correcoes;double maior;};
Medida joga(int ritmo,int jogadores,Rota r,bool folga,double reacao,uint32_t semente){
 std::vector<uint32_t> personagens;for(int i=0;i<jogadores;i++)personagens.push_back(uint32_t(i+1));
 Partida a(ritmo,personagens,r,folga,semente);
 while(!a.luta().estado().encerrada()&&a.luta().agora()<60*90)
  a.tique([&](Ponta& p){return Robo{reacao,p.personagem%2?1:-1}.decide(p.cliente.visto(),p.cliente.heroi());});
 Medida m{a.luta().estado().venceu,0,a.luta().estado().tempo,0,0};
 for(auto& h:a.luta().estado().herois)m.recebidos+=h.recebidos;
 for(auto& p:a.pontas){m.correcoes+=p->cliente.correcoes;m.maior=std::max(m.maior,p->cliente.maiorCorrecao);}
 return m;
}
// Maior reação, em ms, com que o robô ainda vence sem levar golpe em todas as sementes.
int limite(int ritmo,Rota r,bool folga,int sementes){
 int ultimo=-1;
 for(int ms=0;ms<1700;ms+=20){
  for(int s=1;s<=sementes;s++){const auto m=joga(ritmo,1,r,folga,ms/1000.,uint32_t(s*7919));if(!m.venceu||m.recebidos)return ultimo;}
  ultimo=ms;
 }
 return ultimo;
}
void combateComAtraso(){
 const Rota brasil{2,2,1,.01},longe{5,5,1,.01};
 for(int ritmo:{1,2,3}){
  const int local=limite(ritmo,{},true,1),direto=limite(ritmo,longe,false,1),comFolga=limite(ritmo,longe,true,1);
  // Decidir pela tela do jogador devolve quase toda a folga que o atraso tira.
  assert(direto<local-100);assert(comFolga>=local-100);
  for(int n:{1,2,3,4}){const auto m=joga(ritmo,n,brasil,true,.25,77);assert(m.venceu);}
 }
 std::puts("Combate: 1 a 4 jogadores vencem com atraso, e a folga compensa a distancia");
}
void tabela(){
 std::puts("Maior reacao (ms) que ainda vence sem dano. Variacao de ate 17 ms por sentido, perda de 2%.");
 std::puts("ida e volta | ritmo 1 direto/folga | ritmo 2 direto/folga | ritmo 3 direto/folga");
 for(int t:{0,1,2,3,4,5,6,8}){
  const Rota r{t,t,t?1:0,t?.02:0.};
  std::printf("%7d ms  |",t*2*1000/60);
  for(int ritmo:{1,2,3})std::printf("  %5d / %5d       |",limite(ritmo,r,false,3),limite(ritmo,r,true,3));
  std::puts("");
 }
 std::puts("Grupo, ritmo 2, reacao de 250 ms, 67 ms de ida e volta: jogadores, venceu, tempo, golpes recebidos, maior correcao (m)");
 for(int n:{1,2,3,4}){const auto m=joga(2,n,{2,2,1,.02},true,.25,3);std::printf("  %d  %s  %.1f s  %d  %.2f\n",n,m.venceu?"sim":"nao",m.tempo,m.recebidos,m.maior);}
}
}
int main(int n,char** a){
 if(n>1&&!std::strcmp(a[1],"tabela")){tabela();return 0;}
 igualAoDueloLocal();previsao();abuso();riscoDaFolga();instancias();combateComAtraso();
}
