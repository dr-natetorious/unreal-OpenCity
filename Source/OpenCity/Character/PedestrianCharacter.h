#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/CharacterVariant.h"
#include "PedestrianCharacter.generated.h"

class UStaticMeshComponent;

// Lego-style pedestrian NPC. Patrols A↔B on a sidewalk segment.
// Spawned and destroyed by ACityBlockActor alongside buildings.
UCLASS()
class OPENCITY_API APedestrianCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    APedestrianCharacter();

    // Set the patrol route and walk speed. Teleports to WaypointA immediately.
    void InitPatrol(FVector A, FVector B, float SpeedCmS);

    // Stamp a color variant onto the minifig mesh components.
    void ApplyVariant(const FCharacterVariant& Variant);

    virtual void Tick(float DeltaSeconds) override;

#if WITH_AUTOMATION_TESTS
    FVector Test_GetCurrentWaypoint() const;
#endif

private:
    FVector WaypointA = FVector::ZeroVector;
    FVector WaypointB = FVector::ZeroVector;
    int32   CurrentTarget = 1;
    float   WaypointReachRadiusCm = 60.f;

    // ── Lego minifig mesh components ─────────────────────────────────────────
    UPROPERTY(VisibleAnywhere, Category="OpenCity|Mesh")
    TObjectPtr<UStaticMeshComponent> TorsoMesh;

    UPROPERTY(VisibleAnywhere, Category="OpenCity|Mesh")
    TObjectPtr<UStaticMeshComponent> HipsMesh;

    UPROPERTY(VisibleAnywhere, Category="OpenCity|Mesh")
    TObjectPtr<UStaticMeshComponent> LeftLegMesh;

    UPROPERTY(VisibleAnywhere, Category="OpenCity|Mesh")
    TObjectPtr<UStaticMeshComponent> RightLegMesh;

    UPROPERTY(VisibleAnywhere, Category="OpenCity|Mesh")
    TObjectPtr<UStaticMeshComponent> LeftArmMesh;

    UPROPERTY(VisibleAnywhere, Category="OpenCity|Mesh")
    TObjectPtr<UStaticMeshComponent> RightArmMesh;

    UPROPERTY(VisibleAnywhere, Category="OpenCity|Mesh")
    TObjectPtr<UStaticMeshComponent> HeadMesh;
};
