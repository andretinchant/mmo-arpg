#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

// Cidade compartilhada, grupo, incursão privada e volta. Regras de uma autoridade só, em memória e em tiques
// fixos. Sem transporte, login, disco ou combate. Números e mapas são do ensaio, não decisões do jogo.
namespace Mundo {
inline constexpr int Hz=20;
inline constexpr double Dt=1./Hz,Passo=5.7*Dt; // a velocidade do protótipo
inline constexpr size_t MaxGrupo=4;

struct P {double x=0,y=0;};
inline double longe(P a,P b){return std::hypot(a.x-b.x,a.y-b.y);}

struct Ajuste {
 uint32_t tolerancia=60*Hz;  // quem caiu mantém o lugar por este tempo
 uint32_t carga=30*Hz;       // prazo para o grupo inteiro carregar o destino
 double raio=18;             // até onde se vê na cidade
 double cidade=60;           // lado da cidade quadrada
};

// Percurso mínimo do ensaio: corredor com alavanca, porta e fim.
inline constexpr P Entrada{2,0},Alavanca{6,2},Fim{28,0};
inline constexpr double Porta=12,Comprimento=30,MeiaLargura=3,Alcance=1.5;

enum class Codigo {Ok,SessaoInvalida,ChaveVazia,ChaveEmUso,Invalido,GrupoCheio,SemConvite,JaTemGrupo,SemGrupo,SoLider,
                   MembroAusente,EmTransferencia,EmIncursao,ForaDaCidade,ForaDaIncursao,SemReserva,Longe,Fechada,JaFeito,
                   OutroLugar,OutroGrupo,ComposicaoMudou};
enum class Fase {Reservada,Percurso,Concluida};
// Em que pé está agora a execução de que um resultado fala. As três últimas são finais.
enum class Estado {Nenhum,Reservada,EmCurso,Concluida,Cancelada,Vencida,Encerrada};

// A conexão já validada por quem integra. O cliente nunca informa o próprio personagem.
struct Sessao {uint32_t personagem=0,numero=0;};
// codigo e id contam o que aconteceu com o pedido, e não mudam ao repetir. estado e dentro são de agora:
// dentro diz se este personagem ainda está ligado àquela execução.
struct Resultado {Codigo codigo=Codigo::Ok;uint32_t id=0;bool repetido=false;Estado estado=Estado::Nenhum;bool dentro=false;};

struct Visto {uint32_t personagem=0;P p;bool ligado=true;};
struct Vista {
 uint32_t incursao=0,reserva=0,grupo=0,versao=0; // incursao zero: está na cidade. versao: muda a cada troca de integrantes e a cada entrada reservada
 Fase fase=Fase::Reservada;
 bool aberta=false;
 P eu;
 std::vector<Visto> outros;
 int marcador=0;
};

// Cada pedido diz sobre qual execução ou grupo ele é. Um pedido atrasado, feito para outro, é recusado sem efeito.
class Autoridade {
public:
 explicit Autoridade(Ajuste a={}):ajuste(a){}

 // Conexão nova e validada. Invalida a anterior e devolve o personagem para onde a autoridade diz que ele está.
 Sessao conecta(uint32_t personagem){
  auto [i,novo]=fichas.try_emplace(personagem);
  Ficha& f=i->second;
  if(novo)f.p=praca();
  recarrega(personagem,f);
  f.ligado=true;
  return {personagem,++f.sessao};
 }
 // Só a conexão atual pode cair: a queda de uma antiga chega tarde e não derruba a nova.
 Codigo cai(Sessao s){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  f->ligado=false;f->caiu=tique;recarrega(s.personagem,*f);
  return Codigo::Ok;
 }

 // O cliente pede uma direção. Um passo por tique, e a porta fechada não deixa passar.
 Codigo anda(Sessao s,uint32_t onde,P d){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  if(onde!=f->incursao)return Codigo::OutroLugar;
  const double n=std::hypot(d.x,d.y);
  if(!std::isfinite(n))return Codigo::Invalido;
  if(f->andou==tique+1)return Codigo::JaFeito;
  f->andou=tique+1;
  if(n<.05)return Codigo::Ok;
  const P q{f->p.x+d.x/n*Passo,f->p.y+d.y/n*Passo};
  if(!f->incursao){f->p={std::clamp(q.x,0.,ajuste.cidade),std::clamp(q.y,0.,ajuste.cidade)};return Codigo::Ok;}
  const double fim=!incursoes.at(f->incursao).aberta&&f->p.x<=Porta?Porta:Comprimento;
  f->p={std::clamp(q.x,0.,fim),std::clamp(q.y,-MeiaLargura,MeiaLargura)};
  return Codigo::Ok;
 }

