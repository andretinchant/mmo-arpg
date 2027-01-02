#pragma once
#include "Arena.h"
#include <cmath>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>

// Autoridade e cliente da luta em Arena.h, sem transporte. Quem integra entrega os Pacotes e os Retratos
// por onde quiser. Tudo aqui é determinístico e avança em tiques fixos.
namespace Rede {
using namespace Arena;
inline constexpr int Hz=60;
inline constexpr double Dt=1./Hz;
inline constexpr int Redundancia=12;   // cada pacote repete os últimos comandos ainda não confirmados
inline constexpr int Espera=6;         // tiques sem comando antes de o herói seguir parado
inline constexpr int FolgaMaxima=15;   // 250 ms: limite da espera pela tela do jogador

struct Pacote {uint32_t instancia=0;std::vector<Comando> comandos;};

// O que a autoridade conta a um integrante. Os outros heróis vão só com o que aparece na tela.
struct Outro {P p{},dir{};int hp=0;double swing=0,dash=0;};
struct Retrato {
 uint32_t sessao=0; // para o cliente descartar o que foi feito para uma conexão anterior
 uint32_t instancia=0,tique=0,confirmado=0;
 Heroi eu;
 std::vector<Outro> outros;
 P inimigo{},mira{};
 int hpInimigo=0;
 double preparo=0,sinal=0,abertura=0,recarga=0;
 bool varre=false,venceu=false,perdida=false;
};

class Instancia {
public:
 // folga: o golpe só é decidido para cada herói quando chega o comando que ele deu vendo o impacto.
 // Hipótese em medição, não garantia: "visto" vem do cliente. Quem mentir ganha até FolgaMaxima tiques para
 // esquivar depois do impacto (ver riscoDaFolga em Testes/rede.cpp). Usar em produção pede tempo validado pela autoridade.
 Instancia(uint32_t numero,int ritmo,std::vector<uint32_t> personagens,bool usaFolga)
 :id(numero),folga(usaFolga),membros(personagens),luta(ritmo,int(personagens.size())),vagas(personagens.size()){}

