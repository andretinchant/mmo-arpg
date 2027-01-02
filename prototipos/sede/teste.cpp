#include "sede.h"
#include <cassert>
#include <iostream>
using namespace Sede;

namespace {
const Sessao a1{"conta-a","a1"}, a2{"conta-a","a2"}, b1{"conta-b","b1"};
const std::string A="guilda-a", B="guilda-b";
const Pedido forjar{Acao::Atribuir}, bancada{Acao::Atribuir,Estacao::Bancada}, melhorar{Acao::Melhorar};
Pedido receber(int id){return {Acao::Receber,Estacao::Forja,id};}
Vista ver(const Laboratorio& l,const Sessao& s=a1,const std::string& g=A) {
    auto v=l.consultar(s,g);
    assert(v);
    return *v;
}
Resultado pedir(Laboratorio& l,const std::string& k,Pedido p,const Sessao& s=a1,const std::string& g=A){
    return l.solicitar(s,g,k,p);
}
int fabricar(Laboratorio& l,const std::string& prefix) {
    auto r=pedir(l,prefix+"-atribuir",forjar);assert(r.codigo==Codigo::Ok);
    assert(l.concluir_trabalho(A,r.ordem).codigo==Codigo::Ok);
    auto c=pedir(l,prefix+"-receber",receber(r.ordem));
    assert(c.codigo==Codigo::Ok);
    return c.qualidade;
}
int total(const Vista& v){int n=0;for(auto [q,c]:v.equipamentos){assert(q>=0);n+=c;}return n;}
void invariantes(const Vista& v,int inicial,int gasto_melhoria,int custo_receita) {
    assert(v.disponiveis>=0&&v.reservados>=0);
    int consumido=0, reservado=0, ativas=0, recebidas=0;
    for(auto [id,o]:v.ordens) {
        if(o.fase!=Fase::Recebida){++ativas;assert(v.ativa==id);}
        if(o.fase==Fase::Atribuida)reservado+=o.reservados;
        else {assert(o.reservados==0);consumido+=custo_receita;}
        if(o.fase==Fase::Recebida)++recebidas;
    }
    assert(ativas<=1 && (ativas!=0)==(v.ativa!=0));
    assert(v.reservados==reservado);
    assert(v.disponiveis+v.reservados+consumido+gasto_melhoria==inicial);
    assert(total(v)==recebidas);
}
}
int main() {
    Laboratorio l;
    auto cfg=l.parametros();const int esperado=cfg.habilidade_ferreiro+cfg.nivel_inicial;
    // E01: ambos avatares veem a mesma sede, conta alheia e contexto forjado não podem ler/escrever.
    assert(ver(l).disponiveis==ver(l,a2).disponiveis);
    assert(!l.consultar(b1,A));assert(!l.consultar({"conta-b","a2"},A));
    assert(!l.consultar(a1,B));
    assert(pedir(l,"secreto",forjar,b1,A).codigo==Codigo::Negado);
    assert(pedir(l,"secreto",forjar,{"conta-a","b1"},A).codigo==Codigo::Negado);
    assert(pedir(l,"",forjar).codigo==Codigo::ChaveInvalida);
    // E02: bancada incompatível não reserva nem gera ordem.
    assert(pedir(l,"bancada",bancada).codigo==Codigo::Incompativel);
    assert(ver(l).ordens.empty()&&ver(l).disponiveis==cfg.materiais_iniciais);
    auto r=pedir(l,"op-1",forjar);assert(r.codigo==Codigo::Ok&&r.ordem==1&&r.qualidade==esperado);
    auto v=ver(l,a2);assert(v.ativa==r.ordem&&v.reservados==cfg.custo_receita);
    assert(v.disponiveis==cfg.materiais_iniciais-cfg.custo_receita);
    // Retry em outro personagem: mesmo efeito, chave conflitante e segunda ordem rejeitadas.
    auto retry=pedir(l,"op-1",forjar,a2);
    assert(retry.repetido&&retry.ordem==r.ordem&&retry.codigo==Codigo::Ok);
    assert(pedir(l,"op-1",melhorar,a2).codigo==Codigo::Conflito);
    assert(pedir(l,"concorrente",forjar,a2).codigo==Codigo::Ocupada);
    assert(pedir(l,"up-bloq",melhorar).codigo==Codigo::Ocupada);
    assert(pedir(l,"cedo",receber(r.ordem)).codigo==Codigo::NaoPronta);
    assert(pedir(l,"desconhecida",receber(999)).codigo==Codigo::OrdemAusente);
    assert(pedir(l,"roubo",receber(r.ordem),b1,A).codigo==Codigo::Negado);
    invariantes(ver(l),cfg.materiais_iniciais,0,cfg.custo_receita);
    // E03: produção consome reserva uma vez; resultado ainda não está no inventário.
    assert(l.concluir_trabalho(A,r.ordem).codigo==Codigo::Ok);
    assert(l.concluir_trabalho(A,r.ordem).codigo==Codigo::JaProduzida);
    assert(l.concluir_trabalho(B,r.ordem).codigo==Codigo::OrdemAusente);
    v=ver(l,a2);assert(v.ordens.at(r.ordem).fase==Fase::Pronta&&v.reservados==0&&total(v)==0);
    assert(pedir(l,"ainda-ativa",forjar).codigo==Codigo::Ocupada);
    assert(pedir(l,"cedo",receber(r.ordem)).repetido); // erro terminal do pedido anterior
    assert(pedir(l,"get-1",receber(r.ordem),a2).codigo==Codigo::Ok);
    assert(pedir(l,"get-1",receber(r.ordem)).repetido);
    assert(pedir(l,"get-nova",receber(r.ordem)).codigo==Codigo::JaRecebida);
    assert(l.concluir_trabalho(A,r.ordem).codigo==Codigo::JaProduzida);
    assert(total(ver(l))==1&&ver(l).equipamentos.at(esperado)==1);
    invariantes(ver(l),cfg.materiais_iniciais,0,cfg.custo_receita);
    // E04: melhoria apenas da estação; perfil do trabalhador permanece, custo único.
    assert(pedir(l,"up-1",melhorar,a2).codigo==Codigo::Ok);
    assert(pedir(l,"up-1",melhorar).repetido);
    assert(pedir(l,"up-nova",melhorar).codigo==Codigo::JaMelhorada);
    v=ver(l);assert(v.nivel_forja==cfg.nivel_melhorado&&v.habilidade==cfg.habilidade_ferreiro);
    assert(v.ordens.at(r.ordem).qualidade()==esperado);
    int melhor=fabricar(l,"segunda");assert(melhor==cfg.habilidade_ferreiro+cfg.nivel_melhorado&&melhor>esperado);
    v=ver(l,a2);assert(v.equipamentos.at(esperado)==1&&v.equipamentos.at(melhor)==1);
    invariantes(v,cfg.materiais_iniciais,cfg.custo_melhoria,cfg.custo_receita);
    // E05: insumos insuficientes após as duas ordens e melhoria, sem mutação.
    assert(pedir(l,"sem-material",forjar).codigo==Codigo::SemMaterial);
    assert(ver(l).disponiveis==v.disponiveis&&ver(l).ordens.size()==v.ordens.size());
    // Conta B está isolada; a mesma chave de A pode identificar uma intenção distinta em B.
    assert(ver(l,b1,B).disponiveis==cfg.materiais_iniciais&&ver(l,b1,B).ordens.empty());
    auto rb=pedir(l,"op-1",forjar,b1,B);assert(rb.codigo==Codigo::Ok&&rb.ordem==1&&!rb.repetido);
    assert(total(ver(l))==2&&ver(l).ativa==0);
    // E06: comparação controlada do efeito do perfil (mesma receita e estação; outro fixture).
    Parametros outro=cfg; outro.habilidade_ferreiro=cfg.habilidade_ferreiro+2;
    Laboratorio q(outro);
    assert(fabricar(q,"controle")==esperado+2);
    assert(ver(q).nivel_forja==cfg.nivel_inicial&&ver(q).disponiveis==cfg.materiais_iniciais-cfg.custo_receita);
    // E07: melhoria sem material, snapshot retornado não é acesso mutável.
    Parametros curto=cfg;curto.materiais_iniciais=0;Laboratorio m(curto);
    assert(pedir(m,"up",melhorar).codigo==Codigo::SemMaterial);
    assert(pedir(m,"ordem",forjar).codigo==Codigo::SemMaterial);
    auto copia=ver(m);copia.disponiveis=999;assert(ver(m).disponiveis==0);
    bool invalido=false;try{Parametros bad;bad.custo_receita=0;Laboratorio invalid(bad);}
    catch(const std::invalid_argument&){invalido=true;}assert(invalido);
    std::cout<<"E01-E07: OK (isolamento, reserva, produção, entrega, melhoria, perfis, escassez; "
             <<"retry e conservação verificados)\n";
}
