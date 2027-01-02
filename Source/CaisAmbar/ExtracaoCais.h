#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace Porto {
// Uma ocorrência de teste por cadáver original, um coletor, uma execução local.
enum class MaterialExtraido { TentaculoPolvo };
enum class FaseExtracao { Inativa, Retorno, Aberta, Fechada };
enum class ColetorEstado { Disponivel, EmCaminho, Coletando, Confirmado, Morto };
enum class CorpoEstado { Latente, Disponivel, Reservado, Esgotado };
struct ConfigExtracao {
 // A janela inclui a caminhada até todos os andares, não o retorno inicial do jogador.
 double janela=150., coleta=3.2, primeiroRespawn=5., novoRespawn=9.;
 double velocidadeColetor=3.2, velocidadeAmeaca=3.5, preparoAmeaca=.65, recargaAmeaca=1.;
 int vidaColetor=60, vidaAmeaca=40, danoAmeaca=12;
};
struct EstoqueLocalGuilda {
 std::uint64_t tentaculos=0;
 void creditar(MaterialExtraido material){
  if(material==MaterialExtraido::TentaculoPolvo)++tentaculos;
 }
};
struct ExtracaoCais {
 ConfigExtracao config{};
 FaseExtracao fase=FaseExtracao::Inativa;
 ColetorEstado coletor=ColetorEstado::Disponivel;
 MaterialExtraido material=MaterialExtraido::TentaculoPolvo;
 std::array<CorpoEstado,7> corpos{};
 double restante=0, coletaRestante=0, respawnRestante=0, feedback=0;
 int vida=0, alvo=-1, ultimo=-1, confirmados=0, entregues=0;
 bool aberta()const{return fase==FaseExtracao::Aberta;}
 bool retornando()const{return fase==FaseExtracao::Retorno;}
 bool trabalhando()const{return aberta()&&(coletor==ColetorEstado::EmCaminho||coletor==ColetorEstado::Coletando);}
 bool podeDespachar()const{return retornando()&&coletor==ColetorEstado::Disponivel;}
 bool elegivel(int id)const{return id>=0&&id<int(corpos.size())&&corpos[id]==CorpoEstado::Disponivel;}
 void prepararRetorno(){
  if(fase!=FaseExtracao::Inativa)return;
  fase=FaseExtracao::Retorno;vida=config.vidaColetor;
 }
 void derrota(int id){
  if(id>=0&&id<int(corpos.size())&&fase!=FaseExtracao::Fechada&&corpos[id]==CorpoEstado::Latente)
   corpos[id]=CorpoEstado::Disponivel;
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
   corpos[alvo]=CorpoEstado::Esgotado;ultimo=alvo;alvo=-1;++confirmados;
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
  for(auto c:corpos)if(c==CorpoEstado::Esgotado){saldo.creditar(material);++entregues;}
  return true;
 }
};
} // namespace Porto
