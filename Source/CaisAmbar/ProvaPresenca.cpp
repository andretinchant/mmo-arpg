#include "ProvaPresenca.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "InputCoreTypes.h"

AProvaPresencaMode::AProvaPresencaMode()
{
 DefaultPawnClass=AProvaPresencaPawn::StaticClass();
 HUDClass=AProvaPresencaHUD::StaticClass();
}

void AProvaPresencaMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
 // A ligação e o PlayerController já pertencem ao Unreal. O ID de
 // presença é criado exclusivamente aqui, não vem do payload do cliente.
 if(!IsValid(NewPlayer)||NewPlayer->GetPawn()) return;
 if(ProximaPresenca==MAX_int32) return;
 const int32 Id=ProximaPresenca++;
 const FVector Inicio((Id%2)?-300.0:300.0,0.0,100.0);
 RestartPlayerAtTransform(NewPlayer,FTransform(FRotator::ZeroRotator,Inicio));
 if(AProvaPresencaPawn* Pawn=Cast<AProvaPresencaPawn>(NewPlayer->GetPawn()))
 {
  Presencas.Add(NewPlayer,Id);
  Pawn->PresenceId=Id;
  Pawn->ForceNetUpdate();
  UE_LOG(LogTemp,Display,TEXT("PROVA_PRESENCA: entrou %d; modo=%d"),Id,static_cast<int32>(GetNetMode()));
 }
}

void AProvaPresencaMode::Logout(AController* Exiting)
{
 int32 Id=0;
 if(Presencas.RemoveAndCopyValue(Exiting,Id))
  UE_LOG(LogTemp,Display,TEXT("PROVA_PRESENCA: saiu %d"),Id);
 Super::Logout(Exiting);
}

AProvaPresencaPawn::AProvaPresencaPawn()
{
 bReplicates=true;
 SetReplicateMovement(true);
 PrimaryActorTick.bCanEverTick=true;
 UCharacterMovementComponent* Movement=GetCharacterMovement();
 Movement->DefaultLandMovementMode=MOVE_Flying;
 Movement->DefaultWaterMovementMode=MOVE_Flying;
 Movement->MaxFlySpeed=350.f;
 Movement->BrakingDecelerationFlying=1000.f;
 Movement->SetPlaneConstraintNormal(FVector::UpVector);
 Movement->SetPlaneConstraintEnabled(true);
 // ACharacter possui transporte, posse, previsão e correções nativos.
}

void AProvaPresencaPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AProvaPresencaPawn,PresenceId);
}

void AProvaPresencaPawn::BeginPlay()
{
 Super::BeginPlay();
 if(HasAuthority()) GetCharacterMovement()->SetMovementMode(MOVE_Flying);
}

void AProvaPresencaPawn::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 // Cada processo cliente apenas informa intenção do próprio Character,
 // inclusive as combinações: o movimento replicado é governado pelo engine.
 if(!IsLocallyControlled()) return;
 const APlayerController* PC=Cast<APlayerController>(GetController());
 if(!IsValid(PC)) return;
 const float X=(PC->IsInputKeyDown(EKeys::D)?1.f:0.f)-(PC->IsInputKeyDown(EKeys::A)?1.f:0.f);
 const float Y=(PC->IsInputKeyDown(EKeys::W)?1.f:0.f)-(PC->IsInputKeyDown(EKeys::S)?1.f:0.f);
 const FVector Intent=FVector(X,Y,0).GetClampedToMaxSize(1.0);
 AddMovementInput(Intent);
}

