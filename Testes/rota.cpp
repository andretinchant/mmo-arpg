#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <iostream>
using namespace Porto;
Game g;
void run(Input i={},int frames=1){
 for(int n=0;n<frames;n++){g.tick(1./60,i);assert(g.hp>0);assert(Game::valid(g.p,g.floor));}
}
void go(P dest,bool attack=true){
 int timeout=1600;
 while((dest-g.p).len()>.14){
  assert(--timeout);
  run({dest-g.p,false,attack,false,true,true});
 }
 std::cout<<dest.x<<","<<dest.y<<" floor "<<g.floor<<" hp "<<g.hp<<" kills "<<g.kills<<std::endl;
}
void use(Action a){
 assert(g.action()==a);
 run({{},true});
 while(g.travel>0)run();
}
int main(){
 go(west);use(Action::Locked);assert(!g.floor);
 go({8,7});go({41,7});go(east);use(Action::Up);
 go({41,23});go({23.5,23});go(coil);
 use(Action::Take);assert(g.module);
 use(Action::Jump);assert(g.floor==0);
 go({7,7});go(west);use(Action::Up);
 go({8,21});
 run({{},false,true,false,true,true},370);
 go(seal);use(Action::Close);assert(g.won);
 g=Game();g.p=east;use(Action::Up);use(Action::Down);assert(g.floor==0);
 g=Game();g.p=coil;g.floor=1;g.height=6;run({{},false,true},20);assert(g.enemies[5].hp==60);
 use(Action::Take);use(Action::Jump);assert(g.enemies[5].hp<=0);
 g=Game();g.p={13,7};g.module=true;run({{},false,false,false,true,true});assert(g.enemies[0].hp==5);
 g=Game();g.p={17,7};for(int n=0;n<2000;n++)g.tick(.016,{});assert(g.hp==0);
 std::cout<<"OK"<<std::endl;
}
