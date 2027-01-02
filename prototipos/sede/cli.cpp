#include "sede.h"
#include <iostream>
#include <sstream>
#include <string>
using namespace Sede;

namespace {
void mostrar(const Resultado& r) {
    std::cout<<nome(r.codigo)<<(r.repetido?" (retry: resposta registrada)":"");
    if(r.ordem)std::cout<<" | ordem "<<r.ordem;
    if(r.qualidade)std::cout<<" | pontuação ilustrativa "<<r.qualidade;
    std::cout<<"\n";
}
const char* nome(Fase f){
    switch(f){case Fase::Atribuida:return "atribuída/reservada";
              case Fase::Pronta:return "pronta para receber";
              case Fase::Recebida:return "recebida";}
    return "?";
}
void status(const Laboratorio& l,const Sessao& s,const std::string& g) {
    auto v=l.consultar(s,g);
    if(!v){mostrar({Codigo::Negado});return;}
    std::cout<<s.personagem<<" / "<<g<<" | material livre "<<v->disponiveis<<" reservado "<<v->reservados
             <<" | ferreiro (habilidade "<<v->habilidade<<") | forja nível "<<v->nivel_forja
             <<" | ordem ativa "<<v->ativa<<"\n";
    for(const auto& [id,o]:v->ordens)
        std::cout<<"  Ordem "<<id<<": "<<nome(o.fase)<<" | previsão/resultado "<<o.qualidade()
                 <<" = perfil "<<o.habilidade<<" + estação "<<o.nivel_estacao<<"\n";
    std::cout<<"  Equipamentos recebidos: ";
    if(v->equipamentos.empty())std::cout<<"nenhum";
    for(auto [q,c]:v->equipamentos)std::cout<<"[qualidade "<<q<<": "<<c<<"] ";
    std::cout<<"\n";
}
void intro(const Laboratorio& l){
    const auto& c=l.parametros();
    std::cout<<"LABORATÓRIO PORTÁTIL DA SEDE — números e fórmula fictícios; sem UE, relógio ou persistência\n"
             <<"Receita de equipamento: "<<c.custo_receita<<" unidades de insumo; 1 saída. "
             <<"Melhoria de forja: "<<c.custo_melhoria<<" unidades.\n"
             <<"Pontuação demonstrativa = habilidade do ferreiro + nível da forja. "
             <<"Não são regras reais de qualidade, custo, salário ou duração.\n";
}
void demo(){
    Laboratorio l;intro(l);
    const Sessao a1{"conta-a","a1"}, a2{"conta-a","a2"}, b1{"conta-b","b1"};
    const std::string g="guilda-a";
    const Pedido atribuir{Acao::Atribuir}, melhoria{Acao::Melhorar};
    auto pedir=[&](const Sessao& s,const std::string& k,Pedido p){auto r=l.solicitar(s,g,k,p);mostrar(r);return r;};
    auto receber=[](int id){return Pedido{Acao::Receber,Estacao::Forja,id};};
    std::cout<<"\n1) Sede inicial\n";status(l,a1,g);
    std::cout<<"2) Bancada incompatível, atribuir à forja e reservar insumo\n";
    pedir(a1,"bancada",{Acao::Atribuir,Estacao::Bancada});
    auto r=pedir(a1,"atribuir-1",atribuir);
    std::cout<<"3) Trocar de avatar e retentar a mesma intenção (sem consumir outra vez)\n";
    pedir(a2,"atribuir-1",atribuir);status(l,a2,g);
    std::cout<<"4) Simular evento de conclusão do trabalho; receber resultado\n";
    mostrar(l.concluir_trabalho(g,r.ordem));pedir(a2,"receber-1",receber(r.ordem));
    pedir(a1,"receber-repetido",receber(r.ordem));status(l,a1,g);
    std::cout<<"5) Melhorar apenas a forja e repetir a receita\n";
    pedir(a1,"melhorar-1",melhoria);auto s=pedir(a2,"atribuir-2",atribuir);
    mostrar(l.concluir_trabalho(g,s.ordem));pedir(a1,"receber-2",receber(s.ordem));status(l,a2,g);
    std::cout<<"6) Material insuficiente e acesso entre guildas\n";pedir(a1,"sem-insumo",atribuir);
    status(l,b1,g);status(l,b1,"guilda-b");
    std::cout<<"7) Controle do efeito do perfil: novo laboratório, habilidade maior, mesma forja inicial\n";
    Parametros outro=l.parametros();outro.habilidade_ferreiro+=2;Laboratorio c(outro);
    auto z=c.solicitar(a1,g,"controle",atribuir);mostrar(z);
    mostrar(c.concluir_trabalho(g,z.ordem));mostrar(c.solicitar(a1,g,"coletar",receber(z.ordem)));status(c,a1,g);
}
void ajuda(){
    std::cout<<"status | avatar a1|a2|b1 | alvo guilda-a|guilda-b | atribuir forja|bancada CHAVE\n"
               "concluir ID (evento interno simulado) | receber ID CHAVE | melhorar CHAVE | ajuda | sair\n"
               "Use a mesma chave para repetir a mesma intenção; uma nova ação exige nova chave.\n"
               "O comando concluir representa o trabalho delegado realizado pela autoridade do laboratório, "
               "não um comando permitido a clientes do jogo.\n";
}
void interativo(){
    Laboratorio l;intro(l);ajuda();
    Sessao s{"conta-a","a1"};std::string g="guilda-a", linha;
    while(std::cout<<"> "<<std::flush,std::getline(std::cin,linha)){
        std::istringstream in(linha);std::string cmd,x,y;int id=0;
        if(!(in>>cmd))continue;
        if(cmd=="sair")return;
        if(cmd=="ajuda"){ajuda();continue;}
        if(cmd=="status"){status(l,s,g);continue;}
        if(cmd=="avatar"&&in>>x) {
            if(x=="a1"||x=="a2"){s={"conta-a",x};g="guilda-a";}
            else if(x=="b1"){s={"conta-b",x};g="guilda-b";}
            else {std::cout<<"Avatar de teste inválido.\n";continue;}
            status(l,s,g);continue;
        }
        if(cmd=="alvo"&&in>>x){g=x;status(l,s,g);continue;}
        if(cmd=="atribuir"&&in>>x>>y&&(x=="forja"||x=="bancada")){
            mostrar(l.solicitar(s,g,y,{Acao::Atribuir,x=="forja"?Estacao::Forja:Estacao::Bancada}));continue;
        }
        if(cmd=="melhorar"&&in>>x){mostrar(l.solicitar(s,g,x,{Acao::Melhorar}));continue;}
        if(cmd=="receber"&&in>>id>>x&&id>0){mostrar(l.solicitar(s,g,x,{Acao::Receber,Estacao::Forja,id}));continue;}
        if(cmd=="concluir"&&in>>id&&id>0){
            if(!l.consultar(s,g))mostrar({Codigo::Negado});
            else mostrar(l.concluir_trabalho(g,id));
            continue;
        }
        std::cout<<"Comando inválido. Digite ajuda.\n";
    }
}
}
int main(int argc,char* argv[]){
    if(argc==1||(argc==2&&std::string(argv[1])=="demo")){demo();return 0;}
    if(argc==2&&std::string(argv[1])=="interativo"){interativo();return 0;}
    std::cerr<<"Uso: sede [demo|interativo]\n";return 2;
}