void AProvaPresencaHUD::DrawHUD()
{
 Super::DrawHUD();
 if(!Canvas) return;
 const float W=Canvas->SizeX,H=Canvas->SizeY;
 if(W<1||H<1) return;
 const FLinearColor Background(0.025f,0.045f,0.06f,1.f);
 const FLinearColor Grid(0.14f,0.20f,0.23f,1.f);
 const FLinearColor White(0.92f,0.94f,0.95f,1.f);
 const FLinearColor Own(0.12f,0.85f,0.75f,1.f);
 const FLinearColor Other(1.f,0.70f,0.24f,1.f);
 DrawRect(Background,0,0,W,H);
 DrawText(TEXT("VESPERA / HUB DE TESTE LOCAL"),White,20,16,nullptr,1.5f);
 const APlayerController* PC=GetOwningPlayerController();
 const APawn* Local=IsValid(PC)?PC->GetPawn():nullptr;
 if(!IsValid(Local))
 {
  DrawText(TEXT("Aguardando personagem atribuido pelo servidor"),White,20,54,nullptr,1.f);
  return;
 }
 const FVector Center=Local->GetActorLocation();
 // Planta compartilhada, centrada no próprio personagem. Representa
 // coordenadas reais dos atores UE; não mantém uma segunda simulação.
 const float Scale=FMath::Max(0.015f,FMath::Min(W,H)/4500.f);
 const float Left=12.f,Right=W-12.f,Top=85.f,Bottom=H-100.f;
 if(Right<=Left||Bottom<=Top) return;
 auto Screen=[&](const FVector& Pos){return FVector2D(W/2+(Pos.X-Center.X)*Scale,H/2-(Pos.Y-Center.Y)*Scale);};
 for(int32 I=-5;I<=5;++I)
 {
  const double GX=FMath::FloorToDouble(Center.X/400.0)*400.0+400.0*I;
  const double GY=FMath::FloorToDouble(Center.Y/400.0)*400.0+400.0*I;
  const FVector2D P=Screen(FVector(GX,GY,0));
  if(P.X>Left&&P.X<Right) DrawLine(P.X,Top,P.X,Bottom,Grid,1.f);
  if(P.Y>Top&&P.Y<Bottom) DrawLine(Left,P.Y,Right,P.Y,Grid,1.f);
 }
 int32 Count=0;
 for(TActorIterator<AProvaPresencaPawn> It(GetWorld());It;++It)
 {
  const AProvaPresencaPawn* Pawn=*It;
  if(Pawn->GetPresenceId()==0) continue; // não desenhar identidade enquanto replica
  ++Count;
  const FVector2D Raw=Screen(Pawn->GetActorLocation());
  const FVector2D P(FMath::Clamp(Raw.X,static_cast<double>(Left+12),static_cast<double>(Right-12)),
                    FMath::Clamp(Raw.Y,static_cast<double>(Top+12),static_cast<double>(Bottom-12)));
  const bool Mine=Pawn==Local;
  const bool Out=Raw.X!=P.X||Raw.Y!=P.Y;
  const FLinearColor Color=Mine?Own:Other;
  DrawRect(Color,P.X-7,P.Y-7,14,14);
  const FString Label=FString::Printf(TEXT("Presenca %d"),Pawn->GetPresenceId())+(Mine?TEXT(" (voce)"):TEXT(""))+(Out?TEXT(" > fora da vista"):TEXT(""));
  DrawText(Label,Color,FMath::Clamp(static_cast<float>(P.X)+10,Left,FMath::Max(Left,Right-200)),P.Y-12,nullptr,1.f);
 }
 DrawText(FString::Printf(TEXT("Presencas replicadas: %d   |   %s"),Count,
  GetNetMode()==NM_Client?TEXT("CLIENTE UE"):TEXT("SEM CLIENTE REMOTO")),White,20,54,nullptr,1.f);
 DrawRect(Background,0,Bottom,W,H-Bottom);
 DrawText(FString::Printf(TEXT("Posicao UE x %.0f / y %.0f"),Center.X,Center.Y),Own,20,Bottom+12,nullptr,1.f);
 DrawText(TEXT("WASD para mover | turquesa: voce | ambar: outro jogador"),White,20,Bottom+38,nullptr,1.f);
 DrawText(TEXT("Recorte nativo de presenca, sem combate, login ou persistencia."),White,20,Bottom+62,nullptr,0.9f);
}
