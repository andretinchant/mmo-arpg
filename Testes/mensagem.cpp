// Mensagens da luta em bytes (issue #57): ida e volta exata, recusa do que não está inteiro e a mesma luta com e sem elas.
#define _GLIBCXX_ASSERTIONS
#include "../Source/CaisAmbar/Mensagem.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Mensagem;

namespace {
struct Sorte {
 uint32_t s;
 uint32_t operator()(){s=s*1664525u+1013904223u;return s>>16;}
 uint32_t u32(){const uint32_t a=(*this)();return a<<16|(*this)();}
 double real(){for(;;){const uint64_t a=u32();const double d=std::bit_cast<double>(a<<32|u32());if(std::isfinite(d))return d;}}
 P ponto(){const double x=real();return {x,real()};}
 bool sim(){return (*this)()&1;}
};
// Igualdade bit a bit, para -0 e 0 não passarem por iguais.
bool igual(double a,double b){return std::bit_cast<uint64_t>(a)==std::bit_cast<uint64_t>(b);}
bool igual(P a,P b){return igual(a.x,b.x)&&igual(a.y,b.y);}
bool igual(const Comando& a,const Comando& b){return a.seq==b.seq&&a.visto==b.visto&&igual(a.mover,b.mover)&&a.atacar==b.atacar&&a.esquivar==b.esquivar&&a.rede==b.rede;}
bool igual(const Pacote& a,const Pacote& b){
 if(a.instancia!=b.instancia||a.comandos.size()!=b.comandos.size())return false;
 for(size_t i=0;i<a.comandos.size();i++)if(!igual(a.comandos[i],b.comandos[i]))return false;
 return true;
}
bool igual(const Heroi& a,const Heroi& b){
 return igual(a.p,b.p)&&igual(a.dir,b.dir)&&igual(a.dashDir,b.dashDir)&&igual(a.distancia,b.distancia)&&a.hp==b.hp&&a.recebidos==b.recebidos
  &&igual(a.swing,b.swing)&&igual(a.dash,b.dash)&&igual(a.rollCD,b.rollCD)&&igual(a.netCD,b.netCD)&&igual(a.inv,b.inv)&&igual(a.hurt,b.hurt)&&igual(a.freeze,b.freeze);
}
bool igual(const Retrato& a,const Retrato& b){
 if(a.outros.size()!=b.outros.size())return false;
 for(size_t i=0;i<a.outros.size();i++){const Outro &x=a.outros[i],&y=b.outros[i];if(!igual(x.p,y.p)||!igual(x.dir,y.dir)||x.hp!=y.hp||!igual(x.swing,y.swing)||!igual(x.dash,y.dash))return false;}
 return a.sessao==b.sessao&&a.instancia==b.instancia&&a.tique==b.tique&&a.confirmado==b.confirmado&&igual(a.eu,b.eu)&&igual(a.inimigo,b.inimigo)&&igual(a.mira,b.mira)
  &&a.hpInimigo==b.hpInimigo&&igual(a.preparo,b.preparo)&&igual(a.sinal,b.sinal)&&igual(a.abertura,b.abertura)&&igual(a.recarga,b.recarga)
  &&a.varre==b.varre&&a.venceu==b.venceu&&a.perdida==b.perdida;
}
Pacote pacote(Sorte& s,int n){
 Pacote p;p.instancia=s.u32();
 for(int i=0;i<n;i++){Comando c;c.seq=s.u32();c.visto=s.u32();c.mover=s.ponto();c.atacar=s.sim();c.esquivar=s.sim();c.rede=s.sim();p.comandos.push_back(c);}
 return p;
}
Retrato retrato(Sorte& s,int outros){
 Retrato r;r.sessao=s.u32();r.instancia=s.u32();r.tique=s.u32();r.confirmado=s.u32();
 Heroi& h=r.eu;for(P* v:{&h.p,&h.dir,&h.dashDir,&h.distancia,&r.inimigo,&r.mira})*v=s.ponto();
 for(double* v:{&h.swing,&h.dash,&h.rollCD,&h.netCD,&h.inv,&h.hurt,&h.freeze,&r.preparo,&r.sinal,&r.abertura,&r.recarga})*v=s.real();
 for(int* v:{&h.hp,&h.recebidos,&r.hpInimigo})*v=int(s.u32());
 for(int i=0;i<outros;i++){Outro o;o.p=s.ponto();o.dir=s.ponto();o.hp=int(s.u32());o.swing=s.real();o.dash=s.real();r.outros.push_back(o);}
 r.varre=s.sim();r.venceu=s.sim();r.perdida=s.sim();
 return r;
}

void idaEVolta(){
 Sorte s{1};
 for(int k=0;k<20000;k++){
  const Pacote p=pacote(s,k%(Redundancia+1));const auto q=lePacote(escreve(p));assert(q&&igual(p,*q));
  const Retrato r=retrato(s,k%MaxJogadores);const auto t=leRetrato(escreve(r));assert(t&&igual(r,*t));
 }
 // O formato é fixo: quem mudar a ordem ou o tamanho tem que mudar a versão.
 Pacote p;p.instancia=0x01020304;Comando c;c.seq=5;c.visto=6;c.mover={1,-2};c.esquivar=true;p.comandos={c};
 assert(escreve(p)==(Bytes{1,1,4,3,2,1,1,5,0,0,0,6,0,0,0,0,0,0,0,0,0,0xf0,0x3f,0,0,0,0,0,0,0,0xc0,2}));
 std::puts("Ida e volta: 40 mil mensagens iguais bit a bit");
}

// O que foi mexido é recusado ou é, ele mesmo, uma mensagem válida com uma forma só.
template<class Le> bool canonica(const Bytes& b,Le le){const auto m=le(b);return !m||escreve(*m)==b;}
template<class Le> void estraga(const Bytes& certa,Le le){
 assert(le(certa));
 for(size_t n=0;n<certa.size();n++)assert(!le(Bytes(certa.begin(),certa.begin()+long(n))));
 Bytes b=certa;b.push_back(0);assert(!le(b));
 for(size_t i=0;i<certa.size();i++)for(int bit=0;bit<8;bit++){b=certa;b[i]^=uint8_t(1<<bit);assert(i<2?!le(b):canonica(b,le));}
}
void recusas(){
 const auto lp=[](const Bytes& b){return lePacote(b);};const auto lr=[](const Bytes& b){return leRetrato(b);};
 Sorte s{2};
 for(int n=0;n<=Redundancia;n++)estraga(escreve(pacote(s,n)),lp);
 for(int n=0;n<MaxJogadores;n++)estraga(escreve(retrato(s,n)),lr);
 // Uma não passa pela outra.
 assert(!leRetrato(escreve(pacote(s,3)))&&!lePacote(escreve(retrato(s,1)))&&!lePacote(Bytes{})&&!leRetrato(Bytes{}));
 // Quantidade a mais, mesmo com todos os bytes presentes.
 assert(!lePacote(escreve(pacote(s,Redundancia+1)))&&!leRetrato(escreve(retrato(s,MaxJogadores))));
 // Número não finito em qualquer campo real.
 for(double ruim:{std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity(),-std::numeric_limits<double>::infinity()}){
  for(int i=0;i<2;i++){Pacote p=pacote(s,2);(i?p.comandos[1].mover.y:p.comandos[1].mover.x)=ruim;assert(!lePacote(escreve(p)));}
  for(int i=0;i<29;i++){
   Retrato r=retrato(s,1);Heroi& h=r.eu;Outro& o=r.outros[0];
   double* campos[]={&h.p.x,&h.p.y,&h.dir.x,&h.dir.y,&h.dashDir.x,&h.dashDir.y,&h.distancia.x,&h.distancia.y,&h.swing,&h.dash,&h.rollCD,&h.netCD,&h.inv,&h.hurt,&h.freeze,
    &o.p.x,&o.p.y,&o.dir.x,&o.dir.y,&o.swing,&o.dash,&r.inimigo.x,&r.inimigo.y,&r.mira.x,&r.mira.y,&r.preparo,&r.sinal,&r.abertura,&r.recarga};
   static_assert(sizeof campos/sizeof *campos==29);
   *campos[i]=ruim;assert(!leRetrato(escreve(r)));
  }
 }
 // Lixo de qualquer tamanho, com e sem o começo certo.
 int aceitas=0;
 for(int k=0;k<300000;k++){
  Bytes b(s()%420);for(auto& x:b)x=uint8_t(s());
  if(b.size()>7&&k%4){b[0]=Versao;b[1]=uint8_t(1+k%2);if(k%8>3&&k%2==0){b[6]=uint8_t(s()%13);b.resize(7+b[6]*25u);for(size_t i=31;i<b.size();i+=25)b[i]&=7;}}
  assert(canonica(b,lp)&&canonica(b,lr));aceitas+=bool(lp(b));
 }
 assert(aceitas>1000);
 std::printf("Recusas: cortes, sobras, bits trocados, quantidades, numeros nao finitos e 300 mil lixos (%d formavam pacote valido)\n",aceitas);
}

// Dois personagens que entraram o mesmo número de vezes não aceitam o retrato um do outro.
void sessaoUnica(){
 Servidor s;const uint32_t luta=s.cria(1,{1,2});
 const Conexao a=s.entra(1).value(),b=s.entra(2).value();assert(a.sessao&&b.sessao&&a.sessao!=b.sessao);
 const Bytes deA=escreve(*s.retrato(a)),deB=escreve(*s.retrato(b));
 Cliente k(luta,0,b.sessao);
 k.recebe(*leRetrato(deA));assert(k.comanda({}).comandos.empty());
 k.recebe(*leRetrato(deB));assert(k.comanda({}).comandos.size()==1&&igual(k.heroi().p,s.instancia(luta)->estado().herois[1].p));
 // O número de um também não abre a vaga do outro.
 assert(!s.atual({1,b.sessao})&&!s.atual({2,a.sessao}));
 std::vector<uint32_t> vistos{a.sessao,b.sessao};
 for(int i=0;i<60;i++){const uint32_t n=s.entra(uint32_t(1+i%5)).value().sessao;for(uint32_t v:vistos)assert(v!=n);vistos.push_back(n);}
 std::puts("Sessao unica: o retrato de outro personagem e ignorado");
}

// No fim dos números, a entrada é recusada sem tocar em nada, e nenhum número volta a ser usado.
void limite(){
 Servidor s(UINT32_MAX-2);const uint32_t luta=s.cria(1,{1,2});
 const Conexao a=s.entra(1).value(),b=s.entra(2).value();assert(a.sessao==UINT32_MAX-1&&b.sessao==UINT32_MAX);
 // Um outro servidor recebe o mesmo, sem as tentativas recusadas: os dois têm que andar iguais.
 Servidor par(UINT32_MAX-2);par.cria(1,{1,2});par.entra(1);par.entra(2);
 const auto anda=[&](uint32_t seq){Pacote p;p.instancia=luta;for(uint32_t i=0;i<8;i++){Comando c;c.seq=seq+i;c.mover={1,0};p.comandos.push_back(c);}return p;};
 for(Servidor* x:{&s,&par})assert(x->recebe(a,anda(1))&&x->recebe(b,anda(1)));
 const P antes=s.instancia(luta)->estado().herois[0].p;
 // Com comandos na fila: quem já está, quem nunca entrou e quem está em luta.
 for(int i=0;i<5;i++)for(uint32_t c:{1u,2u,3u,0u})assert(!s.entra(c));
 assert(s.atual(a)&&s.atual(b)&&!s.atual({1,0})&&!s.atual({1,1})&&!s.atual({2,0})&&igual(*s.retrato(a),*par.retrato(a)));
 for(int t=0;t<20;t++){s.avanca();par.avanca();for(Conexao c:{a,b})assert(igual(*s.retrato(c),*par.retrato(c)));}
 assert(s.retrato(a)->confirmado==8&&s.instancia(luta)->estado().herois[0].p.x>antes.x); // a fila de antes foi cumprida
 assert(s.recebe(a,anda(9))&&s.retrato(a)->sessao==a.sessao);
 // O número da luta segue a mesma regra, e a recusa não prende ninguém.
 Servidor l(0,UINT32_MAX-1);assert(l.cria(1,{1})==UINT32_MAX);
 for(int i=0;i<3;i++)assert(l.cria(1,{2})==0);
 const Conexao dois=l.entra(2).value();assert(!l.retrato(dois)&&l.instancia(UINT32_MAX)&&!l.instancia(0)&&!l.instancia(1)&&l.retrato(l.entra(1).value())->instancia==UINT32_MAX);
 l.encerra(UINT32_MAX);assert(l.cria(1,{1})==0); // encerrar não devolve o número
 std::puts("Limite: sem numero novo, a entrada e a luta sao recusadas e nada muda");
}

// A mesma luta, com perda, atraso e reenvio, termina igual com objetos em memória e com bytes.
struct Fim {Retrato a,b;int correcoes=0;size_t maiorPacote=0,maiorRetrato=0;double sobe=0,desce=0;uint32_t tiques=0;};
Fim luta(bool bytes,int jogadores){
 Servidor s;std::vector<uint32_t> quem;for(int i=0;i<jogadores;i++)quem.push_back(uint32_t(i+1));
 const uint32_t id=s.cria(1,quem);Sorte sorte{uint32_t(70+jogadores)};Fim f;
 struct Ponta {Conexao c;Cliente k;std::deque<std::pair<uint32_t,Pacote>> sobe;std::deque<std::pair<uint32_t,Retrato>> desce;};
 std::deque<Ponta> pontas;
 for(uint32_t q:quem){const Conexao c=s.entra(q).value();pontas.push_back({c,Cliente(id,2,c.sessao),{},{}});}
 uint32_t t=0;
 for(;t<3600&&!s.instancia(id)->estado().encerrada();t++){
  for(Ponta& p:pontas){
   if(sorte()%100>=10)p.desce.push_back({t+4,*s.retrato(p.c)});
   while(!p.desce.empty()&&p.desce.front().first<=t){
    Retrato r=p.desce.front().second;p.desce.pop_front();
    if(bytes){const Bytes b=escreve(r);f.maiorRetrato=std::max(f.maiorRetrato,b.size());f.desce+=double(b.size());r=*leRetrato(b);}
    p.k.recebe(r);
   }
   p.k.atualizaTela();
   Comando c;const Retrato& v=p.k.visto();const P d=p.k.heroi().p-v.inimigo;
   if(v.preparo>0){if(v.varre){if(d.len()<3.9)c.mover=d;}else if((p.k.heroi().p-v.mira).len()<2.1){const P m=v.mira-v.inimigo;c.mover={-m.y,m.x};}}
   else if(v.abertura>0){c.atacar=true;if(d.len()>2)c.mover=d*-1;}
   else if(v.recarga<=0&&d.len()>2)c.mover=d*-1;
   c.esquivar=sorte()%90==0;c.rede=sorte()%200==0;
   Pacote m=p.k.comanda(c);
   if(sorte()%100>=10)p.sobe.push_back({t+4,m});
   while(!p.sobe.empty()&&p.sobe.front().first<=t){
    Pacote x=p.sobe.front().second;p.sobe.pop_front();
    if(bytes){const Bytes b=escreve(x);f.maiorPacote=std::max(f.maiorPacote,b.size());f.sobe+=double(b.size());x=*lePacote(b);}
    s.recebe(p.c,x);
   }
  }
  s.avanca();
 }
 f.a=*s.retrato(pontas.front().c);f.b=*s.retrato(pontas.back().c);f.tiques=t;
 for(Ponta& p:pontas)f.correcoes+=p.k.correcoes;
 return f;
}
void mesmaLuta(){
 for(int n=1;n<=MaxJogadores;n++){
  const Fim a=luta(false,n),b=luta(true,n);
  assert(a.tiques==b.tiques&&a.tiques>120&&a.correcoes==b.correcoes&&igual(a.a,b.a)&&igual(a.b,b.b));
  const double seg=double(b.tiques)/Hz*n;
  // Cabe folgado em um datagrama comum, sem fragmentar.
  assert(b.maiorPacote<=1000&&b.maiorRetrato<=1000);
  std::printf("Mesma luta, %d jogador(es): %.1f s, pacote ate %zu B, retrato ate %zu B, por jogador sobe %.1f kB/s e desce %.1f kB/s\n",n,double(b.tiques)/Hz,b.maiorPacote,b.maiorRetrato,b.sobe/seg/1000,b.desce/seg/1000);
 }
}
}
int main(){idaEVolta();recusas();sessaoUnica();limite();mesmaLuta();}
