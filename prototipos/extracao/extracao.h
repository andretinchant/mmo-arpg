#pragma once
#include <map>
#include <set>
#include <string>
#include <optional>
#include <utility>

namespace Extracao {
// Fixtures sintéticas, não catálogo de produção, autenticação ou transporte.
enum class Origem { Cadaver, Veio, Concha, Estante };
enum class Especialidade { Sushiman, Minerador, AmbientalDeTeste };
enum class FaseInstancia { Combate, Extracao, Fechada };
enum class EstadoRecurso { Latente, Disponivel, EmExtracao, Esgotado };
enum class EstadoDespacho { Ativo, Extraido, Entregue, Interrompido };
enum class Codigo { Ok, Negado, AcaoInvalida, ChaveInvalida, Conflito, OutraInstancia, InstanciaAusente,
                    SemJanela, RecursoAusente, Decorativo, Latente, Reservado, Esgotado,
                    TrabalhadorInvalido, Incompativel, Indisponivel, MortoNestaInstancia,
                    DespachoAusente, Interrompido, NaoExtraido, JaExtraido, JaEntregue,
                    JaDerrotado, JaAberta, JaFechada, JaMorto, NaoPresente };
inline const char* nome(Codigo c){
    switch(c){
    case Codigo::Ok:return "OK";case Codigo::Negado:return "acesso negado";
    case Codigo::AcaoInvalida:return "ação inválida";case Codigo::ChaveInvalida:return "chave vazia";case Codigo::Conflito:return "intenção conflitante";
    case Codigo::OutraInstancia:return "recurso/despacho de outra instância";
    case Codigo::InstanciaAusente:return "instância ausente";case Codigo::SemJanela:return "janela fechada ou ainda não aberta";
    case Codigo::RecursoAusente:return "recurso ausente";case Codigo::Decorativo:return "objeto decorativo, sem recurso";
    case Codigo::Latente:return "cadáver ainda não disponível";case Codigo::Reservado:return "recurso reservado";
    case Codigo::Esgotado:return "recurso esgotado";case Codigo::TrabalhadorInvalido:return "trabalhador inválido";
    case Codigo::Incompativel:return "especialidade incompatível";case Codigo::Indisponivel:return "trabalhador indisponível";
    case Codigo::MortoNestaInstancia:return "morto nesta instância";case Codigo::DespachoAusente:return "despacho ausente";
    case Codigo::Interrompido:return "despacho interrompido";case Codigo::NaoExtraido:return "resultado não confirmado";
    case Codigo::JaExtraido:return "já extraído";case Codigo::JaEntregue:return "já entregue";
    case Codigo::JaDerrotado:return "derrota já confirmada";case Codigo::JaAberta:return "janela já aberta";
    case Codigo::JaFechada:return "instância já fechada";case Codigo::JaMorto:return "morte já confirmada";
    case Codigo::NaoPresente:return "trabalhador ausente desta instância";
    }
    return "desconhecido";
}
struct Sessao {std::string conta, personagem;};
struct RefRecurso {
    std::string instancia, ocorrencia;
    bool operator==(const RefRecurso&)const=default;
};
struct Recurso {
    Origem origem;
    EstadoRecurso estado;
    Especialidade exige;
    std::string material; // marcador de laboratório, não drop aprovado
    int reserva=0;        // identidade do despacho, zero = sem reserva
};
struct Instancia {
    std::string guilda;
    FaseInstancia fase=FaseInstancia::Combate;
    std::map<std::string,Recurso> recursos;
    std::set<std::string> decoracao; // nunca cria uma ocorrência de recurso
    std::set<std::string> mortos;     // identidade de contratado nesta execução
};
struct Trabalhador {
    std::string guilda;
    Especialidade especialidade;
    bool elegivel=true;
    int ocupado=0;
    // Depois da morte, disponibilidade fora da execução fica pendente; não há retorno automático.
    bool aguardaResolucao=false;
};
struct Despacho {
    RefRecurso recurso;
    std::string trabalhador, guilda, material;
    EstadoDespacho estado=EstadoDespacho::Ativo;
};
struct Entrega {
    int despacho;
    std::string guilda;
    RefRecurso recurso;
    std::string material;
    int marcadores=1; // marcador indivisível e fictício, não quantidade final de loot
};
struct Resultado {
    Codigo codigo=Codigo::Ok;
    int despacho=0;
    bool repetido=false;
};
enum class Acao { Reservar, Entregar };
struct Pedido {
    Acao acao;
    std::string instancia;
    RefRecurso recurso{};
    std::string trabalhador{};
    int despacho=0;
    bool operator==(const Pedido&)const=default;
};
struct Vista {
    Instancia instancia;
    std::map<std::string,Trabalhador> trabalhadores;
    std::map<int,Despacho> despachos;
    std::map<int,Entrega> entregas; // ledger sintético da guilda (uma entrada/efeito por despacho)
    std::map<std::string,int> estoque;
};
class Laboratorio {
    struct Registro {Pedido pedido;Resultado resultado;};
    struct Estado {
        std::map<std::string,Instancia> instancias;
        std::map<std::string,Trabalhador> trabalhadores;
        std::map<int,Despacho> despachos;
        std::map<int,Entrega> entregas;
        std::map<std::string,std::map<std::string,int>> estoques;
        std::map<std::string,std::map<std::string,Registro>> pedidos;
        int proximoDespacho=1;
    } e_;
    const std::map<std::string,std::string> contas_{{"conta-a","guilda-a"},{"conta-b","guilda-b"}};
    const std::map<std::string,std::string> personagens_{{"a1","conta-a"},{"a2","conta-a"},{"b1","conta-b"}};
    std::optional<std::string> guilda(const Sessao& s)const{
        auto a=contas_.find(s.conta), p=personagens_.find(s.personagem);
        if(a==contas_.end()||p==personagens_.end()||p->second!=s.conta)return {};
        return a->second;
    }
    static Instancia novaInstancia(const std::string& g){
        Instancia i;i.guilda=g;
        i.recursos.emplace("cadaver-polvo",Recurso{Origem::Cadaver,EstadoRecurso::Latente,Especialidade::Sushiman,"tentaculo-teste"});
        i.recursos.emplace("veio-1",Recurso{Origem::Veio,EstadoRecurso::Disponivel,Especialidade::Minerador,"minerio-teste"});
        i.recursos.emplace("concha-1",Recurso{Origem::Concha,EstadoRecurso::Disponivel,Especialidade::AmbientalDeTeste,"concha-teste"});
        i.recursos.emplace("estante-1",Recurso{Origem::Estante,EstadoRecurso::Disponivel,Especialidade::AmbientalDeTeste,"objeto-teste"});
        i.decoracao.insert("enfeite-1");
        return i;
    }
    static void interromper(Estado& e,int id){
        auto& d=e.despachos.at(id);
        if(d.estado!=EstadoDespacho::Ativo)return;
        auto& r=e.instancias.at(d.recurso.instancia).recursos.at(d.recurso.ocorrencia);
        // Hipótese exclusiva do fixture: reserva não confirmada é liberada, sem criar material.
        r.estado=EstadoRecurso::Disponivel;r.reserva=0;
        auto& t=e.trabalhadores.at(d.trabalhador);
        if(t.ocupado==id)t.ocupado=0;
        d.estado=EstadoDespacho::Interrompido;
    }
    static Resultado aplicar(Estado& e,const std::string& g,const Pedido& p){
        auto ii=e.instancias.find(p.instancia);
        if(ii==e.instancias.end())return {Codigo::InstanciaAusente};
        if(ii->second.guilda!=g)return {Codigo::Negado};
        auto& i=ii->second;
        if(p.acao==Acao::Reservar){
            if(p.recurso.instancia!=p.instancia)return {Codigo::OutraInstancia};
            if(i.fase!=FaseInstancia::Extracao)return {Codigo::SemJanela};
            if(i.decoracao.contains(p.recurso.ocorrencia))return {Codigo::Decorativo};
            auto ri=i.recursos.find(p.recurso.ocorrencia);
            if(ri==i.recursos.end())return {Codigo::RecursoAusente};
            auto ti=e.trabalhadores.find(p.trabalhador);
            if(ti==e.trabalhadores.end()||ti->second.guilda!=g)return {Codigo::TrabalhadorInvalido};
            auto& t=ti->second;auto& r=ri->second;
            if(i.mortos.contains(p.trabalhador))return {Codigo::MortoNestaInstancia};
            if(!t.elegivel||t.ocupado||t.aguardaResolucao)return {Codigo::Indisponivel};
            if(t.especialidade!=r.exige)return {Codigo::Incompativel};
            if(r.estado==EstadoRecurso::Latente)return {Codigo::Latente};
            if(r.estado==EstadoRecurso::EmExtracao)return {Codigo::Reservado,r.reserva};
            if(r.estado==EstadoRecurso::Esgotado)return {Codigo::Esgotado};
            const int id=e.proximoDespacho++;
            e.despachos.emplace(id,Despacho{p.recurso,p.trabalhador,g,r.material});
            r.estado=EstadoRecurso::EmExtracao;r.reserva=id;t.ocupado=id;
            return {Codigo::Ok,id};
        }
        if(p.acao!=Acao::Entregar)return {Codigo::AcaoInvalida};
        auto di=e.despachos.find(p.despacho);
        if(di==e.despachos.end())return {Codigo::DespachoAusente};
        auto& d=di->second;
        if(d.guilda!=g)return {Codigo::DespachoAusente}; // não provar existência de despacho privado alheio
        if(d.recurso.instancia!=p.instancia)return {Codigo::OutraInstancia};
        if(d.estado==EstadoDespacho::Entregue)return {Codigo::JaEntregue,p.despacho};
        if(d.estado==EstadoDespacho::Interrompido)return {Codigo::Interrompido,p.despacho};
        if(d.estado!=EstadoDespacho::Extraido)return {Codigo::NaoExtraido,p.despacho};
        // Hipótese de reconciliação do teste: entrega já extraída pode ser reconhecida mesmo
        // após fechamento/morte. Não define perdas, partilha ou política final.
        e.entregas.emplace(p.despacho,Entrega{p.despacho,g,d.recurso,d.material,1});
        ++e.estoques[g][d.material];
        d.estado=EstadoDespacho::Entregue;
        auto& t=e.trabalhadores.at(d.trabalhador);
        if(t.ocupado==p.despacho)t.ocupado=0;
        return {Codigo::Ok,p.despacho};
    }
public:
    Laboratorio(){
        e_.instancias.emplace("inc-a1",novaInstancia("guilda-a"));
        e_.instancias.emplace("inc-a2",novaInstancia("guilda-a"));
        e_.instancias.emplace("inc-b1",novaInstancia("guilda-b"));
        e_.trabalhadores.emplace("a-sushi",Trabalhador{"guilda-a",Especialidade::Sushiman});
        e_.trabalhadores.emplace("a-mina",Trabalhador{"guilda-a",Especialidade::Minerador});
        e_.trabalhadores.emplace("a-mina2",Trabalhador{"guilda-a",Especialidade::Minerador});
        e_.trabalhadores.emplace("a-amb",Trabalhador{"guilda-a",Especialidade::AmbientalDeTeste});
        e_.trabalhadores.emplace("a-inativo",Trabalhador{"guilda-a",Especialidade::Minerador,false});
        e_.trabalhadores.emplace("b-mina",Trabalhador{"guilda-b",Especialidade::Minerador});
    }
    std::optional<Vista> consultar(const Sessao& s,const std::string& id)const{
        auto g=guilda(s);auto i=e_.instancias.find(id);
        if(!g||i==e_.instancias.end()||i->second.guilda!=*g)return {};
        Vista v;v.instancia=i->second;
        for(const auto& [k,t]:e_.trabalhadores)if(t.guilda==*g)v.trabalhadores.emplace(k,t);
        for(const auto& [k,d]:e_.despachos)if(d.guilda==*g&&d.recurso.instancia==id)v.despachos.emplace(k,d);
        for(const auto& [k,d]:e_.entregas)if(d.guilda==*g)v.entregas.emplace(k,d);
        if(auto st=e_.estoques.find(*g);st!=e_.estoques.end())v.estoque=st->second;
        return v;
    }
    Resultado solicitar(const Sessao& s,const std::string& chave,const Pedido& p){
        auto g=guilda(s);if(!g)return {Codigo::Negado};
        // Autorização antes do lookup da chave: não devolver resultados privados de outra guilda.
        auto i=e_.instancias.find(p.instancia);
        if(i==e_.instancias.end())return {Codigo::InstanciaAusente};
        if(i->second.guilda!=*g)return {Codigo::Negado};
        // Um valor fora do enum não é uma intenção válida; não consulta nem ocupa a chave.
        if(p.acao!=Acao::Reservar&&p.acao!=Acao::Entregar)return {Codigo::AcaoInvalida};
        if(chave.empty())return {Codigo::ChaveInvalida};
        const auto rg=e_.pedidos.find(*g);
        if(rg!=e_.pedidos.end())if(auto r=rg->second.find(chave);r!=rg->second.end()){
            if(r->second.pedido!=p)return {Codigo::Conflito};
            Resultado res=r->second.resultado;res.repetido=true;return res;
        }
        Estado prox=e_;Resultado res=aplicar(prox,*g,p);
        prox.pedidos[*g].emplace(chave,Registro{p,res});
        e_=std::move(prox);return res;
    }
    // Eventos internos da autoridade simulada. Não expor estas funções como comandos de cliente.
    Resultado derrotar_polvo(const std::string& id){
        auto ii=e_.instancias.find(id);if(ii==e_.instancias.end())return {Codigo::InstanciaAusente};
        auto& i=ii->second;auto& r=i.recursos.at("cadaver-polvo");
        if(r.estado!=EstadoRecurso::Latente)return {Codigo::JaDerrotado};
        if(i.fase==FaseInstancia::Fechada)return {Codigo::SemJanela};
        r.estado=EstadoRecurso::Disponivel;return {};
    }
    Resultado derrotar_chefe(const std::string& id){
        auto i=e_.instancias.find(id);if(i==e_.instancias.end())return {Codigo::InstanciaAusente};
        if(i->second.fase==FaseInstancia::Extracao)return {Codigo::JaAberta};
        if(i->second.fase==FaseInstancia::Fechada)return {Codigo::JaFechada};
        i->second.fase=FaseInstancia::Extracao;return {};
    }
    Resultado concluir(const std::string& id,int despacho){
        auto i=e_.instancias.find(id);if(i==e_.instancias.end())return {Codigo::InstanciaAusente};
        auto di=e_.despachos.find(despacho);if(di==e_.despachos.end())return {Codigo::DespachoAusente};
        auto& d=di->second;if(d.recurso.instancia!=id)return {Codigo::OutraInstancia};
        if(d.estado==EstadoDespacho::Extraido||d.estado==EstadoDespacho::Entregue)return {Codigo::JaExtraido,despacho};
        if(d.estado==EstadoDespacho::Interrompido)return {Codigo::Interrompido,despacho};
        if(i->second.fase!=FaseInstancia::Extracao)return {Codigo::SemJanela};
        const auto& t=e_.trabalhadores.at(d.trabalhador);
        if(i->second.mortos.contains(d.trabalhador)||t.ocupado!=despacho)return {Codigo::Indisponivel};
        auto& r=i->second.recursos.at(d.recurso.ocorrencia);
        if(r.estado!=EstadoRecurso::EmExtracao||r.reserva!=despacho)return {Codigo::Conflito};
        r.estado=EstadoRecurso::Esgotado;r.reserva=0;
        d.estado=EstadoDespacho::Extraido;return {Codigo::Ok,despacho};
    }
    Resultado morte(const std::string& id,const std::string& trabalhador){
        auto i=e_.instancias.find(id);if(i==e_.instancias.end())return {Codigo::InstanciaAusente};
        if(i->second.mortos.contains(trabalhador))return {Codigo::JaMorto};
        if(i->second.fase!=FaseInstancia::Extracao)return {Codigo::SemJanela};
        auto t=e_.trabalhadores.find(trabalhador);
        if(t==e_.trabalhadores.end()||t->second.guilda!=i->second.guilda)return {Codigo::TrabalhadorInvalido};
        if(!t->second.ocupado||e_.despachos.at(t->second.ocupado).recurso.instancia!=id)return {Codigo::NaoPresente};
        Estado prox=e_;auto& w=prox.trabalhadores.at(trabalhador);
        const int despacho=w.ocupado;
        prox.instancias.at(id).mortos.insert(trabalhador);
        w.aguardaResolucao=true; // situação fora desta instância não é automaticamente resolvida
        interromper(prox,despacho); // preserva resultado já extraído/entregue
        e_=std::move(prox);return {Codigo::Ok,despacho};
    }
    Resultado fechar(const std::string& id){
        auto i=e_.instancias.find(id);if(i==e_.instancias.end())return {Codigo::InstanciaAusente};
        if(i->second.fase==FaseInstancia::Fechada)return {Codigo::JaFechada};
        Estado prox=e_;
        prox.instancias.at(id).fase=FaseInstancia::Fechada;
        for(const auto& [k,d]:prox.despachos)if(d.recurso.instancia==id)interromper(prox,k);
        e_=std::move(prox);return {};
    }
};
inline Pedido reserva(const std::string& instancia,const std::string& ocorrencia,const std::string& trabalhador){
    return {Acao::Reservar,instancia,{instancia,ocorrencia},trabalhador,0};
}
inline Pedido entrega(const std::string& instancia,int despacho){return {Acao::Entregar,instancia,{},{},despacho};}
} // namespace Extracao