 // ---- Grupo
 // grupo zero cria um.
 Codigo convida(Sessao s,uint32_t grupo,uint32_t alvo){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  if(grupo!=f->grupo)return Codigo::OutroGrupo;
  const auto a=fichas.find(alvo);
  if(alvo==s.personagem||a==fichas.end()||!a->second.ligado)return Codigo::Invalido;
  if(f->reserva)return Codigo::EmTransferencia;
  if(a->second.grupo)return Codigo::JaTemGrupo;
  if(!f->grupo){
   f->grupo=++ultimo;grupos[f->grupo]={s.personagem,1,{s.personagem},{}};
  }
  Grupo& g=grupos.at(f->grupo);
  if(g.lider!=s.personagem)return Codigo::SoLider;
  if(g.membros.size()>=MaxGrupo)return Codigo::GrupoCheio;
  g.convites.insert(alvo);
  return Codigo::Ok;
 }
 Codigo aceita(Sessao s,uint32_t grupo){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  const auto i=grupos.find(grupo);
  // A mesma resposta para grupo inexistente e sem convite: o número não revela nada.
  if(i==grupos.end()||!i->second.convites.count(s.personagem))return Codigo::SemConvite;
  if(f->grupo)return Codigo::JaTemGrupo;
  if(f->reserva||fichas.at(i->second.lider).reserva)return Codigo::EmTransferencia; // a composição reservada não muda
  if(i->second.membros.size()>=MaxGrupo)return Codigo::GrupoCheio;
  i->second.convites.erase(s.personagem);i->second.membros.push_back(s.personagem);++i->second.versao;f->grupo=grupo;
  return Codigo::Ok;
 }
 Codigo saiDoGrupo(Sessao s,uint32_t grupo){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  if(!f->grupo)return Codigo::SemGrupo;
  if(grupo!=f->grupo)return Codigo::OutroGrupo;
  if(f->reserva)cancela(f->reserva,Estado::Cancelada);
  desliga(s.personagem,*f);
  return Codigo::Ok;
 }

 // ---- Entrada em duas fases
 // Reserva uma execução para a composição que o líder estava vendo: o grupo (zero, sozinho) e a
 // versão da vista. Se ela mudou no caminho, nada é reservado. Um pedido atrasado não abre uma segunda incursão. Ninguém sai da cidade ainda.
 Resultado pedeEntrada(Sessao s,const std::string& chave,uint32_t grupo,uint32_t versao){return operacao(s,chave,{'e',grupo,versao},[&](Ficha& f)->Resultado{
  if(f.incursao)return {Codigo::EmIncursao,f.incursao};
  if(f.reserva)return {Codigo::EmTransferencia,f.reserva};
  if(grupo!=f.grupo)return {Codigo::OutroGrupo};
  std::vector<uint32_t> quem{s.personagem};
  if(f.grupo){
   const Grupo& g=grupos.at(f.grupo);
   if(g.lider!=s.personagem)return {Codigo::SoLider};
   quem=g.membros;
  }
  if(versao!=versaoDe(f))return {Codigo::ComposicaoMudou};
  for(uint32_t c:quem){
   const Ficha& m=fichas.at(c);
   if(!m.ligado)return {Codigo::MembroAusente};
   if(m.incursao)return {Codigo::EmIncursao};
   if(m.reserva)return {Codigo::EmTransferencia};
  }
  const uint32_t id=++ultimo;
  incursoes[id]={Fase::Reservada,quem,{},false,tique+ajuste.carga};
  for(uint32_t c:quem)fichas.at(c).reserva=id;
  ++(f.grupo?grupos.at(f.grupo).versao:f.sozinho);
  return {Codigo::Ok,id};
 });}
 // O cliente terminou de carregar. Quando o último termina, todos mudam de lugar no mesmo passo.
 Codigo carregou(Sessao s,uint32_t id){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  if(f->incursao&&f->incursao==id)return Codigo::JaFeito;
  if(!id||f->reserva!=id)return Codigo::SemReserva;
  Incursao& i=incursoes.at(id);
  i.prontos.insert(s.personagem);
  if(i.prontos.size()<i.membros.size())return Codigo::Ok;
  i.fase=Fase::Percurso;
  for(size_t k=0;k<i.membros.size();k++){Ficha& m=fichas.at(i.membros[k]);m.reserva=0;m.incursao=id;m.p={Entrada.x,Entrada.y+double(k)*.8-1.2};}
  return Codigo::Ok;
 }
 // Qualquer integrante desiste enquanto a entrada não aconteceu. Todos continuam na cidade.
 Codigo desiste(Sessao s,uint32_t id){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  if(!id||f->reserva!=id)return Codigo::SemReserva;
  cancela(id,Estado::Cancelada);
  return Codigo::Ok;
 }

