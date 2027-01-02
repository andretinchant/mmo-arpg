#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace Porto {
// Uma ocorrência por cadáver; identidade local à incursão, sem RNG ou economia definitiva.
enum class MaterialExtraido { TentaculoPolvo };
enum class FaseExtracao { Inativa, Retorno, Aberta, Fechada };
enum class ColetorEstado { Disponivel, EmCaminho, Coletando, Confirmado, Morto };
enum class CorpoEstado { Latente, Disponivel, Reservado, Esgotado };
enum class CondicaoCorpo { Preservado, Danificado, Irrecuperavel };
enum class HabilidadeColetor { Novato, Experiente };
enum class Raridade { Comum, Incomum, Raro };
inline constexpr int corposOriginais=7, maxCorposRespawn=12, maxCorpos=corposOriginais+maxCorposRespawn;
struct Pickup {
 int corpo;
 MaterialExtraido material;
 Raridade raridade;
 int quantidade;
 double instante; // segundos desde a abertura da porta
};
struct ConfigExtracao {
 // A janela inclui a caminhada até todos os andares, não o retorno inicial do jogador.
 double janela=150., coleta=3.2, primeiroRespawn=5., novoRespawn=9.;
 double velocidadeColetor=3.2, velocidadeAmeaca=3.5, preparoAmeaca=.65, recargaAmeaca=1.;
 int vidaColetor=60, vidaAmeaca=40, danoAmeaca=12;
 int limiteRespawn=4; // oferta de carcaças por morte, incluindo as irrecuperáveis
};
struct EstoqueLocalGuilda {
 std::uint64_t tentaculos=0;
 std::array<std::uint64_t,3> porRaridade{};
 std::uint64_t quantidade(Raridade r)const{return porRaridade[static_cast<int>(r)];}
 void creditar(const Pickup& evento){
  if(evento.material==MaterialExtraido::TentaculoPolvo){
   tentaculos+=evento.quantidade;
   porRaridade[static_cast<int>(evento.raridade)]+=evento.quantidade;
  }
 }
};
struct ExtracaoCais {
 ConfigExtracao config{};
 FaseExtracao fase=FaseExtracao::Inativa;
 ColetorEstado coletor=ColetorEstado::Disponivel;
 MaterialExtraido material=MaterialExtraido::TentaculoPolvo;
 std::array<CorpoEstado,maxCorpos> corpos{};
 std::array<CondicaoCorpo,maxCorpos> condicao{};
 std::array<Raridade,maxCorpos> raridade{};
 HabilidadeColetor habilidade=HabilidadeColetor::Novato;
 std::vector<Pickup> eventos;
 int respawnsRegistrados=0;
 int limiteCarcacas()const{return std::clamp(config.limiteRespawn,0,maxCorposRespawn);}
 int quantidade(Raridade r)const{
  int n=0;for(const auto& e:eventos)if(e.raridade==r)n+=e.quantidade;return n;
 }
 double restante=0, coletaRestante=0, respawnRestante=0, feedback=0;
 int vida=0, alvo=-1, ultimo=-1, confirmados=0, entregues=0;
 bool aberta()const{return fase==FaseExtracao::Aberta;}
 bool retornando()const{return fase==FaseExtracao::Retorno;}
 bool trabalhando()const{return aberta()&&(coletor==ColetorEstado::EmCaminho||coletor==ColetorEstado::Coletando);}
 bool podeDespachar()const{return retornando()&&coletor==ColetorEstado::Disponivel;}
 bool elegivel(int id)const{
  return id>=0&&id<int(corpos.size())&&corpos[id]==CorpoEstado::Disponivel
   &&condicao[id]!=CondicaoCorpo::Irrecuperavel
   &&(condicao[id]!=CondicaoCorpo::Danificado||habilidade==HabilidadeColetor::Experiente);
 }
 bool trocarHabilidade(){
  if(!podeDespachar())return false;
  habilidade=habilidade==HabilidadeColetor::Novato?HabilidadeColetor::Experiente:HabilidadeColetor::Novato;
  return true;
 }
 void prepararRetorno(){
  if(fase!=FaseExtracao::Inativa)return;
  fase=FaseExtracao::Retorno;vida=config.vidaColetor;
 }
 void derrota(int id){
  if(id<0||id>=corposOriginais||fase==FaseExtracao::Fechada||corpos[id]!=CorpoEstado::Latente)return;
  constexpr CondicaoCorpo c[]={CondicaoCorpo::Preservado,CondicaoCorpo::Danificado,
   CondicaoCorpo::Irrecuperavel,CondicaoCorpo::Preservado,CondicaoCorpo::Danificado,
   CondicaoCorpo::Preservado,CondicaoCorpo::Preservado};
  constexpr Raridade r[]={Raridade::Comum,Raridade::Comum,Raridade::Comum,
   Raridade::Incomum,Raridade::Raro,Raridade::Comum,Raridade::Raro};
  condicao[id]=c[id];raridade[id]=r[id];corpos[id]=CorpoEstado::Disponivel;
 }
 // Chamado uma única vez no cruzamento de HP vivo -> morto de uma nova ameaça.
 // Despawn não chama este método; cada slot é consumido inclusive se irrecuperável.
 int derrotaRespawn(){
  if(!trabalhando()||respawnsRegistrados>=limiteCarcacas())return -1;
  const int indice=respawnsRegistrados++,id=corposOriginais+indice;
  constexpr CondicaoCorpo c[]={CondicaoCorpo::Preservado,CondicaoCorpo::Danificado,CondicaoCorpo::Irrecuperavel};
  constexpr Raridade r[]={Raridade::Incomum,Raridade::Comum,Raridade::Raro,Raridade::Comum};
  condicao[id]=c[indice%3];raridade[id]=r[indice%4];corpos[id]=CorpoEstado::Disponivel;
  return id;
 }
 bool despachar(){
  if(!podeDespachar())return false;
  fase=FaseExtracao::Aberta;restante=config.janela;
  coletor=ColetorEstado::EmCaminho;respawnRestante=config.primeiroRespawn;return true;
 }
 bool reservar(int id){
  if(!trabalhando()||alvo>=0||!elegivel(id))return false;
  corpos[id]=CorpoEstado::Reservado;alvo=id;coletaRestante=config.coleta;return true;
 }
 void chegar(){if(trabalhando()&&alvo>=0&&coletor==ColetorEstado::EmCaminho)coletor=ColetorEstado::Coletando;}
 void coletar(double dt){
  if(!aberta()||coletor!=ColetorEstado::Coletando||alvo<0||corpos[alvo]!=CorpoEstado::Reservado)return;
  coletaRestante=std::max(0.,coletaRestante-dt);
  if(coletaRestante<=0){
   corpos[alvo]=CorpoEstado::Esgotado;
   eventos.push_back({alvo,material,raridade[alvo],1,config.janela-restante});
   ultimo=alvo;alvo=-1;++confirmados;
   feedback=1.8;coletor=ColetorEstado::EmCaminho;
  }
 }
 void interromper(){
  if(alvo>=0&&corpos[alvo]==CorpoEstado::Reservado)corpos[alvo]=CorpoEstado::Disponivel;
  alvo=-1;coletaRestante=0;
 }
 void ferir(int dano){
  if(!trabalhando()||dano<=0)return;
  vida=std::max(0,vida-dano);
  if(vida==0){interromper();coletor=ColetorEstado::Morto;}
 }
 void terminarCaminho(){if(trabalhando()&&alvo<0)coletor=ColetorEstado::Confirmado;}
 bool tempoEsgotado(double dt){
  if(!aberta())return false;
  restante=std::max(0.,restante-dt);feedback=std::max(0.,feedback-dt);return restante<=0;
 }
 // Fechar equivale ao retorno local. Resgate só ocorrências confirmadas,
 // mesmo se o coletor morreu depois de uma coleta anterior.
 bool fechar(EstoqueLocalGuilda& saldo){
  if(!aberta()&&!retornando())return false;
  interromper();fase=FaseExtracao::Fechada;
  for(const auto& evento:eventos){saldo.creditar(evento);entregues+=evento.quantidade;}
  return true;
 }
};
} // namespace Porto
