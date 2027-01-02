#include "extracao.h"
#include <cassert>
#include <iostream>
using namespace Extracao;
namespace {
const Sessao a1{"conta-a","a1"},a2{"conta-a","a2"},b1{"conta-b","b1"};
const std::string A="inc-a1",A2="inc-a2",B="inc-b1";
Vista ver(const Laboratorio& l,const std::string& i=A,const Sessao& s=a1){auto v=l.consultar(s,i);assert(v);return *v;}
Resultado pedir(Laboratorio& l,const std::string& k,const Pedido& p,const Sessao& s=a1){return l.solicitar(s,k,p);}
EstadoRecurso estado(const Laboratorio& l,const std::string& r,const std::string& i=A,const Sessao& s=a1){return ver(l,i,s).instancia.recursos.at(r).estado;}
int saldo(const Vista& v,const std::string& m){auto i=v.estoque.find(m);return i==v.estoque.end()?0:i->second;}
void invariantes(const Vista& v){
 // Cada efeito confirmado representa um despacho único e um marcador creditado.
 std::map<std::string,int> somas;
 for(const auto& [id,e]:v.entregas){assert(id==e.despacho&&e.guilda==v.instancia.guilda&&e.marcadores==1);++somas[e.material];}
 assert(v.estoque==somas);
 for(const auto& [id,r]:v.instancia.recursos){
    if(r.estado==EstadoRecurso::EmExtracao){
        assert(r.reserva>0);
        const auto& d=v.despachos.at(r.reserva);
        assert(d.recurso.ocorrencia==id&&d.estado==EstadoDespacho::Ativo);
        assert(v.trabalhadores.at(d.trabalhador).ocupado==r.reserva);
    }else assert(r.reserva==0);
 }
 for(const auto& [id,d]:v.despachos){
    if(d.estado==EstadoDespacho::Entregue)assert(v.entregas.contains(id));
    else assert(!v.entregas.contains(id));
 }
}
}
int main(){
 Laboratorio l;
 // X01: origem, acesso, janela, decoração. Cadáver latente; ambiente existe, mas sem comando de coleta direta.
 assert(!l.consultar(b1,A)&&!l.consultar({"conta-a","b1"},A));
 assert(ver(l).instancia.recursos.size()==4&&ver(l).instancia.decoracao.contains("enfeite-1"));
 assert(!ver(l).instancia.recursos.contains("enfeite-1"));
 assert(estado(l,"cadaver-polvo")==EstadoRecurso::Latente);
 assert(estado(l,"veio-1")==EstadoRecurso::Disponivel&&estado(l,"concha-1")==EstadoRecurso::Disponivel&&estado(l,"estante-1")==EstadoRecurso::Disponivel);
 assert(pedir(l,"antes",reserva(A,"veio-1","a-mina")).codigo==Codigo::SemJanela);
 assert(l.derrotar_chefe(A).codigo==Codigo::Ok&&l.derrotar_chefe(A).codigo==Codigo::JaAberta);
 assert(pedir(l,"cad-vivo",reserva(A,"cadaver-polvo","a-sushi")).codigo==Codigo::Latente);
 assert(pedir(l,"decor",reserva(A,"enfeite-1","a-amb")).codigo==Codigo::Decorativo);
 assert(!ver(l).instancia.recursos.contains("enfeite-1")&&ver(l).despachos.empty()&&ver(l).estoque.empty());
 assert(l.derrotar_polvo(A).codigo==Codigo::Ok&&l.derrotar_polvo(A).codigo==Codigo::JaDerrotado);
 assert(estado(l,"cadaver-polvo")==EstadoRecurso::Disponivel&&estado(l,"cadaver-polvo",A2)==EstadoRecurso::Latente);
 // X02: isolamento, vinculação da conta, autorização antes do retry, compatibilidade e elegibilidade.
 assert(pedir(l,"x",reserva(A,"veio-1","b-mina")).codigo==Codigo::TrabalhadorInvalido);
 assert(pedir(l,"inexistente",reserva(A,"veio-1","fantasma")).codigo==Codigo::TrabalhadorInvalido);
 assert(pedir(l,"inativo",reserva(A,"veio-1","a-inativo")).codigo==Codigo::Indisponivel);
 assert(pedir(l,"inc",reserva(A,"veio-1","a-sushi")).codigo==Codigo::Incompativel);
 assert(pedir(l,"",reserva(A,"veio-1","a-mina")).codigo==Codigo::ChaveInvalida);
 auto cruzada=reserva(A,"veio-1","a-mina");cruzada.recurso.instancia=A2;
 assert(pedir(l,"cruzada",cruzada).codigo==Codigo::OutraInstancia);
 assert(pedir(l,"acesso",reserva(A,"veio-1","a-mina"),b1).codigo==Codigo::Negado);
 assert(pedir(l,"acesso",reserva(A,"veio-1","a-mina"),{"conta-b","a1"}).codigo==Codigo::Negado);
 assert(estado(l,"veio-1")==EstadoRecurso::Disponivel);
 // X03: disputa lógica por ocorrência e trabalhador; retry entre avatares da mesma guilda.
 auto r=pedir(l,"mina",reserva(A,"veio-1","a-mina"));assert(r.codigo==Codigo::Ok&&r.despacho>0);
 auto rr=pedir(l,"mina",reserva(A,"veio-1","a-mina"),a2);
 assert(rr.codigo==Codigo::Ok&&rr.despacho==r.despacho&&rr.repetido);
 assert(pedir(l,"mina",reserva(A,"veio-1","a-mina2"),a2).codigo==Codigo::Conflito);
 assert(pedir(l,"mina",reserva(A,"veio-1","a-mina"),b1).codigo==Codigo::Negado);
 assert(pedir(l,"disputa",reserva(A,"veio-1","a-mina2")).codigo==Codigo::Reservado);
 assert(l.derrotar_chefe(A2).codigo==Codigo::Ok);
 assert(pedir(l,"ocupado",reserva(A2,"veio-1","a-mina")).codigo==Codigo::Indisponivel);
 assert(estado(l,"veio-1",A2)==EstadoRecurso::Disponivel);
 assert(estado(l,"veio-1")==EstadoRecurso::EmExtracao&&ver(l).estoque.empty());
 invariantes(ver(l));
 // X04: resultado confirmado não equivale a entrega. Esgotamento estável; retry não gera loot.
 assert(pedir(l,"cedo",entrega(A,r.despacho)).codigo==Codigo::NaoExtraido);
 assert(l.concluir(A2,r.despacho).codigo==Codigo::OutraInstancia);
 assert(l.concluir(A,r.despacho).codigo==Codigo::Ok&&l.concluir(A,r.despacho).codigo==Codigo::JaExtraido);
 assert(estado(l,"veio-1")==EstadoRecurso::Esgotado&&ver(l).estoque.empty());
 assert(pedir(l,"recoleta",reserva(A,"veio-1","a-mina2")).codigo==Codigo::Esgotado);
 assert(pedir(l,"entrega-cruzada",entrega(A2,r.despacho)).codigo==Codigo::OutraInstancia);
 // Repro da revisão: enum desconhecido não vira entrega nem ocupa uma chave válida.
 auto bad=entrega(A,r.despacho);bad.acao=static_cast<Acao>(99);
 auto inv=pedir(l,"entrega",bad,a2);assert(inv.codigo==Codigo::AcaoInvalida&&!inv.repetido);
 assert(pedir(l,"mina",bad,a1).codigo==Codigo::AcaoInvalida); // antes de procurar chave já registrada
 auto antes=ver(l);assert(antes.estoque.empty()&&antes.entregas.empty());
 assert(antes.despachos.at(r.despacho).estado==EstadoDespacho::Extraido);
 assert(antes.instancia.recursos.at("veio-1").estado==EstadoRecurso::Esgotado);
 assert(antes.trabalhadores.at("a-mina").ocupado==r.despacho);
 auto valido=pedir(l,"entrega",entrega(A,r.despacho),a2);
 assert(valido.codigo==Codigo::Ok&&!valido.repetido); // chave não foi consumida pela ação inválida
 assert(pedir(l,"entrega",entrega(A,r.despacho)).repetido);
 assert(pedir(l,"entrega-nova",entrega(A,r.despacho)).codigo==Codigo::JaEntregue);
 assert(l.concluir(A,r.despacho).codigo==Codigo::JaExtraido);
 assert(saldo(ver(l),"minerio-teste")==1&&saldo(ver(l,A2,a2),"minerio-teste")==1);
 assert(ver(l,B,b1).estoque.empty());invariantes(ver(l));
 // X05: morte antes de extrair: estado terminal do NPC na execução, sem geração de recurso.
 auto m=pedir(l,"mina2",reserva(A2,"veio-1","a-mina"));assert(m.codigo==Codigo::Ok);
 assert(l.morte(A,"a-mina").codigo==Codigo::NaoPresente);
 assert(l.morte(A2,"a-mina").codigo==Codigo::Ok&&l.morte(A2,"a-mina").codigo==Codigo::JaMorto);
 assert(ver(l,A2).instancia.mortos.contains("a-mina")&&ver(l,A2).trabalhadores.at("a-mina").aguardaResolucao);
 assert(l.concluir(A2,m.despacho).codigo==Codigo::Interrompido);
 assert(pedir(l,"coletar-morto",entrega(A2,m.despacho)).codigo==Codigo::Interrompido);
 assert(pedir(l,"mina2",reserva(A2,"veio-1","a-mina"),a2).repetido); // resultado de reserva pretérito, não reenvio
 assert(pedir(l,"reenviar",reserva(A2,"veio-1","a-mina"),a2).codigo==Codigo::MortoNestaInstancia);
 assert(estado(l,"veio-1",A2)==EstadoRecurso::Disponivel&&saldo(ver(l),"minerio-teste")==1);
 auto substituto=pedir(l,"substituto-fixture",reserva(A2,"veio-1","a-mina2"));assert(substituto.codigo==Codigo::Ok);
 // X06: morte após extração não define perda permanente. Fixture reconcilia resultado confirmado no fechamento.
 auto s=pedir(l,"sushi",reserva(A,"cadaver-polvo","a-sushi"));assert(s.codigo==Codigo::Ok);
 assert(l.concluir(A,s.despacho).codigo==Codigo::Ok);
 assert(l.morte(A,"a-sushi").codigo==Codigo::Ok&&l.morte(A,"a-sushi").codigo==Codigo::JaMorto);
 assert(l.derrotar_polvo(A).codigo==Codigo::JaDerrotado);
 assert(pedir(l,"sushi-de-novo",reserva(A,"cadaver-polvo","a-sushi")).codigo==Codigo::MortoNestaInstancia);
 auto a=pedir(l,"amb",reserva(A,"concha-1","a-amb"));assert(a.codigo==Codigo::Ok);
 assert(l.fechar(A).codigo==Codigo::Ok&&l.fechar(A).codigo==Codigo::JaFechada&&l.derrotar_chefe(A).codigo==Codigo::JaFechada);
 assert(l.concluir(A,a.despacho).codigo==Codigo::Interrompido);
 assert(pedir(l,"concha-apos",entrega(A,a.despacho)).codigo==Codigo::Interrompido);
 assert(pedir(l,"estante-apos",reserva(A,"estante-1","a-amb")).codigo==Codigo::SemJanela);
 assert(pedir(l,"sushi-ret",entrega(A,s.despacho),a2).codigo==Codigo::Ok);
 assert(pedir(l,"sushi-ret",entrega(A,s.despacho),a1).repetido);
 assert(pedir(l,"sushi-ret2",entrega(A,s.despacho),a1).codigo==Codigo::JaEntregue);
 assert(saldo(ver(l),"tentaculo-teste")==1&&saldo(ver(l),"concha-teste")==0);
 assert(ver(l).trabalhadores.at("a-sushi").aguardaResolucao);
 invariantes(ver(l));
 // X07: A2 não foi fechada pela outra instância. Recurso ambiental independente.
 assert(ver(l,A2).instancia.fase==FaseInstancia::Extracao);
 assert(l.concluir(A2,substituto.despacho).codigo==Codigo::Ok);
 assert(pedir(l,"mina-A2-ret",entrega(A2,substituto.despacho)).codigo==Codigo::Ok);
 assert(saldo(ver(l,A2),"minerio-teste")==2);
 auto concha=pedir(l,"concha-A2",reserva(A2,"concha-1","a-amb"));assert(concha.codigo==Codigo::Ok);
 assert(l.concluir(A2,concha.despacho).codigo==Codigo::Ok);
 assert(pedir(l,"concha-entrega",entrega(A2,concha.despacho)).codigo==Codigo::Ok);
 auto estante=pedir(l,"estante-A2",reserva(A2,"estante-1","a-amb"));assert(estante.codigo==Codigo::Ok);
 assert(l.concluir(A2,estante.despacho).codigo==Codigo::Ok);
 assert(pedir(l,"estante-entrega",entrega(A2,estante.despacho)).codigo==Codigo::Ok);
 assert(saldo(ver(l,A2),"concha-teste")==1&&saldo(ver(l,A2),"objeto-teste")==1);
 assert(estado(l,"estante-1")==EstadoRecurso::Disponivel&&estado(l,"estante-1",A2)==EstadoRecurso::Esgotado);
 assert(!ver(l,A2).instancia.recursos.contains("enfeite-1"));
 // Morte da outra instância não equivale a elegibilidade automática fora dela.
 assert(pedir(l,"morto-fora",reserva(A2,"cadaver-polvo","a-sushi")).codigo==Codigo::Indisponivel);
 invariantes(ver(l,A2));invariantes(ver(l));
 // X08: outra guilda independente, chaves de pedido iguais podem existir por guilda.
 assert(l.derrotar_chefe(B).codigo==Codigo::Ok);
 auto rb=pedir(l,"mina",reserva(B,"veio-1","b-mina"),b1);
 assert(rb.codigo==Codigo::Ok&&!rb.repetido&&rb.despacho!=r.despacho);
 assert(l.concluir(B,rb.despacho).codigo==Codigo::Ok);
 assert(pedir(l,"acesso-entrega",entrega(B,rb.despacho)).codigo==Codigo::Negado);
 assert(pedir(l,"id-alheio",entrega(A2,rb.despacho)).codigo==Codigo::DespachoAusente);
 assert(pedir(l,"b-ret",entrega(B,rb.despacho),b1).codigo==Codigo::Ok);
 assert(saldo(ver(l,B,b1),"minerio-teste")==1&&saldo(ver(l,A2),"minerio-teste")==2);
 assert(!ver(l,B,b1).trabalhadores.contains("a-mina"));invariantes(ver(l,B,b1));
 assert(l.fechar(A2).codigo==Codigo::Ok);
 // X09: abandonar antes do boss não obriga extração nem gera cadáver/material.
 Laboratorio vazio;assert(vazio.fechar(A).codigo==Codigo::Ok);
 assert(vazio.derrotar_polvo(A).codigo==Codigo::SemJanela&&estado(vazio,"cadaver-polvo")==EstadoRecurso::Latente);
 assert(ver(vazio).entregas.empty()&&ver(vazio).estoque.empty());
 std::cout<<"X01-X09: OK — ocorrência, cadáver/ambiente/decoração, autorização, reserva, isolamento, morte, fechamento e entrega única\n";
}
