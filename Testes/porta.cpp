// Porta de entrada da autoridade (issue #59): credencial, apresentação, primeiro retrato, presença única e faltas.
#define _GLIBCXX_ASSERTIONS
#include "../Source/CaisAmbar/Porta.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
using namespace Porta;

namespace {
struct Sorte {uint32_t s;uint32_t operator()(){s=s*1664525u+1013904223u;return s>>16;}};
Bilhete bilhete(uint8_t n){Bilhete b;b.fill(n);return b;}
constexpr uint32_t Dia=24*3600*Hz;
struct Mesa {
 Servidor s;Autoridade p{s};
 explicit Mesa(uint32_t gastas=0):s(gastas){for(uint8_t c=1;c<=4;c++)assert(p.registra(c,bilhete(c),Dia));}
 // Um transporte que reaproveita lugares: cada lugar guarda a geração que a porta deu. Nos testes, fala-se do lugar.
 std::map<uint32_t,uint32_t> geracao,deQuem;
 uint32_t lugar(uint32_t g)const{const auto i=deQuem.find(g);return i==deQuem.end()?0:i->second;}
 uint32_t ger(uint32_t l)const{const auto i=geracao.find(l);return i==geracao.end()?0:i->second;}
 bool abre(uint32_t l){const uint32_t g=p.abre();if(g){geracao[l]=g;deQuem[g]=l;}return g;}
 void fechou(uint32_t l){p.fechou(ger(l));}
 Saida manda(uint32_t l,const Bytes& b){Saida r=p.chega(ger(l),b.data(),b.size());if(r.derruba)r.derruba=lugar(r.derruba);return r;}
 std::optional<Bytes> retrato(uint32_t l)const{return p.retrato(ger(l));}
 std::vector<Bytes> desfechos(uint32_t l)const{return p.desfechos(ger(l));}
 uint32_t presente(uint32_t c)const{const uint32_t g=p.presente(c);return g?lugar(g):0;}
 std::vector<uint32_t> avanca(){std::vector<uint32_t> r;for(uint32_t g:p.avanca())r.push_back(lugar(g));return r;}
 void tique(){s.avanca();assert(p.avanca().empty());}
};
Visitante novo(uint8_t quem,uint64_t desafio){Visitante v(quem,0);assert(v.recomeca(bilhete(quem),desafio));return v;}
// O conteúdo do envelope.
Bytes miolo(const Bytes& b){assert(leEntrega(b.data(),b.size()));return {b.begin()+long(TamanhoEntrega),b.end()};}
bool recebe(Visitante& v,const Bytes& b){return v.chega(b.data(),b.size());}
// Abre, apresenta e entrega o aceite.
Visitante entra(Mesa& m,uint32_t lig,uint8_t quem,uint64_t desafio){
 Visitante v=novo(quem,desafio);assert(m.abre(lig));
 const Saida r=m.manda(lig,v.apresenta());assert(!r.fecha&&recebe(v,r.resposta)&&v.selo().personagem==quem);
 return v;
}
Comando anda(double x,double y){Comando c;c.mover={x,y};return c;}
Bytes foto(const Servidor& s,Conexao c){const auto r=s.retrato(c);return r?escreve(*r):Bytes{};}
// Tudo o que se vê do servidor, para provar que algo não teve efeito.
Bytes tudo(const Servidor& s,uint32_t luta,std::initializer_list<Conexao> quem){
 Bytes r;
 for(Conexao c:quem){const Bytes f=foto(s,c);r.insert(r.end(),f.begin(),f.end());for(const Desfecho& d:s.pendentes(c)){const Bytes b=escreve(Fim{c.sessao,d});r.insert(r.end(),b.begin(),b.end());}}
 if(const auto* i=s.instancia(luta))r.push_back(uint8_t(i->agora()));
 return r;
}

void credencial(){
 Mesa m;
 assert(!m.p.registra(0,bilhete(9),9)&&!m.p.registra(5,Bilhete{},9)&&!m.p.registra(5,bilhete(9),0)&&!m.p.registra(5,bilhete(1),9)); // sem dono, vazio, sem prazo e de outro
 assert(m.p.registra(1,bilhete(1),Dia)); // o mesmo, para o mesmo dono, renova o prazo
 // Errado, de ninguém e vencido dão a mesma resposta.
 const Bytes recusa{1,5};uint32_t lig=10;
 const auto tenta=[&](const Bilhete& b,uint32_t quem=5){assert(m.abre(++lig));Saida r=m.manda(lig,escreve(Apresentacao{b,{1,quem,7}}));assert(*leEntrega(r.resposta.data(),r.resposta.size())==(Selo{1,quem,7}));r.resposta=miolo(r.resposta);return r;};
 for(const Bilhete& b:{bilhete(77),Bilhete{}}){const Saida r=tenta(b);assert(r.resposta==recusa&&!r.fecha&&!r.derruba&&!m.retrato(lig));}
 Bilhete quase=bilhete(1);quase[15]^=1;assert(tenta(quase,1).resposta==recusa);
 // Bilhete certo para outro personagem: recusa, e quem é dono dele não sente nada.
 {const Visitante dono=entra(m,80,1,3);const Conexao c{1,dono.aceito()->sessao};for(uint32_t q:{2u,5u,UINT32_MAX})assert(tenta(bilhete(1),q).resposta==recusa&&m.presente(1)==80&&!m.presente(q)&&m.s.atual(c));}
 m.p.registra(5,bilhete(5),3);m.avanca();m.avanca();assert(tenta(bilhete(5)).resposta!=recusa&&m.presente(5)==lig);
 const uint32_t dentro=lig;m.avanca();
 assert(tenta(bilhete(5)).resposta==recusa&&m.presente(5)==dentro); // venceu: não entra de novo, e quem está dentro fica
 m.p.registra(5,bilhete(55),Dia);assert(tenta(bilhete(5)).resposta==recusa&&tenta(bilhete(55)).derruba==dentro);
 m.p.revoga(5);assert(tenta(bilhete(55)).resposta==recusa&&m.presente(5)==lig-1);
 // Recusado pode tentar o certo na mesma ligação, até o limite de faltas.
 assert(m.abre(90)&&miolo(m.manda(90,escreve(Apresentacao{bilhete(77),{1,2,7}})).resposta)==recusa);
 assert(miolo(m.manda(90,escreve(Apresentacao{bilhete(2),{1,2,7}})).resposta).size()>2&&m.presente(2)==90);
 std::puts("Credencial: prazo, troca e revogacao, com a mesma recusa para todos");
}

// O que é de um, entregue por engano ao outro, em cada momento possível.
void trocas(){
 Mesa m;const uint32_t luta=m.s.cria(1,{1,2});
 Visitante a=novo(1,111),b=novo(2,222);m.abre(1);m.abre(2);
 const Bytes okA=m.manda(1,a.apresenta()).resposta;const Bytes fotoA=*m.retrato(1);
 // B ainda não foi aceito: nem aceite, nem foto de A. A foto do próprio B também espera o aceite dele.
 assert(!recebe(b,okA)&&!recebe(b,fotoA)&&!b.aceito()&&!b.jogo()&&!b.comanda({}));
 const Bytes okB=m.manda(2,b.apresenta()).resposta;const Bytes fotoB=*m.retrato(2);
 assert(!recebe(b,fotoB)&&!b.jogo());
 assert(recebe(b,okB)&&b.selo().personagem==2);
 // Aceito e sem foto: a de A não vira a primeira.
 assert(!recebe(b,okA)&&b.selo().personagem==2&&!recebe(b,fotoA)&&!b.jogo()&&!b.comanda({}));
 assert(recebe(b,fotoB)&&b.jogo()&&b.comanda({}));
 // Depois de uma foto válida.
 for(int i=0;i<5;i++)m.tique();
 const P antes=b.jogo()->heroi().p;assert(!recebe(b,*m.retrato(1))&&b.jogo()->heroi().p.x==antes.x&&b.jogo()->heroi().p.y==antes.y);
 // B volta: o aceite e as fotos da conexão anterior não servem, nem um aceite de desafio repetido por outro.
 const Bytes velha=*m.retrato(2);Visitante c=novo(2,333);m.abre(3);
 const Saida r=m.manda(3,c.apresenta());assert(r.derruba==2&&!m.retrato(2));
 assert(!recebe(c,okB)&&!recebe(c,velha)&&!c.aceito());
 assert(recebe(c,r.resposta)&&c.aceito()->sessao!=b.aceito()->sessao&&!recebe(c,velha)&&!recebe(c,okB)&&!c.jogo());
 assert(recebe(c,*m.retrato(3))&&c.jogo()&&!recebe(c,velha)&&!recebe(c,*m.retrato(1)));
 // Quem ficou na conexão velha não recebe a nova.
 assert(!recebe(b,*m.retrato(3)));
 // O resultado também é de quem é, e uma confirmação por engano não gasta o do outro.
 for(int i=0;i<3000&&!m.s.instancia(luta)->estado().encerrada();i++)m.tique();
 m.s.encerra(luta);recebe(a,okA);
 const auto fa=m.desfechos(1),fc=m.desfechos(3);assert(fa.size()==1&&fc.size()==1);
 assert(!recebe(c,fa[0])&&c.desfechos().empty()&&recebe(c,fc[0])&&c.desfechos().size()==1&&recebe(a,fa[0]));
 assert(m.manda(3,escreveConfirma(luta)).efeito&&m.desfechos(1).size()==1);
 std::puts("Trocas: aceite, retrato e resultado de outro sao ignorados em todos os momentos");
}

void presenca(){
 Mesa m;const uint32_t luta=m.s.cria(1,{1,2});const auto eu=[&]{return m.s.instancia(luta)->estado().herois[0];};
 Visitante a=entra(m,1,1,5);const Conexao ca{1,a.aceito()->sessao};
 // Resposta perdida: repetir na mesma ligação dá o mesmo aceite e não abre outra sessão.
 for(int i=0;i<20;i++){const Saida r=m.manda(1,a.apresenta());assert(!r.fecha&&!r.derruba&&r.resposta==entrega(a.selo(),escreve(Aceite{ca.sessao}))&&m.s.atual(ca));}
 // Outra apresentação na mesma ligação não troca de personagem nem de desafio.
 for(const Apresentacao& x:{Apresentacao{bilhete(2),{1,2,5}},Apresentacao{bilhete(1),{1,2,5}},Apresentacao{bilhete(1),{1,1,6}}}){const Saida r=m.manda(1,escreve(x));assert(r.resposta.empty()&&!r.derruba&&m.s.atual(ca)&&!m.presente(2));}
 recebe(a,*m.retrato(1));
 // A mesma credencial em duas ligações: fica a última, e a primeira não faz mais nada.
 Visitante b=novo(1,9);m.abre(2);const Saida r=m.manda(2,b.apresenta());
 assert(r.derruba==1&&!r.fecha&&m.presente(1)==2&&!m.s.atual(ca)&&!m.retrato(1)&&m.desfechos(1).empty());
 const P p=eu().p;
 for(int i=0;i<10;i++){assert(m.manda(1,*a.comanda(anda(1,0))).fecha);m.tique();}
 assert(eu().p.x==p.x&&eu().p.y==p.y);
 // O fim da ligação antiga chega depois e não derruba a nova.
 m.fechou(1);assert(m.presente(1)==2);
 recebe(b,r.resposta);recebe(b,*m.retrato(2));assert(!m.manda(2,*b.comanda(anda(1,0))).fecha);m.tique();assert(eu().p.x>p.x);
 assert(m.retrato(2)&&leRetrato(miolo(*m.retrato(2)))->outros.size()==1&&m.s.instancia(luta)->integrantes().size()==2);
 // Fechar a atual libera, e o número da ligação pode ser usado de novo sem herdar nada.
 m.fechou(2);assert(!m.presente(1)&&m.abre(2)&&!m.retrato(2));
 // Trocar de ligação muitas vezes, sempre uma presença só.
 uint32_t atual=0;for(uint32_t k=0;k<50;k++){Visitante v=novo(1,100+k);m.abre(100+k);const Saida t=m.manda(100+k,v.apresenta());assert(t.derruba==atual);atual=100+k;int n=0;for(uint32_t j=0;j<=k;j++)n+=bool(m.retrato(100+j));assert(n==1);}
 // Sem números de sessão: a nova é recusada e a atual fica.
 Mesa cheia(UINT32_MAX-1);cheia.s.cria(1,{1});Visitante x=entra(cheia,1,1,5);cheia.abre(2);
 const Saida sem=cheia.manda(2,escreve(Apresentacao{bilhete(1),{1,1,6}}));assert(miolo(sem.resposta)==(Bytes{1,5})&&!sem.derruba&&cheia.presente(1)==1&&cheia.retrato(1)&&recebe(x,*cheia.retrato(1)));
 std::puts("Presenca: uma por personagem, com bilhete repetido, resposta perdida e queda atrasada");
}

void faltas(){
 // Sem se apresentar: nada é aceito, nada é contado, e o prazo fecha.
 Mesa m;m.s.cria(1,{1,2});m.abre(1);
 Pacote p;p.instancia=1;p.comandos={anda(1,0)};p.comandos[0].seq=1;
 assert(!m.retrato(1)&&m.desfechos(1).empty());
 const Bytes ruins[]={{},{1},{9,9},{1,0},{1,8},{1,3},escreve(p),escreveConfirma(1),escreveConfirma(0),escreveRecusa(),escreve(Aceite{1}),escreve(Fim{1,{1,true}}),entrega({1,1,1},escreve(Aceite{1})),Bytes(5000,1)};
 for(const Bytes& b:ruins){m.fechou(1);m.abre(1);for(int i=1;i<=MaxFaltas;i++){const Saida r=m.manda(1,b);assert(r.resposta.empty()&&!r.efeito&&r.fecha==(i==MaxFaltas));}assert(m.manda(1,b).fecha&&m.abre(1));}
 // Adivinhar bilhete também gasta faltas.
 m.fechou(1);m.abre(1);for(int i=1;i<=MaxFaltas;i++)assert(m.manda(1,escreve(Apresentacao{bilhete(99),{1,1,uint64_t(i)}})).fecha==(i==MaxFaltas));
 assert(m.manda(1,escreve(Apresentacao{bilhete(1),{1,1,1}})).fecha&&!m.presente(1));
 // O prazo é só de quem não entrou.
 Visitante v=entra(m,7,1,5);m.abre(8);
 std::vector<uint32_t> fechadas;uint32_t quando=0;for(uint32_t t=1;t<=2*PrazoApresentacao;t++)for(uint32_t n:m.avanca()){fechadas.push_back(n);quando=t;}
 assert(fechadas==std::vector<uint32_t>{8}&&quando==PrazoApresentacao&&m.presente(1)==7&&m.manda(8,v.apresenta()).fecha);
 std::puts("Faltas: sem aceite nada vale, e insistir ou demorar fecha a ligacao");
}

// Comando e confirmação sem valor não mudam nada, comparado a um servidor igual que não os recebeu.
void semEfeito(){
 Mesa m,par;const uint32_t luta=m.s.cria(1,{1,2});par.s.cria(1,{1,2});const uint32_t outra=m.s.cria(1,{3});par.s.cria(1,{3});
 Visitante a=entra(m,1,1,5),b=entra(par,1,1,5);entra(m,2,2,6);entra(par,2,2,6);
 const Conexao um{1,a.aceito()->sessao},dois{2,a.aceito()->sessao+1};
 recebe(a,*m.retrato(1));recebe(b,*par.retrato(1));
 const auto iguais=[&]{assert(tudo(m.s,luta,{um,dois})==tudo(par.s,luta,{um,dois}));};
 std::vector<Bytes> passados;int mexeu=0;
 for(int t=0;t<400&&!m.s.instancia(luta)->estado().encerrada();t++){
  const Comando c=anda(t/15%2?1:-1,-.4);const Bytes bom=*a.comanda(c),igual=*b.comanda(c);assert(bom==igual);
  m.manda(1,bom);par.manda(1,igual);
  // Repetido, antigo, de outra luta, do futuro e confirmação de luta que não acabou. Nenhum conta falta.
  passados.push_back(bom);assert(!m.manda(1,bom).fecha&&!m.manda(1,passados[size_t(t)/2]).fecha);
  Pacote x=*lePacote(bom);x.instancia=outra;assert(!m.manda(1,escreve(x)).fecha);
  x.instancia=luta;if(!x.comandos.empty()){x.comandos.back().visto=UINT32_MAX;x.comandos.back().seq+=1;assert(!m.manda(1,escreve(x)).fecha);}
  for(uint32_t id:{luta,outra,999u})assert(!m.manda(1,escreveConfirma(id)).efeito);
  iguais();m.tique();par.tique();iguais();
  recebe(a,*m.retrato(1));recebe(b,*par.retrato(1));mexeu+=a.jogo()->heroi().p.x!=8;
 }
 assert(mexeu>100);
 // Fim da luta: um efeito por pessoa, repetindo a confirmação à vontade e por conexões novas.
 for(Mesa* q:{&m,&par}){for(int i=0;i<3000&&!q->s.instancia(luta)->estado().encerrada();i++)q->tique();assert(!q->manda(1,escreveConfirma(luta)).efeito);q->s.encerra(luta);}
 iguais();int efeitos=0;
 for(int i=0;i<10;i++){const Saida r=m.manda(1,escreveConfirma(luta));if(r.efeito){++efeitos;assert(r.efeito->instancia==luta);}assert(!r.fecha&&!m.manda(1,escreveConfirma(outra)).efeito);}
 Visitante c=entra(m,30,1,8);efeitos+=bool(m.manda(30,escreveConfirma(luta)).efeito);assert(efeitos==1&&m.desfechos(30).empty()&&m.desfechos(2).size()==1);
 // Quem caiu antes de confirmar recebe o resultado na volta, e confirma uma vez.
 m.fechou(2);Visitante d=entra(m,31,2,9);const auto f=m.desfechos(31);assert(f.size()==1&&recebe(d,f[0])&&m.manda(31,escreveConfirma(luta)).efeito&&!m.manda(31,escreveConfirma(luta)).efeito);
 // Vários resultados esperando: cada confirmação gasta só o dela, e o efeito é o dela.
 std::vector<uint32_t> lutas;for(int k=0;k<3;k++){const uint32_t id=m.s.cria(1,{4});for(int i=0;i<3000&&!m.s.instancia(id)->estado().encerrada();i++)m.tique();m.s.encerra(id);lutas.push_back(id);}
 entra(m,40,4,10);assert(m.desfechos(40).size()==3);size_t resta=3;
 for(uint32_t id:{lutas[1],lutas[2],lutas[0]}){const Saida r=m.manda(40,escreveConfirma(id));assert(r.efeito&&r.efeito->instancia==id&&m.desfechos(40).size()==--resta);}
 std::puts("Sem efeito: repetido, antigo, de outra luta e confirmacao a mais nao mudam nada");
}

// Uma luta nova na mesma conexão, e fotos da anterior chegando depois.
void outraLuta(){
 Mesa m;const uint32_t g1=m.s.cria(1,{1});Visitante v=entra(m,1,1,5);recebe(v,*m.retrato(1));const Bytes velha=*m.retrato(1);
 for(int i=0;i<3000&&!m.s.instancia(g1)->estado().encerrada();i++)m.tique();
 m.s.encerra(g1);assert(!m.retrato(1));
 const uint32_t g2=m.s.cria(1,{1});assert(recebe(v,*m.retrato(1))&&!recebe(v,velha)&&v.jogo()->heroi().hp==100);
 const Bytes c=*v.comanda(anda(1,0));assert(lePacote(c)->instancia==g2&&!m.manda(1,c).fecha);m.tique();
 assert(m.s.instancia(g2)->estado().herois[0].p.x>8);
 std::puts("Outra luta: a mesma conexao segue para a seguinte");
}

// Formato das mensagens novas: ida e volta, cortes, sobras e bits trocados.
void formato(){
 const Apresentacao a{bilhete(3),{9,10,0x0102030405060708}};const Bytes ba=escreve(a);
 assert(ba.size()==34&&*leApresentacao(ba.data(),ba.size())==a&&ba[18]==9&&ba[22]==10&&ba[26]==8&&ba[33]==1);
 const Bytes bo=escreve(Aceite{3}),bf=escreve(Fim{4,{5,true}}),bc=escreveConfirma(6),be=entrega(a.selo,bo);
 const auto f=*leFim(bf.data(),bf.size());assert(f.sessao==4&&f.desfecho.instancia==5&&f.desfecho.venceu&&*leConfirma(bc.data(),bc.size())==6&&leAceite(bo.data(),bo.size())->sessao==3);
 assert(be.size()==TamanhoEntrega+bo.size()&&*leEntrega(be.data(),be.size())==a.selo&&miolo(be)==bo);
 // Cada leitor sobre cada mensagem mexida: recusa, ou é a única forma de escrever o que leu.
 const auto confere=[](const Bytes& b){
  const auto* d=b.data();const size_t n=b.size();int lidas=0;
  if(const auto x=leApresentacao(d,n)){assert(escreve(*x)==b&&x->selo.valido());++lidas;}
  if(const auto x=leAceite(d,n)){assert(escreve(*x)==b&&x->sessao);++lidas;}
  if(const auto x=leFim(d,n)){assert(escreve(*x)==b);++lidas;}
  if(const auto x=leConfirma(d,n)){assert(escreveConfirma(*x)==b);++lidas;}
  if(const auto x=leEntrega(d,n)){assert(x->valido()&&entrega(*x,miolo(b))==b);++lidas;}
  assert(lidas<=1&&(!lidas||tipo(d,n)));return lidas;
 };
 for(const Bytes& b:{ba,bo,bf,bc,be}){
  assert(confere(b)==1);
  // O envelope não conhece o tamanho do conteúdo: cortes e sobras dele são recusados por quem lê o conteúdo.
  const size_t fixo=b==be?TamanhoEntrega+1:b.size();
  for(size_t n=0;n<fixo;n++)assert(!confere(Bytes(b.begin(),b.begin()+long(n))));
  Bytes x=b;if(b!=be){x.push_back(0);assert(!confere(x));}
  for(size_t i=0;i<b.size();i++)for(int k=0;k<8;k++){x=b;x[i]^=uint8_t(1<<k);confere(x);if(i==0)assert(!confere(x)&&!tipo(x.data(),x.size()));}
 }
 // Zero não identifica nada.
 for(const Selo& z:{Selo{0,1,1},Selo{1,0,1},Selo{1,1,0}})assert(!confere(escreve(Apresentacao{bilhete(1),z}))&&!confere(entrega(z,bo)));
 for(const Bytes& b:{escreve(Aceite{0}),escreve(Fim{0,{1,true}}),escreve(Fim{1,{0,true}}),escreveConfirma(0)})assert(!confere(b));
 std::puts("Formato: mensagens novas inteiras ou recusadas");
}

// Tudo o que a aplicação pode mostrar ou enviar a partir do visitante, sem avançar nada.
Bytes mostra(const Visitante& v){
 Bytes r;const auto junta=[&](const Bytes& b){r.push_back(uint8_t(b.size()));r.insert(r.end(),b.begin(),b.end());};
 r.push_back(uint8_t(v.recusas()));
 if(v.aceito())junta(escreve(*v.aceito()));
 for(const auto& [i,d]:v.desfechos())junta(escreve(Fim{i,d}));
 if(const Cliente* c=v.jogo()){Retrato x=c->visto();junta(escreve(x));x.eu=c->heroi();junta(escreve(x));}
 return r;
}
const Bytes Nada{0};

// O visitante recusa identificador inválido antes de ter qualquer estado, e depois também. Achado na revisão do PR #60.
void identificadores(){
 Retrato r;r.sessao=7;r.instancia=3;r.eu.p={8,15};
 Visitante v(1,0);
 // Sem tentativa: nada a enviar, nada a mostrar, nada a receber. Dado inválido não começa uma.
 assert(v.apresenta().empty()&&mostra(v)==Nada&&!recebe(v,entrega({1,1,5},escreve(Aceite{7})))&&!recebe(v,entrega({},escreve(Aceite{7}))));
 assert(!v.recomeca(Bilhete{},5)&&!v.recomeca(bilhete(1),0)&&!v.selo().tentativa&&v.apresenta().empty());
 Visitante ninguem(0,0);assert(!ninguem.recomeca(bilhete(1),5));
 assert(v.recomeca(bilhete(1),5)&&v.selo()==(Selo{1,1,5}));const Selo meu=v.selo();
 const auto com=[&](uint32_t sessao,uint32_t instancia,Selo s){Retrato x=r;x.sessao=sessao;x.instancia=instancia;return entrega(s,escreve(x));};
 const Selo alheios[]={{2,1,5},{1,2,5},{1,1,6},{0,1,5},{1,0,5},{1,1,0},{}};
 // Antes do aceite, nada entra, nem o que estaria certo depois. Sem envelope, nunca.
 for(uint32_t s:{0u,7u})for(uint32_t i:{0u,3u,UINT32_MAX})assert(!recebe(v,com(s,i,meu))&&mostra(v)==Nada&&!v.comanda({}));
 assert(!recebe(v,entrega(meu,escreve(Fim{7,{3,true}})))&&!recebe(v,entrega(meu,escreve(Aceite{0})))&&!recebe(v,escreve(Aceite{7}))&&!recebe(v,escreveRecusa())&&!recebe(v,{})&&mostra(v)==Nada);
 for(const Selo& s:alheios)assert(!recebe(v,entrega(s,escreve(Aceite{7})))&&!recebe(v,entrega(s,escreveRecusa()))&&mostra(v)==Nada);
 assert(recebe(v,entrega(meu,escreve(Aceite{7}))));const Bytes aceito=mostra(v);
 // Aceito e sem luta: a luta zero era o caso que usava um cliente que não existia.
 for(const Bytes& b:{com(7,0,meu),com(0,3,meu),com(8,3,meu),entrega(meu,escreve(Fim{0,{3,true}})),entrega(meu,escreve(Fim{8,{3,true}})),entrega(meu,escreve(Fim{7,{0,true}})),entrega(meu,escreve(Aceite{9})),entrega(meu,escreveRecusa())})assert(!recebe(v,b)&&mostra(v)==aceito&&!v.comanda({}));
 for(const Selo& s:alheios)assert(!recebe(v,com(7,3,s))&&!recebe(v,entrega(s,escreve(Fim{7,{3,true}})))&&mostra(v)==aceito);
 assert(recebe(v,com(7,3,meu))&&v.jogo()&&v.comanda({}));const Bytes jogando=mostra(v);
 // Com luta: o inválido não troca o que já havia.
 for(const Bytes& b:{com(7,0,meu),com(7,2,meu),com(0,3,meu),com(6,9,meu),com(8,9,meu),entrega(meu,escreve(Aceite{9})),entrega(meu,escreve(Aceite{6}))})assert(!recebe(v,b)&&mostra(v)==jogando);
 for(const Selo& s:alheios)assert(!recebe(v,com(7,9,s))&&!recebe(v,entrega(s,escreve(Aceite{9})))&&mostra(v)==jogando);
 std::puts("Identificadores: o visitante recusa zero, outro personagem, outra sessao e outra luta sem mudar nada");
}

// Contrato da tentativa: nada de uma tentativa anterior aparece na atual, nem por um instante. De propósito, tudo o que
// poderia separar as duas por sorte é igual: mesmo desafio, mesmo bilhete e, com o servidor reiniciado, as mesmas
// sessões e as mesmas lutas.
void isolamento(){
 Visitante v(1,0),outro(2,0);std::vector<Bytes> passado;int recusadas=0,tentativas=0;
 const auto ecoa=[&]{const Bytes antes=mostra(v);for(const Bytes& b:passado){assert(!recebe(v,b)&&mostra(v)==antes);++recusadas;}};
 for(int servidor=0;servidor<4;servidor++){
  Mesa m;uint32_t luta=m.s.cria(1,{1,2});
  for(uint32_t k=0;k<6;k++){
   std::vector<Bytes> desta;const auto chegou=[&](const Bytes& b){desta.push_back(b);return recebe(v,b);};
   const Selo antes=v.selo();assert(v.recomeca(bilhete(1),5)&&v.selo().tentativa==antes.tentativa+1);++tentativas;
   // Antes de qualquer mensagem já não há o que mostrar, nem o que enviar além da apresentação.
   assert(mostra(v)==Nada&&!v.comanda(anda(1,0)));ecoa();assert(mostra(v)==Nada);
   const uint32_t lig=10+k;m.abre(lig);
   if(k%3==2){ // esta é recusada: a recusa também é só dela
    const Bytes n=m.manda(lig,escreve(Apresentacao{bilhete(9),v.selo()})).resposta;assert(chegou(n)&&v.recusas()==1&&mostra(v)!=Nada);ecoa();m.fechou(lig);
    passado.insert(passado.end(),desta.begin(),desta.end());continue;
   }
   // Quem usa o mesmo desafio com outro personagem, na mesma altura da conta.
   outro.recomeca(bilhete(2),5);m.abre(50+k);const Bytes alheio=m.manda(50+k,outro.apresenta()).resposta;recebe(outro,alheio);assert(!recebe(v,alheio)&&mostra(v)==Nada);
   const Bytes ok=m.manda(lig,v.apresenta()).resposta;assert(mostra(v)==Nada&&chegou(ok)&&!v.jogo()&&v.desfechos().empty());ecoa();
   assert(!recebe(v,*m.retrato(50+k))&&!v.jogo()&&chegou(*m.retrato(lig))&&v.jogo()->heroi().hp==m.s.instancia(luta)->estado().herois[0].hp);ecoa();
   for(int i=0;i<20;i++){m.manda(lig,*v.comanda(anda(k%2?1:-1,0)));m.tique();chegou(*m.retrato(lig));if(i%7==0)ecoa();}
   if(k%2){ // acaba a luta, com o resultado chegando nesta tentativa, e outra começa
    for(int i=0;i<3000&&!m.s.instancia(luta)->estado().encerrada();i++)m.tique();
    chegou(*m.retrato(lig));m.s.encerra(luta);const auto f=m.desfechos(lig);assert(!f.empty());for(const Bytes& b:f)assert(chegou(b));
    assert(v.desfechos().size()==f.size());ecoa();luta=m.s.cria(1,{1,2});
   }
   passado.insert(passado.end(),desta.begin(),desta.end());
  }
 }
 // No fim dos números de tentativa, recusa e não toca na atual.
 Visitante fim(1,0,UINT32_MAX-1);assert(fim.recomeca(bilhete(1),5)&&recebe(fim,entrega({UINT32_MAX,1,5},escreve(Aceite{7}))));
 const Bytes tem=mostra(fim);for(int i=0;i<3;i++)assert(!fim.recomeca(bilhete(1),5)&&mostra(fim)==tem&&fim.selo().tentativa==UINT32_MAX);
 assert(tentativas==24&&recusadas>10000);
 std::printf("Isolamento: %d tentativas com o mesmo desafio; %d mensagens de antes recusadas, sem aparecer em nenhum instante\n",tentativas,recusadas);
}

// O transporte reaproveita o lugar de uma conexão que acabou, e o trabalho atrasado dela ainda chega.
void geracoes(){
 for(int como=0;como<4;como++){
  Mesa m,par;for(Mesa* q:{&m,&par})q->s.cria(1,{1,2});
  Visitante a=entra(m,1,1,5);entra(par,1,1,5);const uint32_t velha=m.ger(1);recebe(a,*m.retrato(1));
  const Bytes tarde[]={a.apresenta(),*a.comanda(anda(1,0)),escreveConfirma(1),escreve(Apresentacao{bilhete(2),{1,2,8}}),{},Bytes(50,7)};
  // Acaba por queda, por reentrada, por faltas ou por prazo. Depois, o mesmo lugar recebe outra conexão.
  const auto acaba=[&](Mesa& q){
   if(como==0)q.fechou(1);
   if(como==1){entra(q,9,1,6);q.fechou(9);}
   if(como==2)for(int i=0;i<MaxFaltas;i++)q.manda(1,{});
   if(como==3){q.fechou(1);q.abre(1);for(uint32_t i=0;i<PrazoApresentacao;i++)q.avanca();}
  };
  const uint32_t antes=m.ger(1);acaba(m);acaba(par);
  Visitante b=entra(m,1,1,7),d=entra(par,1,1,7);assert(m.ger(1)>velha&&m.ger(1)>antes);
  recebe(b,*m.retrato(1));recebe(d,*par.retrato(1));
  const Conexao agora{1,b.aceito()->sessao};
  for(int t=0;t<60;t++){
   // Tudo o que a geração antiga ainda pode fazer, inclusive avisar que fechou, mais de uma vez.
   for(const Bytes& x:tarde){const Saida r=m.p.chega(velha,x.data(),x.size());assert(r.fecha&&r.resposta.empty()&&!r.derruba&&!r.efeito);}
   m.p.fechou(velha);m.p.fechou(0);assert(m.presente(1)==1&&!m.presente(2)&&!m.p.retrato(velha)&&m.p.desfechos(velha).empty()&&m.s.atual(agora));
   const Bytes x=*b.comanda(anda(0,-1)),y=*d.comanda(anda(0,-1));assert(x==y);m.manda(1,x);par.manda(1,y);
   m.tique();par.tique();assert(tudo(m.s,1,{agora})==tudo(par.s,1,{agora}));
   recebe(b,*m.retrato(1));recebe(d,*par.retrato(1));
  }
  // A ordem de derrubar também fala da geração, e não do lugar.
  m.abre(5);const Bytes ap=escreve(Apresentacao{bilhete(1),{1,1,77}});const Saida r=m.p.chega(m.ger(5),ap.data(),ap.size());assert(r.derruba==m.ger(1)&&r.derruba!=velha);
 }
 // No fim dos números, recusa sem tocar em quem está.
 Servidor s;Autoridade p(s,UINT32_MAX-1);p.registra(1,bilhete(1),Dia);const uint32_t u=p.abre();assert(u==UINT32_MAX);
 const Bytes ap=escreve(Apresentacao{bilhete(1),{1,1,5}});assert(!p.chega(u,ap.data(),ap.size()).fecha);
 for(int i=0;i<3;i++)assert(p.abre()==0&&p.presente(1)==u);
 p.fechou(u);assert(p.abre()==0);
 std::puts("Geracoes: o trabalho atrasado de uma conexao extinta nao toca na atual, mesmo no lugar dela");
}

// Programas que se reconectam, às vezes com o mesmo personagem, e mensagens guardadas, trocadas e estragadas.
void sorteado(){
 int aceites=0,quedas=0,efeitosTotais=0,alheias=0;
 for(uint32_t rodada=0;rodada<7;rodada++){
  Sorte g{rodada*77+5};Mesa m;
  struct Programa {Visitante v;uint8_t quem;uint32_t lig=0;std::vector<Bytes> subidas{};};
  // A quem e a qual tentativa cada mensagem da autoridade foi mandada, anotado à parte do que ela diz de si.
  struct Carta {Bytes b;size_t dono;uint32_t tentativa;};
  std::vector<Programa> gente;for(uint8_t i=0;i<8;i++)gente.push_back({Visitante(1u+i%5,0),uint8_t(1+i%5)});
  std::vector<Carta> caixa;std::map<std::pair<uint32_t,uint32_t>,int> efeitos;uint32_t prox=0,luta=0;
  const auto entregaA=[&](size_t i,const Carta& c){
   const Bytes antes=mostra(gente[i].v);const bool minha=c.dono==i&&c.tentativa==gente[i].v.selo().tentativa;
   const bool entrou=recebe(gente[i].v,c.b);
   if(!minha){assert(!entrou&&mostra(gente[i].v)==antes);++alheias;}
   return entrou;
  };
  for(int t=0;t<4000;t++){
   if(!luta||!m.s.instancia(luta)){std::vector<uint32_t> q;for(uint32_t c=1;c<=4;c++)if(g()%2)q.push_back(c);luta=m.s.cria(int(1+g()%3),q);}
   else if(m.s.instancia(luta)->estado().encerrada()||g()%3000==0)m.s.encerra(luta);
   for(size_t i=0;i<gente.size();i++){
    Programa& e=gente[i];
    if(!e.lig&&g()%40)continue; // fechada: espera um pouco antes de tentar de novo
    if(!e.lig||g()%200==0){ // conexão nova; a anterior nem sempre é fechada
     if(e.lig&&g()%2)m.fechou(e.lig);
     e.lig=++prox;m.abre(e.lig);assert(e.v.recomeca(bilhete(e.quem),1000+i)&&mostra(e.v)==Nada);
    }
    Bytes b=g()%3?(e.v.jogo()?*e.v.comanda(anda(double(g()%3)-1,double(g()%3)-1)):e.v.apresenta()):e.subidas.empty()?Bytes{}:e.subidas[g()%e.subidas.size()];
    if(!e.v.desfechos().empty()&&g()%2)b=escreveConfirma(e.v.desfechos().rbegin()->first);
    if(g()%40==0&&!b.empty())b[g()%b.size()]^=uint8_t(1+g()%255);else if(g()%10==0)e.subidas.push_back(b);
    const uint32_t tentativa=e.v.selo().tentativa;
    const Saida r=m.manda(e.lig,b);
    if(r.efeito){++efeitosTotais;uint32_t dono=0;for(uint32_t c=1;c<=4;c++)if(m.presente(c)==e.lig)dono=c;assert(dono&&++efeitos[std::pair(dono,r.efeito->instancia)]==1);}
    if(r.derruba){++quedas;assert(r.derruba!=e.lig&&!m.retrato(r.derruba)&&m.manda(r.derruba,e.v.apresenta()).fecha);}
    // Uma apresentação guardada de antes leva o selo dela, e a resposta também: não serve para a tentativa atual.
    if(!r.resposta.empty()){const Selo s=*leEntrega(r.resposta.data(),r.resposta.size());const Carta c{r.resposta,i,s==e.v.selo()?tentativa:0};if(g()%4)aceites+=entregaA(i,c)&&e.v.aceito();caixa.push_back(c);}
    if(const auto f=m.retrato(e.lig);f&&*leEntrega(f->data(),f->size())==e.v.selo()){const Carta c{*f,i,tentativa};if(g()%4)entregaA(i,c);if(g()%50==0)caixa.push_back(c);}
    for(const Bytes& f:m.desfechos(e.lig))if(*leEntrega(f.data(),f.size())==e.v.selo()){const Carta c{f,i,tentativa};entregaA(i,c);if(g()%5==0)caixa.push_back(c);}
    for(int k=0;k<2&&!caixa.empty();k++)entregaA(i,caixa[g()%caixa.size()]);
    if(caixa.size()>300)caixa.erase(caixa.begin(),caixa.begin()+150);
    if(e.subidas.size()>60)e.subidas.erase(e.subidas.begin(),e.subidas.begin()+30);
    if(r.fecha)e.lig=0;
   }
   m.s.avanca();m.avanca();
   std::set<uint32_t> usadas;for(uint32_t c=1;c<=4;c++)if(const uint32_t l=m.presente(c))assert(usadas.insert(l).second);
   for(uint32_t l=prox>40?prox-40:1;l<=prox;l++)if(m.retrato(l))assert(usadas.count(l));
  }
 }
 std::printf("Sorteado: %d aceites, %d conexoes trocadas, %d efeitos, nenhum repetido; %d mensagens de outra tentativa, nenhuma vista\n",aceites,quedas,efeitosTotais,alheias);
 assert(aceites>500&&quedas>200&&efeitosTotais>25&&alheias>10000);
}
}
int main(){formato();credencial();trocas();presenca();faltas();semEfeito();outraLuta();identificadores();isolamento();geracoes();sorteado();}
