#pragma once
#include "Mensagem.h"

// Entre o transporte e a autoridade: diz quem é cada ligação e o que ela pode. Não depende da engine.
// Quem integra só leva bytes e sorteia os bilhetes e desafios com um gerador seguro.
namespace Porta {
using namespace Mensagem;
inline constexpr int MaxFaltas=5;
inline constexpr uint32_t PrazoApresentacao=5*Hz;

// O que fazer depois de uma mensagem. Ao mandar fechar, a porta já esqueceu a ligação.
struct Saida {
 Bytes resposta;                 // vazia: nada a enviar
 bool fecha=false;               // fechar esta ligação, depois de enviar a resposta
 uint32_t derruba=0;             // fechar também esta, que perdeu o personagem para a nova
 std::optional<Desfecho> efeito; // confirmado agora pela primeira vez: é aqui que um efeito único acontece
};

// Lado da autoridade. Nada do que chega em uma mensagem diz de quem ela é: só a ligação por onde veio.
class Autoridade {
public:
 // ligacoesGastas existe para testar o limite, como em Servidor.
 explicit Autoridade(Servidor& s,uint32_t ligacoesGastas=0):servidor(s),ultima(ligacoesGastas){}

 // Um bilhete por personagem; registrar de novo troca o anterior. Quem já está dentro continua.
 // Serve até vencer, e não só uma vez: a resposta pode se perder, e a pessoa precisa conseguir voltar.
 bool registra(uint32_t personagem,const Bilhete& b,uint32_t validade){
  if(!personagem||!validade||b==Bilhete{})return false;
  for(const auto& [q,c]:bilhetes)if(q!=personagem&&c.bilhete==b)return false;
  bilhetes[personagem]={b,tique+validade};
  return true;
 }
 void revoga(uint32_t personagem){bilhetes.erase(personagem);}

 // O transporte abriu uma ligação. O número sai daqui e nunca se repete: é a geração dela. Prenda-o à conexão do
 // transporte e a tudo o que ela agendar. Assim, trabalho atrasado de uma conexão que acabou chega com um número
 // que não existe mais, mesmo que o transporte reaproveite o lugar dela. Zero: recusada, acabaram os números.
 uint32_t abre(){
  if(ultima==UINT32_MAX)return 0;
  ligacoes.emplace(++ultima,Ligacao{{},{},tique+PrazoApresentacao,0});
  return ultima;
 }
 // O transporte fechou. O fim de uma ligação antiga não mexe na que ficou com o personagem.
 void fechou(uint32_t ligacao){esquece(ligacao);}

 Saida chega(uint32_t ligacao,const uint8_t* dados,size_t tamanho){
  const auto i=ligacoes.find(ligacao);
  if(i==ligacoes.end())return {{},true,0,{}};
  Ligacao& l=i->second;
  const auto t=tipo(dados,tamanho);
  if(t==Tipo::Apresentacao)if(const auto a=leApresentacao(dados,tamanho))return apresenta(ligacao,l,*a);
  if(l.conexao&&t==Tipo::Comandos)if(const auto p=lePacote(dados,tamanho)){
   servidor.recebe(*l.conexao,*p); // de outra luta ou repetido: sem efeito, e comum quando a rede atrasa
   return {};
  }
  if(l.conexao&&t==Tipo::Confirma)if(const auto id=leConfirma(dados,tamanho)){
   Saida s;
   for(const Desfecho& d:servidor.pendentes(*l.conexao))if(d.instancia==*id&&servidor.confirma(*l.conexao,*id))s.efeito=d;
   return s;
  }
  return falta(ligacao,l,{});
 }

 // O que mandar a esta ligação. Vazio se ela não se apresentou ou se o personagem não está em luta.
 std::optional<Bytes> retrato(uint32_t ligacao)const{
  const auto i=ligacoes.find(ligacao);
  if(i==ligacoes.end()||!i->second.conexao)return std::nullopt;
  const auto r=servidor.retrato(*i->second.conexao);
  return r?std::optional(entrega(i->second.feita.selo,escreve(*r))):std::nullopt;
 }
 // Repetir até que sejam confirmados.
 std::vector<Bytes> desfechos(uint32_t ligacao)const{
  std::vector<Bytes> r;
  const auto i=ligacoes.find(ligacao);
  if(i!=ligacoes.end()&&i->second.conexao)for(const Desfecho& d:servidor.pendentes(*i->second.conexao))r.push_back(entrega(i->second.feita.selo,escreve(Fim{i->second.conexao->sessao,d})));
  return r;
 }
 // Um tique da porta. Devolve as ligações a fechar, por não terem se apresentado a tempo.
 std::vector<uint32_t> avanca(){
  ++tique;
  std::vector<uint32_t> r;
  for(const auto& [n,l]:ligacoes)if(!l.conexao&&tique>=l.prazo)r.push_back(n);
  for(uint32_t n:r)esquece(n);
  return r;
 }
 // Para operação e testes: por qual ligação o personagem está presente, ou zero.
 uint32_t presente(uint32_t personagem)const{const auto i=quem.find(personagem);return i==quem.end()?0:i->second;}
private:
 struct Credencial {Bilhete bilhete{};uint64_t ate=0;};
 struct Ligacao {std::optional<Conexao> conexao;Apresentacao feita;uint64_t prazo=0;int faltas=0;};

