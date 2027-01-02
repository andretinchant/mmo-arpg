#pragma once
#include <algorithm>
#include <cstdint>

namespace Porto {
// Uma ocorrência tipada, um coletor, uma execução local. Hipóteses de playtest,
// não quantidades, durações, manutenção ou regras de economia definitivas.
enum class MaterialExtraido { TentaculoPolvo };
enum class FaseExtracao { Inativa, Aberta, Fechada };
enum class ColetorEstado { Disponivel, EmCaminho, Coletando, Confirmado, Morto };
}

namespace Porto {
struct ConfigExtracao {
 double janela=40., coleta=12., primeiroRespawn=1.7, novoRespawn=5.;
 double velocidadeColetor=2.6, velocidadeAmeaca=2.1, preparoAmeaca=.65, recargaAmeaca=1.;
 int vidaColetor=45, vidaAmeaca=40, danoAmeaca=12;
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
 double restante=0, coletaRestante=0, respawnRestante=0;
 int vida=0;
 bool confirmado=false, entregue=false;
 bool aberta()const{return fase==FaseExtracao::Aberta;}
 bool trabalhando()const{return aberta()&&(coletor==ColetorEstado::EmCaminho||coletor==ColetorEstado::Coletando);}
 bool podeDespachar()const{return aberta()&&coletor==ColetorEstado::Disponivel;}
 void abrir(){
  if(fase!=FaseExtracao::Inativa)return;
  fase=FaseExtracao::Aberta;restante=config.janela;
  vida=config.vidaColetor;coletaRestante=config.coleta;
 }
 bool despachar(){
  if(!podeDespachar())return false;
  coletor=ColetorEstado::EmCaminho;respawnRestante=config.primeiroRespawn;return true;
 }
 void chegar(){if(aberta()&&coletor==ColetorEstado::EmCaminho)coletor=ColetorEstado::Coletando;}
 void coletar(double dt){
  if(!aberta()||coletor!=ColetorEstado::Coletando)return;
  coletaRestante=std::max(0.,coletaRestante-dt);
  if(coletaRestante<=0){confirmado=true;coletor=ColetorEstado::Confirmado;}
 }
 void ferir(int dano){
  if(!trabalhando()||dano<=0)return;
  vida=std::max(0,vida-dano);
  if(vida==0)coletor=ColetorEstado::Morto;
 }
 bool tempoEsgotado(double dt){
  if(!aberta())return false;
  restante=std::max(0.,restante-dt);return restante<=0;
 }
 // Entrega e fechamento na mesma transição local; nenhuma saída sem confirmação.
 // Repetir por E, fim do relógio ou outra chamada não duplica a ocorrência.
 bool fechar(EstoqueLocalGuilda& saldo){
  if(!aberta())return false;
  fase=FaseExtracao::Fechada;
  if(confirmado&&!entregue){saldo.creditar(material);entregue=true;}
  return true;
 }
};
} // namespace Porto