 // ---- Percurso. A autoridade confere lugar, distância e ordem. Nada do resultado vem do cliente.
 Codigo abre(Sessao s,uint32_t id){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  if(!f->incursao)return Codigo::ForaDaIncursao;
  if(id!=f->incursao)return Codigo::OutroLugar;
  Incursao& i=incursoes.at(f->incursao);
  if(longe(f->p,Alavanca)>Alcance)return Codigo::Longe;
  if(i.aberta)return Codigo::JaFeito;
  i.aberta=true;
  return Codigo::Ok;
 }
 // O marcador sintético vai uma vez para cada um que ainda está na incursão, ligado ou dentro da tolerância.
 Codigo conclui(Sessao s,uint32_t id){
  Ficha* f=valida(s);
  if(!f)return Codigo::SessaoInvalida;
  if(!f->incursao)return Codigo::ForaDaIncursao;
  if(id!=f->incursao)return Codigo::OutroLugar;
  Incursao& i=incursoes.at(f->incursao);
  if(i.fase==Fase::Concluida)return Codigo::JaFeito;
  if(!i.aberta)return Codigo::Fechada;
  if(longe(f->p,Fim)>Alcance)return Codigo::Longe;
  i.fase=Fase::Concluida;
  for(uint32_t c:i.membros)++fichas.at(c).marcador;
  return Codigo::Ok;
 }
 // Volta à cidade, tendo concluído ou não. Concluir não expulsa ninguém: a janela de extração cabe aqui.
 Resultado volta(Sessao s,const std::string& chave,uint32_t id){return operacao(s,chave,{'v',id,0},[&](Ficha& f)->Resultado{
  if(!f.incursao)return {Codigo::ForaDaIncursao};
  if(id!=f.incursao)return {Codigo::OutroLugar};
  sai(s.personagem,f);f.p=praca();
  return {Codigo::Ok,id};
 });}

 void avanca(){
  ++tique;
  std::vector<uint32_t> vencidas;
  for(const auto& [id,i]:incursoes)if(i.fase==Fase::Reservada&&tique>=i.prazo)vencidas.push_back(id);
  for(uint32_t id:vencidas)cancela(id,Estado::Vencida);
  for(auto& [c,f]:fichas)if(!f.ligado&&tique-f.caiu>=ajuste.tolerancia){
   if(f.reserva)cancela(f.reserva,Estado::Cancelada);
   if(f.incursao)sai(c,f);
   if(f.grupo)desliga(c,f);
   f.p=praca();
  }
 }

 // Tudo o que este personagem pode saber. Quem está em outro lugar não aparece nem como ausência.
 std::optional<Vista> vista(Sessao s)const{
  const Ficha* f=valida(s);
  if(!f)return std::nullopt;
  Vista v;v.incursao=f->incursao;v.reserva=f->reserva;v.grupo=f->grupo;v.versao=versaoDe(*f);v.eu=f->p;v.marcador=f->marcador;
  if(f->incursao){
   const Incursao& i=incursoes.at(f->incursao);v.fase=i.fase;v.aberta=i.aberta;
   for(uint32_t c:i.membros)if(c!=s.personagem){const Ficha& m=fichas.at(c);v.outros.push_back({c,m.p,m.ligado});}
  }else for(const auto& [c,m]:fichas)
   if(c!=s.personagem&&m.ligado&&!m.incursao&&longe(m.p,f->p)<=ajuste.raio)v.outros.push_back({c,m.p,true});
  return v;
 }
 // Para testes e operação. Não é resposta a cliente.
 size_t abertas()const{return incursoes.size();}
 size_t emGrupo(uint32_t grupo)const{const auto g=grupos.find(grupo);return g==grupos.end()?0:g->second.membros.size();}
 std::vector<uint32_t> membros(uint32_t incursao)const{const auto i=incursoes.find(incursao);return i==incursoes.end()?std::vector<uint32_t>{}:i->second.membros;}
 uint32_t agora()const{return tique;}
private:
 // O pedido inteiro: qual operação e sobre o quê. A mesma chave com outra intenção é conflito, não repetição.
 struct Intencao {char tipo;uint32_t a,b;bool operator==(const Intencao&)const=default;};
 struct Ficha {
  uint32_t sessao=0,sozinho=0,caiu=0,andou=0,grupo=0,reserva=0,incursao=0;
  bool ligado=false;
  P p;
  int marcador=0;
  std::map<std::string,std::pair<Intencao,Resultado>> feitas;
 };
 struct Grupo {uint32_t lider=0,versao=1;std::vector<uint32_t> membros;std::set<uint32_t> convites;};
 struct Incursao {Fase fase=Fase::Reservada;std::vector<uint32_t> membros;std::set<uint32_t> prontos;bool aberta=false;uint32_t prazo=0;};

