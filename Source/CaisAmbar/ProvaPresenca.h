#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ProvaPresenca.generated.h"

// Modo explicitamente separado: não altera CaisMode nem a rota padrão.
UCLASS()
class AProvaPresencaMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 AProvaPresencaMode();
 virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
 virtual void Logout(AController* Exiting) override;
private:
 int32 ProximaPresenca=1;
 TMap<AController*,int32> Presencas; // autoridade, chaves removidas em Logout
};

UCLASS()
class AProvaPresencaPawn : public ACharacter
{
 GENERATED_BODY()
public:
 AProvaPresencaPawn();
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 int32 GetPresenceId() const { return PresenceId; }
private:
 friend class AProvaPresencaMode;
 UPROPERTY(Replicated) int32 PresenceId=0;
};

UCLASS()
class AProvaPresencaHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
