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
  return r?std::optional(escreve(*r)):std::nullopt;
 }
 // Repetir até que sejam confirmados.
 std::vector<Bytes> desfechos(uint32_t ligacao)const{
  std::vector<Bytes> r;
  const auto i=ligacoes.find(ligacao);
  if(i!=ligacoes.end()&&i->second.conexao)for(const Desfecho& d:servidor.pendentes(*i->second.conexao))r.push_back(escreve(Fim{i->second.conexao->sessao,d}));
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
  for(const auto& [q,c]:bilhetes)if(c.bilhete==a.bilhete&&q==a.personagem&&tique<c.ate)personagem=q;
  // Os números de sessão podem ter acabado. Por isso a ligação atual só cai depois de haver uma nova.
  const auto nova=personagem?servidor.entra(personagem):std::nullopt;
  if(!nova)return falta(ligacao,l,escreveRecusa());
  l.conexao=nova;l.feita=a;
  const uint32_t antiga=presente(personagem);
  if(antiga)esquece(antiga);
  quem[personagem]=ligacao;
  return {aceite(l),false,antiga,{}};
 }
 static Bytes aceite(const Ligacao& l){return escreve(Aceite{l.feita.desafio,l.conexao->personagem,l.conexao->sessao});}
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

// Lado do cliente, um por conexão. Só acredita em um retrato depois do aceite que responde ao seu desafio, para o
// personagem que ele espera.
class Visitante {
public:
 Visitante(uint32_t personagem,const Bilhete& b,uint64_t desafio,int atrasoDeTela):eu{b,personagem,desafio},tela(atrasoDeTela){}
 Bytes apresenta()const{return escreve(eu);} // pode repetir enquanto não houver aceite
 // Falso quando a mensagem foi ignorada.
 bool chega(const uint8_t* dados,size_t tamanho){
  const auto t=tipo(dados,tamanho);
  if(t==Tipo::Aceite){
   const auto a=leAceite(dados,tamanho);
   // Se o sorteio repetir um desafio, o aceite de uma tentativa anterior pode chegar antes. As sessões só sobem,
   // então a maior é a atual, e o que veio com a menor é descartado.
   if(!a||a->desafio!=eu.desafio||a->personagem!=eu.personagem||(aceito&&a->sessao<=aceito->sessao))return false;
   aceito=a;luta=0;cliente.reset();desfechos.clear();return true;
  }
  if(!aceito)return t==Tipo::Recusa&&tamanho==2&&(recusas++,true);
  if(t==Tipo::Retrato){
   const auto r=leRetrato(dados,tamanho);
   // Luta zero não existe. Sem esta recusa, o primeiro retrato não criaria o cliente que vai recebê-lo.
   if(!r||!r->instancia||r->sessao!=aceito->sessao||r->instancia<luta)return false;
   if(!cliente||r->instancia>luta){luta=r->instancia;cliente.emplace(luta,tela,aceito->sessao);} // uma luta nova, na mesma conexão
   cliente->recebe(*r);return true;
  }
  if(t==Tipo::Desfecho)if(const auto f=leFim(dados,tamanho);f&&f->sessao==aceito->sessao){desfechos[f->desfecho.instancia]=f->desfecho;return true;}
  return false;
 }
 // Vazio enquanto não houver aceite e luta.
 std::optional<Bytes> comanda(const Comando& c){
  if(!cliente)return std::nullopt;
  cliente->atualizaTela();
  return escreve(cliente->comanda(c));
 }
 const Cliente* jogo()const{return cliente?&*cliente:nullptr;}
 std::optional<Aceite> aceito;
 std::map<uint32_t,Desfecho> desfechos; // mostrar e responder com escreveConfirma
 int recusas=0;
private:
 Apresentacao eu;
 int tela;
 uint32_t luta=0;
 std::optional<Cliente> cliente;
};
}
