#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeistCharacter.h"
#include "BankPrologueDirector.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class AHeistPoliceCar;

UENUM(BlueprintType)
enum class EPrologueBeat : uint8
{
    BradThreatensHostage,
    TrevorKnocks,
    MichaelCalmsWorkers,
    TrevorStrikesGuard,
    MichaelBindsGuard,
    MichaelControlsLobby,
    VaultDoor,
    CollectCash,
    TrevorRescuesMichael,
    BradAtRearExit,
    EscapeToVan,
    PoliceChase,
    ReachSafehouse,
    MeetAtWorkbench,
    SafehouseDebrief,
    CampaignReady,
    DriveToDocks,
    FindDockContact,
    DockContactDialogue,
    SearchDockContainer,
    MissionThreeComplete,
    ReturnToSafehouse,
    AnalyzePhone,
    PhoneAnalysisDialogue,
    MissionFourReady,
    MeetFranklin,
    FranklinIntroduction,
    FranklinMissionReady,
    FranklinDriveToYard,
    FranklinMeetContact,
    FranklinContactDialogue,
    FranklinCollectKeys,
    FranklinTakeCar,
    FranklinDriveToGarage,
    FranklinMissionComplete,
    DriveToNorthline,
    NorthlineRecon,
    NorthlineReconComplete,
    NorthlineGateRoute,
    NorthlineFenceRoute,
    BradDies,
    Complete
};

UCLASS()
class BADTHEFAUTO_API ABankPrologueDirector : public AActor
{
    GENERATED_BODY()

public:
    ABankPrologueDirector();
    virtual void Tick(float DeltaSeconds) override;

    void Initialize(AHeistCharacter* InMichael, AHeistCharacter* InTrevor, AHeistCharacter* InBrad);
    void HandleInteract(AHeistCharacter* InteractingCharacter);
    void HandleFire(AHeistCharacter* FiringCharacter);

    FString GetObjective() const { return Objective; }
    FString GetHint() const { return Hint; }
    EPrologueBeat GetBeat() const { return Beat; }
    FString GetWaypointStatus() const;

private:
    UPROPERTY()
    TObjectPtr<AHeistCharacter> Michael;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> Trevor;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> Brad;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> DockContact;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> MainGuard;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> Hostage;

    UPROPERTY()
    TArray<TObjectPtr<AHeistCharacter>> BankWorkers;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> BaseShapeMaterial;

    UPROPERTY()
    TObjectPtr<UStaticMesh> RecoveryOilDrumMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> RecoveryTireStackMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> RecoveryToolChestMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> RecoveryYardSignMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> RecoveryPalletMesh;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> StaffDoor;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> VaultDoor;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> RearExitDoor;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> CashPile;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> ChargeProp;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> DockEvidenceItem;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> RepoKeysProp;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> RepoContact;

    UPROPERTY()
    TObjectPtr<AHeistPoliceCar> PoliceCar;

    UPROPERTY()
    TObjectPtr<AHeistPoliceCar> BackupPoliceCar;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> ChaseBlockingBarriers;

    bool bBackupUnitDispatched = false;
    bool bRoadHazardSpawned = false;
    bool bRoadHazardCleared = false;
    bool bSafehouseMissionStarted = false;
    bool bSafehouseArrivalPromptShown = false;
    bool bDockArrivalPromptShown = false;
    bool bReturnArrivalPromptShown = false;
    bool bNorthlineArrivalPromptShown = false;
    bool bRepoYardArrivalPromptShown = false;
    bool bRepoGarageArrivalPromptShown = false;

    EPrologueBeat Beat = EPrologueBeat::BradThreatensHostage;
    FString Objective;
    FString Hint;
    float BeatTimer = 0.0f;
    float ActionPoseTimer = 0.0f;

    UPROPERTY()
    TObjectPtr<AHeistCharacter> TimedPoseCharacter;

    void BuildBankInterior();
    void SpawnBankPeople();
    UStaticMeshComponent* AddBox(const TCHAR* Name, const FVector& Location,
        const FVector& Dimensions, const FLinearColor& Color, bool bBlockPlayers = true);
    UStaticMeshComponent* AddPropMesh(const TCHAR* Name, UStaticMesh* Mesh,
        const FVector& Location, const FVector& Scale, bool bBlockPlayers = false);
    AHeistCharacter* SpawnPerson(EHeistRole Role, const FVector& Location);
    bool IsNear(const AHeistCharacter* Character, const FVector& Target, float Radius) const;
    void SetBeat(EPrologueBeat NewBeat, const FString& NewObjective, const FString& NewHint);
    void SwitchTo(EHeistRole Role);
    void OpenStaffDoor();
    void OpenVault();
    void KnockDownGuard();
    void BlowRearExit();
    void FinishBradBeat();
};
