#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Porto.h"
#include "Cais.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

UCLASS()
class ACaisMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 ACaisMode();
};

UCLASS()
class ACaisPawn : public APawn
{
 GENERATED_BODY()
public:
 ACaisPawn();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 Porto::Game G;
 float Clock=0;
 bool Paused=false;
 bool ShowMap=false;
private:
 UPROPERTY() TObjectPtr<UCameraComponent> Cam;
 UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
 UPROPERTY() TObjectPtr<UMaterialInterface> PaletteBase;
 UPROPERTY() TMap<FString,TObjectPtr<UMaterialInterface>> Paint;
 bool PaletteReady=false;
 int32 PaletteApplied=0,PaletteDefaulted=0;
 USceneComponent *LineCue=nullptr,*ImpactCue=nullptr,*GuardCue=nullptr,*RecoveryCue=nullptr,*LimitCue=nullptr,*Hero=nullptr,*Hammer=nullptr,*Drone=nullptr,*Pulse=nullptr,*Core=nullptr,*Diamond=nullptr;
 USceneComponent *Levels[3]{},*Lifts[2]{},*Foes[7]{},*Nets[7]{},*Warnings[7]{};
 // Placeholders somente de apresentação da fase pós-chefe; sem colisão.
 USceneComponent *Coletor=nullptr,*DespachoCue=nullptr,*Ameaca=nullptr,*AmeacaCue=nullptr,*PortaEsq=nullptr,*PortaDir=nullptr;
 TArray<USceneComponent*> RestosRespawn; // visual de ocorrência, sem criar loot
 USceneComponent* Group(USceneComponent* Parent);
 UStaticMeshComponent* Part(USceneComponent* Parent,int Kind,FVector Position,FVector Size,const TCHAR* Hex,FRotator Rot=FRotator::ZeroRotator);
 void BuildPort();
 void BuildCast();
 void Refresh(float Dt);
};

// Índice do evento confirmado e horário de entrada no HUD, não uma segunda entrega.
struct FCaisPickupCard { int32 Indice=0; float Inicio=0; };

UCLASS()
class ACaisHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
private:
 int32 LootLidos=0;
 TArray<int32> LootFila;
 TArray<FCaisPickupCard> LootVisiveis;
};
