#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <iostream>
using namespace Porto;
int main(){
 for(int fps:{24,30,60,90,144,240}){
  int steps=int(std::ceil(90./fps));
  double dt=1./(fps*steps);
  Game g;
  auto frame=[&](Input cmd){
   for(int j=0;j<steps;j++){
    g.tick(dt,cmd); cmd.use=cmd.roll=cmd.net=cmd.pull=false;
    assert(Game::valid(g.p,g.floor));
    assert(g.height>=0 && g.height<=12);
   }
  };
  auto go=[&](P end){
   int timeout=fps*12;
   while((g.p-end).len()>.17){assert(--timeout);frame({end-g.p,false,true,false,true,true});}
   while(g.freeze>0)frame({});
  };
  auto use=[&](){frame({{},true});while(g.travel>0)frame({});assert(g.height==6*g.floor);};
  go({9,7});go({41,7});go(east);use();
  go({41,23});go({23.5,23});go(coil);use();use();
  go({7,7});go(west);use();go({8,21});
  for(int i=0;i<fps*6;i++)frame({{},false,true,false,true,true});
  go(seal);use();assert(g.won);
  g=Game();g.p={17,7};g.enemies[0].wind=.08;g.enemies[0].aim=g.p;
  frame({{-1,0},false,false,true});
  for(int i=0;i<fps/3;i++)frame({});
  assert(g.hp==100 && g.p.x<14.6);
  std::cout<<fps<<" FPS ok\n";
 }
}
