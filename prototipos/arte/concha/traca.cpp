// Traçador de raios pequeno, só para a prova de arte. Sem dependências.
//   traca ocl  triangulos pontos saida           luz do céu que chega a cada ponto
//   traca ver  cena saida largura altura amostras imagem linear em float
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
struct V {float x=0,y=0,z=0;};
static V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V operator*(V a,float k){return {a.x*k,a.y*k,a.z*k};}
static V operator*(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cruz(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V unit(V a){return a*(1/std::sqrt(std::max(1e-20f,dot(a,a))));}
struct Sorte {uint64_t s;float operator()(){s=s*6364136223846793005ull+1442695040888963407ull;uint32_t x=uint32_t(((s>>18)^s)>>27),r=uint32_t(s>>59);x=(x>>r)|(x<<((-r)&31));return float(x>>8)*(1/16777216.f);}};
static void base(V n,V& t,V& b){t=unit(std::abs(n.x)>.5f?cruz(n,{0,1,0}):cruz(n,{1,0,0}));b=cruz(n,t);}
static V cosseno(V n,Sorte& r){V t,b;base(n,t,b);const float a=6.2831853f*r(),q=r(),s=std::sqrt(q);return unit(t*(std::cos(a)*s)+b*(std::sin(a)*s)+n*std::sqrt(1-q));}

struct Tri {V a,e1,e2;};
struct No {V lo,hi;int filho,n;}; // n>0: folha com n triângulos a partir de filho
struct Arvore {
 std::vector<Tri> t;std::vector<int> id;std::vector<No> nos;std::vector<V> c;
 void monta(const std::vector<V>& p){
  const int n=int(p.size()/3);t.resize(n);id.resize(n);c.resize(n);
  for(int i=0;i<n;i++){t[i]={p[i*3],p[i*3+1]-p[i*3],p[i*3+2]-p[i*3]};id[i]=i;c[i]=(p[i*3]+p[i*3+1]+p[i*3+2])*(1/3.f);}
  nos.reserve(n*2+1);nos.push_back({});divide(0,0,n);
 }
 void divide(int k,int a,int b){
  V lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f},cl=lo,ch=hi;
  auto poe=[](V& l,V& h,V p){l={std::min(l.x,p.x),std::min(l.y,p.y),std::min(l.z,p.z)};h={std::max(h.x,p.x),std::max(h.y,p.y),std::max(h.z,p.z)};};
  for(int i=a;i<b;i++){const Tri& q=t[id[i]];poe(lo,hi,q.a);poe(lo,hi,q.a+q.e1);poe(lo,hi,q.a+q.e2);poe(cl,ch,c[id[i]]);}
  nos[k].lo=lo;nos[k].hi=hi;
  if(b-a<=4){nos[k].filho=a;nos[k].n=b-a;return;}
  const V d=ch-cl;const int e=d.x>d.y&&d.x>d.z?0:d.y>d.z?1:2;const int m=(a+b)/2;
  std::nth_element(id.begin()+a,id.begin()+m,id.begin()+b,[&](int i,int j){return (&c[i].x)[e]<(&c[j].x)[e];});
  const int f=int(nos.size());nos.push_back({});nos.push_back({});nos[k].filho=f;nos[k].n=0;divide(f,a,m);divide(f+1,m,b);
 }
 bool raio(V o,V d,float& longe,int& quem,float& u,float& v,bool qualquer=false)const{
  const V i{1/(std::abs(d.x)<1e-9f?1e-9f:d.x),1/(std::abs(d.y)<1e-9f?1e-9f:d.y),1/(std::abs(d.z)<1e-9f?1e-9f:d.z)};
  int pilha[64],n=0;pilha[n++]=0;bool achou=false;
  while(n){
   const No& k=nos[pilha[--n]];
   const V a=(k.lo-o)*i,b=(k.hi-o)*i;
   const float t0=std::max({std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z),0.f}),t1=std::min({std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z),longe});
   if(t0>t1)continue;
   if(!k.n){pilha[n++]=k.filho;pilha[n++]=k.filho+1;continue;}
   for(int j=k.filho;j<k.filho+k.n;j++){
    const Tri& q=t[id[j]];const V p=cruz(d,q.e2);const float det=dot(q.e1,p);if(std::abs(det)<1e-12f)continue;
    const float inv=1/det;const V s=o-q.a;const float x=dot(s,p)*inv;if(x<0||x>1)continue;
    const V w=cruz(s,q.e1);const float y=dot(d,w)*inv;if(y<0||x+y>1)continue;
    const float h=dot(q.e2,w)*inv;if(h<=1e-5f||h>=longe)continue;
    longe=h;quem=id[j];u=x;v=y;achou=true;if(qualquer)return true;
   }
  }
  return achou;
 }
};
template<class T> static std::vector<T> le(const char* f){std::ifstream a(f,std::ios::binary|std::ios::ate);if(!a){std::fprintf(stderr,"nao abriu %s\n",f);std::exit(1);}std::vector<T> v(size_t(a.tellg())/sizeof(T));a.seekg(0);a.read((char*)v.data(),std::streamsize(v.size()*sizeof(T)));return v;}
template<class F> static void todos(int n,F f){std::atomic<int> i{0};std::vector<std::thread> t;for(unsigned k=0;k<std::max(1u,std::thread::hardware_concurrency());k++)t.emplace_back([&]{for(int j;(j=i++)<n;)f(j);});for(auto& x:t)x.join();}

