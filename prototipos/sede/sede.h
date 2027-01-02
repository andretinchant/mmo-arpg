#pragma once
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace Sede {
// Laboratório em memória; valores e fórmula de qualidade são apenas fixtures.
struct Parametros {
    int materiais_iniciais=12;
    int custo_receita=3;
    int custo_melhoria=4;
    int habilidade_ferreiro=2;
    int nivel_inicial=1;
    int nivel_melhorado=2;
};
enum class Estacao { Forja, Bancada };
enum class Fase { Atribuida, Pronta, Recebida };
enum class Codigo { Ok, Negado, ChaveInvalida, Conflito, Incompativel, SemMaterial,
                    Ocupada, OrdemAusente, NaoPronta, JaRecebida, JaProduzida, JaMelhorada };
inline const char* nome(Codigo c) {
    switch(c) {
        case Codigo::Ok: return "OK";
        case Codigo::Negado: return "acesso negado";
        case Codigo::ChaveInvalida: return "chave vazia";
        case Codigo::Conflito: return "chave com intenção diferente";
        case Codigo::Incompativel: return "estação incompatível";
        case Codigo::SemMaterial: return "material insuficiente";
        case Codigo::Ocupada: return "ordem em andamento";
        case Codigo::OrdemAusente: return "ordem ausente";
        case Codigo::NaoPronta: return "produção não concluída";
        case Codigo::JaRecebida: return "resultado já recebido";
        case Codigo::JaProduzida: return "produção já concluída";
        case Codigo::JaMelhorada: return "forja já melhorada";
    }
    return "desconhecido";
}
// "Sessao" é contexto sintético concedido pelo harness, não credencial real.
// Um futuro servidor deve obter ambos os campos da autenticação/seleção autorizada.
struct Sessao { std::string conta, personagem; };
struct Resultado {
    Codigo codigo=Codigo::Ok;
    int ordem=0;
    int qualidade=0;
    bool repetido=false;
};
struct Ordem {
    Fase fase=Fase::Atribuida;
    int reservados=0;
    int habilidade=0;         // snapshot do perfil contratado
    int nivel_estacao=0;      // snapshot da infraestrutura
    int qualidade() const { return habilidade+nivel_estacao; } // hipótese ilustrativa
};
struct Vista {
    int disponiveis=0, reservados=0, nivel_forja=0, habilidade=0;
    int ativa=0, proxima=1;
    std::map<int,Ordem> ordens;
    std::map<int,int> equipamentos; // qualidade sintética -> quantidade
};
enum class Acao { Atribuir, Receber, Melhorar };
struct Pedido {
    Acao acao;
    Estacao estacao=Estacao::Forja;
    int ordem=0;
    bool operator==(const Pedido&) const = default;
};
class Laboratorio {
    struct Registro { Pedido pedido; Resultado resultado; };
    struct Guilda { Vista v; std::map<std::string,Registro> operacoes; };
    Parametros cfg_;
    std::map<std::string,Guilda> guildas_;
    std::map<std::string,std::string> contas_guildas_{{"conta-a","guilda-a"},{"conta-b","guilda-b"}};
    std::map<std::string,std::string> personagem_conta_{{"a1","conta-a"},{"a2","conta-a"},{"b1","conta-b"}};
    bool autorizado(const Sessao& s,const std::string& guilda) const {
        auto a=contas_guildas_.find(s.conta), p=personagem_conta_.find(s.personagem);
        return a!=contas_guildas_.end() && p!=personagem_conta_.end() &&
               p->second==s.conta && a->second==guilda && guildas_.contains(guilda);
    }
    // Operação sequencial do laboratório: aplicar em cópia e comprometer estado + registro juntos.
    // Não é transação durável, não protege concorrência entre threads/processos.
    Resultado aplicar(Vista& v,const Pedido& p) const {
        switch(p.acao) {
            case Acao::Atribuir: {
                if(p.estacao!=Estacao::Forja) return {Codigo::Incompativel};
                if(v.ativa) return {Codigo::Ocupada,v.ativa};
                if(v.disponiveis<cfg_.custo_receita) return {Codigo::SemMaterial};
                const int id=v.proxima++;
                v.disponiveis-=cfg_.custo_receita;
                v.reservados+=cfg_.custo_receita;
                v.ordens.emplace(id,Ordem{Fase::Atribuida,cfg_.custo_receita,v.habilidade,v.nivel_forja});
                v.ativa=id;
                return {Codigo::Ok,id,v.ordens.at(id).qualidade()};
            }
            case Acao::Receber: {
                auto it=v.ordens.find(p.ordem);
                if(it==v.ordens.end()) return {Codigo::OrdemAusente};
                Ordem& o=it->second;
                if(o.fase==Fase::Recebida) return {Codigo::JaRecebida,p.ordem,o.qualidade()};
                if(o.fase!=Fase::Pronta) return {Codigo::NaoPronta,p.ordem};
                o.fase=Fase::Recebida;
                ++v.equipamentos[o.qualidade()];
                v.ativa=0;
                return {Codigo::Ok,p.ordem,o.qualidade()};
            }
            case Acao::Melhorar:
                if(v.ativa) return {Codigo::Ocupada,v.ativa}; // hipótese: não alterar infraestrutura com ordem ativa
                if(v.nivel_forja==cfg_.nivel_melhorado) return {Codigo::JaMelhorada};
                if(v.disponiveis<cfg_.custo_melhoria) return {Codigo::SemMaterial};
                v.disponiveis-=cfg_.custo_melhoria;
                v.nivel_forja=cfg_.nivel_melhorado;
                return {Codigo::Ok};
        }
        return {Codigo::Conflito};
    }
public:
    explicit Laboratorio(Parametros cfg={}) : cfg_(cfg) {
        const auto pequeno=[](int n){return n>=0&&n<=1000;};
        if(!pequeno(cfg.materiais_iniciais)||!pequeno(cfg.custo_receita)||cfg.custo_receita==0||
           !pequeno(cfg.custo_melhoria)||cfg.custo_melhoria==0||!pequeno(cfg.habilidade_ferreiro)||
           !pequeno(cfg.nivel_inicial)||!pequeno(cfg.nivel_melhorado)||cfg.nivel_melhorado<=cfg.nivel_inicial)
            throw std::invalid_argument("parâmetros ilustrativos inválidos");
        for(const auto& [conta,id]:contas_guildas_) {
            (void)conta;
            Guilda g;
            g.v.disponiveis=cfg.materiais_iniciais;
            g.v.habilidade=cfg.habilidade_ferreiro; // ferreiro fictício já contratado
            g.v.nivel_forja=cfg.nivel_inicial;
            guildas_.emplace(id,std::move(g));
        }
    }
    const Parametros& parametros() const { return cfg_; }
    std::optional<Vista> consultar(const Sessao& s,const std::string& guilda) const {
        if(!autorizado(s,guilda)) return {};
        return guildas_.at(guilda).v; // snapshot; chamador não altera estado canônico
    }
    Resultado solicitar(const Sessao& s,const std::string& guilda,const std::string& chave,const Pedido& p) {
        if(!autorizado(s,guilda)) return {Codigo::Negado};
        if(chave.empty()) return {Codigo::ChaveInvalida};
        Guilda& original=guildas_.at(guilda);
        if(auto it=original.operacoes.find(chave);it!=original.operacoes.end()) {
            if(!(it->second.pedido==p)) return {Codigo::Conflito};
            auto r=it->second.resultado; r.repetido=true; return r;
        }
        // Chave de operação é única dentro da guilda, deliberadamente compartilhada entre A1/A2.
        Guilda proximo=original;
        auto r=aplicar(proximo.v,p);
        proximo.operacoes.emplace(chave,Registro{p,r});
        original=std::move(proximo);
        return r;
    }
    // Evento de conclusão interno ao harness: NÃO é comando de cliente válido em arquitetura de rede.
    // Identidade da guilda+ordem é a chave natural do efeito; retry não consome insumo outra vez.
    Resultado concluir_trabalho(const std::string& guilda,int id) {
        auto g=guildas_.find(guilda);
        if(g==guildas_.end()) return {Codigo::OrdemAusente};
        Vista& v=g->second.v;
        auto it=v.ordens.find(id);
        if(it==v.ordens.end()) return {Codigo::OrdemAusente};
        Ordem& o=it->second;
        if(o.fase!=Fase::Atribuida) return {Codigo::JaProduzida,id,o.qualidade()};
        v.reservados-=o.reservados;
        o.reservados=0;
        o.fase=Fase::Pronta;
        return {Codigo::Ok,id,o.qualidade()};
    }
};
} // namespace Sede