 Saida apresenta(uint32_t ligacao,Ligacao& l,const Apresentacao& a){
  // Repetir a mesma apresentação devolve o mesmo aceite. Mudar de ideia na mesma ligação, não.
  if(l.conexao)return a==l.feita?Saida{aceite(l),false,0,{}}:falta(ligacao,l,{});
  uint32_t personagem=0;
  for(const auto& [q,c]:bilhetes)if(c.bilhete==a.bilhete&&q==a.selo.personagem&&tique<c.ate)personagem=q;
  // Os números de sessão podem ter acabado. Por isso a ligação atual só cai depois de haver uma nova.
  const auto nova=personagem?servidor.entra(personagem):std::nullopt;
  if(!nova)return falta(ligacao,l,entrega(a.selo,escreveRecusa()));
  l.conexao=nova;l.feita=a;
  const uint32_t antiga=presente(personagem);
  if(antiga)esquece(antiga);
  quem[personagem]=ligacao;
  return {aceite(l),false,antiga,{}};
 }
 static Bytes aceite(const Ligacao& l){return entrega(l.feita.selo,escreve(Aceite{l.conexao->sessao}));}
 Saida falta(uint32_t ligacao,Ligacao& l,Bytes resposta){
  const bool fim=++l.faltas>=MaxFaltas;
  if(fim)esquece(ligacao);
  return {std::move(resposta),fim,0,{}};
 }
 void esquece(uint32_t ligacao){
  const auto i=ligacoes.find(ligacao);
  if(i==ligacoes.end())return;
  if(i->second.conexao)quem.erase(i->second.conexao->personagem); // quem perde o personagem é esquecido antes de a nova entrar
  ligacoes.erase(i);
 }
 Servidor& servidor;
 uint64_t tique=0;
 uint32_t ultima;
 std::map<uint32_t,Credencial> bilhetes;
 std::map<uint32_t,Ligacao> ligacoes;
 std::map<uint32_t,uint32_t> quem;
};

// Lado do cliente, um por programa aberto. É a única fonte do que a tela mostra, e só guarda a tentativa atual:
// - começar outra apaga tudo antes de qualquer mensagem, então entre uma e outra não há o que mostrar;
// - o número da tentativa só sobe e volta em tudo o que a autoridade manda. Ele é conferido antes de ler o resto.
// Por isso nada de uma tentativa anterior entra na atual, nem por um instante, e isso não depende do sorteio.
class Visitante {
public:
 // tentativasGastas: para continuar a conta de antes, se quem integra a guardar, e para testar o limite.
 Visitante(uint32_t personagem,int atrasoDeTela,uint32_t tentativasGastas=0):eu(personagem),tela(atrasoDeTela),ultima(tentativasGastas){}
 // Uma conexão nova. Falso, sem mudar nada, com dado inválido ou se os números de tentativa acabaram.
 bool recomeca(const Bilhete& b,uint64_t desafio){
  if(ultima==UINT32_MAX||!eu||!desafio||b==Bilhete{})return false;
  agora=Tentativa{};
  agora.pedido={b,{++ultima,eu,desafio}};
  return true;
 }
 // O que enviar ao abrir a conexão. Pode repetir enquanto não houver aceite. Vazio antes da primeira tentativa.
 Bytes apresenta()const{return agora.pedido.selo.valido()?escreve(agora.pedido):Bytes{};}
 // Falso quando a mensagem foi ignorada.
 bool chega(const uint8_t* dados,size_t tamanho){
  const auto selo=leEntrega(dados,tamanho);
  if(!selo||*selo!=agora.pedido.selo)return false;
  dados+=TamanhoEntrega;tamanho-=TamanhoEntrega;
  const auto t=tipo(dados,tamanho);
  if(!agora.aceite){
   if(t==Tipo::Aceite)agora.aceite=leAceite(dados,tamanho);
   else if(t==Tipo::Recusa&&tamanho==2)return ++agora.recusas,true;
   return agora.aceite.has_value();
  }
  if(t==Tipo::Retrato){
   const auto r=leRetrato(dados,tamanho);
   // Luta zero não existe. Sem esta recusa, o primeiro retrato não criaria o cliente que vai recebê-lo.
   if(!r||!r->instancia||r->sessao!=agora.aceite->sessao||r->instancia<agora.luta)return false;
   if(r->instancia>agora.luta){agora.luta=r->instancia;agora.cliente.emplace(agora.luta,tela,r->sessao);} // uma luta nova, na mesma conexão
   agora.cliente->recebe(*r);return true;
  }
  if(t==Tipo::Desfecho)if(const auto f=leFim(dados,tamanho);f&&f->sessao==agora.aceite->sessao){agora.desfechos[f->desfecho.instancia]=f->desfecho;return true;}
  return false;
 }
 // Vazio enquanto não houver aceite e luta nesta tentativa.
 std::optional<Bytes> comanda(const Comando& c){
  if(!agora.cliente)return std::nullopt;
  agora.cliente->atualizaTela();
  return escreve(agora.cliente->comanda(c));
 }
 // O que a tela pode mostrar. Tudo é da tentativa atual.
 const Cliente* jogo()const{return agora.cliente?&*agora.cliente:nullptr;}
 const std::optional<Aceite>& aceito()const{return agora.aceite;}
 const std::map<uint32_t,Desfecho>& desfechos()const{return agora.desfechos;} // responder com escreveConfirma
 int recusas()const{return agora.recusas;}
 const Selo& selo()const{return agora.pedido.selo;}
private:
 struct Tentativa {Apresentacao pedido;std::optional<Aceite> aceite;uint32_t luta=0;std::optional<Cliente> cliente;std::map<uint32_t,Desfecho> desfechos;int recusas=0;};
 uint32_t eu;
 int tela;
 uint32_t ultima;
 Tentativa agora;
};
}