static int oclusao(char** a){
 Arvore arv;arv.monta(le<V>(a[2]));const auto p=le<V>(a[3]);const int n=int(p.size()/2);std::vector<float> r(n);
 const int lote=4096;
 todos((n+lote-1)/lote,[&](int l){for(int i=l*lote;i<std::min(n,(l+1)*lote);i++){
  Sorte s{uint64_t(i)*7919u+13};s();const V q=p[size_t(i)*2],m=p[size_t(i)*2+1];int livres=0;const int N=48;
  for(int k=0;k<N;k++){const V d=cosseno(m,s);float u,v;int w;V o=q+m*.008f;
   if(d.z<0&&o.z/-d.z<.5f)continue; // o chão também tapa
   bool livre=true;
   for(int z=0;z<4;z++){float t=.9f;if(!arv.raio(o,d,t,w,u,v))break;
    // A forma lisa pode ficar um pouco atrás da malha: sair por dentro dela não é estar tapado.
    if(t<.05f&&dot(cruz(arv.t[w].e1,arv.t[w].e2),d)>0){o=o+d*(t+1e-4f);continue;}
    livre=false;break;}
   livres+=livre;}
  r[size_t(i)]=float(livres)/N;}});
 std::ofstream(a[4],std::ios::binary).write((char*)r.data(),std::streamsize(r.size()*4));return 0;
}

struct Canto {V p,n,t;float w,u,v;}; // como no arquivo exportado, já com Z para cima
struct Textura {int l=0,a=0;std::vector<float> d;
 V cor(float u,float v)const{u=std::clamp(u,0.f,1.f)*l-.5f;v=std::clamp(v,0.f,1.f)*a-.5f;const int x=int(std::floor(u)),y=int(std::floor(v));const float f=u-x,g=v-y;
  auto q=[&](int i,int j){i=std::clamp(i,0,l-1);j=std::clamp(j,0,a-1);const float* p=&d[size_t(j*l+i)*3];return V{p[0],p[1],p[2]};};
  return (q(x,y)*(1-f)+q(x+1,y)*f)*(1-g)+(q(x,y+1)*(1-f)+q(x+1,y+1)*f)*g;}};
