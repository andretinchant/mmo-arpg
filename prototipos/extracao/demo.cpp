#include "extracao.h"
#include <iostream>
using namespace Extracao;
namespace {
const char* fase(EstadoRecurso x){
 switch(x){case EstadoRecurso::Latente:return "latente";case EstadoRecurso::Disponivel:return "disponível";
 case EstadoRecurso::EmExtracao:return "em extração";case EstadoRecurso::Esgotado:return "esgotado";}
 return "?";
}
void resposta(Resultado r){
 std::cout<<nome(r.codigo);
 if(r.despacho)std::cout<<" | despacho "<<r.despacho;
 if(r.repetido)std::cout<<" | retry: resposta histórica (consulte o estado atual)";
 std::cout<<"\n";
}
void mostrar(const Laboratorio& l,const Sessao& s,const std::string& id){
 auto v=l.consultar(s,id);if(!v){std::cout<<"acesso negado\n";return;}
 std::cout<<id<<" / "<<v->instancia.guilda<<"\n";
 for(const auto& [k,r]:v->instancia.recursos)std::cout<<"  "<<k<<": "<<fase(r.estado)<<"\n";
 for(const auto& d:v->instancia.decoracao)std::cout<<"  "<<d<<": decoração (sem recurso)\n";
 for(const auto& d:v->instancia.mortos)std::cout<<"  "<<d<<": morto nesta execução\n";
 std::cout<<"  Marcadores entregues à guilda:\n";
 if(v->estoque.empty())std::cout<<"    nenhum\n";
 for(const auto& [k,n]:v->estoque)std::cout<<"    "<<k<<": "<<n<<"\n";
}
}
int main(){
 Laboratorio l;const Sessao a1{"conta-a","a1"},a2{"conta-a","a2"},b1{"conta-b","b1"};
 const std::string id="inc-a1", outra="inc-a2";
 std::cout<<"LABORATÓRIO DE OCORRÊNCIAS DE EXTRAÇÃO | marcadores fictícios; sem UE, rede, persistência ou relógio\n";
 mostrar(l,a1,id);
 std::cout<<"\nA autoridade simulada confirma derrota do polvo e do chefe\n";
 resposta(l.derrotar_polvo(id));resposta(l.derrotar_chefe(id));mostrar(l,a1,id);
 std::cout<<"\nA1 despacha minerador; A2 repete a intenção; outro minerador disputa o mesmo veio\n";
 auto m=l.solicitar(a1,"m",reserva(id,"veio-1","a-mina"));resposta(m);
 resposta(l.solicitar(a2,"m",reserva(id,"veio-1","a-mina")));
 resposta(l.solicitar(a2,"disputa",reserva(id,"veio-1","a-mina2")));
 std::cout<<"\nMorte antes de confirmação: não retorna à mesma instância\n";
 resposta(l.morte(id,"a-mina"));
 resposta(l.solicitar(a2,"m2",reserva(id,"veio-1","a-mina")));
 resposta(l.concluir(id,m.despacho));
 std::cout<<"\nSushiman extrai tentáculo, instância fecha e resultado já confirmado é reconciliado no fixture\n";
 auto p=l.solicitar(a1,"p",reserva(id,"cadaver-polvo","a-sushi"));resposta(p);
 resposta(l.concluir(id,p.despacho));mostrar(l,a1,id);
 resposta(l.fechar(id));resposta(l.solicitar(a2,"r",entrega(id,p.despacho)));
 resposta(l.solicitar(a1,"r",entrega(id,p.despacho)));
 resposta(l.solicitar(a1,"r2",entrega(id,p.despacho)));
 mostrar(l,a2,id);
 std::cout<<"\nOutra execução tem ocorrências próprias e A2 vê a mesma guilda; conta B não acessa A\n";
 mostrar(l,a2,outra);mostrar(l,b1,id);
}
