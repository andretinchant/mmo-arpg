// Casos N01 a N10 do ensaio multiplayer, em simulação. Com "tabela", mede quanto cada jogador recebe na cidade.
#define _GLIBCXX_ASSERTIONS
#include "mundo.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <tuple>
using namespace Mundo;

namespace {
constexpr uint32_t A=1,B=2,C=3,D=4,E=5;
// O que um cliente em dia manda: o lugar e o grupo que está vendo agora.
Vista tela(const Autoridade& a,Sessao s){return a.vista(s).value_or(Vista{});}
Codigo anda(Autoridade& a,Sessao s,P d){return a.anda(s,tela(a,s).incursao,d);}
Codigo abre(Autoridade& a,Sessao s){return a.abre(s,tela(a,s).incursao);}
Codigo conclui(Autoridade& a,Sessao s){return a.conclui(s,tela(a,s).incursao);}
Codigo convida(Autoridade& a,Sessao s,uint32_t alvo){return a.convida(s,tela(a,s).quando,alvo);}
uint32_t numero(const Autoridade& a,Sessao s,uint32_t grupo){for(const Convite& c:tela(a,s).convites)if(c.grupo==grupo)return c.numero;return 0;}
Codigo aceita(Autoridade& a,Sessao s,uint32_t grupo){return a.aceita(s,numero(a,s,grupo),tela(a,s).quando.vinculo);}
Codigo saiDoGrupo(Autoridade& a,Sessao s){const Momento m=tela(a,s).quando;return a.saiDoGrupo(s,m.grupo,m.vinculo);}
Codigo desiste(Autoridade& a,Sessao s){return a.desiste(s,tela(a,s).reserva);}
Resultado pede(Autoridade& a,Sessao s,const std::string& k){return a.pedeEntrada(s,k,tela(a,s).quando);}
Resultado volta(Autoridade& a,Sessao s,const std::string& k){return a.volta(s,k,tela(a,s).incursao);}
void passa(Autoridade& a,int n){for(int i=0;i<n;i++)a.avanca();}
void vai(Autoridade& a,Sessao s,P alvo,int limite=800){
 for(int i=0;i<limite;i++){const P eu=a.vista(s)->eu;if(longe(eu,alvo)<.3)return;anda(a,s,{alvo.x-eu.x,alvo.y-eu.y});a.avanca();}
}
bool ve(const Autoridade& a,Sessao s,uint32_t quem){const auto v=a.vista(s);for(const auto& o:v->outros)if(o.personagem==quem)return true;return false;}
uint32_t junta(Autoridade& a,Sessao lider,std::vector<Sessao> resto){
 for(Sessao s:resto)assert(convida(a,lider,s.personagem)==Codigo::Ok);
 const uint32_t g=a.vista(lider)->quando.grupo;
 for(Sessao s:resto)assert(aceita(a,s,g)==Codigo::Ok);
 return g;
}
uint32_t entra(Autoridade& a,std::vector<Sessao> quem,const std::string& chave){
 const Resultado r=pede(a,quem[0],chave);assert(r.codigo==Codigo::Ok);
 for(Sessao s:quem)assert(a.carregou(s,r.id)==Codigo::Ok);
 for(Sessao s:quem)assert(a.vista(s)->incursao==r.id);
 return r.id;
}
void completa(Autoridade& a,Sessao s){vai(a,s,Alavanca);assert(abre(a,s)==Codigo::Ok);vai(a,s,Fim);assert(conclui(a,s)==Codigo::Ok);}

void n01(){
 Autoridade a;const Sessao sa=a.conecta(A),sb=a.conecta(B);
 const P antes=a.vista(sb)->outros.at(0).p;
 for(int i=0;i<20;i++){assert(anda(a,sa,{1,0})==Codigo::Ok);a.avanca();}
 const P depois=a.vista(sb)->outros.at(0).p;
 assert(std::abs(depois.x-antes.x-20*Passo)<1e-9&&depois.y==antes.y);
 for(uint32_t c:{C,D,E})a.conecta(c);
 assert(a.vista(sa)->outros.size()==4&&a.vista(sa)->incursao==0);
 // Andar depressa demais ou para lugar nenhum.
 assert(anda(a,sa,{1e300,0})==Codigo::Ok&&anda(a,sa,{1,0})==Codigo::JaFeito);a.avanca();
 assert(std::abs(a.vista(sa)->eu.x-antes.x-21*Passo)<1e-9);
 assert(anda(a,sa,{std::numeric_limits<double>::quiet_NaN(),0})==Codigo::Invalido);
 // Fora do alcance da vista, um não recebe o outro, e isso vale para os dois.
 vai(a,sa,{59,30});assert(!ve(a,sa,B)&&!ve(a,sb,A));
 std::puts("N01 cidade: presenca, movimento e alcance da vista");
}
void n02(){
 Autoridade a;Sessao s[6];for(uint32_t c=1;c<=5;c++)s[c]=a.conecta(c);
 const uint32_t g=junta(a,s[A],{s[B],s[C],s[D]});
 assert(convida(a,s[A],E)==Codigo::GrupoCheio&&aceita(a,s[E],g)==Codigo::SemConvite&&a.emGrupo(g)==4);
 assert(convida(a,s[B],E)==Codigo::SoLider&&pede(a,s[B],"b").codigo==Codigo::SoLider);
 const uint32_t i1=entra(a,{s[A],s[B],s[C],s[D]},"k1");
 assert(a.vista(s[E])->outros.empty()&&a.vista(s[E])->incursao==0);
 const uint32_t i2=entra(a,{s[E]},"k1"); // a chave de um não interfere na do outro
 assert(i1!=i2&&a.vista(s[A])->outros.size()==3&&a.vista(s[E])->outros.empty()&&!ve(a,s[A],E));
 // Cinco convites aceitos ao mesmo tempo: o quinto fica de fora.
 Autoridade b;Sessao t[7];for(uint32_t c=1;c<=6;c++)t[c]=b.conecta(c);
 for(uint32_t c=2;c<=6;c++)assert(convida(b,t[1],c)==Codigo::Ok);
 const uint32_t h=b.vista(t[1])->quando.grupo;int dentro=0;for(uint32_t c=2;c<=6;c++)dentro+=aceita(b,t[c],h)==Codigo::Ok;
 assert(dentro==3&&b.emGrupo(h)==4);
 // Quem está numa incursão não aparece na cidade, por maior que seja a vista.
 Ajuste j;j.raio=1e9;Autoridade d(j);const Sessao u=d.conecta(A),w=d.conecta(B);assert(ve(d,w,A));entra(d,{u},"k");assert(!ve(d,w,A)&&!ve(d,u,B));
 std::puts("N02 grupo de quatro, solo, quinto recusado");
}
void n03(){
 Autoridade a;const Sessao sa=a.conecta(A),sb=a.conecta(B);junta(a,sa,{sb});
 const Vista v=*a.vista(sa);const auto manda=[&](const char* k){return a.pedeEntrada(sa,k,v.quando);}; // a mesma mensagem, repetida
 const Resultado r=manda("k");
 for(int i=0;i<3;i++){const Resultado q=manda("k");assert(q.repetido&&q.codigo==Codigo::Ok&&q.id==r.id);}
 const Resultado outra=manda("k2");assert(outra.codigo==Codigo::EmTransferencia&&outra.id==r.id);
 assert(volta(a,sa,"k").codigo==Codigo::ChaveEmUso&&manda("").codigo==Codigo::ChaveVazia);
 assert(a.abertas()==1);
 for(Sessao s:{sa,sb})a.carregou(s,r.id);
 assert(manda("k").id==r.id&&manda("k3").codigo==Codigo::EmIncursao&&a.abertas()==1);
 // A composição reservada não muda.
 Autoridade b;const Sessao x=b.conecta(A),y=b.conecta(B),z=b.conecta(C);const uint32_t g=junta(b,x,{y});
 assert(convida(b,x,C)==Codigo::Ok);pede(b,x,"k");
 assert(aceita(b,z,g)==Codigo::EmTransferencia&&b.emGrupo(g)==2&&convida(b,x,C)==Codigo::EmTransferencia);
 std::puts("N03 pedido repetido: uma incursao, uma associacao");
}
void n04(){
 Ajuste j;j.carga=100;Autoridade a(j);Sessao s[5];for(uint32_t c=1;c<=4;c++)s[c]=a.conecta(c);
 const uint32_t g=junta(a,s[A],{s[B],s[C],s[D]});
 uint32_t id=pede(a,s[A],"1").id;
 for(uint32_t c:{A,B,C})assert(a.carregou(s[c],id)==Codigo::Ok);
 // Um não carregou: ninguém entrou, todos ainda se veem na cidade e nada do percurso funciona.
 for(uint32_t c=1;c<=4;c++)assert(a.vista(s[c])->incursao==0&&a.vista(s[c])->reserva==id&&a.vista(s[c])->outros.size()==3);
 assert(abre(a,s[A])==Codigo::ForaDaIncursao&&conclui(a,s[A])==Codigo::ForaDaIncursao);
 passa(a,100);
 for(uint32_t c=1;c<=4;c++)assert(a.vista(s[c])->reserva==0&&a.vista(s[c])->incursao==0);
 assert(a.abertas()==0&&a.emGrupo(g)==4&&a.carregou(s[D],id)==Codigo::SemReserva);
 // Com alguém desligado, nem reserva.
 a.cai(s[D]);assert(pede(a,s[A],"0").codigo==Codigo::MembroAusente&&a.abertas()==0);s[D]=a.conecta(D);
 // Desistir solta o grupo inteiro na hora.
 id=pede(a,s[A],"2").id;assert(desiste(a,s[D])==Codigo::Ok&&a.abertas()==0&&!a.vista(s[A])->reserva);
 // Quem carregou e caiu antes da hora tem que carregar de novo. O grupo não entra com um corpo vazio.
 id=pede(a,s[A],"3").id;for(uint32_t c:{B,C,D})a.carregou(s[c],id);
 a.cai(s[D]);assert(a.carregou(s[A],id)==Codigo::Ok&&!a.vista(s[A])->incursao);
 s[D]=a.conecta(D);assert(!a.vista(s[D])->incursao&&a.vista(s[D])->reserva==id);
 assert(a.carregou(s[D],id)==Codigo::Ok&&a.vista(s[A])->incursao==id&&a.vista(s[D])->incursao==id);
 for(uint32_t c=1;c<=4;c++)assert(volta(a,s[c],"v").codigo==Codigo::Ok);
 // O mesmo vale para quem troca de conexão sem a antiga ter caído.
 id=pede(a,s[A],"4").id;for(uint32_t c:{B,C,D})a.carregou(s[c],id);
 s[D]=a.conecta(D);assert(a.carregou(s[A],id)==Codigo::Ok&&!a.vista(s[A])->incursao);
 assert(a.carregou(s[D],id)==Codigo::Ok&&a.vista(s[A])->incursao==id);
 // Resposta perdida depois de entrar: repetir não faz nada, e a vista diz onde o personagem está.
 assert(a.carregou(s[D],id)==Codigo::JaFeito&&a.abertas()==1);
 std::puts("N04 entrada interrompida: todos entram ou ninguem entra");
}
void n05n06(){
 Autoridade a;Sessao s[6];for(uint32_t c=1;c<=5;c++)s[c]=a.conecta(c);
 junta(a,s[A],{s[B],s[C],s[D]});
 const uint32_t i1=entra(a,{s[A],s[B],s[C],s[D]},"k");entra(a,{s[E]},"k");
 // Ordem e distância.
 assert(abre(a,s[A])==Codigo::Longe&&conclui(a,s[A])==Codigo::Fechada);
 vai(a,s[E],{20,0},400);assert(a.vista(s[E])->eu.x==Porta); // a porta segura
 vai(a,s[A],Alavanca);assert(abre(a,s[A])==Codigo::Ok&&abre(a,s[A])==Codigo::JaFeito);
 for(uint32_t c:{A,B,C,D})assert(a.vista(s[c])->aberta);
 assert(!a.vista(s[E])->aberta);
 vai(a,s[B],{20,0});assert(a.vista(s[B])->eu.x>Porta);
 for(int i=0;i<60;i++){anda(a,s[E],{1,0});a.avanca();}assert(a.vista(s[E])->eu.x==Porta);
 assert(conclui(a,s[B])==Codigo::Longe);
 // E conhece o número da incursão alheia. Não adianta.
 const Vista antes=*a.vista(s[A]);
 assert(a.carregou(s[E],i1)==Codigo::SemReserva&&a.vista(s[E])->outros.empty());
 const Vista depois=*a.vista(s[A]);assert(depois.outros.size()==3&&depois.aberta==antes.aberta&&depois.fase==antes.fase);
 // Nem com a sessão certa em nome de outro personagem.
 assert(!a.vista({A,s[A].numero+1})&&abre(a,{99,1})==Codigo::SessaoInvalida);
 vai(a,s[E],Alavanca);assert(abre(a,s[E])==Codigo::Ok);vai(a,s[E],Fim);assert(conclui(a,s[E])==Codigo::Ok);
 assert(a.vista(s[E])->marcador==1&&a.vista(s[A])->marcador==0&&a.vista(s[A])->fase==Fase::Percurso);
 std::puts("N05 e N06 porta, ordem, alcance e acesso indevido");
}
void n07n08(){
 Autoridade a;Sessao s[5];for(uint32_t c=1;c<=3;c++)s[c]=a.conecta(c);
 const uint32_t g=junta(a,s[A],{s[B],s[C]}),id=entra(a,{s[A],s[B],s[C]},"k");
 vai(a,s[A],Alavanca);abre(a,s[A]);vai(a,s[B],{15,0});
 const Sessao velha=s[B];const P onde=a.vista(s[B])->eu;
 a.cai(s[B]);passa(a,15*Hz);
 assert(anda(a,velha,{1,0})==Codigo::SessaoInvalida&&!a.vista(velha));
 assert(a.vista(s[A])->outros.size()==2); // o lugar continua dele
 s[B]=a.conecta(B);const Vista v=*a.vista(s[B]);
 assert(v.incursao==id&&v.aberta&&v.marcador==0&&v.eu.x==onde.x&&v.eu.y==onde.y);
 assert(anda(a,velha,{1,0})==Codigo::SessaoInvalida&&a.cai(velha)==Codigo::SessaoInvalida&&a.vista(s[B])); // a queda da antiga chega tarde
 // Trocar de conexão sem a antiga ter caído também deixa uma só.
 const Sessao outra=a.conecta(B);assert(!a.vista(s[B])&&a.vista(outra)&&a.vista(s[A])->outros.size()==2);s[B]=outra;
 // N08: C passa do prazo.
 a.cai(s[C]);passa(a,60*Hz-1);assert(a.membros(id).size()==3);a.avanca();
 assert(a.membros(id).size()==2&&a.emGrupo(g)==2&&a.vista(s[A])->outros.size()==1);
 passa(a,15*Hz);s[C]=a.conecta(C);const Vista c=*a.vista(s[C]);
 assert(c.incursao==0&&c.quando.grupo==0&&c.marcador==0&&c.outros.empty());
 // Todos somem: a incursão é liberada, e não antes do prazo.
 a.cai(s[A]);a.cai(s[B]);passa(a,60*Hz-1);assert(a.abertas()==1);a.avanca();assert(a.abertas()==0&&a.emGrupo(g)==0);
 std::puts("N07 e N08 volta dentro do prazo, e fim do prazo");
}
void n09n10(){
 Autoridade a;Sessao s[6];for(uint32_t c=1;c<=5;c++)s[c]=a.conecta(c);
 junta(a,s[A],{s[B],s[C],s[D]});const uint32_t i1=entra(a,{s[A],s[B],s[C],s[D]},"k");entra(a,{s[E]},"k");
 a.cai(s[D]);completa(a,s[A]); // D caiu há pouco e ainda tem o lugar
 for(Sessao q:{s[A],s[B],s[A]})assert(conclui(a,q)==Codigo::JaFeito);
 s[D]=a.conecta(D);for(uint32_t c:{A,B,C,D})assert(a.vista(s[c])->marcador==1);
 assert(a.vista(s[E])->marcador==0);
 // Concluir não expulsa ninguém. Cada um volta quando pede, e a resposta perdida pode ser repetida.
 assert(a.vista(s[A])->incursao==i1&&a.vista(s[A])->fase==Fase::Concluida);
 assert(volta(a,s[A],"v").id==i1);const P praca=a.vista(s[A])->eu;
 for(int i=0;i<10;i++){anda(a,s[A],{1,0});a.avanca();}
 const Resultado r=a.volta(s[A],"v",i1);assert(r.repetido&&r.id==i1&&r.codigo==Codigo::Ok&&!r.dentro&&r.estado==Estado::Concluida&&a.vista(s[A])->eu.x>praca.x); // repetir não teleporta
 assert(volta(a,s[A],"v2").codigo==Codigo::ForaDaIncursao);
 assert(!ve(a,s[A],B)&&a.vista(s[B])->outros.size()==2);
 for(uint32_t c:{B,C,D})assert(volta(a,s[c],"v").codigo==Codigo::Ok);
 assert(a.abertas()==1&&a.vista(s[A])->outros.size()==3);
 // Nova incursão em três, depois de um sair do grupo. Começa fechada, e sair antes não conta.
 assert(saiDoGrupo(a,s[A])==Codigo::Ok&&pede(a,s[C],"x").codigo==Codigo::SoLider);
 const uint32_t i3=entra(a,{s[B],s[C],s[D]},"nova");assert(i3!=i1&&!a.vista(s[B])->aberta);
 for(uint32_t c:{B,C,D}){assert(volta(a,s[c],"n").codigo==Codigo::Ok);assert(a.vista(s[c])->marcador==1);}
 assert(a.abertas()==1); // só a de E
 // Uma chave antiga não leva de volta nem cria outra.
 assert(a.pedeEntrada(s[E],"k",{0,0,1}).repetido&&pede(a,s[A],"k").codigo==Codigo::ChaveEmUso&&!a.vista(s[A])->incursao&&a.abertas()==1);
 std::puts("N09 e N10 conclusao unica, volta e nova incursao");
}

// Pedidos que chegam depois da hora, feitos para outra execução ou outro grupo. Achados na revisão do PR #54.
void atrasados(){
 Ajuste j;j.carga=100;Autoridade a(j);Sessao s[5];for(uint32_t c=1;c<=4;c++)s[c]=a.conecta(c);
 junta(a,s[A],{s[B]});const Vista ab=*a.vista(s[A]);
 const Resultado r1=a.pedeEntrada(s[A],"same",ab.quando);assert(r1.estado==Estado::Reservada&&r1.dentro);
 for(Sessao q:{s[A],s[B]})a.carregou(q,r1.id);
 completa(a,s[A]);
 // A sai antes de B: a execução segue, mas não com ele.
 volta(a,s[A],"v1");{const Resultado q=a.pedeEntrada(s[A],"same",ab.quando);assert(q.repetido&&q.id==r1.id&&q.estado==Estado::Concluida&&!q.dentro);}
 assert(pede(a,s[A],"cedo").codigo==Codigo::EmIncursao); // B ainda está lá
 volta(a,s[B],"v1");
 // Troca B por C. A chave antiga não vale para a composição nova, e a intenção antiga conta que acabou.
 saiDoGrupo(a,s[B]);const uint32_t g=junta(a,s[A],{s[C]});const Vista ac=*a.vista(s[A]);assert(g!=ab.quando.grupo);
 assert(a.pedeEntrada(s[A],"same",ac.quando).codigo==Codigo::ChaveEmUso);
 {const Resultado q=a.pedeEntrada(s[A],"same",ab.quando);assert(q.repetido&&q.codigo==Codigo::Ok&&q.id==r1.id&&q.estado==Estado::Encerrada&&!q.dentro);}
 assert(a.pedeEntrada(s[A],"x1",ab.quando).codigo==Codigo::OutroGrupo&&a.abertas()==0);
 // O mesmo grupo com outra gente também não: o líder pediu vendo A e C, e D entrou no caminho.
 convida(a,s[A],D);assert(aceita(a,s[D],g)==Codigo::Ok);
 assert(a.pedeEntrada(s[A],"x2",ac.quando).codigo==Codigo::GrupoMudou&&a.abertas()==0);
 saiDoGrupo(a,s[D]);assert(a.vista(s[A])->quando.versao!=ac.quando.versao); // voltar a ser A e C não é a mesma versão
 {const Vista tres=*a.vista(s[A]);convida(a,s[A],B);aceita(a,s[B],g);const Vista quatro=*a.vista(s[A]);saiDoGrupo(a,s[B]);
  assert(tres.quando.versao!=quatro.quando.versao&&a.pedeEntrada(s[A],"x3",quatro.quando).codigo==Codigo::GrupoMudou&&a.pedeEntrada(s[A],"x3",a.vista(s[A])->quando).codigo==Codigo::ChaveEmUso);}
 // Desistência e volta atrasadas, feitas para a execução anterior.
 const Vista v2=*a.vista(s[A]);const Resultado r2=pede(a,s[A],"2");desiste(a,s[C]);
 const Vista v3=*a.vista(s[A]);const Resultado r3=pede(a,s[A],"3");assert(r3.codigo==Codigo::Ok&&r3.id!=r2.id);
 assert(a.desiste(s[A],r2.id)==Codigo::SemReserva&&a.desiste(s[A],r1.id)==Codigo::SemReserva&&a.desiste(s[A],0)==Codigo::SemReserva&&a.vista(s[A])->reserva==r3.id);
 for(Sessao q:{s[A],s[C]})assert(a.carregou(q,r3.id)==Codigo::Ok);
 assert(a.volta(s[A],"v2",r1.id).codigo==Codigo::OutroLugar&&a.volta(s[A],"v3",0).codigo==Codigo::OutroLugar&&a.volta(s[A],"v1",r3.id).codigo==Codigo::ChaveEmUso&&a.vista(s[A])->incursao==r3.id);
 const P eu=a.vista(s[A])->eu;
 assert(a.anda(s[A],0,{1,0})==Codigo::OutroLugar&&a.anda(s[A],r1.id,{1,0})==Codigo::OutroLugar&&a.vista(s[A])->eu.x==eu.x);
 vai(a,s[A],Alavanca);assert(a.abre(s[A],r1.id)==Codigo::OutroLugar&&!a.vista(s[A])->aberta);
 abre(a,s[A]);vai(a,s[A],Fim);assert(a.conclui(s[A],r1.id)==Codigo::OutroLugar&&a.vista(s[A])->marcador==1);
 // Saída e convite atrasados, feitos para o grupo anterior.
 assert(a.saiDoGrupo(s[A],ab.quando.grupo,ab.quando.vinculo)==Codigo::OutroGrupo&&a.convida(s[A],ab.quando,D)==Codigo::OutroGrupo&&a.convida(s[A],{},D)==Codigo::OutroGrupo&&a.emGrupo(g)==2);
 for(Sessao q:{s[A],s[C]})volta(a,q,"fim");
 // Repetir depois do fim diz como acabou: cancelada, vencida ou encerrada. E não cria outra.
 const Vista v4=*a.vista(s[A]);
 const Resultado r4=pede(a,s[A],"4");passa(a,100);
 for(const auto& [k,v,id,como]:{std::tuple{"2",v2,r2.id,Estado::Cancelada},{"3",v3,r3.id,Estado::Encerrada},{"4",v4,r4.id,Estado::Vencida}}){
  const Resultado q=a.pedeEntrada(s[A],k,v.quando);assert(q.repetido&&q.codigo==Codigo::Ok&&q.id==id&&q.estado==como&&!q.dentro);
 }
 // Uma entrada com chave nova, mas pedida antes da última, não abre outra. Em grupo ou sozinho.
 assert(a.pedeEntrada(s[A],"5",v3.quando).codigo==Codigo::GrupoMudou&&a.abertas()==0);
 const Vista so=*a.vista(s[B]);entra(a,{s[B]},"so");volta(a,s[B],"so2");
 assert(a.pedeEntrada(s[B],"so3",so.quando).codigo==Codigo::VinculoMudou&&a.pedeEntrada(s[B],"so",so.quando).repetido&&a.abertas()==0);
 // Cair até expirar também cancela a reserva do grupo, e a repetição conta isso à conexão nova.
 Ajuste curto;curto.tolerancia=20;Autoridade b(curto);const Sessao x=b.conecta(A),y=b.conecta(B);junta(b,x,{y});const Vista w=*b.vista(x);
 const Resultado r5=pede(b,x,"5");b.cai(x);passa(b,20);const Sessao z=b.conecta(A);
 {const Resultado q=b.pedeEntrada(z,"5",w.quando);assert(q.repetido&&q.id==r5.id&&q.estado==Estado::Cancelada&&!q.dentro);}
 assert(!b.vista(y)->reserva&&b.abertas()==0);
 // Uma recusa não fala de execução nenhuma.
 assert(a.volta(s[A],"nada",r3.id).estado==Estado::Nenhum);
 std::puts("Atrasados: pedido para outra execucao, grupo ou composicao nao tem efeito");
}

// Pedido com chave nova, feito DURANTE uma reserva ou incursão e entregue depois que ela acabou. Terceira revisão.
void durante(){
 for(int sozinho=0;sozinho<2;sozinho++){
  Ajuste j;j.carga=100;Autoridade a(j);Sessao s[5];for(uint32_t c=1;c<=4;c++)s[c]=a.conecta(c);
  std::vector<Sessao> quem{s[A]};if(!sozinho){junta(a,s[A],{s[B],s[C]});quem={s[A],s[B],s[C]};}
  const Sessao outro=quem.back();
  const Codigo velho=sozinho?Codigo::VinculoMudou:Codigo::GrupoMudou;
  const auto nada=[&](const char* k,const Vista& v){
   assert(a.pedeEntrada(s[A],k,v.quando).codigo==velho&&a.abertas()==0&&a.pedeEntrada(s[A],k,v.quando).repetido&&!a.vista(s[A])->reserva);
   assert(a.convida(s[A],v.quando,D)==velho&&a.vista(s[D])->convites.empty());
  };
  // Cada forma de acabar: outro desiste, o prazo vence, alguém conclui e todos voltam.
  Resultado r=pede(a,s[A],"1");const Vista d1=*a.vista(s[A]);assert(d1.reserva==r.id);
  assert(a.pedeEntrada(s[A],"na hora",d1.quando).codigo==Codigo::EmTransferencia);
  desiste(a,outro);nada("tarde 1",d1);assert(pede(a,s[A],"1").codigo==Codigo::ChaveEmUso&&a.abertas()==0);
  r=pede(a,s[A],"2");const Vista d2=*a.vista(s[A]);passa(a,100);assert(!a.vista(s[A])->reserva);nada("tarde 2",d2);
  r=pede(a,s[A],"3");const Vista d3=*a.vista(s[A]);for(Sessao q:quem)a.carregou(q,r.id);
  const Vista d4=*a.vista(s[A]);assert(d4.incursao==r.id);
  for(Sessao q:quem)volta(a,q,"v");
  nada("tarde 3",d3);nada("tarde 4",d4);
  // Com a vista de agora, entra. E a mensagem original de cada entrada continua contando o que houve.
  const Vista v=*a.vista(s[A]);r=a.pedeEntrada(s[A],"5",v.quando);assert(r.codigo==Codigo::Ok&&r.dentro&&a.pedeEntrada(s[A],"5",v.quando).id==r.id&&a.abertas()==1);
 }
 std::puts("Durante: pedido feito no meio de uma entrada nao abre outra depois");
}
void vinculos(){
 Autoridade a;const Sessao x=a.conecta(A),y=a.conecta(B);std::map<uint32_t,uint32_t> era{{A,1},{B,1}};
 const auto mudou=[&](bool deX,bool deY){for(const auto& [q,m]:{std::pair{x,deX},{y,deY}}){const uint32_t v=a.vista(q)->quando.vinculo;assert(m?v>era[q.personagem]:v==era[q.personagem]);era[q.personagem]=v;}};
 convida(a,x,B);mudou(true,false);
 const uint32_t n=numero(a,y,a.vista(x)->quando.grupo);convida(a,x,B);assert(n&&numero(a,y,a.vista(x)->quando.grupo)==n);mudou(false,false);
 aceita(a,y,a.vista(x)->quando.grupo);mudou(false,true);
 pede(a,x,"1");mudou(true,true);desiste(a,y);mudou(true,true);
 const uint32_t id=pede(a,x,"2").id;mudou(true,true);a.carregou(x,id);mudou(false,false);a.carregou(y,id);mudou(true,true);
 anda(a,x,{1,0});abre(a,x);mudou(false,false);
 volta(a,x,"v");mudou(true,false);volta(a,y,"v");mudou(false,true);
 // Sair do grupo derruba a reserva que dependia dele, e o grupo de dois acaba para os dois.
 pede(a,x,"3");mudou(true,true);assert(saiDoGrupo(a,y)==Codigo::Ok&&!a.vista(x)->reserva&&!a.vista(y)->reserva&&!a.vista(x)->quando.grupo&&a.abertas()==0);mudou(true,true);
 // Com três, quem fica no grupo não muda de vínculo, e quem sai muda.
 const Sessao z=a.conecta(C);junta(a,x,{y,z});mudou(true,true);const uint32_t vz=a.vista(z)->quando.vinculo;saiDoGrupo(a,z);assert(a.vista(z)->quando.vinculo>vz);mudou(false,false);
 // Os dois lados do fim do grupo, sem reserva no meio.
 saiDoGrupo(a,y);mudou(true,true);
}
// O que o líder via deixa de valer quando QUALQUER integrante passa a poder ou a não poder entrar. Quarta revisão.
void elegibilidade(){
 for(uint32_t n=2;n<=4;n++)for(uint32_t quem=2;quem<=n;quem++){
  Ajuste j;j.tolerancia=50;j.carga=100;Autoridade a(j);Sessao s[5];for(uint32_t c=1;c<=4;c++)s[c]=a.conecta(c);
  std::vector<Sessao> resto;for(uint32_t c=2;c<=n;c++)resto.push_back(s[c]);
  const uint32_t g=junta(a,s[A],resto);int pedidos=0;
  const auto chave=[&]{return "p"+std::to_string(pedidos++);};
  // O grupo ainda não pode entrar. Tira a vista do líder, muda um só integrante e entrega o pedido feito com a vista de antes.
  const auto muda=[&](auto&& faz){
   const Vista v=*a.vista(s[A]);
   const std::string cedo=chave();const Resultado r0=a.pedeEntrada(s[A],cedo,v.quando);assert(r0.codigo!=Codigo::Ok);
   faz();const size_t abertas=a.abertas();
   const Vista w=*a.vista(s[A]);assert(w.quando.versao>v.quando.versao&&w.quando.vinculo==v.quando.vinculo&&w.quando.grupo==g);
   assert(a.pedeEntrada(s[A],chave(),v.quando).codigo==Codigo::GrupoMudou&&a.abertas()==abertas&&!a.vista(s[A])->reserva);
   assert(n==4||a.convida(s[A],v.quando,D)==Codigo::GrupoMudou);
   const Resultado r=a.pedeEntrada(s[A],cedo,v.quando);assert(r.repetido&&r.codigo==r0.codigo&&r.id==r0.id); // a recusa original continua a mesma
  };
  // Volta da incursão, um de cada vez. quem é o último a voltar.
  const Vista antes=*a.vista(s[A]);const Resultado r1=pede(a,s[A],"1");for(uint32_t c=1;c<=n;c++)a.carregou(s[c],r1.id);
  volta(a,s[A],"v");
  for(uint32_t c=2;c<=n;c++)if(c!=quem)muda([&]{assert(volta(a,s[c],"v").codigo==Codigo::Ok);});
  muda([&]{assert(volta(a,s[quem],"v").codigo==Codigo::Ok);});
  // Repetir o pedido já atendido conta a mesma execução e não abre outra.
  {const Resultado r=a.pedeEntrada(s[A],"1",antes.quando);assert(r.repetido&&r.codigo==Codigo::Ok&&r.id==r1.id&&r.estado==Estado::Encerrada&&a.abertas()==0);}
  // Cair: a vista de todos prontos não vale mais, nem depois que a pessoa volta.
  const Vista prontos=*a.vista(s[A]);assert(a.cai(s[quem])==Codigo::Ok);
  const Vista sem=*a.vista(s[A]);assert(sem.quando.versao>prontos.quando.versao);
  assert(a.pedeEntrada(s[A],chave(),prontos.quando).codigo==Codigo::GrupoMudou&&a.pedeEntrada(s[A],"ausente",sem.quando).codigo==Codigo::MembroAusente);
  muda([&]{s[quem]=a.conecta(quem);});
  assert(a.pedeEntrada(s[A],chave(),prontos.quando).codigo==Codigo::GrupoMudou&&a.pedeEntrada(s[A],"ausente",sem.quando).codigo==Codigo::MembroAusente&&a.abertas()==0);
  // Trocar de conexão sem a queda ter sido vista também conta.
  const Vista troca=*a.vista(s[A]);s[quem]=a.conecta(quem);
  assert(a.vista(s[A])->quando.versao>troca.quando.versao&&a.pedeEntrada(s[A],chave(),troca.quando).codigo==Codigo::GrupoMudou&&a.abertas()==0);
  // O próprio líder troca de conexão: a vista da anterior não serve na nova.
  const Vista minha=*a.vista(s[A]);a.cai(s[A]);s[A]=a.conecta(A);assert(a.pedeEntrada(s[A],chave(),minha.quando).codigo==Codigo::GrupoMudou&&a.abertas()==0);
  // Quem caiu dentro da incursão e expirou sai do grupo. O pedido de antes disso não vale para os que ficaram.
  const Resultado r2=pede(a,s[A],"2");assert(r2.codigo==Codigo::Ok);for(uint32_t c=1;c<=n;c++)a.carregou(s[c],r2.id);
  for(uint32_t c=1;c<=n;c++)if(c!=quem)volta(a,s[c],"w");
  a.cai(s[quem]);const Vista preso=*a.vista(s[A]);passa(a,50);
  assert(a.abertas()==0&&a.pedeEntrada(s[A],chave(),preso.quando).codigo==(n==2?Codigo::OutroGrupo:Codigo::GrupoMudou)&&a.abertas()==0);
  // Com a vista de agora, quem ficou entra.
  assert(pede(a,s[A],"3").codigo==Codigo::Ok&&a.abertas()==1);
 }
 // Sozinho, trocar de conexão também gasta a vista.
 Autoridade a;Sessao x=a.conecta(A);const Vista v=*a.vista(x);x=a.conecta(A);assert(a.pedeEntrada(x,"k",v.quando).codigo==Codigo::VinculoMudou&&a.abertas()==0&&pede(a,x,"q").codigo==Codigo::Ok);
 std::puts("Elegibilidade: a volta, a queda ou a conexao nova de um integrante gasta a vista do lider");
}
// Ir e voltar à mesma situação não ressuscita pedidos feitos antes. Achado na segunda revisão do PR #54.
void idaEVolta(){
 Autoridade a;Sessao s[5];for(uint32_t c=1;c<=4;c++)s[c]=a.conecta(c);
 // Sozinho, em grupo e sozinho de novo: a entrada solo antiga, com chave nunca vista, não abre nada.
 const Vista so=*a.vista(s[A]);assert(!so.quando.grupo);
 const uint32_t g1=junta(a,s[A],{s[B]});const Vista emGrupo=*a.vista(s[A]);entra(a,{s[A],s[B]},"k");
 for(Sessao q:{s[A],s[B]})volta(a,q,"v");
 saiDoGrupo(a,s[B]);assert(!a.vista(s[A])->quando.grupo&&a.emGrupo(g1)==0);
 assert(a.pedeEntrada(s[A],"nunca vista",so.quando).codigo==Codigo::VinculoMudou&&a.abertas()==0);
 assert(a.convida(s[A],so.quando,D)==Codigo::VinculoMudou&&!a.vista(s[A])->quando.grupo&&a.vista(s[D])->convites.empty());
 assert(a.saiDoGrupo(s[A],g1,emGrupo.quando.vinculo)==Codigo::SemGrupo);
 // Só formar e desfazer o grupo, sem entrar em lugar nenhum, também conta.
 {const Vista v=*a.vista(s[A]);junta(a,s[A],{s[B]});saiDoGrupo(a,s[A]);assert(a.pedeEntrada(s[A],"outra",v.quando).codigo==Codigo::VinculoMudou&&a.pedeEntrada(s[B],"outra",{}).codigo==Codigo::VinculoMudou&&a.abertas()==0);}
 // Com a vista atual, a mesma intenção vale, e repeti-la devolve a mesma execução.
 {const Vista v=*a.vista(s[A]);const Resultado r=a.pedeEntrada(s[A],"agora",v.quando),q=a.pedeEntrada(s[A],"agora",v.quando);assert(r.codigo==Codigo::Ok&&q.repetido&&q.id==r.id&&q.estado==Estado::Reservada&&q.dentro&&a.abertas()==1);a.desiste(s[A],r.id);
  const Resultado z=a.pedeEntrada(s[A],"agora",v.quando);assert(z.repetido&&z.id==r.id&&z.estado==Estado::Cancelada&&!z.dentro&&a.abertas()==0);}
 // B sai e volta ao mesmo grupo. A saída antiga dele não o tira nem derruba a reserva de todos.
 const uint32_t g=junta(a,s[A],{s[B],s[C]});const Vista b1=*a.vista(s[B]);
 saiDoGrupo(a,s[B]);assert(a.emGrupo(g)==2);
 convida(a,s[A],B);const uint32_t n=numero(a,s[B],g);const uint32_t antes=a.vista(s[B])->quando.vinculo;
 assert(a.aceita(s[B],n,antes)==Codigo::Ok&&a.vista(s[B])->quando.grupo==b1.quando.grupo);
 const Resultado r=pede(a,s[A],"trio");assert(r.codigo==Codigo::Ok);
 assert(a.saiDoGrupo(s[B],g,b1.quando.vinculo)==Codigo::VinculoMudou&&a.vista(s[B])->reserva==r.id&&a.vista(s[A])->reserva==r.id&&a.emGrupo(g)==3);
 // Aceite repetido ou atrasado: o convite valeu uma vez, e o seguinte tem outro número.
 desiste(a,s[A]);assert(a.aceita(s[B],n,antes)==Codigo::SemConvite);
 saiDoGrupo(a,s[B]);convida(a,s[A],B);const uint32_t m=numero(a,s[B],g);
 assert(m&&m!=n&&a.aceita(s[B],n,a.vista(s[B])->quando.vinculo)==Codigo::SemConvite&&!a.vista(s[B])->quando.grupo);
 // Um aceite do convite certo, dado antes de B ir a outro grupo e voltar, também não vale.
 const uint32_t v1=a.vista(s[B])->quando.vinculo;junta(a,s[D],{s[B]});saiDoGrupo(a,s[B]);
 assert(a.aceita(s[B],m,v1)==Codigo::VinculoMudou&&!a.vista(s[B])->quando.grupo&&a.aceita(s[B],m,a.vista(s[B])->quando.vinculo)==Codigo::Ok);
 // Convite atrasado: B aceitou, saiu, e o pedido repetido do líder não o chama de novo.
 {saiDoGrupo(a,s[B]);const Vista l=*a.vista(s[A]);convida(a,s[A],B);assert(a.convida(s[A],l.quando,B)==Codigo::Ok&&a.vista(s[B])->convites.size()==1);
  aceita(a,s[B],g);saiDoGrupo(a,s[B]);assert(a.convida(s[A],l.quando,B)==Codigo::GrupoMudou&&a.vista(s[B])->convites.empty());}
 // Toda entrada e saída de grupo, reserva ou incursão muda o vínculo de cada atingido. Nada mais muda.
 vinculos();
 // O número de um convite não serve a outra pessoa.
 convida(a,s[A],B);assert(a.aceita(s[D],numero(a,s[B],g),a.vista(s[D])->quando.vinculo)==Codigo::SemConvite);
 std::puts("Ida e volta: pedido antigo nao vale na mesma situacao de novo");
}

// Pedidos sorteados, com conexões velhas, chaves repetidas e números alheios. O que não pode acontecer nunca acontece.
void sorteado(){
 uint32_t x=2061;auto sorte=[&](uint32_t n){x=x*1664525u+1013904223u;return (x>>16)%n;};
 int tardios=0,entradas=0,conclusoes=0,cancelos=0;size_t maior=0;
 for(int rodada=0;rodada<30;rodada++){
  Ajuste j;j.tolerancia=60;j.carga=40;Autoridade a(j);constexpr uint32_t N=8;
  std::vector<std::vector<Sessao>> todas(N+1);std::map<uint32_t,int> marcas;std::vector<std::vector<std::pair<Vista,std::map<uint32_t,uint32_t>>>> telas(N+1);std::set<uint32_t> usados;std::vector<uint32_t> ultimo(N+1);std::map<uint32_t,std::set<uint32_t>> contou;uint32_t maiorId=0;
  for(uint32_t c=1;c<=N;c++)todas[c].push_back(a.conecta(c));
  // Contagem à parte, feita só do que se vê de fora: quantas vezes cada um mudou de conexão ou de lugar.
  std::vector<uint32_t> mexeu(N+1);std::vector<std::tuple<size_t,bool,uint32_t,uint32_t>> era(N+1);
  const auto observa=[&]{for(uint32_t k=1;k<=N;k++){const auto w=a.vista(todas[k].back());const std::tuple<size_t,bool,uint32_t,uint32_t> e{todas[k].size(),bool(w),w?w->reserva:0,w?w->incursao:0};if(e!=era[k]){era[k]=e;++mexeu[k];}}};
  const auto foto=[&](uint32_t c,uint32_t grupo){std::map<uint32_t,uint32_t> f{{c,mexeu[c]}};for(uint32_t k:a.integrantes(grupo))f[k]=mexeu[k];return f;};
  for(int t=0;t<2500;t++){
   for(int vez=0;vez<3;vez++){
   const uint32_t c=1+sorte(N),outro=1+sorte(N);
   const Sessao s=sorte(12)?todas[c].back():todas[c][sorte(uint32_t(todas[c].size()))];
   // De vez em quando o pedido foi feito vendo uma tela antiga.
   observa();Vista v=tela(a,s);auto viu=foto(c,v.quando.grupo);const auto hoje=foto(c,tela(a,todas[c].back()).quando.grupo);
   if(!sorte(6)&&!telas[c].empty())std::tie(v,viu)=telas[c][telas[c].size()-1-sorte(uint32_t(std::min<size_t>(telas[c].size(),sorte(2)?5:400)))];else if(telas[c].size()<4000)telas[c].push_back({v,viu});
   const auto antes=a.vista(todas[c].back());const bool velha=antes&&(v.incursao!=antes->incursao||v.reserva!=antes->reserva||!(v.quando==antes->quando));
   const std::string chave=std::to_string(sorte(30)?uint32_t(t*3+vez):sorte(50));
   switch(sorte(14)){
    case 0:if(!sorte(12))todas[c].push_back(a.conecta(c));break;
    case 1:if(!sorte(12))a.cai(s);break;
    case 2:case 3:if(a.convida(s,v.quando,outro)==Codigo::Ok)assert(v.quando==antes->quando&&viu==hoje);break;
    case 4:case 7:case 11:if(sorte(4)){for(const Convite& q:v.convites)if(a.aceita(s,q.numero,v.quando.vinculo)==Codigo::Ok){assert(usados.insert(q.numero).second&&v.quando.vinculo==antes->quando.vinculo);break;}}else a.aceita(s,sorte(maiorId+2),v.quando.vinculo);break;
    case 5:if(!sorte(12)&&a.saiDoGrupo(s,v.quando.grupo,v.quando.vinculo)==Codigo::Ok)assert(v.quando.grupo==antes->quando.grupo&&v.quando.vinculo==antes->quando.vinculo);break;
    case 6:if(!sorte(7)){const Resultado r=a.pedeEntrada(s,chave,v.quando);maiorId=std::max(maiorId,r.id);if(r.codigo==Codigo::Ok&&!r.repetido)assert(v.quando==antes->quando&&viu==hoje&&r.dentro);}break;
    case 8:if(!sorte(2)&&a.desiste(s,v.reserva)==Codigo::Ok){++cancelos;assert(v.reserva==antes->reserva);}break;
    case 9:if(!sorte(6)){const Resultado r=a.volta(s,chave,v.incursao);if(r.codigo==Codigo::Ok&&!r.repetido)assert(v.incursao==antes->incursao);}break;
    case 10:a.carregou(s,sorte(maiorId+2));break;
    default:break;
   }
   tardios+=velha;}
   for(uint32_t k=1;k<=N;k++){
    const Sessao q=todas[k].back();const auto w=a.vista(q);if(!w)continue;
    if(w->reserva&&!sorte(8)&&a.carregou(q,w->reserva)==Codigo::Ok&&a.vista(q)->incursao)++entradas;
    if(!w->incursao){anda(a,q,{double(sorte(3))-1,double(sorte(3))-1});continue;}
    const P alvo=w->fase==Fase::Concluida?Entrada:w->aberta?Fim:Alavanca;anda(a,q,{alvo.x-w->eu.x,alvo.y-w->eu.y});abre(a,q);
    const std::vector<uint32_t> dentro=a.membros(w->incursao);
    if(conclui(a,q)==Codigo::Ok){
     ++conclusoes;
     for(uint32_t m:dentro){assert(contou[w->incursao].insert(m).second);++marcas[m];}
    }
   }
   a.avanca();
   // Regras que valem depois de qualquer pedido.
   std::map<uint32_t,uint32_t> onde;
   for(uint32_t id=1;id<=maiorId;id++){const auto m=a.membros(id);assert(m.size()<=MaxGrupo);for(uint32_t k:m)assert(onde.emplace(k,id).second);}
   for(uint32_t k=1;k<=N;k++){
    for(size_t i=0;i+1<todas[k].size();i++)assert(!a.vista(todas[k][i]));
    const auto w=a.vista(todas[k].back());if(!w){continue;}
    assert(w->quando.vinculo>=ultimo[k]);ultimo[k]=w->quando.vinculo;
    assert(w->marcador==marcas[k]&&!(w->incursao&&w->reserva)&&a.emGrupo(w->quando.grupo)<=MaxGrupo&&(!w->quando.grupo||a.emGrupo(w->quando.grupo)>=1));
    const uint32_t lugar=w->incursao?w->incursao:w->reserva;assert((onde.count(k)?onde[k]:0)==lugar);
    maior=std::max(maior,w->incursao?w->outros.size()+1:0);
    for(const Visto& o:w->outros){
     const auto z=a.vista(todas[o.personagem].back());
     if(z){assert(z->incursao==w->incursao);if(!w->incursao)assert(longe(z->eu,w->eu)<=18);}
     else assert(w->incursao&&!o.ligado);
    }
   }
  }
  for(uint32_t k=1;k<=N;k++)a.cai(todas[k].back());
  passa(a,61);assert(a.abertas()==0);
 }
 assert(entradas>200&&conclusoes>100&&cancelos>20&&maior==4&&tardios>10000);
 std::printf("Sorteado: 225000 pedidos, %d entradas, %d conclusoes, %d desistencias, %d vendo tela antiga, nenhuma regra quebrada\n",entradas,conclusoes,cancelos,tardios);
}

// Quantas presenças cada jogador recebe por tique. Serve para pensar em capacidade; não escolhe nenhuma.
void tabela(){
 std::puts("jogadores | todos espalhados: media e pior | todos na praca: media e pior");
 for(int n:{5,50,100,200,500}){
  double media[2]{};size_t pior[2]{};
  for(int junto=0;junto<2;junto++){
   Autoridade a;std::vector<Sessao> s;uint32_t x=7;auto sorte=[&]{x=x*1664525u+1013904223u;return (x>>16)/65536.;};
   for(int i=0;i<n;i++)s.push_back(a.conecta(uint32_t(i+1)));
   std::vector<P> alvo;for(int i=0;i<n;i++)alvo.push_back(junto?P{25+10*sorte(),25+10*sorte()}:P{60*sorte(),60*sorte()});
   for(int t=0;t<300;t++){for(int i=0;i<n;i++){const P e=a.vista(s[size_t(i)])->eu;if(longe(e,alvo[size_t(i)])>.3)anda(a,s[size_t(i)],{alvo[size_t(i)].x-e.x,alvo[size_t(i)].y-e.y});}a.avanca();if(n>200&&t>160)break;}
   for(Sessao q:s){const size_t k=a.vista(q)->outros.size();media[junto]+=double(k)/n;pior[junto]=std::max(pior[junto],k);}
  }
  std::printf("%9d | %6.0f e %3zu                    | %6.0f e %3zu\n",n,media[0],pior[0],media[1],pior[1]);
 }
}
}

int main(int n,char** a){
 if(n>1&&!std::strcmp(a[1],"tabela")){tabela();return 0;}
 n01();n02();n03();n04();n05n06();n07n08();n09n10();atrasados();idaEVolta();durante();elegibilidade();sorteado();
}