static int ver(char** a){
 std::ifstream f(a[2],std::ios::binary);auto num=[&]{int x;f.read((char*)&x,4);return x;};
 float cam[14];f.read((char*)cam,sizeof cam);const int nt=num();std::vector<Canto> c(size_t(nt)*3);f.read((char*)c.data(),std::streamsize(c.size()*sizeof(Canto)));std::vector<int> mat(nt);f.read((char*)mat.data(),nt*4);
 Textura tx[4];for(auto& t:tx){t.l=num();t.a=num();t.d.resize(size_t(t.l*t.a)*3);f.read((char*)t.d.data(),std::streamsize(t.d.size()*4));}
 std::vector<V> p;for(auto& q:c)p.push_back(q.p);Arvore arv;arv.monta(p);
 const int L=std::atoi(a[4]),H=std::atoi(a[5]),N=std::atoi(a[6]);std::vector<V> img(size_t(L*H));
 const V olho{cam[0],cam[1],cam[2]},alvo{cam[3],cam[4],cam[5]};const float aberto=std::tan(cam[6]*.5f*3.14159265f/180),chao=cam[7],forca=cam[8],estudio=cam[9];
 const V fr=unit(alvo-olho),di=unit(cruz(fr,{0,0,1})),ci=cruz(di,fr);
 const V sol=unit({cam[10],cam[11],cam[12]});
 auto ceu=[&](V d){const float h=std::max(0.f,d.z);if(estudio>0)return V{.50f,.49f,.47f}*(.35f+.9f*h);
  V r=V{.030f,.055f,.070f}*(.5f+1.1f*h);
  r=r+V{1.f,.52f,.18f}*(1.6f*std::pow(std::max(0.f,dot(d,unit({-.9f,-.2f,.25f}))),24.f)); // luminárias da rua
  r=r+V{.15f,.75f,.85f}*(1.1f*std::pow(std::max(0.f,dot(d,unit({.8f,.7f,.35f}))),18.f));return r;};
 const V luz=estudio>0?V{1.25f,1.15f,1.02f}:V{.92f,.84f,.74f};
 todos(H,[&](int y){for(int x=0;x<L;x++){
  V soma{};Sorte s{uint64_t(y)*L+x+1};s();s();
  for(int k=0;k<N;k++){
   V o=olho,d=unit(fr+di*((2*(x+s())/L-1)*aberto)+ci*((1-2*(y+s())/H)*aberto*H/L)),tp{1,1,1},r{};bool duro=true;
   for(int b=0;b<5;b++){
    float t=1e9f,u=0,v=0;int q=-1;const bool bateu=arv.raio(o,d,t,q,u,v);const float tc=d.z<-1e-6f?-o.z/d.z:1e9f;
    V P,Ng,Ns,cor,emi{};float asp;
    if(chao>0&&tc>1e-4f&&(!bateu||tc<t)){
     P=o+d*tc;Ng=Ns={0,0,1};const float m=.5f+.5f*std::sin(P.x*3.1f+1.3f*std::sin(P.y*2.3f));
     if(estudio>0){cor={.44f,.39f,.34f};asp=.9f;}else{cor=V{.030f,.034f,.038f}*(.8f+.4f*m);asp=.16f+.30f*m;
      const float gx=P.x*7+std::sin(P.y*19)*.3f,gy=P.y*7+std::sin(P.x*17)*.3f;Ns=unit({.012f*std::sin(gx*3),.012f*std::sin(gy*3.7f),1});}
    }else if(bateu){
     const Canto *w=&c[size_t(q)*3];const float z=1-u-v;auto mix=[&](V A,V B,V C){return A*z+B*u+C*v;};P=o+d*t;
     Ng=unit(cruz(w[1].p-w[0].p,w[2].p-w[0].p));V n=unit(mix(w[0].n,w[1].n,w[2].n));const V T=unit(mix(w[0].t,w[1].t,w[2].t)-n*dot(mix(w[0].t,w[1].t,w[2].t),n)),B=cruz(n,T)*w[0].w;
     const float U=w[0].u*z+w[1].u*u+w[2].u*v,W=w[0].v*z+w[1].v*u+w[2].v*v;
     const V e=tx[2].cor(U,W)*2+V{-1,-1,-1};Ns=unit(T*e.x+B*e.y+n*e.z);if(dot(Ng,d)>0)Ng=Ng*-1;if(dot(Ns,Ng)<.05f)Ns=unit(Ns+Ng*(.08f-dot(Ns,Ng)));
     cor=tx[0].cor(U,W);asp=tx[1].cor(U,W).y;if(mat[q]==1)emi=tx[3].cor(U,W)*forca;
    }else{const V e=ceu(d);r=r+tp*(duro?e:e);break;}
    r=r+tp*emi;
    const V O=P+Ng*2e-4f;const float al=std::max(.02f,asp*asp);const V vi=d*-1;const float nv=std::max(.02f,dot(Ns,vi));
    auto brdf=[&](V l){const float nl=dot(Ns,l);if(nl<=0||dot(Ng,l)<=0)return V{};const V h=unit(l+vi);const float nh=std::max(0.f,dot(Ns,h)),vh=std::max(0.f,dot(vi,h)),q2=nh*nh*(al*al-1)+1,D=al*al/(3.14159265f*q2*q2),kk=al*.5f,G=1/((nl*(1-kk)+kk)*(nv*(1-kk)+kk)*4),F=.04f+.96f*std::pow(1-vh,5.f);
     return (cor*((1-F)/3.14159265f)+V{1,1,1}*(D*G*F))*nl;};
    {const V l=unit(sol+V{s()-.5f,s()-.5f,s()-.5f}*.10f);float tt=1e9f,uu,vv;int qq;const V f2=brdf(l);if(dot(f2,f2)>0&&!arv.raio(O,l,tt,qq,uu,vv,true)){V g=tp*f2*luz*3.14159265f*.55f;const float m=std::max({g.x,g.y,g.z});if(m>6)g=g*(6/m);r=r+g;}}
    const float F=.04f+.96f*std::pow(1-nv,5.f),pe=std::clamp(F*2+.15f*(1-asp),.08f,.85f);V l;
    if(s()<pe){V tt,bb;base(Ns,tt,bb);const float u1=s(),u2=6.2831853f*s(),ct=std::sqrt((1-u1)/(1+(al*al-1)*u1)),st=std::sqrt(std::max(0.f,1-ct*ct));const V h=unit(tt*(std::cos(u2)*st)+bb*(std::sin(u2)*st)+Ns*ct);l=h*(2*dot(vi,h))-vi;if(dot(l,Ng)<=0)break;const float fr2=.04f+.96f*std::pow(1-std::max(0.f,dot(vi,h)),5.f);tp=tp*(fr2/pe);duro=asp<.3f;}
    else{l=cosseno(Ns,s);if(dot(l,Ng)<=0)break;tp=tp*cor*((1-F)/(1-pe));duro=false;}
    o=O;d=unit(l);
    if(b>1){const float m=std::min(.95f,std::max({tp.x,tp.y,tp.z}));if(s()>m)break;tp=tp*(1/m);}
   }
   const float m=std::max({r.x,r.y,r.z});if(!(m<1e9f))r={};else if(m>12)r=r*(12/m);soma=soma+r;
  }
  img[size_t(y*L+x)]=soma*(1.f/N);}});
 std::ofstream(a[3],std::ios::binary).write((char*)img.data(),std::streamsize(img.size()*sizeof(V)));return 0;
}
int main(int n,char** a){
 if(n==5&&!std::strcmp(a[1],"ocl"))return oclusao(a);
 if(n==7&&!std::strcmp(a[1],"ver"))return ver(a);
 std::fputs("uso: traca ocl|ver ...\n",stderr);return 1;
}