 int vaga(uint32_t personagem)const{
  for(size_t i=0;i<membros.size();i++)if(membros[i]==personagem)return int(i);
  return -1;
 }
 bool recebe(uint32_t personagem,const Pacote& p){
  const int i=vaga(personagem);
  if(i<0||p.instancia!=id||p.comandos.size()>size_t(Redundancia))return false;
  for(const Comando& c:p.comandos)if(!std::isfinite(c.mover.x)||!std::isfinite(c.mover.y)||c.visto>tique)return false;
  auto& v=vagas[size_t(i)];
  for(const Comando& c:p.comandos){
   const uint32_t ultimo=v.fila.empty()?v.feito:v.fila.back().seq;
   // Repetidos são ignorados. Um salto na ordem só acontece se a perda passar da redundância.
   if(c.seq>ultimo&&c.seq-ultimo<=uint32_t(4*Hz)&&v.fila.size()<size_t(2*Hz))v.fila.push_back(c);
  }
  return true;
 }
 // O personagem voltou por outra conexão: o que a anterior deixou por fazer não vale mais.
 void volta(uint32_t personagem){
  const int i=vaga(personagem);
  if(i>=0)vagas[size_t(i)].fila.clear();
 }
 void avanca(){
  if(luta.encerrada())return;
  ++tique;
  const bool age=luta.relogios(Dt);
  for(size_t i=0;i<vagas.size();i++)passos(int(i));
  if(luta.venceu)return;
  Golpe g;
  if(age&&!resolvendo&&luta.inimigo(Dt,g)){golpe=g;golpe.tique=tique;resolvendo=true;acertou=false;falta.assign(vagas.size(),true);}
  if(resolvendo)resolve();
 }
 // Só quem tem vaga recebe o estado da luta.
 std::optional<Retrato> retrato(uint32_t personagem)const{
  const int minha=vaga(personagem);
  if(minha<0)return std::nullopt;
  const size_t i=size_t(minha);
  Retrato r;
  r.instancia=id;r.tique=tique;r.confirmado=vagas[i].feito;r.eu=luta.herois[i];
  for(size_t j=0;j<luta.herois.size();j++)if(j!=i){auto& h=luta.herois[j];r.outros.push_back({h.p,h.dir,h.hp,h.swing,h.dash});}
  r.inimigo=luta.e.p;r.mira=luta.e.aim;r.hpInimigo=luta.e.hp;
  r.preparo=luta.e.wind;r.sinal=luta.sinal();r.abertura=luta.abertura;r.recarga=luta.e.cool;
  r.varre=luta.varre;r.venceu=luta.venceu;r.perdida=luta.perdida();
  return r;
 }
 const std::vector<uint32_t>& integrantes()const{return membros;}
 const Luta& estado()const{return luta;}
 uint32_t agora()const{return tique;}
 const uint32_t id;
private:
 struct Vaga {std::deque<Comando> fila;uint32_t feito=0,visto=0;int credito=0,parado=0;};
 // Um comando por tique, e até dois para recuperar atraso. O crédito impede andar mais rápido que o relógio.
 void passos(int i){
  auto& v=vagas[size_t(i)];
  v.credito=std::min(v.credito+1,2*Espera);
  int n=0;
  while(!v.fila.empty()&&v.credito>0&&n<(v.fila.size()>2?2:1)){
   const Comando c=v.fila.front();v.fila.pop_front();
   luta.heroi(i,Dt,c);
   v.feito=c.seq;v.visto=std::max(v.visto,c.visto);--v.credito;++n;
  }
  if(n){v.parado=0;return;}
  // Cair a conexão não congela recargas nem invulnerabilidade: o herói segue parado.
  if(++v.parado>Espera&&v.credito>0){luta.heroi(i,Dt,{});--v.credito;}
 }
 void resolve(){
  bool todos=true;
  for(size_t i=0;i<vagas.size();i++){
   if(!falta[i])continue;
   const bool viu=vagas[i].visto+1>=golpe.tique,esgotou=tique-golpe.tique>=uint32_t(FolgaMaxima);
   if(!folga||viu||esgotou){acertou|=luta.atinge(int(i),golpe);falta[i]=false;}
   else if(luta.herois[i].vivo())todos=false;
  }
  if(todos){luta.conclui(acertou);resolvendo=false;}
 }
 bool folga;
 std::vector<uint32_t> membros;
 Luta luta;
 std::vector<Vaga> vagas;
 uint32_t tique=0;
 bool resolvendo=false,acertou=false;
 Golpe golpe;
 std::vector<bool> falta;
};

// Como uma luta terminou para um integrante. Não é prêmio: quem integra decide o que fazer com isso.
struct Desfecho {uint32_t instancia=0;bool venceu=false;};

// Quem está falando. Quem integra guarda uma por conexão que validou e a passa em cada chamada; nada disto
// vem do pacote. Só o personagem, sem sessão, vale apenas para quem nunca chamou entra().
struct Conexao {
 uint32_t personagem=0,sessao=0;
 Conexao(uint32_t quem,uint32_t numero=0):personagem(quem),sessao(numero){}
};

// Cria e guarda instâncias. Um personagem participa de no máximo uma por vez.
class Servidor {
public:
 // Quantos números já foram gastos. Zero em uso normal; existe para testar o limite sem bilhões de entradas.
 explicit Servidor(uint32_t sessoesGastas=0,uint32_t lutasGastas=0):ultima(lutasGastas),ultimaSessao(sessoesGastas){}
 uint32_t cria(int ritmo,const std::vector<uint32_t>& personagens,bool folga=true){
  if(personagens.empty()||personagens.size()>size_t(MaxJogadores)||ritmo<1||ritmo>3)return 0;
  for(size_t i=0;i<personagens.size();i++){
   if(onde.count(personagens[i]))return 0;
   for(size_t j=0;j<i;j++)if(personagens[j]==personagens[i])return 0;
  }
  if(ultima==Esgotado)return 0; // recusa em vez de reutilizar um número
  const uint32_t id=++ultima;
  instancias.emplace(id,Instancia(id,ritmo,personagens,folga));
  for(uint32_t c:personagens)onde[c]=id;
  return id;
 }
 // Conta, guilda pessoal e party são entidades próprias e ficam fora daqui: a vaga é só do personagem admitido.
 bool recebe(Conexao c,const Pacote& p){
  const auto o=onde.find(c.personagem);
  return atual(c)&&o!=onde.end()&&o->second==p.instancia&&instancias.at(o->second).recebe(c.personagem,p);
 }
 // Chamar quando uma conexão nova do personagem foi validada. A anterior deixa de valer na hora, para tudo.
 // O número separa o velho do novo e nunca se repete neste servidor, nem entre personagens. Não é segredo e não prova quem é o jogador.
 // Sem número novo para dar, recusa e não muda nada: quem está conectado continua, e ninguém mais entra até o
 // processo da autoridade recomeçar.
 std::optional<Conexao> entra(uint32_t personagem){
  if(ultimaSessao==Esgotado)return std::nullopt;
  const auto o=onde.find(personagem);
  if(o!=onde.end())instancias.at(o->second).volta(personagem);
  return Conexao{personagem,sessoes[personagem]=++ultimaSessao};
 }
 bool atual(Conexao c)const{const auto s=sessoes.find(c.personagem);return c.sessao==(s==sessoes.end()?0:s->second);}
 // O retrato sai da luta em que o personagem está: quem pede não escolhe a instância.
 std::optional<Retrato> retrato(Conexao c)const{
  const auto o=onde.find(c.personagem);
  if(!atual(c)||o==onde.end())return std::nullopt;
  auto r=instancias.at(o->second).retrato(c.personagem);
  if(r)r->sessao=c.sessao;
  return r;
 }
 void avanca(){for(auto& i:instancias)i.second.avanca();}
 void encerra(uint32_t id){
  const auto i=instancias.find(id);
  if(i==instancias.end())return;
  const Luta& l=i->second.estado();
  // Uma luta interrompida não tem desfecho. Uma encerrada tem um por integrante, mesmo que ele tenha caído.
  for(uint32_t c:i->second.integrantes()){onde.erase(c);if(l.encerrada())desfechos[c][id]={id,l.venceu};}
  instancias.erase(i);
 }
 // Fica disponível até o personagem confirmar, para uma resposta perdida poder ser repetida.
 std::vector<Desfecho> pendentes(Conexao c)const{
  std::vector<Desfecho> r;
  const auto d=desfechos.find(c.personagem);
  if(atual(c)&&d!=desfechos.end())for(const auto& x:d->second)r.push_back(x.second);
  return r;
 }
 // Verdadeiro só na primeira vez: é aqui que um efeito único pode acontecer.
 bool confirma(Conexao c,uint32_t instancia){
  const auto d=desfechos.find(c.personagem);
  if(!atual(c)||d==desfechos.end()||!d->second.erase(instancia))return false;
  if(d->second.empty())desfechos.erase(d);
  return true;
 }
 const Instancia* instancia(uint32_t id)const{const auto i=instancias.find(id);return i==instancias.end()?nullptr:&i->second;}
private:
 static constexpr uint32_t Esgotado=UINT32_MAX;
 uint32_t ultima,ultimaSessao;
 std::map<uint32_t,Instancia> instancias;
 std::map<uint32_t,uint32_t> onde,sessoes;
 std::map<uint32_t,std::map<uint32_t,Desfecho>> desfechos;
};

class Cliente {
public:
 Cliente(uint32_t instancia,int atrasoDeTela,uint32_t sessaoAtual=0):id(instancia),tela(uint32_t(atrasoDeTela)),sessao(sessaoAtual){}
 // Aplica o comando na hora, sem esperar a autoridade, e devolve o pacote a enviar.
 Pacote comanda(Comando c){
  Pacote p;p.instancia=id;
  if(!pronto)return p; // sem retrato não há o que mostrar nem de onde continuar a contagem
  c.seq=++seq;c.visto=mostrado.tique;
  pendentes.push_back({c,{}});
  if(eu.vivo())mover(eu,Dt,c);
  pendentes.back().depois=eu;
  const size_t n=std::min(pendentes.size(),size_t(Redundancia));
  for(size_t i=pendentes.size()-n;i<pendentes.size();i++)p.comandos.push_back(pendentes[i].comando);
  return p;
 }
 void recebe(const Retrato& r){
  if(r.instancia!=id||r.sessao!=sessao)return;
  fila[r.tique]=r;
  if(!pronto||r.tique>novo){
   novo=r.tique;
   if(!pronto)seq=r.confirmado; // quem volta continua a contagem de onde a autoridade parou
   corrige(r);
   pronto=true;
  }
 }
 // O inimigo e os outros aparecem um pouco no passado, para absorver a variação do atraso.
 void atualizaTela(){
  if(!pronto)return;
  const uint32_t alvo=novo>tela?novo-tela:0;
  auto i=fila.upper_bound(alvo);
  if(i==fila.begin())return;
  --i;
  if(i->first>=mostrado.tique)mostrado=i->second;
  fila.erase(fila.begin(),i);
 }
 const Heroi& heroi()const{return eu;}
 const Retrato& visto()const{return mostrado;}
 int correcoes=0;
 double maiorCorrecao=0;
private:
 struct Pendente {Comando comando;Heroi depois;};
 void corrige(const Retrato& r){
  const Heroi* previsto=nullptr;
  for(auto& p:pendentes)if(p.comando.seq==r.confirmado)previsto=&p.depois;
  if(previsto){
   const double erro=(previsto->p-r.eu.p).len();
   if(erro>1e-9){++correcoes;maiorCorrecao=std::max(maiorCorrecao,erro);}
  }
  while(!pendentes.empty()&&pendentes.front().comando.seq<=r.confirmado)pendentes.pop_front();
  eu=r.eu;
  for(auto& p:pendentes){if(eu.vivo())mover(eu,Dt,p.comando);p.depois=eu;}
 }
 uint32_t id,tela,sessao,seq=0,novo=0;
 bool pronto=false;
 Heroi eu;
 std::deque<Pendente> pendentes;
 std::map<uint32_t,Retrato> fila;
 Retrato mostrado;
};
}
