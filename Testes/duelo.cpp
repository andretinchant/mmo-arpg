#include "../Source/CaisAmbar/Porto.h"
#include <cassert>
#include <iostream>
using namespace Porto;
int main(){
 for(int fps:{24,30,60,90,144,240})for(int tier:{1,2,3}){
  for(bool smart:{false,true}){
   Game g;g.start(tier);
   int steps=int(std::ceil(90./fps));
   for(int i=0;i<fps*60&&!g.won&&g.hp>0;i++){
    Input cmd;cmd.attack=true;
    auto &e=g.enemies[0];
    if(smart){
     if(e.wind>0 && g.signal()-e.wind>.23){
      if(g.sweep && (g.p-e.p).len()<3.7)cmd.move=(g.p-e.p).unit();
      if(!g.sweep && (g.p-e.aim).len()<1.9)cmd.move={e.aim.x<8?1.:-1.,0};
     }else if(g.opening>0&&(g.p-e.p).len()>2.0)cmd.move=e.p-g.p;
    }
    for(int j=0;j<steps;j++)g.tick(1./(fps*steps),cmd);
   }
   if(smart)std::cout<<fps<<" tier "<<tier<<" t="<<g.timer<<" HP="<<g.hp<<" avoided="<<g.avoided<<std::endl;
   assert(smart?(g.won&&g.hp==100&&g.avoided==4):(g.hp==0&&g.blocks>0&&!g.won));
   g.start(0);assert(g.floor==0&&g.tier==0&&g.hp==100);
  }
 }
}
