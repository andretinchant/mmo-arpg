// Volta à luta depois de cair a conexão (issue #50). Sem argumentos, roda os testes. Com "tabela", mede o custo de ficar fora.
#define _GLIBCXX_ASSERTIONS // acesso fora dos limites aborta o teste
#include "../Source/CaisAmbar/Rede.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace Rede;

namespace {
struct Sorte {uint32_t s;uint32_t operator()(){s=s*1664525u+1013904223u;return s>>16;}};
struct Rota {int atraso=0,variacao=0,perda=0;}; // tiques, tiques e por cento

// Uma conexão. Trocar de conexão não apaga o que a anterior já tinha posto no caminho.
struct Ligacao {
 Conexao quem;Cliente cliente;bool aberta=true;
 std::multimap<uint32_t,Pacote> sobe;std::multimap<uint32_t,Retrato> desce;
 Ligacao(Conexao q,uint32_t luta,int tela):quem(q),cliente(luta,tela,q.sessao){}
};
struct Mundo {
 Servidor s;Sorte sorte;Rota rota;uint32_t agora=0;
 std::vector<std::unique_ptr<Ligacao>> ligacoes;
 Mundo(Rota r,uint32_t semente):sorte{semente},rota(r){}
 Ligacao& liga(uint32_t personagem){
  const Conexao quem=s.entra(personagem).value();
  // A luta vem da autoridade: o cliente novo não sabe, e não escolhe, onde o personagem está.
  const Retrato r=s.retrato(quem).value();
  ligacoes.push_back(std::make_unique<Ligacao>(quem,r.instancia,rota.variacao?rota.variacao+1:0));
  envia(*ligacoes.back());
  return *ligacoes.back();
 }
 bool passa(){return int(sorte()%100)>=rota.perda;}
 uint32_t chega(){return agora+uint32_t(rota.atraso)+(rota.variacao?sorte()%uint32_t(rota.variacao+1):0u);}
 void envia(Ligacao& l){if(auto r=s.retrato(l.quem);r&&passa())l.desce.emplace(chega(),*r);}
 template<class F> void tique(F decide){
  for(auto& l:ligacoes){
   if(l->aberta){
    while(!l->desce.empty()&&l->desce.begin()->first<=agora){l->cliente.recebe(l->desce.begin()->second);l->desce.erase(l->desce.begin());}
    l->cliente.atualizaTela();
    const Pacote p=l->cliente.comanda(decide(*l));
    if(passa())l->sobe.emplace(chega(),p);
   }
   while(!l->sobe.empty()&&l->sobe.begin()->first<=agora){s.recebe(l->quem,l->sobe.begin()->second);l->sobe.erase(l->sobe.begin());}
  }
  s.avanca();++agora;
  for(auto& l:ligacoes)if(l->aberta)envia(*l);
 }
};
const Heroi& heroi(const Mundo& m,uint32_t luta,uint32_t c){const auto* i=m.s.instancia(luta);return i->estado().herois[size_t(i->vaga(c))];}
Comando anda(double x,double y){Comando c;c.mover={x,y};return c;}
// Vai e volta longe do inimigo, para a luta durar.
Comando ronda(uint32_t t){return anda(t/15%2?1:-1,-.4);}

// Queda em instantes diferentes da luta, com a rede boa e ruim: o herói obedece logo e as duas pontas concordam.
void volta(){
 int quedas=0,mortos=0;uint32_t pior=0;
 for(Rota r:{Rota{0,0,0},Rota{4,0,0},Rota{6,3,0},Rota{6,3,20}})for(uint32_t cai=1;cai<=600;cai+=23)for(int fora:{0,1,30,150}){
  Mundo m(r,cai*7+uint32_t(fora));const uint32_t luta=m.s.cria(1,{1,2});
  m.liga(1);m.liga(2);
  for(uint32_t t=0;t<cai;t++)m.tique([&](Ligacao&){return ronda(t);});
  m.ligacoes[0]->aberta=false;
  for(int t=0;t<fora;t++)m.tique([&](Ligacao&){return ronda(uint32_t(t));});
  if(m.s.instancia(luta)->estado().encerrada())continue;
  Ligacao& nova=m.liga(1);
  if(!heroi(m,luta,1).vivo()){++mortos;continue;}
  // Anda contra a parede do lado mais longe: dá para ver de quem é o comando.
  const double x0=heroi(m,luta,1).p.x,dir=x0<8?1:-1;uint32_t t=0;
  while((heroi(m,luta,1).p.x-x0)*dir<.3&&t<200&&heroi(m,luta,1).vivo()&&!m.s.instancia(luta)->estado().encerrada()){m.tique([&](Ligacao& l){return &l==&nova?anda(dir,0):ronda(t);});++t;}
  if(!heroi(m,luta,1).vivo()||m.s.instancia(luta)->estado().encerrada()){++mortos;continue;}
  pior=std::max(pior,t);assert(t<=uint32_t(2*(r.atraso+r.variacao)+(r.perda?40:12))); // ida e volta, mais o passo de 0,3 m e uma pausa de impacto
  m.rota.perda=0;
  // Parado, só um golpe recém-sofrido separa as duas pontas, e por no máximo uma viagem.
  bool concordam=false;
  for(int k=0;k<80&&!concordam;k++){
   m.tique([&](Ligacao&){return Comando{};});
   const Heroi &c=nova.cliente.heroi(),&h=heroi(m,luta,1);
   concordam=k>=40&&(c.p-h.p).len()<1e-9&&c.hp==h.hp;
  }
  assert(concordam);
  assert(m.s.instancia(luta)->estado().herois.size()==2&&m.s.retrato(m.ligacoes[1]->quem)->outros.size()==1); // uma presença só
  ++quedas;
 }
 assert(quedas>200&&mortos>0);
 std::printf("Volta: %d quedas retomadas, no maximo %u tiques ate andar; %d ja sem vida ou luta\n",quedas,pior,mortos);
}

// A conexão antiga continua mandando: nada dela vale, nem o que já estava na fila.
void sessaoAntiga(){
 Servidor s;const uint32_t luta=s.cria(1,{1});const auto& h=s.instancia(luta)->estado().herois[0];
 const auto pacote=[&](uint32_t seq,int n,P mover){Pacote p;p.instancia=luta;for(int i=0;i<n;i++){Comando c;c.seq=seq+uint32_t(i);c.mover=mover;p.comandos.push_back(c);}return p;};
 const Conexao a=s.entra(1).value();assert(s.recebe(a,pacote(1,10,{1,0})));s.avanca();
 const Retrato velho=s.retrato(a).value();
 const P antes=h.p;
 const Conexao b=s.entra(1).value();assert(b.sessao!=a.sessao&&s.atual(b)&&!s.atual(a));
 // O pacote não tem onde declarar uma sessão: quem diz de quem ele é são os parâmetros de quem integra.
 for(int t=0;t<30;t++){
  for(Conexao c:{a,Conexao{1},Conexao{1,b.sessao+1}})assert(!s.recebe(c,pacote(20+uint32_t(t),5,{1,0}))&&!s.retrato(c));
  s.avanca();
 }
 assert(h.p.x==antes.x&&h.p.y==antes.y);
 // Um retrato feito para a conexão anterior, entregue por engano à nova, não mexe na contagem dela.
 for(int t=0;t<40;t++){assert(s.recebe(b,pacote(2+uint32_t(t),1,{})));s.avanca();}
 const Conexao c=s.entra(1).value();Cliente k(luta,0,c.sessao);
 k.recebe(velho);assert(k.comanda({}).comandos.empty());
 k.recebe(s.retrato(c).value());k.recebe(velho);
 const P p0=h.p;assert(s.recebe(c,k.comanda(anda(1,0))));s.avanca();assert(h.p.x>p0.x);
 // A entrada de um não derruba a sessão do outro nem move a luta vizinha.
 const uint32_t vizinha=s.cria(1,{2});const Conexao d=s.entra(2).value();s.entra(1);
 Pacote p=pacote(1,1,{-1,0});p.instancia=vizinha;assert(s.recebe(d,p)&&s.atual(d));
 // Nem descarta o que um parceiro da mesma luta já tinha mandado.
 const uint32_t dupla=s.cria(1,{5,6});const auto& par=s.instancia(dupla)->estado().herois[1];const double x=par.p.x;
 p=pacote(1,5,{1,0});p.instancia=dupla;assert(s.recebe(6,p));s.entra(5);
 for(int t=0;t<5;t++)s.avanca();
 assert(std::abs(par.p.x-x-5*5.7*Dt)<1e-9);
 // Sem luta, entrar funciona e não cria nada.
 const Conexao fora=s.entra(77).value();assert(!s.retrato(fora)&&s.pendentes(fora).empty());
 std::puts("Sessao antiga: recusada em comando e consulta, e a fila dela descartada");
}

// O cliente novo que ainda não recebeu nada não inventa comandos.
void semRetrato(){
 Cliente k(9,0,3);
 for(int i=0;i<50;i++){const Pacote p=k.comanda(anda(1,0));assert(p.comandos.empty()&&p.instancia==9);}
 Servidor s;const uint32_t luta=s.cria(1,{1});const Conexao q=s.entra(1).value();Cliente j(luta,0,q.sessao);
 j.recebe(s.retrato(q).value());assert(j.comanda({}).comandos.back().seq==1);
 std::puts("Sem retrato: nenhum comando enviado");
}

// Joga até o fim. Quem está parado perde; quem bate na abertura depois de sair da marca ganha.
Comando joga(const Retrato& r,const Heroi& eu){
 Comando c;const P v=eu.p-r.inimigo;
 if(r.preparo>0){if(r.varre){if(v.len()<3.9)c.mover=v;}else if((eu.p-r.mira).len()<2.1){const P m=r.mira-r.inimigo;c.mover={-m.y,m.x};}}
 else if(r.abertura>0){c.atacar=true;if(v.len()>2)c.mover=v*-1;}
 else if(r.recarga<=0&&v.len()>2)c.mover=v*-1;
 return c;
}
void desfecho(){
 Servidor s;const uint32_t g=s.cria(1,{1,2}),outra=s.cria(1,{3}),larga=s.cria(1,{4});
 const Conexao um=s.entra(1).value();Cliente k(g,0,um.sessao);
 // O 2 caiu antes do fim e não volta a tempo. O 3 fica parado e perde.
 for(int t=0;t<60*120&&!(s.instancia(g)->estado().encerrada()&&s.instancia(outra)->estado().encerrada());t++){
  k.recebe(s.retrato(um).value());k.atualizaTela();s.recebe(um,k.comanda(joga(k.visto(),k.heroi())));s.avanca();
 }
 assert(s.instancia(g)->estado().venceu&&s.instancia(outra)->estado().perdida());
 assert(s.pendentes(um).empty()); // antes de encerrar não há desfecho
 s.encerra(g);s.encerra(g);s.encerra(outra);
 // Resposta perdida: perguntar de novo, mesmo por outra conexão, devolve o mesmo e único desfecho.
 int efeitos=0;std::map<uint32_t,Conexao> agora;
 for(int vez=0;vez<3;vez++){
  for(uint32_t c:{1u,2u}){const Conexao q=s.entra(c).value();agora.insert_or_assign(c,q);const auto d=s.pendentes(q);assert(d.size()==1&&d[0].instancia==g&&d[0].venceu);}
  assert(!s.confirma(agora.at(1),outra)&&!s.confirma(3,g)&&!s.confirma(99,g)); // de outra luta ou de fora
 }
 // A confirmação atrasada da conexão anterior não gasta o que a nova ainda precisa receber.
 for(Conexao velha:{um,Conexao{1},Conexao{1,agora.at(1).sessao-1},Conexao{1,agora.at(1).sessao+1}})assert(!s.confirma(velha,g)&&s.pendentes(velha).empty());
 assert(s.pendentes(agora.at(1)).size()==1);
 for(int vez=0;vez<5;vez++)for(uint32_t c:{1u,2u})efeitos+=s.confirma(agora.at(c),g);
 assert(efeitos==2&&s.pendentes(agora.at(1)).empty()&&s.pendentes(agora.at(2)).empty());
 assert(s.pendentes(3).size()==1&&!s.pendentes(3)[0].venceu);
 // Luta interrompida sem fim: ninguém ganhou nem perdeu.
 assert(!s.instancia(larga)||!s.instancia(larga)->estado().venceu);
 Servidor q;const uint32_t meio=q.cria(1,{1});q.avanca();q.encerra(meio);assert(q.pendentes(1).empty()&&!q.confirma(1,meio));
 // Livre para outra luta, com o desfecho anterior ainda por confirmar.
 const uint32_t nova=s.cria(2,{3});assert(nova&&s.pendentes(3).size()==1&&s.confirma(3,outra)&&s.instancia(nova));
 std::puts("Desfecho: um por integrante, repetivel ate confirmar, e sem vazar entre lutas");
}

// Quanto tempo o herói parado aguenta. Ajuda a decidir o que fazer com quem caiu; não decide.
void tabela(){
 std::puts("ritmo | sozinho, cai no inicio | em dupla, o outro fica perto do inimigo e joga bem");
 for(int ritmo=1;ritmo<=3;ritmo++){
  Servidor s;const uint32_t so=s.cria(ritmo,{1}),d=s.cria(ritmo,{2,3});Cliente k(d,0);int fim=0;
  for(int t=1;t<60*120&&!(s.instancia(so)->estado().encerrada()&&s.instancia(d)->estado().encerrada());t++){
   k.recebe(s.retrato(3).value());k.atualizaTela();s.recebe(3,k.comanda(joga(k.visto(),k.heroi())));s.avanca();
   if(!fim&&s.instancia(so)->estado().encerrada())fim=t;
  }
  const Luta& l=s.instancia(d)->estado();
  std::printf("%5d | perde em %4.1f s         | %s, com %d de vida em quem caiu\n",ritmo,fim/60.,l.venceu?"vencem":"perdem",l.herois[0].hp);
 }
}
}

int main(int n,char** a){
 if(n>1&&!std::strcmp(a[1],"tabela")){tabela();return 0;}
 volta();sessaoAntiga();semRetrato();desfecho();
}
