#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <iostream>
using namespace Porto;
namespace {
constexpr double dt=1./120.;
Input usar(){Input i;i.use=true;return i;}
Input atacar(){Input i;i.attack=true;return i;}
void passos(Game& g,double s,Input i={}){
 for(int n=0;n<int(s/dt);++n){g.tick(dt,i);i.use=i.roll=i.net=i.pull=false;}
}
void chefeFixture(Game& g){
 g.startRoute(true,true);g.module=true;g.floor=2;g.height=12;g.p={8,21};g.dir={0,1};
 g.enemies.back().hp=25;g.enemies.back().p={8,22};
 g.tick(dt,atacar());assert(g.enemies.back().hp<=0&&g.extracao.retornando()&&!g.won);
 assert(g.extracao.podeDespachar()&&g.extracao.restante==0&&g.estoque.tentaculos==0&&g.ameaca.hp==0);
 assert(g.action()==Action::None||g.action()==Action::Down);
}
void entradaFixture(Game& g){
 // Setup dirigido para casos extremos; rotaNova percorre realmente o caminho.
 g.floor=0;g.height=0;g.p=entradaEquipe;g.freeze=0;
 assert(g.action()==Action::Dispatch);
}
void despachar(Game& g){
 g.tick(dt,usar());assert(g.extracao.trabalhando()&&!g.extracao.podeDespachar());
 assert(g.posColetor.x<0&&g.extracao.restante>0);
}
void retornarFrente(Game& g){
 g.floor=0;g.height=0;g.p=retornoFrente;g.freeze=0;
 assert(g.action()==Action::Close);g.tick(dt,usar());
 assert(g.won&&g.extracao.fase==FaseExtracao::Fechada);
}
void casos(){
 Game g;g.startRoute(true,true);passos(g,1);
 assert(!g.extracao.aberta()&&!g.extracao.podeDespachar());
 chefeFixture(g);
 // Nenhum timer, respawn de extração, nem coleta até E na entrada real.
 passos(g,160);assert(g.extracao.retornando()&&g.extracao.restante==0&&g.ameaca.hp==0&&!g.won);
 g.p=seal;assert(g.action()==Action::None);g.p=west;assert(g.action()==Action::Down);
 assert((g.goal()-west).len()<.001);
 assert(Game::valid(entradaEquipe,0)&&Game::valid(retornoFrente,0));
 assert((entradaEquipe-retornoFrente).len()>2*Game::raioInteracao);
 retornarFrente(g);assert(g.estoque.tentaculos==0&&g.extracao.entregues==0);
 g.fecharExtracao();passos(g,1,usar());assert(g.estoque.tentaculos==0);

 chefeFixture(g);entradaFixture(g);despachar(g);retornarFrente(g);
 assert(g.extracao.confirmados==0&&g.estoque.tentaculos==0);

 chefeFixture(g);
 // Cadáver perto da entrada e corpos distintos; inimigos vivos não viram recursos.
 g.enemies[0].hp=0;g.enemies[0].p={4,5};
 g.enemies[5].hp=0;g.enemies[5].p={9,7};
 g.enemies[1].hp=0;g.enemies[1].p={36,7};
 entradaFixture(g);assert(g.extracao.trocarHabilidade());despachar(g);
 int t=120*120;while(g.extracao.trabalhando()&&t-->0)g.tick(dt,{});
 assert(g.extracao.coletor==ColetorEstado::Morto&&!g.extracao.podeDespachar()&&g.extracao.vida==0);
 assert(g.extracao.corpos[2]==CorpoEstado::Latente);
 const int confirmados=g.extracao.confirmados;
 g.p=entradaEquipe;g.freeze=0;g.tick(dt,usar());
 assert(g.extracao.coletor==ColetorEstado::Morto&&!g.extracao.podeDespachar());
 retornarFrente(g);assert(g.estoque.tentaculos==unsigned(confirmados)&&g.extracao.entregues==confirmados);
 g.fecharExtracao();assert(g.estoque.tentaculos==unsigned(confirmados));
 // Timeout real na fase aberta encerra uma coleta ainda não confirmada.
 Game curto;curto.extracao.config.janela=1.;chefeFixture(curto);entradaFixture(curto);despachar(curto);
 passos(curto,2);assert(curto.won&&curto.extracao.entregues==0&&curto.estoque.tentaculos==0);
 g.start(1);g.enemies[0].hp=0;g.tick(dt,{});assert(!g.extracao.aberta());
 std::cout<<"Retorno sem relógio, entrada/saída distintas, morte sem reentrada e liquidação parcial OK\n";
}
void casosLoot(){
 // Condição não determina raridade; seleção só antes do envio.
 ExtracaoCais x;for(int i=0;i<corposOriginais;++i)x.derrota(i);
 assert(x.condicao[0]==CondicaoCorpo::Preservado&&x.condicao[1]==CondicaoCorpo::Danificado
        &&x.raridade[0]==x.raridade[1]);
 assert(x.condicao[4]==CondicaoCorpo::Danificado&&x.raridade[4]==x.raridade[6]);
 assert(!x.trocarHabilidade());
 x.prepararRetorno();assert(x.elegivel(0)&&!x.elegivel(1)&&!x.elegivel(2));
 assert(x.trocarHabilidade()&&x.elegivel(1)&&x.elegivel(4)&&!x.elegivel(2));
 assert(x.despachar()&&!x.trocarHabilidade());assert(!x.reservar(2));
 for(int id:{0,1,4,6}){
  assert(x.reservar(id));x.chegar();x.coletar(x.config.coleta);
  assert(!x.reservar(id));x.derrota(id);assert(!x.elegivel(id));
 }
 assert(x.eventos.size()==4&&x.quantidade(Raridade::Comum)==2&&x.quantidade(Raridade::Raro)==2);
 EstoqueLocalGuilda saldo;
 assert(saldo.tentaculos==0&&x.fechar(saldo)&&!x.fechar(saldo));
 assert(saldo.tentaculos==4&&saldo.quantidade(Raridade::Comum)==2&&saldo.quantidade(Raridade::Raro)==2);
 // Ameaça real viva/morta: ataque do jogador confirma carcaça só uma vez.
 Game g;chefeFixture(g);entradaFixture(g);
 Input escolha;escolha.trocarColetor=true;g.tick(dt,escolha);
 assert(g.extracao.habilidade==HabilidadeColetor::Experiente);
 despachar(g);g.rotaColetor=RotaColetor::BaixoLeste;
 g.p={6,7};g.ameaca=Guard{{7,7},0,25,40};g.posColetor={6,7};
 g.freeze=g.swing=0;g.tick(dt,atacar());
 assert(g.ameaca.hp<=0&&g.extracao.respawnsRegistrados==1);
 assert(g.extracao.corpos[7]==CorpoEstado::Disponivel&&g.pisoCorpo(7)==0);
 const P pos=g.posCorpo(7);
 const int kills=g.kills;g.strike(g.ameaca,25,{});assert(g.kills==kills&&g.extracao.respawnsRegistrados==1&&(g.posCorpo(7)-pos).len()==0);
 // Desembarcar/despawn não concede ocorrência e nova ameaça ganha novo ID.
 g.ameaca=Guard{east,0,40,40};g.embarcarColetor(east,1,false,RotaColetor::Passarela);
 assert(g.ameaca.hp==0&&g.extracao.respawnsRegistrados==1);
 g.pisoColetor=g.floor=1;g.viagemColetor=0;g.rotaColetor=RotaColetor::Passarela;
 for(int n=0;n<10;++n){
  g.ameaca=Guard{{41,23},1,40,40};g.strike(g.ameaca,40,{});
 }
 assert(g.extracao.respawnsRegistrados==4&&g.extracao.corpos[11]==CorpoEstado::Latente);
 assert(g.extracao.condicao[9]==CondicaoCorpo::Irrecuperavel&&!g.extracao.elegivel(9));
 assert(g.extracao.elegivel(8)&&g.pisoCorpo(8)==1&&g.pisoCorpo(7)==0);
 assert(g.extracao.eventos.empty()&&g.estoque.tentaculos==0);
 ExtracaoCais semOferta;semOferta.config.limiteRespawn=0;semOferta.prepararRetorno();assert(semOferta.despachar());
 assert(semOferta.derrotaRespawn()==-1);
 semOferta.config.limiteRespawn=1000;
 for(int n=0;n<maxCorposRespawn;++n)assert(semOferta.derrotaRespawn()==corposOriginais+n);
 assert(semOferta.derrotaRespawn()==-1&&semOferta.respawnsRegistrados==maxCorposRespawn);
 // Apresentação consome histórico de confirmações, não HP/despawn; continua
 // consultável quando jogador e coletor estão em pisos diferentes.
 assert(g.extracao.reservar(8));g.extracao.chegar();g.extracao.coletar(g.extracao.config.coleta);
 g.floor=2;g.travel=.5;assert(g.extracao.eventos.size()==1&&g.extracao.eventos[0].corpo==8);
 g.extracao.tempoEsgotado(1);assert(g.extracao.eventos.size()==1);
 g.fecharExtracao();g.fecharExtracao();assert(g.estoque.tentaculos==1);
 std::cout<<"Condição/raridade, seleção, ataque real, despawn, limite finito e evento fora do piso OK\n";
}
void rotaNova(int fps,bool H,bool atacarTrajeto=true,bool experiente=false){
 Game g;g.startRoute(H,true);
 const int sub=int(std::ceil(90./fps));const double step=1./(fps*sub);
 bool audit=false,respawn=false,visita1=false,visita2=false,coletou=false;
 int respawns=0,confirmadoAnterior=0,antAmeaca=0;double inicioJanela=0;
 std::array<bool,maxCorpos> coletados{};
 auto frame=[&](Input c){
  for(int k=0;k<sub;k++){
   const P antes=g.posColetor;const int piso=g.pisoColetor;const double viagem=g.viagemColetor;
   g.tick(step,c);c.use=c.roll=c.net=c.pull=c.trocarColetor=false;
   assert(Game::valid(g.p,g.floor));
   if(audit){
    assert((g.posColetor-antes).len()<=g.extracao.config.velocidadeColetor*step+.171);
    if(g.pisoColetor!=piso){
     assert(viagem>0&&g.viagemColetor<=0);
     const P porto=g.posColetor;
     assert((porto-east).len()<.001||(porto-coil).len()<.001||(porto-west).len()<.001);
    }
    if(g.rotaColetor!=RotaColetor::Entrada&&g.viagemColetor<=0)assert(Game::valid(g.posColetor,g.pisoColetor));
    if(g.pisoColetor==1)visita1=true;
    if(g.pisoColetor==2)visita2=true;
    if(g.ameaca.hp>0){respawn=true;assert(g.ameaca.floor==g.pisoColetor);if(antAmeaca<=0)++respawns;}
    antAmeaca=g.ameaca.hp;
    if(g.extracao.confirmados>confirmadoAnterior){
     assert(g.extracao.confirmados==confirmadoAnterior+1&&g.extracao.feedback>0&&g.extracao.ultimo>=0);
     assert(g.extracao.corpos[g.extracao.ultimo]==CorpoEstado::Esgotado);
     assert(g.extracao.eventos.size()==size_t(g.extracao.confirmados));
     const auto& evento=g.extracao.eventos.back();
     assert(evento.corpo==g.extracao.ultimo&&!coletados[evento.corpo]&&evento.quantidade==1);
     assert(evento.raridade==g.extracao.raridade[evento.corpo]&&evento.instante>=0);
     coletados[evento.corpo]=true;
     coletou=true;confirmadoAnterior=g.extracao.confirmados;
    }
   }
  }
  assert(g.hp>0);
 };
 auto go=[&](P target){int t=fps*35;while((g.p-target).len()>.17){
  if(--t==0){std::cerr<<"GO stuck floor="<<g.floor<<" p="<<g.p.x<<","<<g.p.y<<" target="<<target.x<<","<<target.y<<"\n";assert(false);}P next=Game::proximoPasso(g.p,target,g.floor);
  frame({next-g.p,false,atacarTrajeto,false,atacarTrajeto,atacarTrajeto});
 }};
 auto use=[&](Action a){assert(g.action()==a);frame(usar());while(g.travel>0)frame({});};
 // Rota H/A original, até a derrota real do guardião.
 go(west);use(Action::Locked);go({8,7});
 int t=fps*40;
 while(H&&g.enemies[0].hp>0){
  assert(--t);const auto& e=g.enemies[0];const P v=g.p-e.p;Input c=atacar();
  if(g.phase==Phase::Tell&&g.signal()-e.wind>=.25&&g.lineThreat(g.p)){
   P side{-g.lockedFacing.y,g.lockedFacing.x};if(!Game::valid(g.p+side*.6,0))side=side*-1;c.move=side;
  }else if((g.phase==Phase::Approach||g.phase==Phase::Recover)&&v.len()>2.)c.move=v*-1;
  frame(c);
 }
 go({41,7});go(east);use(Action::Up);go({41,23});go({23.5,23});go(coil);use(Action::Take);use(Action::Jump);
 go({7,7});go(west);use(Action::Up);go({8,21});
 for(int n=0;n<fps*7;++n)frame({{},false,true,false,true,true});
 assert(g.extracao.retornando()&&g.enemies.back().hp<=0&&g.extracao.restante==0&&g.ameaca.hp==0);
 go(west);use(Action::Down);go(entradaEquipe);
 assert(g.extracao.retornando()&&g.extracao.restante==0);
 std::array<bool,7> mortos{};int mortosNaEntrada=0;
 for(size_t i=0;i<mortos.size();++i){mortos[i]=g.enemies[i].hp<=0;if(mortos[i])++mortosNaEntrada;}
 if(!atacarTrajeto)assert(mortosNaEntrada<int(mortos.size()));
 if(experiente){Input escolha;escolha.trocarColetor=true;frame(escolha);}
 assert(g.extracao.habilidade==(experiente?HabilidadeColetor::Experiente:HabilidadeColetor::Novato));
 use(Action::Dispatch);audit=true;inicioJanela=g.extracao.restante;
 assert(g.posColetor.x<0);
 int limite=fps*145;
 while(g.extracao.trabalhando()&&limite-->0){
  if(g.travel>0){frame({});continue;}
  Input c;c.attack=atacarTrajeto;P alvo=g.posColetor;bool transporte=false;
  // Acompanhar pelos mesmos elevadores/queda do jogador. Sem mover estado
  // do personagem ou do coletor diretamente.
  if(g.floor!=g.pisoColetor){
   transporte=true;
   alvo=g.floor==2?west:g.floor==1?coil:(g.pisoColetor==1?east:west);
  }else if(g.viagemColetor>0){transporte=true;alvo=g.posColetor;}
  else if(g.rotaColetor==RotaColetor::Entrada){frame({});continue;}
  else if(g.ameaca.hp>0&&g.ameaca.floor==g.floor){
   alvo=g.ameaca.p;c.attack=c.net=c.pull=true;
  }
  if(transporte){
   auto a=g.action();
   if((alvo-g.p).len()<.5&&(a==Action::Up||a==Action::Down||a==Action::Jump))c.use=true;
   else c.move=Game::proximoPasso(g.p,alvo,g.floor)-g.p;
  }else if((alvo-g.p).len()>1.35)c.move=Game::proximoPasso(g.p,alvo,g.floor)-g.p;
  frame(c);
 }
 assert(limite>0&&respawn&&respawns>=2&&visita1&&visita2&&coletou);
 assert(g.rotaColetor==RotaColetor::Fim&&g.extracao.coletor==ColetorEstado::Confirmado);
 for(size_t i=0;i<mortos.size();++i){
  if(mortos[i]){
   const auto c=g.extracao.condicao[i];
   const bool esperado=c==CondicaoCorpo::Preservado||(c==CondicaoCorpo::Danificado&&experiente);
   assert(g.extracao.corpos[i]==(esperado?CorpoEstado::Esgotado:CorpoEstado::Disponivel));
  }
  if(g.enemies[i].hp>0)assert(g.extracao.corpos[i]==CorpoEstado::Latente);
 }
 int total=g.extracao.confirmados;assert(total>=1&&g.estoque.tentaculos==0);
 int vivos=0;for(const auto& e:g.enemies)if(e.hp>0)++vivos;
 if(!atacarTrajeto)assert(vivos>0);
 const double tempoUsado=inicioJanela-g.extracao.restante;
 audit=false;
 // A rota assistida deve chegar ao último piso com o coletor, não auto teleportar.
 if(g.floor==0){go(west);use(Action::Up);}
 assert(g.floor==2);go(seal);use(Action::Close);
 assert(g.won&&g.extracao.entregues==total&&g.estoque.tentaculos==unsigned(total));
  for(auto r:{Raridade::Comum,Raridade::Incomum,Raridade::Raro})assert(g.estoque.quantidade(r)==unsigned(g.extracao.quantidade(r)));
 assert(g.extracao.respawnsRegistrados<=g.extracao.limiteCarcacas());
 const int respawnsRegistrados=g.extracao.respawnsRegistrados;
 g.fecharExtracao();g.tick(step,usar());assert(g.estoque.tentaculos==unsigned(total));
 g.startRoute(H,true);assert(g.estoque.tentaculos==unsigned(total)&&g.extracao.confirmados==0);
 std::cout<<fps<<" FPS "<<(H?"H":"A")<<": chefe -> retorno -> porta -> pisos 0/1/0/2 -> "<<total<<" tentáculos únicos, "<<mortosNaEntrada<<" corpos na entrada, "<<vivos<<" vivos ao fim, "<<respawns<<" respawns, "<<respawnsRegistrados<<" carcaças geradas, "<<(experiente?"experiente":"novato")<<", "<<tempoUsado<<"s de janela usados OK\n";
}
}
int main(){
 casos();casosLoot();for(int fps:{24,60,144})rotaNova(fps,true);rotaNova(60,false);rotaNova(60,true,false);rotaNova(60,true,true,true);
 // Identidade e confirmação de ocorrências distintas; mutações repetidas não duplicam.
 EstoqueLocalGuilda saldo;ExtracaoCais x;x.derrota(0);x.derrota(1);x.derrota(0);x.prepararRetorno();assert(x.trocarHabilidade()&&x.despachar());
 assert(!x.reservar(2)&&x.reservar(0)&&!x.reservar(1));x.chegar();x.coletar(x.config.coleta);
 assert(x.confirmados==1&&x.feedback>0&&!x.reservar(0)&&x.reservar(1));
 x.chegar();x.ferir(x.config.vidaColetor);assert(x.corpos[1]==CorpoEstado::Disponivel&&!x.reservar(1));
 assert(x.fechar(saldo)&&x.entregues==1&&saldo.tentaculos==1&&!x.fechar(saldo));
 x=ExtracaoCais{};x.prepararRetorno();x.derrota(0);x.derrota(1);assert(x.trocarHabilidade()&&x.despachar());
 for(int id:{0,1}){assert(x.reservar(id));x.chegar();x.coletar(x.config.coleta);}
 assert(x.tempoEsgotado(x.config.janela)&&x.fechar(saldo)&&x.entregues==2&&saldo.tentaculos==3);
 std::cout<<"Ocorrência por corpo, feedback real, morte parcial e timeout/retorno idempotentes OK\n";
}
