#pragma once
#include "Rede.h"
#include <bit>

// Comandos e retratos em bytes, para o transporte que for. Não depende da engine.
// Quem lê não confia em quem escreveu: a mensagem vale inteira ou não vale nada, e só existe uma forma de
// escrever cada conteúdo. Os números vão sem perda, porque cliente e autoridade precisam prever igual.
namespace Mensagem {
using namespace Rede;
using Bytes=std::vector<uint8_t>;
inline constexpr uint8_t Versao=1;
enum class Tipo:uint8_t {Comandos=1,Retrato=2};

class Escritor {
public:
 explicit Escritor(Tipo t){u8(Versao);u8(uint8_t(t));}
 void u8(uint8_t v){b.push_back(v);}
 void u32(uint32_t v){for(int i=0;i<4;i++)u8(uint8_t(v>>(8*i)));}
 void i32(int v){u32(uint32_t(v));}
 void real(double v){const auto x=std::bit_cast<uint64_t>(v);u32(uint32_t(x));u32(uint32_t(x>>32));}
 void ponto(P v){real(v.x);real(v.y);}
 Bytes b;
};

// Nunca lê além do tamanho. Qualquer erro no caminho faz fim() responder falso.
class Leitor {
public:
 Leitor(const uint8_t* dados,size_t tamanho,Tipo t):p(dados),resta(tamanho){exige(u8()==Versao);exige(u8()==uint8_t(t));}
 uint8_t u8(){if(!resta){ok=false;return 0;}--resta;return *p++;}
 uint32_t u32(){uint32_t v=0;for(int i=0;i<4;i++)v|=uint32_t(u8())<<(8*i);return v;}
 int i32(){return int(u32());}
 double real(){const uint64_t a=u32(),v=a|uint64_t(u32())<<32;const double d=std::bit_cast<double>(v);exige(std::isfinite(d));return ok?d:0;}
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
inline std::optional<Pacote> lePacote(const Bytes& b){return lePacote(b.data(),b.size());}
inline std::optional<Retrato> leRetrato(const Bytes& b){return leRetrato(b.data(),b.size());}
}
