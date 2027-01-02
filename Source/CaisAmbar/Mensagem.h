#pragma once
#include "Rede.h"
#include <array>
#include <bit>

// Comandos e retratos em bytes, para o transporte que for. Não depende da engine.
// Quem lê não confia em quem escreveu: a mensagem vale inteira ou não vale nada, e só existe uma forma de
// escrever cada conteúdo. Os números vão sem perda, porque cliente e autoridade precisam prever igual.
namespace Mensagem {
using namespace Rede;
using Bytes=std::vector<uint8_t>;
inline constexpr uint8_t Versao=1;
enum class Tipo:uint8_t {Comandos=1,Retrato=2,Apresentacao=3,Aceite=4,Recusa=5,Desfecho=6,Confirma=7,Entrega=8};

// Credencial da prova, sorteada por quem integra. Não é login, não é sessão e nunca vai para log.
using Bilhete=std::array<uint8_t,16>;
// De qual tentativa de entrada se fala. O cliente conta as próprias tentativas, diz o personagem que espera e sorteia
// um desafio. Tudo o que a autoridade manda volta com o selo da tentativa a que responde. Dizer o personagem não dá
// direito a ele: quem decide é o bilhete, e a diferença é recusada.
struct Selo {
 uint32_t tentativa=0,personagem=0;uint64_t desafio=0;
 bool operator==(const Selo&)const=default;
 bool valido()const{return tentativa&&personagem&&desafio;}
};
struct Apresentacao {Bilhete bilhete{};Selo selo;bool operator==(const Apresentacao&)const=default;};
struct Aceite {uint32_t sessao=0;};
// O desfecho de uma luta, com a sessão a quem foi contado, como no retrato.
struct Fim {uint32_t sessao=0;Desfecho desfecho;};

class Escritor {
public:
 explicit Escritor(Tipo t){u8(Versao);u8(uint8_t(t));}
 void u8(uint8_t v){b.push_back(v);}
 void u32(uint32_t v){for(int i=0;i<4;i++)u8(uint8_t(v>>(8*i)));}
 void u64(uint64_t v){u32(uint32_t(v));u32(uint32_t(v>>32));}
 void i32(int v){u32(uint32_t(v));}
 void real(double v){u64(std::bit_cast<uint64_t>(v));}
 void ponto(P v){real(v.x);real(v.y);}
 Bytes b;
};

// Nunca lê além do tamanho. Qualquer erro no caminho faz fim() responder falso.
class Leitor {
public:
 Leitor(const uint8_t* dados,size_t tamanho,Tipo t):p(dados),resta(tamanho){exige(u8()==Versao);exige(u8()==uint8_t(t));}
 uint8_t u8(){if(!resta){ok=false;return 0;}--resta;return *p++;}
 uint32_t u32(){uint32_t v=0;for(int i=0;i<4;i++)v|=uint32_t(u8())<<(8*i);return v;}
 uint64_t u64(){const uint64_t a=u32();return a|uint64_t(u32())<<32;}
 int i32(){return int(u32());}
 double real(){const double d=std::bit_cast<double>(u64());exige(std::isfinite(d));return ok?d:0;}
 P ponto(){const double x=real();return {x,real()};}
 void exige(bool certo){if(!certo)ok=false;}
 bool fim()const{return ok&&!resta;}
private:
 const uint8_t* p;size_t resta;bool ok=true;
};

inline Bytes escreve(const Pacote& p){
 Escritor e(Tipo::Comandos);
 e.u32(p.instancia);e.u8(uint8_t(p.comandos.size()));
 for(const Comando& c:p.comandos){
  e.u32(c.seq);e.u32(c.visto);e.ponto(c.mover);
  e.u8(uint8_t(c.atacar|c.esquivar<<1|c.rede<<2));
 }
 return e.b;
}
inline std::optional<Pacote> lePacote(const uint8_t* dados,size_t tamanho){
 Leitor l(dados,tamanho,Tipo::Comandos);
 Pacote p;p.instancia=l.u32();
 const int n=l.u8();l.exige(n<=Redundancia);
 if(n<=Redundancia)for(int i=0;i<n;i++){
  Comando c;c.seq=l.u32();c.visto=l.u32();c.mover=l.ponto();
  const uint8_t b=l.u8();l.exige(b<8);
  c.atacar=b&1;c.esquivar=b&2;c.rede=b&4;
  p.comandos.push_back(c);
 }
 if(!l.fim())return std::nullopt;
 return p;
}

inline Bytes escreve(const Retrato& r){
 Escritor e(Tipo::Retrato);
 e.u32(r.sessao);e.u32(r.instancia);e.u32(r.tique);e.u32(r.confirmado);
 const Heroi& h=r.eu;
 for(P v:{h.p,h.dir,h.dashDir,h.distancia})e.ponto(v);
 e.i32(h.hp);e.i32(h.recebidos);
 for(double v:{h.swing,h.dash,h.rollCD,h.netCD,h.inv,h.hurt,h.freeze})e.real(v);
 e.u8(uint8_t(r.outros.size()));
 for(const Outro& o:r.outros){e.ponto(o.p);e.ponto(o.dir);e.i32(o.hp);e.real(o.swing);e.real(o.dash);}
 e.ponto(r.inimigo);e.ponto(r.mira);e.i32(r.hpInimigo);
 for(double v:{r.preparo,r.sinal,r.abertura,r.recarga})e.real(v);
 e.u8(uint8_t(r.varre|r.venceu<<1|r.perdida<<2));
 return e.b;
}
inline std::optional<Retrato> leRetrato(const uint8_t* dados,size_t tamanho){
 Leitor l(dados,tamanho,Tipo::Retrato);
 Retrato r;r.sessao=l.u32();r.instancia=l.u32();r.tique=l.u32();r.confirmado=l.u32();
 Heroi& h=r.eu;
 for(P* v:{&h.p,&h.dir,&h.dashDir,&h.distancia})*v=l.ponto();
 h.hp=l.i32();h.recebidos=l.i32();
 for(double* v:{&h.swing,&h.dash,&h.rollCD,&h.netCD,&h.inv,&h.hurt,&h.freeze})*v=l.real();
 const int n=l.u8();l.exige(n<MaxJogadores);
 if(n<MaxJogadores)for(int i=0;i<n;i++){
  Outro o;o.p=l.ponto();o.dir=l.ponto();o.hp=l.i32();o.swing=l.real();o.dash=l.real();
  r.outros.push_back(o);
 }
 r.inimigo=l.ponto();r.mira=l.ponto();r.hpInimigo=l.i32();
 for(double* v:{&r.preparo,&r.sinal,&r.abertura,&r.recarga})*v=l.real();
 const uint8_t b=l.u8();l.exige(b<8);
 r.varre=b&1;r.venceu=b&2;r.perdida=b&4;
 if(!l.fim())return std::nullopt;
 return r;
}

// Para escolher quem lê. Não garante que o resto esteja certo.
inline std::optional<Tipo> tipo(const uint8_t* dados,size_t tamanho){
 if(tamanho<2||dados[0]!=Versao||dados[1]<uint8_t(Tipo::Comandos)||dados[1]>uint8_t(Tipo::Entrega))return std::nullopt;
 return Tipo(dados[1]);
}
inline void escreve(Escritor& e,const Selo& s){e.u32(s.tentativa);e.u32(s.personagem);e.u64(s.desafio);}
inline Selo leSelo(Leitor& l){Selo s;s.tentativa=l.u32();s.personagem=l.u32();s.desafio=l.u64();l.exige(s.valido());return s;}
inline Bytes escreve(const Apresentacao& a){Escritor e(Tipo::Apresentacao);for(uint8_t x:a.bilhete)e.u8(x);escreve(e,a.selo);return e.b;}
inline std::optional<Apresentacao> leApresentacao(const uint8_t* dados,size_t tamanho){
 Leitor l(dados,tamanho,Tipo::Apresentacao);
 Apresentacao a;for(uint8_t& x:a.bilhete)x=l.u8();
 a.selo=leSelo(l);
 if(!l.fim())return std::nullopt;
 return a;
}
// O envelope de tudo o que vai da autoridade ao cliente. O selo vem antes do conteúdo, para ser conferido antes dele.
inline constexpr size_t TamanhoEntrega=18;
inline Bytes entrega(const Selo& s,const Bytes& conteudo){Escritor e(Tipo::Entrega);escreve(e,s);e.b.insert(e.b.end(),conteudo.begin(),conteudo.end());return e.b;}
// O conteúdo começa em TamanhoEntrega e é lido à parte.
inline std::optional<Selo> leEntrega(const uint8_t* dados,size_t tamanho){
 if(tamanho<=TamanhoEntrega)return std::nullopt;
 Leitor l(dados,TamanhoEntrega,Tipo::Entrega);
 const Selo s=leSelo(l);
 if(!l.fim())return std::nullopt;
 return s;
}
inline Bytes escreve(const Aceite& a){Escritor e(Tipo::Aceite);e.u32(a.sessao);return e.b;}
inline std::optional<Aceite> leAceite(const uint8_t* dados,size_t tamanho){
 Leitor l(dados,tamanho,Tipo::Aceite);
 Aceite a;a.sessao=l.u32();l.exige(a.sessao!=0);
 if(!l.fim())return std::nullopt;
 return a;
}
inline Bytes escreve(const Fim& f){Escritor e(Tipo::Desfecho);e.u32(f.sessao);e.u32(f.desfecho.instancia);e.u8(f.desfecho.venceu);return e.b;}
inline std::optional<Fim> leFim(const uint8_t* dados,size_t tamanho){
 Leitor l(dados,tamanho,Tipo::Desfecho);
 Fim f;f.sessao=l.u32();f.desfecho.instancia=l.u32();const uint8_t v=l.u8();l.exige(v<2);f.desfecho.venceu=v;
 l.exige(f.sessao!=0&&f.desfecho.instancia!=0);
 if(!l.fim())return std::nullopt;
 return f;
}
inline Bytes escreveConfirma(uint32_t instancia){Escritor e(Tipo::Confirma);e.u32(instancia);return e.b;}
inline std::optional<uint32_t> leConfirma(const uint8_t* dados,size_t tamanho){
 Leitor l(dados,tamanho,Tipo::Confirma);
 const uint32_t i=l.u32();l.exige(i!=0);
 if(!l.fim())return std::nullopt;
 return i;
}
// Sem motivo: quem foi recusado não descobre se o bilhete existe, venceu ou é de outro.
inline Bytes escreveRecusa(){return Escritor(Tipo::Recusa).b;}
inline std::optional<Pacote> lePacote(const Bytes& b){return lePacote(b.data(),b.size());}
inline std::optional<Retrato> leRetrato(const Bytes& b){return leRetrato(b.data(),b.size());}
}