 uint32_t versaoDe(const Ficha& f)const{return f.grupo?grupos.at(f.grupo).versao:f.sozinho;}
 P praca()const{return {ajuste.cidade/2,ajuste.cidade/2};}
 const Ficha* valida(Sessao s)const{
  const auto i=fichas.find(s.personagem);
  return i!=fichas.end()&&i->second.ligado&&i->second.sessao==s.numero?&i->second:nullptr;
 }
 Ficha* valida(Sessao s){return const_cast<Ficha*>(std::as_const(*this).valida(s));}
 // Resposta perdida não prova falha: a mesma chave com a mesma intenção devolve o que já aconteceu, sem repetir.
 template<class F> Resultado operacao(Sessao s,const std::string& chave,Intencao intencao,F faz){
  Ficha* f=valida(s);
  if(!f)return {Codigo::SessaoInvalida};
  if(chave.empty())return {Codigo::ChaveVazia};
  if(const auto i=f->feitas.find(chave);i!=f->feitas.end()){
   if(i->second.first!=intencao)return {Codigo::ChaveEmUso};
   Resultado r=i->second.second;r.repetido=true;return atualiza(r,*f);
  }
  const Resultado r=faz(*f);
  f->feitas.emplace(chave,std::pair{intencao,r});
  return atualiza(r,*f);
 }
 Resultado atualiza(Resultado r,const Ficha& f)const{
  if(!r.id)return r;
  r.dentro=f.reserva==r.id||f.incursao==r.id;
  const auto i=incursoes.find(r.id);
  r.estado=i==incursoes.end()?finais.at(r.id):i->second.fase==Fase::Reservada?Estado::Reservada:i->second.fase==Fase::Percurso?Estado::EmCurso:Estado::Concluida;
  return r;
 }
 // Quem caiu ou trocou de conexão tem que carregar o destino de novo antes de o grupo entrar.
 void recarrega(uint32_t c,const Ficha& f){if(f.reserva)incursoes.at(f.reserva).prontos.erase(c);}
 void cancela(uint32_t id,Estado porque){
  const auto i=incursoes.find(id);
  for(uint32_t c:i->second.membros)fichas.at(c).reserva=0;
  incursoes.erase(i);finais[id]=porque;
 }
 void sai(uint32_t c,Ficha& f){
  const auto i=incursoes.find(f.incursao);
  f.incursao=0;
  std::erase(i->second.membros,c);
  if(i->second.membros.empty()){finais[i->first]=Estado::Encerrada;incursoes.erase(i);}
 }
 void desliga(uint32_t c,Ficha& f){
  const auto i=grupos.find(f.grupo);Grupo& g=i->second;
  f.grupo=0;std::erase(g.membros,c);++g.versao;
  if(g.membros.size()>1){if(g.lider==c)g.lider=g.membros.front();return;}
  // Um grupo de um é o jogo solo.
  for(uint32_t m:g.membros)fichas.at(m).grupo=0;
  grupos.erase(i);
 }

 Ajuste ajuste;
 uint32_t tique=0,ultimo=0;
 std::map<uint32_t,Ficha> fichas;
 std::map<uint32_t,Grupo> grupos;
 std::map<uint32_t,Incursao> incursoes;
 std::map<uint32_t,Estado> finais; // como acabou cada execução que não existe mais
};
}
