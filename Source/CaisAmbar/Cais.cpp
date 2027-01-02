#include "Cais.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "InputCoreTypes.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,CaisAmbar,"CaisAmbar");
namespace {
FVector Loc(Porto::P P,double H=0){return FVector(P.y*100,P.x*100,H*100);}
FLinearColor Tint(const TCHAR* Code){return FLinearColor::FromSRGBColor(FColor::FromHex(FString(Code)));}
constexpr auto Steel=TEXT("36475B"), Dark=TEXT("172336"),Gold=TEXT("FFAB38"),Mint=TEXT("45FFE4"),Ivory=TEXT("FFE3B8"),Red=TEXT("F3442C");
// Raridade de teste: cor + texto; nenhuma destas cores é condição da carcaça.
FLinearColor CorRaridade(Porto::Raridade R){
 switch(R){
 case Porto::Raridade::Comum:return Tint(TEXT("D3DDE7"));
 case Porto::Raridade::Incomum:return Tint(TEXT("77E59B"));
 case Porto::Raridade::Raro:return Tint(TEXT("71AFFF"));
 }
 return Tint(TEXT("D3DDE7"));
}
const TCHAR* NomeRaridade(Porto::Raridade R){
 switch(R){
 case Porto::Raridade::Comum:return TEXT("COMUM");
 case Porto::Raridade::Incomum:return TEXT("INCOMUM");
 case Porto::Raridade::Raro:return TEXT("RARO");
 }
 return TEXT("TESTE");
}
const TCHAR* NomeMaterial(Porto::MaterialExtraido M){
 switch(M){case Porto::MaterialExtraido::TentaculoPolvo:return TEXT("Tentáculo de polvo");}
 return TEXT("Recurso de teste");
}
const TCHAR* NomeCondicao(Porto::CondicaoCorpo C){
 switch(C){
 case Porto::CondicaoCorpo::Preservado:return TEXT("PRESERVADO");
 case Porto::CondicaoCorpo::Danificado:return TEXT("DANIFICADO");
 case Porto::CondicaoCorpo::Irrecuperavel:return TEXT("IRRECUPERÁVEL");
 }
 return TEXT("CARCAÇA");
}
const TCHAR* NomeHabilidade(Porto::HabilidadeColetor H){
 return H==Porto::HabilidadeColetor::Experiente?TEXT("EXPERIENTE"):TEXT("NOVATO");
}
}
ACaisMode::ACaisMode(){DefaultPawnClass=ACaisPawn::StaticClass();HUDClass=ACaisHUD::StaticClass();}
ACaisPawn::ACaisPawn(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
 Cam=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
 Cam->SetupAttachment(RootComponent);
 Cam->SetFieldOfView(36);
 Cam->SetRelativeRotation(FRotator(-56,0,0));
 Cam->PostProcessSettings.bOverride_VignetteIntensity=true;
 Cam->PostProcessSettings.VignetteIntensity=.38f;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 Shapes.Add(Cube.Object);Shapes.Add(Sphere.Object);Shapes.Add(Cylinder.Object);
 // The UE5.9 cube mesh may use WorldGridMaterial, not the tintable basic material.
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Tintable(
  TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 PaletteBase=Tintable.Object;
}
USceneComponent* ACaisPawn::Group(USceneComponent* Parent){
 auto* N=NewObject<USceneComponent>(this);
 N->SetupAttachment(Parent);N->RegisterComponent();return N;
}
UStaticMeshComponent* ACaisPawn::Part(USceneComponent* Parent,int Kind,FVector Position,FVector Size,const TCHAR* Hex,FRotator Rot){
 auto* C=NewObject<UStaticMeshComponent>(this);
 C->SetupAttachment(Parent);C->SetStaticMesh(Shapes[Kind]);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 C->SetCanEverAffectNavigation(false);
 C->SetRelativeLocationAndRotation(Position,Rot);C->SetRelativeScale3D(Size/100.);
 FString Key(Hex);
 if(PaletteReady&&!Paint.Contains(Key)){
  // Cache null on failure too, to report once per swatch instead of flooding the log.
  Paint.Add(Key,TObjectPtr<UMaterialInterface>{});
  if(auto* Mat=UMaterialInstanceDynamic::Create(PaletteBase.Get(),this)){
   const FLinearColor Requested=Tint(Hex);
   int32 ParameterIndex=INDEX_NONE;
   const bool Set=Mat->InitializeVectorParameterAndGetIndex(TEXT("Color"),Requested,ParameterIndex);
   const FLinearColor Actual=Mat->K2_GetVectorParameterValue(TEXT("Color"));
   if(Set&&Actual.Equals(Requested)){
    Paint[Key]=Mat;
    UE_LOG(LogTemp,Display,TEXT("CaisPalette swatch #%s Color=%s"),*Key,*Actual.ToString());
   }else{
    UE_LOG(LogTemp,Error,TEXT("CaisPalette swatch #%s failed: requested=%s actual=%s"),
     *Key,*Requested.ToString(),*Actual.ToString());
   }
  }else{UE_LOG(LogTemp,Error,TEXT("CaisPalette swatch #%s MID creation failed"),*Key);}
 }
 if(const auto* Mat=Paint.Find(Key);Mat&&Mat->Get()){
  C->SetMaterial(0,Mat->Get());
  if(C->GetMaterial(0)==Mat->Get())++PaletteApplied;
  else ++PaletteDefaulted;
 }else ++PaletteDefaulted;
 C->RegisterComponent();return C;
}
void ACaisPawn::BeginPlay(){
 Super::BeginPlay();
 if(PaletteBase){
  TArray<FMaterialParameterInfo> Params;TArray<FGuid> Ids;
  PaletteBase->GetAllVectorParameterInfo(Params,Ids);
  PaletteReady=Params.ContainsByPredicate([](const FMaterialParameterInfo& P){return P.Name==FName(TEXT("Color"));});
 }
 if(PaletteReady){UE_LOG(LogTemp,Display,TEXT("CaisPalette parent=%s vector Color verified"),*PaletteBase->GetPathName());}
 else{UE_LOG(LogTemp,Error,TEXT("CaisPalette tintable parent or vector Color missing; geometry will use default material"));}
 SetActorLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
 auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
 auto* Key=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
 Key->SetMobility(EComponentMobility::Movable);Key->SetIntensity(5.f);
 Key->SetLightColor(FLinearColor(1.f,.85f,.68f));Sun->SetActorRotation(FRotator(-48,-42,0));
 auto* Fill=GetWorld()->SpawnActor<ADirectionalLight>();
 auto* Rim=CastChecked<UDirectionalLightComponent>(Fill->GetLightComponent());
 Rim->SetMobility(EComponentMobility::Movable);Rim->SetCastShadows(false);
 Rim->SetIntensity(2.8f);Rim->SetLightColor(FLinearColor(.42f,.78f,1.f));Fill->SetActorRotation(FRotator(-32,145,0));
 BuildPort();BuildCast();Refresh(0);
 if(PaletteDefaulted==0){UE_LOG(LogTemp,Display,TEXT("CaisPalette applied=%d defaulted=%d swatches=%d"),PaletteApplied,PaletteDefaulted,Paint.Num());}
 else{UE_LOG(LogTemp,Error,TEXT("CaisPalette applied=%d defaulted=%d swatches=%d; check material setup"),PaletteApplied,PaletteDefaulted,Paint.Num());}
}
void ACaisPawn::BuildPort(){
 using namespace Porto;
 auto* Root=GetRootComponent();
 for(int I=0;I<3;++I){Levels[I]=Group(Root);Levels[I]->SetRelativeLocation(FVector(0,0,I*600));}
 Part(Root,0,{1400,2400,-235},{18000,18000,100},TEXT("0E4354"));
 FRandomStream Rng(2061);
 for(int I=0;I<340;I++)Part(Root,0,{Rng.FRandRange(-1000,4400),Rng.FRandRange(-1700,6500),-184},{6,Rng.FRandRange(35,215),2},I%5?TEXT("166074"):TEXT("39969D"));
 for(auto A:decks){
  auto* N=Levels[A.floor];
  double W=(A.r-A.l)*100,D=(A.t-A.b)*100;
  auto Mid=Loc(A.center());
  Part(N,0,Mid-FVector(0,0,46),{D,W,84},Dark);
  for(double X=A.l;X<A.r;X+=2)for(double Y=A.b;Y<A.t;Y+=2){
   double DX=FMath::Min(2.,A.r-X),DY=FMath::Min(2.,A.t-Y);
   Part(N,0,Loc({X+DX/2,Y+DY/2},-.05),{DY*100-2,DX*100-2,10},
    A.floor==2?TEXT("927E74"):(Rng.RandRange(0,3)?TEXT("52667B"):TEXT("485C70")));
  }
  for(int S:{-1,1}){
   Part(N,0,Mid+FVector(S*(D/2-10),0,1),{10,W,2},A.floor==1?Gold:Mint);
   Part(N,0,Mid+FVector(0,S*(W/2-10),1),{D,10,2},A.floor==1?Gold:Mint);
   for(int T:{-1,1}){
    FVector V=Mid+FVector(S*(D/2-32),T*(W/2-32),0);
    Part(N,2,V-FVector(0,0,115+A.floor*300),{52,52,230.+A.floor*600},Steel);
    Part(N,2,V+FVector(0,0,26),{26,26,52},Dark);
    Part(N,2,V+FVector(0,0,57),{20,20,15},Gold);
   }
  }
 }
 for(int I=0;I<2;I++){
  auto P=I?west:east;
  auto* L=Lifts[I]=Group(Root);L->SetRelativeLocation(Loc(P));
  Part(L,2,{0,0,3},{265,265,5},Gold);
  Part(L,2,{0,0,7},{230,230,5},Dark);
  for(int S:{-1,1}){
   Part(L,0,{0,S*90.,11},{135,10,4},Mint);
   Part(Root,0,Loc(P)+FVector(0,S*153.,I?610:310),{28,24,I?1220.:620.},Steel);
   Part(Root,0,Loc(P)+FVector(-15,S*153.,I?610:310),{4,10,I?1220.:620.},Gold);
   Part(L,0,{0,S*22.,11},{65,12,4},Gold,FRotator(0,S*45.,0));
  }
 }
 for(int I=0;I<15;I++){
  Part(Levels[0],0,Loc({14.6+1.3*I,7},.02),{12,67,3},Ivory);
 }
 // Bonde e sentinelas do fronte.
 auto* Low=Levels[0];
 Part(Low,0,{460,-180,70},{1200,285,320},Ivory);
 Part(Low,0,{460,-180,238},{1150,260,28},Red);
 for(int I=0;I<9;I++)Part(Low,0,{I*125.,-180,140},{104,294,108},TEXT("17526A"));
 for(int S:{-1,1}){
  auto* Bot=Group(Low);Bot->SetRelativeLocation(Loc({12,7+S*3.7}));
  for(int J:{-1,1})Part(Bot,0,{J*45.,0,55},{48,65,110},Steel);
  Part(Bot,0,{0,0,144},{162,100,88},Ivory);Part(Bot,0,{0,52,150},{116,12,22},Mint);
 }
 for(int I=0;I<7;I++){
  auto* Box=Group(Low);Box->SetRelativeLocation(Loc({35.+I*2,-1.8}));
  Part(Box,0,{0,0,60},{300,188,270},I%2?Red:Steel);
  for(int B=0;B<6;B++)Part(Box,0,{B*48.-117,0,197},{9,181,6},Dark);
 }
 auto* Crane=Group(Low);Crane->SetRelativeLocation(Loc({49,10}));
 Part(Crane,0,{0,0,422},{80,80,960},Gold);Part(Crane,0,{0,-310,900},{69,910,65},Gold);
 Part(Crane,0,{0,-695,795},{10,10,210},Dark);
 Part(Crane,0,{0,-695,700},{70,95,40},Gold);
 // Casas calcificadas e entrada da eclusa.
 for(int I=0;I<12;++I){
  auto* House=Group(Root);House->SetRelativeLocation(Loc({I*4.6-3,31.+I%3},-2));
  double H=I<5?17.:8.;
  Part(House,2,{0,0,H*50},{495,490,H*100},TEXT("566680"));
  for(int J=0;J<4;J++){
   Part(House,1,{0,0,H*100+J*51},{640.-J*90,570.-J*65,117},J%2?Ivory:TEXT("DCAA89"));
   Part(House,1,{-237.,J*86.-126,H*100-92},{45,54,96},Gold);
  }
 }
 auto* Top=Levels[2];
 for(int S:{-1,1})for(int I=0;I<6;I++)
  Part(Top,1,Loc({8+S*(3.-I*.36),27},.4+I*.83),{138,126,210},Ivory,FRotator(0,0,S*25.));
 Part(Top,2,Loc(seal,.035),{350,350,6},Mint);Part(Top,2,Loc(seal,.075),{310,310,5},Dark);
 Core=Group(Levels[1]);Core->SetRelativeLocation(Loc(coil));
 for(int I=0;I<4;I++)Part(Core,2,{0,0,40.+I*34},{95,95,21},I%2?Mint:Gold);
 Diamond=Group(Root);Part(Diamond,0,{0,0,0},{38,38,38},Gold,FRotator(45,45,0));
}
void ACaisPawn::BuildCast(){
 using namespace Porto;
 auto* Root=GetRootComponent();
 G.extracaoHabilitada=true; // percurso real, sem modo de laboratório adicional
 Hero=Group(Root);
 for(int S:{-1,1}){
  Part(Hero,0,{4,S*21.,29},{49,32,58},Dark);
  Part(Hero,1,{0,S*41.,105},{61,43,57},Steel);
 }
 Part(Hero,0,{0,0,88},{64,69,81},TEXT("D08C28"));
 Part(Hero,1,{1,0,150},{73,76,76},Gold);
 Part(Hero,0,{32,0,148},{22,65,26},Dark);
 Part(Hero,0,{45,0,149},{5,47,9},Mint);
 Part(Hero,0,{-42,0,99},{33,64,83},Red);
 Part(Hero,0,{-60,0,110},{7,48,12},Ivory);
 Hammer=Group(Hero);Hammer->SetRelativeLocation({18,21,100});
 Part(Hammer,2,{62,0,0},{13,13,137},Ivory,FRotator(90,0,0));
 Part(Hammer,0,{131,0,0},{58,97,63},Steel);Part(Hammer,0,{133,0,0},{19,102,68},Gold);
 Drone=Group(Root);
 Part(Drone,1,{0,0,0},{48,76,38},Mint);
 for(int S:{-1,1})Part(Drone,2,{0,S*48.,0},{49,49,12},Dark);
 Pulse=Group(Root);
 for(int I=0;I<24;I++){
  double A=I*UE_DOUBLE_PI/12;
  Part(Pulse,0,{100*std::cos(A),100*std::sin(A),0},{5,22,8},Mint,FRotator(0,15.*I,0));
 }
 // Marcadores dos ensaios G/H: linha (largura física), guarda e cansaço.
 LineCue=Group(Root);
 // Coordenadas locais: +X = frente; dimensões unitárias escaladas em Refresh.
 Part(LineCue,0,{50,49,0},{100,2,5},Red);
 Part(LineCue,0,{50,-49,0},{100,2,5},Red);
 Part(LineCue,0,{98,0,0},{4,100,5},Red);
 for(int J=1;J<5;J++)Part(LineCue,0,{20.*J,0,0},{3,100,4},Red);
 ImpactCue=Group(Root);
 for(int J=0;J<8;J++)Part(ImpactCue,1,{6.25+12.5*J,0,0},{14,42.-4*J,20.-1.5*J},TEXT("DD6941"));
 GuardCue=Group(Root);
 RecoveryCue=Group(Root);
 // Mesmos centro/raio do predicado de recorte. Segmentos de arco no piso caminhável.
 LimitCue=Group(Root);
 constexpr int Pieces=120;
 for(int J=0;J<Pieces;++J){
  const double A=J*2.*UE_DOUBLE_PI/Pieces,B=(J+1)*2.*UE_DOUBLE_PI/Pieces;
  const P Apos=routeGuardOrigin+P{std::cos(A),std::sin(A)}*routeGuardLeash;
  const P Bpos=routeGuardOrigin+P{std::cos(B),std::sin(B)}*routeGuardLeash;
  const P Mid=(Apos+Bpos)*.5,D=Bpos-Apos;
  if(Game::valid(Mid,0))Part(LimitCue,0,Loc(Mid,.10),{D.len()*100.,7,4},Mint,
      FRotator(0,FMath::RadiansToDegrees(std::atan2(D.x,D.y)),0));
 }
 for(int J=0;J<12;J++){
  const double A=J*UE_DOUBLE_PI/6;
  const FVector Pnt{115*std::cos(A),115*std::sin(A),0};
  Part(GuardCue,0,Pnt,{14,48,7},Gold,FRotator(0,30.*J,0));
  Part(RecoveryCue,0,Pnt,{7,32,5},Mint,FRotator(0,30.*J,0));
 }
 for(int I=0;I<7;++I){
  bool Big=G.enemies[I].boss();
  auto* N=Foes[I]=Group(Root);
  N->SetRelativeScale3D(FVector(Big?1.8:1.));
  Part(N,1,{0,0,84},{115,108,133},TEXT("B34732"));
  for(int J=0;J<8;J++){
   auto* Arm=Group(N);Arm->SetRelativeRotation(FRotator(0,45.*J,0));
   Part(Arm,1,{50,0,30},{97,30,36},TEXT("DD6941"),FRotator(-23,0,0));
   Part(Arm,1,{90,0,17},{37,23,20},Ivory);
   Part(Arm,1,{39,0,86},{57,43,38},Ivory,FRotator(-30,0,0));
  }
  for(int S:{-1,1}){
   Part(N,1,{43,S*23.,116},{22,29,23},Gold);
   Part(N,1,{53,S*23.,116},{8,22,8},Dark);
  }
  if(Big)for(int J=0;J<3;++J)Part(N,2,{-15,0,142.+J*14},{112.-J*22,112.-J*22,21},Ivory);
  Nets[I]=Group(N);
  for(int J=0;J<6;J++)Part(Nets[I],0,{0,0,105},{174,6,7},Mint,FRotator(0,J*30.,0));
  Warnings[I]=Group(Root);
  for(int J=0;J<20;J++){
   double A=J*UE_DOUBLE_PI/10,Radius=Big?280.:155.;
   Part(Warnings[I],0,{Radius*std::cos(A),Radius*std::sin(A),0},{15,Radius*.27,6},Red,FRotator(0,18.*J,0));
  }
 }
 // Coletor e respawn de teste legíveis com as mesmas formas existentes;
 // identidade visual provisória, não modelagem/asset artístico novo.
 // Porta do fronte: folhas deslizantes de prova, sem colisão nova.
 auto* Porta=Group(Root);Porta->SetRelativeLocation(Loc({.35,5}));
 for(int S:{-1,1})Part(Porta,0,{S*113.,0,114},{29,56,228},Steel);
 Part(Porta,0,{0,0,231},{258,58,25},Gold);
 PortaEsq=Group(Porta);PortaDir=Group(Porta);
 Part(PortaEsq,0,{0,0,105},{105,20,205},Dark);
 Part(PortaDir,0,{0,0,105},{105,20,205},Dark);
 Part(PortaEsq,0,{0,-12,112},{90,5,14},Mint);
 Part(PortaDir,0,{0,-12,112},{90,5,14},Mint);
 Coletor=Group(Root);
 Part(Coletor,2,{0,0,62},{62,55,84},Ivory);
 Part(Coletor,1,{0,0,134},{53,53,53},Mint);
 Part(Coletor,0,{0,0,101},{66,62,16},Steel);
 for(int J:{-1,1})Part(Coletor,0,{0,J*17.,22},{32,27,44},Dark);
 DespachoCue=Group(Root);
 for(int J=0;J<20;J++){
  const double A=J*UE_DOUBLE_PI/10.;
  Part(DespachoCue,0,{82*std::cos(A),82*std::sin(A),0},{9,26,5},Mint,FRotator(0,18.*J,0));
 }
 Ameaca=Group(Root);Ameaca->SetRelativeScale3D(FVector(.68));
 Part(Ameaca,1,{0,0,84},{115,108,133},TEXT("B34732"));
 for(int J=0;J<8;J++){
  auto* Arm=Group(Ameaca);Arm->SetRelativeRotation(FRotator(0,45.*J,0));
  Part(Arm,1,{50,0,30},{97,30,36},TEXT("DD6941"),FRotator(-23,0,0));
  Part(Arm,1,{90,0,17},{37,23,20},Ivory);
 }
 // Slots visuais fixos, reutilizados só no reset da incursão; uma ameaça removida
 // ao embarcar não tem slot confirmado e não deixa um corpo fictício.
 for(int I=0;I<maxCorposRespawn;++I){
  auto* N=Group(Root);RestosRespawn.Add(N);
  Part(N,1,{0,0,84},{115,108,133},TEXT("B34732"));
  for(int J=0;J<8;J++){
   auto* Arm=Group(N);Arm->SetRelativeRotation(FRotator(0,45.*J,0));
   Part(Arm,1,{50,0,30},{97,30,36},TEXT("DD6941"),FRotator(-23,0,0));
   Part(Arm,1,{90,0,17},{37,23,20},Ivory);
  }
  N->SetRelativeScale3D(FVector(.68,.68,.17));
  N->SetVisibility(false,true);
 }
 AmeacaCue=Group(Root);
 for(int J=0;J<20;J++){
  const double A=J*UE_DOUBLE_PI/10.;
  Part(AmeacaCue,0,{155*std::cos(A),155*std::sin(A),0},{15,41,6},Red,FRotator(0,18.*J,0));
 }
}
void ACaisPawn::Refresh(float Dt){
 using namespace Porto;
 FVector V=Loc(G.p,G.height+.12);
 Hero->SetRelativeLocation(V);
 Hero->SetRelativeRotation(FRotator(G.dash>0?-32:0,FMath::RadiansToDegrees(std::atan2(G.dir.x,G.dir.y)),G.hurt*64));
 Hammer->SetRelativeRotation(FRotator(0,G.swing>0?90-G.swing*465:40,0));
 Drone->SetRelativeLocation(V+FVector(-68,-95,156+std::sin(Clock*4.)*17));

 Diamond->SetVisibility(!G.tier,true);
 Diamond->SetRelativeLocation(Loc(G.goal(),G.floor*6+2.2+std::sin(Clock*4.)*.26));
 Diamond->SetRelativeRotation(FRotator(0,Clock*85,0));
 Pulse->SetRelativeLocation(V+FVector(0,0,13));Pulse->SetVisibility(G.wave>0,true);
 Pulse->SetRelativeScale3D(FVector(.5+(.45-G.wave)*10));
 for(int I=0;I<2;I++){
  int F=I?2:1;
  double H=G.floor==F?6.*F:0.;
  if(G.travel>0&&!G.drop&&(G.dest==F||G.floor==F))H=G.height;
  else if(G.viagemColetor>0&&!G.quedaColetor&&(G.destColetor==F||G.pisoColetor==F))H=G.alturaColetor;
  Lifts[I]->SetRelativeLocation(Loc(I?west:east,H));
 }
 bool Show1=G.height>4.7||G.p.y<2.||G.p.x<16.;
 bool Show2=G.height>10.8||G.p.x>18.;
 if(Levels[1]->IsVisible()!=Show1)Levels[1]->SetVisibility(Show1,true);
 if(Levels[2]->IsVisible()!=Show2)Levels[2]->SetVisibility(Show2,true);
 Core->SetVisibility(Show1&&!G.module,true);
 for(int I=0;I<7;++I){
  auto& E=G.enemies[I];
  bool Visible=E.floor==0||(E.floor==1?Show1:Show2);
  const bool Corpo=!G.tier&&E.hp<=0;
  Foes[I]->SetVisibility((E.hp>0||Corpo)&&Visible,true);
  const double Escala=E.boss()?1.8:1.;
  // Corpos permanecem no ponto de derrota, achatados e sem colisão (Part).
  Foes[I]->SetRelativeScale3D(FVector(Escala,Escala,Corpo?Escala*.25:Escala));
  Foes[I]->SetRelativeLocation(Loc(E.p,E.floor*6+.06+(Corpo?0.:E.hit)));
  auto Vect=G.p-E.p;
  const bool Locked=I==0&&(G.lineWarning()||(G.guardEncounter()&&G.lineImpact>0));
  if(Locked)Vect=G.lockedFacing;
  const double Tilt=I==0&&G.guardEncounter()&&G.phase==Phase::Recover?-20.:E.hit*180;
  Foes[I]->SetRelativeRotation(Corpo?FRotator::ZeroRotator:FRotator(Tilt,FMath::RadiansToDegrees(std::atan2(Vect.x,Vect.y)),E.wind*23));
  Nets[I]->SetVisibility(E.hp>0&&Visible&&E.net>0,true);
  Warnings[I]->SetRelativeScale3D(FVector(G.tier?G.radius()/1.55:1.));
  Warnings[I]->SetVisibility(E.hp>0&&E.wind>0&&G.floor==E.floor&&!(I==0&&G.lineWarning()),true);
  Warnings[I]->SetRelativeLocation(Loc(E.aim,E.floor*6+.17));
 }
 const bool Aberta=G.extracao.aberta(),Retornando=G.extracao.retornando();
 const bool PortaAberta=Aberta||(G.extracao.fase==FaseExtracao::Fechada&&G.extracao.coletor!=ColetorEstado::Disponivel);
 PortaEsq->SetVisibility(!G.tier,true);PortaDir->SetVisibility(!G.tier,true);
 PortaEsq->SetRelativeLocation({PortaAberta?-164.:-52.,0,0});
 PortaDir->SetRelativeLocation({PortaAberta?164.:52.,0,0});
 const bool ColetorPresente=Retornando||(Aberta&&G.extracao.coletor!=ColetorEstado::Morto);
 const bool PisoColetorVisivel=G.pisoColetor==0||(G.pisoColetor==1?Show1:Show2)||G.viagemColetor>0;
 Coletor->SetVisibility(ColetorPresente&&PisoColetorVisivel,true);
 Coletor->SetRelativeLocation(Loc(G.posColetor,G.alturaColetor+.08));
 DespachoCue->SetVisibility(Retornando,true);
 DespachoCue->SetRelativeLocation(Loc(entradaEquipe,.08));
 const bool PisoAmeacaVisivel=G.ameaca.floor==0||(G.ameaca.floor==1?Show1:Show2);
 Ameaca->SetVisibility(Aberta&&PisoAmeacaVisivel&&G.ameaca.hp>0,true);
 Ameaca->SetRelativeLocation(Loc(G.ameaca.p,G.ameaca.floor*6+.06+G.ameaca.hit));
 const auto MiraColetor=G.posColetor-G.ameaca.p;
 Ameaca->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(std::atan2(MiraColetor.x,MiraColetor.y)),0));
 AmeacaCue->SetVisibility(Aberta&&PisoAmeacaVisivel&&G.ameaca.hp>0&&G.ameaca.wind>0,true);
 AmeacaCue->SetRelativeLocation(Loc(G.ameaca.aim,G.ameaca.floor*6+.15));
 for(int I=0;I<RestosRespawn.Num();++I){
  const int Id=corposOriginais+I;
  const bool Registrado=!G.tier&&G.extracao.corpos[Id]!=CorpoEstado::Latente;
  const int Piso=Registrado?G.pisoCorpo(Id):0;
  const bool Visivel=Registrado&&(Piso==0||(Piso==1?Show1:Show2));
  RestosRespawn[I]->SetVisibility(Visivel,true);
  if(Registrado)RestosRespawn[I]->SetRelativeLocation(Loc(G.posCorpo(Id),Piso*6+.06));
 }
 const auto& Enemy=G.enemies[0];
 const bool TrialAlive=G.guardEncounter()&&Enemy.hp>0&&G.hp>0&&!G.won;
 LineCue->SetVisibility(G.lineWarning()&&Enemy.hp>0&&G.hp>0&&!G.won,true);
 LineCue->SetRelativeLocation(Loc(G.lockedOrigin,G.floor*6+.20));
 LineCue->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(std::atan2(G.lockedFacing.x,G.lockedFacing.y)),0));
 LineCue->SetRelativeScale3D(FVector(G.trialConfig.lineLength,2*G.trialConfig.lineHalfWidth,1));
 ImpactCue->SetVisibility(TrialAlive&&G.lineImpact>0,true);
 ImpactCue->SetRelativeLocation(Loc(G.lockedOrigin,G.floor*6+.50));
 ImpactCue->SetRelativeRotation(FRotator(0,FMath::RadiansToDegrees(std::atan2(G.lockedFacing.x,G.lockedFacing.y)),0));
 ImpactCue->SetRelativeScale3D(FVector(G.trialConfig.lineLength,1,1));
 GuardCue->SetRelativeLocation(Loc(Enemy.p,G.floor*6+.20));
 GuardCue->SetVisibility((TrialAlive&&G.phase==Phase::Guard)||G.routeGuardProtected(),true);
 LimitCue->SetVisibility(G.routeGuardVisible(),true);
 RecoveryCue->SetRelativeLocation(Loc(Enemy.p,G.floor*6+.20));
 RecoveryCue->SetVisibility(TrialAlive&&G.phase==Phase::Recover,true);
 FVector Target=V+FVector(0,0,65)-Cam->GetRelativeRotation().Vector()*3750;
 Cam->SetRelativeLocation(Dt>0?FMath::VInterpTo(Cam->GetRelativeLocation(),Target,Dt,14):Target);
}
void ACaisPawn::Tick(float DeltaSeconds){
 Super::Tick(DeltaSeconds);
 auto* PC=Cast<APlayerController>(GetController());if(!PC||!PC->IsLocalController())return;
 auto Down=[PC](FKey Key){return PC->IsInputKeyDown(Key);};
 auto Tap=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
 if(Tap(EKeys::T)||Tap(EKeys::G)||(!G.tier&&Tap(EKeys::H))||Tap(EKeys::One)||Tap(EKeys::Two)||Tap(EKeys::Three)||Tap(EKeys::R)){
  const int Tier=Tap(EKeys::One)?1:Tap(EKeys::Two)?2:Tap(EKeys::Three)?3:G.tier;
  if(Tap(EKeys::T)){if(G.tier)G.startRoute(false,true);else G.start(1);}
  else if(Tap(EKeys::G))G.start(G.tier?G.tier:1,G.guardCycle()?Porto::Trial::Baseline:Porto::Trial::GuardCycle);
  else if(!G.tier&&Tap(EKeys::H))G.startRoute(!G.routeTrial,true);
  else if(!Tier&&Tap(EKeys::R))G.startRoute(G.routeTrial,true);
  else G.start(Tier,G.trial);
  Paused=false;ShowMap=false;Refresh(0);return;}
 if(Tap(EKeys::P))Paused=!Paused;
 if(!G.tier&&Tap(EKeys::M))ShowMap=!ShowMap;
 if(Paused||ShowMap)return;
 Porto::Input Cmd;
 Cmd.move={double(Down(EKeys::D)||Down(EKeys::Right))-double(Down(EKeys::A)||Down(EKeys::Left)),
 double(Down(EKeys::W)||Down(EKeys::Up))-double(Down(EKeys::S)||Down(EKeys::Down))};
 Cmd.attack=Down(EKeys::LeftMouseButton)||Down(EKeys::J);
 Cmd.use=Tap(EKeys::E);Cmd.roll=Tap(EKeys::SpaceBar);
 Cmd.net=Tap(EKeys::Q);Cmd.pull=Tap(EKeys::F);Cmd.trocarColetor=Tap(EKeys::C);
 double Dt=FMath::Min(.1,double(DeltaSeconds));Clock+=float(Dt);
 int Steps=FMath::Max(1,FMath::CeilToInt(Dt*90.));
 for(int I=0;I<Steps;I++){
  G.tick(Dt/Steps,Cmd);Cmd.use=Cmd.roll=Cmd.net=Cmd.pull=Cmd.trocarColetor=false;
 }
 Refresh(DeltaSeconds);
}
void ACaisHUD::DrawHUD(){
 Super::DrawHUD();
 if(!Canvas||!PlayerOwner)return;
 auto* Player=Cast<ACaisPawn>(PlayerOwner->GetPawn());if(!Player)return;
 using namespace Porto;
 auto& S=Player->G;
 float W=Canvas->SizeX,H=Canvas->SizeY,K=FMath::Min(W/1280.f,H/720.f);
 auto Ink=FLinearColor(.006f,.017f,.032f,.93f),Teal=Tint(Mint),Amber=Tint(Gold),White=Tint(TEXT("EFF8FF")),Dim=Tint(TEXT("B4C7D9"));
 auto Label=[&](FString Txt,float X,float Y,FLinearColor Color,float Size=1.f,bool Center=false){
  float TW=0,TH=0;
  auto* Font=GEngine->GetMediumFont();
  if(Center)GetTextSize(Txt,TW,TH,Font,Size*K);
  DrawText(Txt,Color,X-TW*.5f,Y,Font,Size*K);
 };
 // Só a leitura do log append-only. A fila visual não credita nem altera ocorrência.
 // Clock pausa com mapa/pausa; cada cartão visível recebe sua própria janela de 7,5s.
 const int32 NEventos=static_cast<int32>(S.extracao.eventos.size());
 if(S.tier||S.extracao.fase==FaseExtracao::Inativa||LootLidos>NEventos){
  LootLidos=0;LootFila.Reset();LootVisiveis.Reset();
 }
 if(!S.tier){
  for(int32 I=LootLidos;I<NEventos;++I)LootFila.Add(I);
  LootLidos=NEventos;
  LootVisiveis.RemoveAll([&](const FCaisPickupCard& Card){
   return Card.Indice<0||Card.Indice>=NEventos||Player->Clock-Card.Inicio>=7.5f;
  });
  while(LootVisiveis.Num()<3&&LootFila.Num()>0){
   const int32 I=LootFila[0];LootFila.RemoveAt(0);
   if(I>=0&&I<NEventos)LootVisiveis.Add(FCaisPickupCard{I,Player->Clock});
  }
 }
 // Icone geométrico do tentáculo, independente do mundo/livro de assets.
 auto TentaculoIcon=[&](float X,float Y,float U,FLinearColor Cor){
  const FVector2D Curve[]={{-.41,-.04},{-.31,-.31},{-.05,-.41},{.22,-.31},{.27,-.07},{.08,.15},{-.11,.08}};
  for(int J=0;J<6;++J)DrawLine(X+Curve[J].X*U,Y+Curve[J].Y*U,X+Curve[J+1].X*U,Y+Curve[J+1].Y*U,Cor,.12f*U);
  for(int J=0;J<5;++J)DrawRect(Tint(Ivory),X+Curve[J].X*U-.026f*U,Y+Curve[J].Y*U+.055f*U,.052f*U,.052f*U);
 };
 for(auto& E:S.enemies)if(E.floor==S.floor&&E.hp>0&&(E.p-S.p).len()<10){
  auto Point=Project(Loc(E.p,E.floor*6+(E.boss()?3.6:2.1)));
  DrawRect(Ink,Point.X-31*K,Point.Y,62*K,7*K);
  DrawRect(E.net>0?Teal:Tint(Red),Point.X-30*K,Point.Y+K,60*K*E.hp/E.full,5*K);
 }
 if(S.extracao.aberta()&&S.floor==S.ameaca.floor&&S.ameaca.hp>0){
  auto Point=Project(Loc(S.ameaca.p,S.ameaca.floor*6+1.4));
  DrawRect(Ink,Point.X-31*K,Point.Y,62*K,7*K);
  DrawRect(S.ameaca.net>0?Teal:Tint(Red),Point.X-30*K,Point.Y+K,60*K*S.ameaca.hp/S.ameaca.full,5*K);
  Label(TEXT("RESPAWN FRACO"),Point.X,Point.Y-18*K,White,.8f,true);
 }
 if(S.extracao.aberta()&&S.floor==S.pisoColetor&&S.extracao.trabalhando()&&S.viagemColetor<=0){
  auto Point=Project(Loc(S.posColetor,S.alturaColetor+1.65));
  DrawRect(Ink,Point.X-37*K,Point.Y,74*K,8*K);
  DrawRect(Teal,Point.X-36*K,Point.Y+K,72*K*S.extracao.vida/FMath::Max(1,S.extracao.config.vidaColetor),6*K);
  Label(TEXT("PROTEJA O SUSHIMAN"),Point.X,Point.Y-19*K,Amber,.85f,true);
 }
 auto Marker=[&](P Spot,int Floor,const TCHAR* Txt){
  if(S.tier||S.floor!=Floor||S.travel>0)return;
  auto Point=Project(Loc(Spot,Floor*6+.35));
  if(Point.X<70*K||Point.X>W-70*K||Point.Y<108*K||Point.Y>H-105*K)return;
  DrawRect(Ink,Point.X-72*K,Point.Y,144*K,22*K);
  Label(Txt,Point.X,Point.Y+2*K,Amber,.88f,true);
 };
 Marker(west,0,S.module?TEXT("ELEVADOR OESTE"):TEXT("SEM INDUÇÃO"));
 Marker(east,0,TEXT("ELEVADOR LESTE"));
 Marker(coil,1,S.module?TEXT("SALTO"):TEXT("INDUTOR"));
 Marker(seal,2,S.extracao.aberta()?TEXT("RETORNO"):S.extracao.retornando()?TEXT("CHEFE VENCIDO"):TEXT("ECLUSA"));
 if(S.extracao.retornando()){
  Marker(entradaEquipe,0,TEXT("PORTA DA EQUIPE"));
  // Marcador acima do coletor mesmo se o bonde/porta ocultar o visível;
  // posição continua a da simulação, sem alterar rota, piso ou colisão.
  if(S.floor==0&&S.travel<=0){
   const auto Ponto=Project(Loc(S.posColetor,S.alturaColetor+2.1));
   if(Ponto.X>100*K&&Ponto.X<W-100*K&&Ponto.Y>160*K&&Ponto.Y<H-145*K){
    DrawRect(Ink,Ponto.X-96*K,Ponto.Y,192*K,24*K);
    Label(FString(TEXT("SUSHIMAN / "))+NomeHabilidade(S.extracao.habilidade),Ponto.X,Ponto.Y+3*K,Teal,.82f,true);
   }
  }
 }
 if(S.extracao.retornando()||S.extracao.aberta())Marker(retornoFrente,0,TEXT("SAÍDA LOCAL"));
 // Condição e raridade são informações distintas. Disponível é o estado
 // técnico da ocorrência; a habilidade e o trecho decidem se a coleta cabe.
 if(S.extracao.retornando()||S.extracao.aberta())for(int I=0;I<maxCorpos;++I){
  const auto Estado=S.extracao.corpos[I];
  if(Estado==CorpoEstado::Latente||S.pisoCorpo(I)!=S.floor||S.travel>0||(S.posCorpo(I)-S.p).len()>8)continue;
  const auto Cond=S.extracao.condicao[I];const auto Rar=S.extracao.raridade[I];
  const auto Ponto=Project(Loc(S.posCorpo(I),S.floor*6+.45));
  // Evita esconder vida, controles e painel de cards nas bordas.
  if(Ponto.X<106*K||Ponto.X>W-106*K||Ponto.Y<156*K||Ponto.Y>H-151*K)continue;
  const TCHAR* EstadoTxt=TEXT("AGUARDA COLETA");
  if(Estado==CorpoEstado::Esgotado)EstadoTxt=TEXT("RECOLHIDO • SEM REPETIR");
  else if(Estado==CorpoEstado::Reservado)EstadoTxt=TEXT("EM COLETA");
  else if(Cond==CondicaoCorpo::Irrecuperavel)EstadoTxt=TEXT("NÃO APROVEITÁVEL");
  else if(Cond==CondicaoCorpo::Danificado&&S.extracao.habilidade==HabilidadeColetor::Novato)EstadoTxt=S.extracao.retornando()?TEXT("REQUER EXPERIENTE"):TEXT("PULADO • REQUER EXPERIENTE");
  else if(S.extracao.coletor==ColetorEstado::Morto)EstadoTxt=TEXT("PULADO • COLETOR MORTO");
  else if(I>=corposOriginais&&int(S.trechosRespawn[I-corposOriginais])<int(S.rotaColetor))EstadoTxt=TEXT("PULADO • TRECHO ENCERRADO");
  else if(S.extracao.coletor==ColetorEstado::Confirmado)EstadoTxt=TEXT("PULADO • ROTA ENCERRADA");
  DrawRect(Ink,Ponto.X-101*K,Ponto.Y,202*K,40*K);
  DrawRect(CorRaridade(Rar),Ponto.X-101*K,Ponto.Y,3*K,40*K);
  Label(FString(NomeCondicao(Cond))+TEXT(" / ")+NomeRaridade(Rar),Ponto.X,Ponto.Y+2*K,CorRaridade(Rar),.77f,true);
  Label(EstadoTxt,Ponto.X,Ponto.Y+20*K,Cond==CondicaoCorpo::Irrecuperavel?Tint(Red):Dim,.74f,true);
 }
 // Pictograma de tentáculo em curva, ventosas e +1: somente após uma
 // ocorrência real mudar de Reservado para Esgotado; não é item no chão.
 if(S.extracao.aberta()&&S.extracao.feedback>0&&!S.extracao.eventos.empty()){
  const auto& Evento=S.extracao.eventos.back();
  const int Id=Evento.corpo;
  if(Id>=0&&Id<maxCorpos&&S.pisoCorpo(Id)==S.floor){
   const auto Pnt=Project(Loc(S.posCorpo(Id),S.floor*6+1.55+(.9*(1.8-S.extracao.feedback))));
   if(Pnt.X>50*K&&Pnt.X<W-50*K&&Pnt.Y>160*K&&Pnt.Y<H-150*K){
    DrawRect(Ink,Pnt.X-33*K,Pnt.Y-28*K,68*K,35*K);
    TentaculoIcon(Pnt.X-14*K,Pnt.Y-11*K,29*K,CorRaridade(Evento.raridade));
    Label(FString::Printf(TEXT("+%d"),Evento.quantidade),Pnt.X+17*K,Pnt.Y-25*K,Teal,1.05f,true);
   }
  }
 }
 if(S.routeGuardVisible())Marker(S.enemies[0].p,0,
  !S.routeGuardActive()?TEXT("POLVO PAUSADO"):S.routeGuardProtected()?TEXT("CONCHA FECHADA"):TEXT("POLVO EXPOSTO"));
 DrawRect(Ink,20*K,18*K,353*K,86*K);
 Label(TEXT("VÉSPERA   /   CAIS DE ÂMBAR"),36*K,28*K,Amber,1.15f);
 Label(FString::Printf(TEXT("ENGENHEIRA     %d / 100      +%d m"),S.hp,S.floor*6),36*K,55*K,White);
 DrawRect(Tint(Steel),36*K,82*K,313*K,8*K);DrawRect(Teal,36*K,82*K,313*K*S.hp/100,8*K);
 if(!S.tier&&S.estoque.tentaculos>0){
  DrawRect(Ink,20*K,109*K,353*K,45*K);
  Label(FString::Printf(TEXT("GUILDA LOCAL • %llu tentáculo(s) de teste"),static_cast<unsigned long long>(S.estoque.tentaculos)),36*K,113*K,Teal,.86f);
  Label(FString::Printf(TEXT("Comum %llu"),static_cast<unsigned long long>(S.estoque.quantidade(Raridade::Comum))),36*K,134*K,CorRaridade(Raridade::Comum),.77f);
  Label(FString::Printf(TEXT("Incomum %llu"),static_cast<unsigned long long>(S.estoque.quantidade(Raridade::Incomum))),143*K,134*K,CorRaridade(Raridade::Incomum),.77f);
  Label(FString::Printf(TEXT("Raro %llu"),static_cast<unsigned long long>(S.estoque.quantidade(Raridade::Raro))),260*K,134*K,CorRaridade(Raridade::Raro),.77f);
 }
 FString Task;
 if(S.floor==2)Task=S.enemies.back().hp>0?TEXT("Derrote o guardião. Evite o círculo vermelho."):TEXT("Sele a eclusa ao norte.");
 else if(S.floor==1)Task=S.module?TEXT("Salte do indutor para o cais inferior."):TEXT("Vá ao norte, depois oeste e sul até o indutor.");
 else Task=S.module?TEXT("Volte ao elevador oeste, no fronte."):TEXT("Atravesse o cais a leste. Suba pelo elevador.");
 if(S.tier){
  Task=S.opening>0?TEXT("Guarda aberta! Acerte o martelo."):S.enemies[0].wind>0?(S.sweep?TEXT("Varredura • recue e volte"):TEXT("Estocada • saia de lado")):TEXT("Atraia o golpe. Um erro abre a guarda.");
 }
 if(S.guardEncounter()){
   switch(S.phase){
    case Phase::Approach:Task=TEXT("Atraia o polvo. Prepare a esquiva.");break;
    case Phase::Guard:Task=TEXT("DEFESA • posicione-se; proteja a sua vida");break;
    case Phase::Tell:Task=TEXT("TENTÁCULO • saia da linha vermelha");break;
    case Phase::Recover:Task=TEXT("CANSADO • volte e contra-ataque");break;
   }
 }
 if(S.routeGuardVisible()&&!S.routeGuardActive()){
  Task=S.routeGuardInside(S.p)?TEXT("Vizinho em combate • polvo protegido"):TEXT("Entre no limite azul • polvo protegido");
 }
 if(S.extracao.retornando())Task=S.floor==0?TEXT("Volte à PORTA da equipe. E para abrir."):TEXT("Chefe vencido! Volte à ENTRADA.");
 if(S.extracao.aberta()){
  switch(S.extracao.coletor){
   case ColetorEstado::Disponivel:Task=TEXT("Despache um sushiman ou retorne sem coleta.");break;
   case ColetorEstado::EmCaminho:Task=TEXT("Acompanhe o sushiman pela dungeon.");break;
   case ColetorEstado::Coletando:Task=TEXT("Sushiman coletando. Interrompa o respawn.");break;
   case ColetorEstado::Confirmado:Task=TEXT("Rota de coleta concluída! Retorne.");break;
   case ColetorEstado::Morto:Task=TEXT("Coletor morto nesta incursão. Retorne.");break;
  }
 }
 DrawRect(Ink,W-493*K,18*K,473*K,69*K);
 Label(S.tier?(S.guardCycle()?FString::Printf(TEXT("GUARDA %d    /    %.1f s    /    %d esquivas"),S.tier,S.timer,S.avoided):FString::Printf(TEXT("DUELO %d    /    %.1f s    /    %d esquivas"),S.tier,S.timer,S.avoided)):(S.routeTrial?FString(TEXT("ROTA EXPERIMENTAL / ")):FString(TEXT("INCURSÃO  01     /     ")))+FString(S.floor==2?TEXT("ECLUSA"):S.floor?TEXT("PASSARELA"):TEXT("FRENTE")),W-475*K,28*K,Teal);
 Label(Task,W-475*K,53*K,White);
 if(S.routeGuardVisible()|| (S.routeTrial&&!S.tier&&S.timer>0)){
  DrawRect(Ink,W-493*K,91*K,473*K,25*K);
  Label(FString::Printf(TEXT("ENCONTRO %.1f s / %d evitados / %d bloqueios"),S.timer,S.avoided,S.blocks),W-475*K,95*K,Dim,.86f);
 }
 if(S.extracao.retornando()){
  DrawRect(Ink,W-493*K,91*K,473*K,92*K);
  Label(TEXT("EQUIPE AGUARDANDO FORA • SEM CRONÔMETRO"),W-475*K,95*K,Amber,.9f);
  Label(S.floor==2?TEXT("Desça pelo elevador OESTE (E)."):TEXT("Porta turquesa no fronte."),W-475*K,117*K,White,.9f);
  Label(FString(TEXT("SUSHIMAN "))+NomeHabilidade(S.extracao.habilidade)+TEXT(" (TESTE)"),W-475*K,139*K,Teal,.9f);
  Label(S.extracao.habilidade==HabilidadeColetor::Novato?
   TEXT("Só preservados; C troca na porta • E despacha."):
   TEXT("Preservados e danificados; C troca • E despacha."),W-475*K,161*K,Dim,.84f);
 }
 if(S.extracao.aberta()){
  DrawRect(Ink,W-493*K,91*K,473*K,92*K);
  Label(FString::Printf(TEXT("EXTRAÇÃO TESTE  %.1f s  /  %d tentáculo(s) confirmado(s)"),S.extracao.restante,S.extracao.confirmados),W-475*K,94*K,Amber,.9f);
  DrawRect(Tint(Steel),W-475*K,119*K,425*K,7*K);
  DrawRect(Amber,W-475*K,119*K,425*K*FMath::Clamp(S.extracao.restante/FMath::Max(.001,S.extracao.config.janela),0.,1.),7*K);
  if(S.extracao.trabalhando())Label(FString::Printf(TEXT("Vida %d/%d  /  piso +%d m  /  coleta %.1f s"),S.extracao.vida,S.extracao.config.vidaColetor,S.pisoColetor*6,S.extracao.coletaRestante),W-475*K,132*K,White,.87f);
  else Label(S.extracao.coletor==ColetorEstado::Morto?TEXT("Sem reentrada. Retorno mantém confirmados."):TEXT("Rota concluída. E na saída liquida confirmados."),W-475*K,132*K,White,.87f);
  Label(FString::Printf(TEXT("%s  •  Carcaças de respawn %d/%d (limite teste)"),
   NomeHabilidade(S.extracao.habilidade),S.extracao.respawnsRegistrados,S.extracao.limiteCarcacas()),W-475*K,157*K,Dim,.82f);
 }
 // Cards no HUD, sem dependência de posição/piso/câmera da ocorrência.
 // Mostra por ordem de confirmação, até três simultâneos; fila não perde confirmação.
 auto DrawLootCards=[&](bool Final){
  if(S.tier||LootVisiveis.Num()==0||Player->ShowMap)return;
  const float CX=W-365*K,CW=345*K,CH=68*K,Y=(Final?12.f:189.f)*K;
  DrawRect(Ink,CX,Y,CW,28*K);
  Label(Final?TEXT("COLETAS DO RETORNO"):TEXT("CONFIRMADOS • NÃO DEPOSITADOS"),
   CX+12*K,Y+6*K,Teal,.80f);
  if(LootFila.Num()>0)Label(FString::Printf(TEXT("Fila +%d"),LootFila.Num()),CX+CW-37*K,Y+6*K,White,.79f,true);
  for(int32 J=0;J<LootVisiveis.Num();++J){
   const auto& Card=LootVisiveis[J];
   if(Card.Indice<0||Card.Indice>=NEventos)continue;
   const auto& Evento=S.extracao.eventos[Card.Indice];
   const auto Cor=CorRaridade(Evento.raridade);
   const float CY=Y+(33+J*74)*K;
   DrawRect(Cor,CX,CY,CW,CH);
   DrawRect(Ink,CX+2*K,CY+2*K,CW-4*K,CH-4*K);
   DrawRect(FLinearColor(.025f,.05f,.085f,.98f),CX+8*K,CY+8*K,52*K,52*K);
   TentaculoIcon(CX+34*K,CY+35*K,51*K,Cor);
   Label(NomeRaridade(Evento.raridade),CX+70*K,CY+6*K,Cor,.81f);
   Label(NomeMaterial(Evento.material),CX+70*K,CY+24*K,White,1.02f);
   const TCHAR* Origem=Evento.corpo>=corposOriginais?TEXT("Respawn abatido"):
    (Evento.corpo>=0&&S.enemies[Evento.corpo].boss()?TEXT("Guardião abatido"):TEXT("Corpo abatido"));
   Label(Origem,CX+70*K,CY+46*K,Dim,.79f);
   DrawRect(FLinearColor(.025f,.075f,.09f,.96f),CX+CW-64*K,CY+13*K,50*K,42*K);
   Label(FString::Printf(TEXT("+%d"),Evento.quantidade),CX+CW-39*K,CY+23*K,Cor,1.28f,true);
  }
 };
 if(!S.won&&S.hp>0)DrawLootCards(false);
 auto V=S.goal()-S.p;
 if(!S.tier&&V.len()>2.2&&S.travel<=0){
  float X=W/2+float(V.unit().x)*106*K,Y=H/2-float(V.unit().y)*88*K;
  float DX=float(V.unit().x),DY=-float(V.unit().y);
  for(float Side:{-1.f,1.f})DrawLine(X,Y,X-(DX*14+DY*8*Side)*K,Y-(DY*14-DX*8*Side)*K,Amber,4*K);
 }
 FString Hint;
 switch(S.action()){
 case Action::Up:Hint=TEXT("E   /   Subir");break;
 case Action::Down:Hint=TEXT("E   /   Descer");break;
 case Action::Take:Hint=TEXT("E   /   Recuperar módulo magnético");break;
 case Action::Jump:Hint=TEXT("E   /   Ataque de queda  •  6 m");break;
 case Action::Locked:Hint=TEXT("Requer módulo da passarela leste");break;
 case Action::Close:Hint=S.extracao.aberta()?FString::Printf(TEXT("E  /  Retornar com %d confirmado(s)"),S.extracao.confirmados):S.extracao.retornando()?TEXT("E  /  Sair sem chamar a equipe"):TEXT("E   /   Encerrar a incursão");break;
 case Action::Dispatch:Hint=TEXT("C  /  Trocar coletor     E  /  Despachar");break;
 case Action::Clear:Hint=TEXT("Guardião em combate");break;
 default:break;
 }
 if(S.tier||S.routeGuardActive()){
  auto& Enemy=S.enemies[0];
  if(Enemy.wind>0){
   DrawRect(Ink,W/2-150*K,120*K,300*K,9*K);
   DrawRect(Tint(Red),W/2-150*K,120*K,300*K*(1-Enemy.wind/S.signal()),9*K);
  }
  if(S.guardEncounter()&&S.phase==Phase::Guard){
   DrawRect(Ink,W/2-150*K,120*K,300*K,9*K);
   DrawRect(Amber,W/2-150*K,120*K,300*K*(1-S.phaseTime/S.trialConfig.guard),9*K);
  }
  Hint=S.opening>0?FString::Printf(TEXT("Contra-ataque   %.1f s"),S.opening):S.shield>0?TEXT("Bloqueado pela concha"):TEXT("");
 }
 // O marcador dourado sinaliza a proteção até quando o teste está pausado.
 if(S.routeGuardVisible()&&!S.routeGuardActive()&&Hint.IsEmpty())
  Hint=S.routeGuardInside(S.p)?TEXT("Teste pausado: resolva o outro combate"):TEXT("Fora do limite azul: teste pausado");
 if(S.routeGuardActive()&&S.phase==Phase::Tell&&Hint.IsEmpty())
  Hint=TEXT("Sair do limite azul cancela a estocada");
 if(!Hint.IsEmpty()){
  DrawRect(Ink,W/2-210*K,H-131*K,420*K,36*K);
  Label(Hint,W/2,H-124*K,Amber,1.12f,true);
 }
 DrawRect(Ink,0,H-78*K,W,78*K);
 auto Cool=[](double T)->FString{return T>0?FString::Printf(TEXT(" %.1fs"),T):FString(TEXT(" OK"));};
 Label(FString(TEXT("WASD  Mover     J / Clique  Martelo     Espaço  Esquiva"))+Cool(S.rollCD)+TEXT("     Q  Rede do drone")+Cool(S.netCD)+(S.module?FString(TEXT("     F  Puxar rede"))+Cool(S.pullCD):FString(TEXT("     F  Bloqueado"))),W/2,H-65*K,White,1.f,true);
 Label(S.tier?TEXT("1 / 2 / 3 Ritmo    G Guarda / Original    T Cais    R Repetir    P Pausa"):
  S.extracao.retornando()?TEXT("E Interagir   C Coletor (porta)   M Mapa   T Duelo   G Guarda   H Rota (reinicia)   P Pausa   R Reiniciar"):
  TEXT("E Interagir   M Mapa   T Duelo   G Guarda   H Alternar rota (reinicia)   P Pausa   R Reiniciar"),W/2,H-35*K,Dim,.92f,true);
 if(Player->ShowMap){
  DrawRect(Ink,0,0,W,H);
  Label(TEXT("CAIS DE ÂMBAR    /    M para voltar"),W/2,H/2-245*K,Amber,1.5f,true);
  for(int F=0;F<3;F++){
   float X=W/2+(F-1)*401*K-180*K,Y=H/2+90*K;
   Label(FString::Printf(TEXT("+%d m   /   %s"),6*F,F==0?TEXT("Cais"):F==1?TEXT("Passarela"):TEXT("Eclusa")),X,Y-245*K,F==S.floor?Teal:White,1.2f);
   float U=7.5f*K;
   for(auto A:decks)if(A.floor==F)DrawRect(Tint(Steel),X+A.l*U,Y-A.t*U,(A.r-A.l)*U,(A.t-A.b)*U);
   auto Dot=[&](P Pos,FLinearColor C){DrawRect(C,X+Pos.x*U-5*K,Y-Pos.y*U-5*K,10*K,10*K);};
   if(F!=1)Dot(west,Amber);
   if(F!=2)Dot(east,Amber);
   if(F==1)Dot(coil,White);
   if(F==2)Dot(seal,White);
   if(F==S.floor)Dot(S.p,Teal);
   if(S.extracao.retornando()&&F==0)Dot(entradaEquipe,Amber);
   if(S.extracao.aberta()&&F==S.pisoColetor)Dot(S.posColetor,Tint(Ivory));
  }
  Label(TEXT("Turquesa   Você          Âmbar   Elevadores          Branco   Indutor ou eclusa"),W/2,H/2+146*K,White,1.05f,true);
  Label(Task,W/2,H/2+195*K,Teal,1.14f,true);
 }
 if(Player->Paused||S.won||S.hp<=0){
  DrawRect(Ink,0,H/2-95*K,W,190*K);
  Label(S.won?(S.tier?TEXT("DUELO VENCIDO"):TEXT("INCURSÃO ENCERRADA")):S.hp<=0?TEXT("SINAL PERDIDO"):TEXT("PAUSA"),W/2,H/2-52*K,Amber,2.f,true);
  if(S.tier)Label(FString::Printf(TEXT("%.1f s   /   %d ataques   /   %d evitados   /   %d bloqueios"),S.timer,S.attempts,S.avoided,S.blocks),W/2,H/2+56*K,Teal,1.f,true);
  Label(S.won||S.hp<=0?FString::Printf(TEXT("%d inimigos abatidos     /     R para reiniciar"),S.kills):FString(TEXT("P para continuar")),W/2,H/2+23*K,White,1.25f,true);
  if(!S.tier&&S.extracao.fase==FaseExtracao::Fechada){
   Label(FString::Printf(TEXT("Retorno: +%d confirmado(s)  •  Comum +%d   Incomum +%d   Raro +%d"),
    S.extracao.entregues,S.extracao.quantidade(Raridade::Comum),S.extracao.quantidade(Raridade::Incomum),S.extracao.quantidade(Raridade::Raro)),W/2,H/2+49*K,Teal,.95f,true);
   Label(FString::Printf(TEXT("Saldo local de teste: %llu  •  Comum %llu   Incomum %llu   Raro %llu"),
    static_cast<unsigned long long>(S.estoque.tentaculos),static_cast<unsigned long long>(S.estoque.quantidade(Raridade::Comum)),
    static_cast<unsigned long long>(S.estoque.quantidade(Raridade::Incomum)),static_cast<unsigned long long>(S.estoque.quantidade(Raridade::Raro))),W/2,H/2+72*K,Dim,.86f,true);
  }
  // A última coleta pode coincidir com o timeout. A fila fica acima do
  // overlay final em região reservada (até y=261*K), sem encobrir o
  // resumo central (H/2-52*K >= 308*K) nem os controles inferiores.
  if(S.extracao.fase==FaseExtracao::Fechada)DrawLootCards(true);
 }
}
