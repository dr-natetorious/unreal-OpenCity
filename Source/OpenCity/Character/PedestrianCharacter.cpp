#include "Character/PedestrianCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/CharacterVariant.h"

APedestrianCharacter::APedestrianCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(20.f, 90.f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw   = false;
    bUseControllerRotationRoll  = false;

    GetCharacterMovement()->bOrientRotationToMovement  = true;
    GetCharacterMovement()->RotationRate               = FRotator(0.f, 360.f, 0.f);
    GetCharacterMovement()->MaxWalkSpeed               = 140.f;
    GetCharacterMovement()->MinAnalogWalkSpeed         = 20.f;
    GetCharacterMovement()->BrakingDecelerationWalking = 1000.f;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere"));

    auto MakeBox = [&](const TCHAR* Name, UStaticMesh* Mesh, FVector Loc, FVector Scale)
        -> UStaticMeshComponent*
    {
        UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        C->SetupAttachment(GetCapsuleComponent());
        C->SetRelativeLocation(Loc);
        C->SetRelativeScale3D(Scale);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (Mesh) C->SetStaticMesh(Mesh);
        return C;
    };

    // Lego minifig proportions (capsule half-height = 90cm):
    //   Cube default = 100×100×100 cm.  Scale drives actual size.
    //   Cylinder default = 100cm diameter × 100cm tall.
    //   Sphere default = 100cm diameter.

    // Torso: 40cm wide, 40cm deep, 50cm tall — sits centre of capsule
    TorsoMesh    = MakeBox(TEXT("Torso"),    CubeAsset.Object,     FVector(0, 0,  10), FVector(0.40f, 0.40f, 0.50f));
    // Hips: 38cm wide, 36cm deep, 18cm tall — just below torso
    HipsMesh     = MakeBox(TEXT("Hips"),     CubeAsset.Object,     FVector(0, 0, -30), FVector(0.38f, 0.36f, 0.18f));
    // Legs: two 18cm wide × 50cm tall blocks
    LeftLegMesh  = MakeBox(TEXT("LeftLeg"),  CubeAsset.Object,     FVector(0,  11, -62), FVector(0.18f, 0.18f, 0.50f));
    RightLegMesh = MakeBox(TEXT("RightLeg"), CubeAsset.Object,     FVector(0, -11, -62), FVector(0.18f, 0.18f, 0.50f));
    // Arms: small cylinders on torso sides
    LeftArmMesh  = MakeBox(TEXT("LeftArm"),  CylinderAsset.Object, FVector(0,  26, 10), FVector(0.10f, 0.10f, 0.36f));
    RightArmMesh = MakeBox(TEXT("RightArm"), CylinderAsset.Object, FVector(0, -26, 10), FVector(0.10f, 0.10f, 0.36f));
    // Head: sphere, Lego yellow
    HeadMesh     = MakeBox(TEXT("Head"),     SphereAsset.Object,   FVector(0,  0,  55), FVector(0.28f, 0.28f, 0.30f));
}

void APedestrianCharacter::ApplyVariant(const FCharacterVariant& Variant)
{
    FCharacterVariantLibrary::ApplyColor(TorsoMesh,    Variant.TorsoColor);
    FCharacterVariantLibrary::ApplyColor(LeftArmMesh,  Variant.TorsoColor);
    FCharacterVariantLibrary::ApplyColor(RightArmMesh, Variant.TorsoColor);
    FCharacterVariantLibrary::ApplyColor(HipsMesh,     Variant.LegColor);
    FCharacterVariantLibrary::ApplyColor(LeftLegMesh,  Variant.LegColor);
    FCharacterVariantLibrary::ApplyColor(RightLegMesh, Variant.LegColor);
    FCharacterVariantLibrary::ApplyColor(HeadMesh,     Variant.HeadColor);
}

void APedestrianCharacter::InitPatrol(FVector A, FVector B, float SpeedCmS)
{
    WaypointA = A;
    WaypointB = B;
    CurrentTarget = 1;
    GetCharacterMovement()->MaxWalkSpeed = SpeedCmS;
    SetActorLocation(A);
}

void APedestrianCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const FVector Target = (CurrentTarget == 0) ? WaypointA : WaypointB;
    const FVector Delta  = Target - GetActorLocation();
    const float   Dist   = Delta.Size2D();

    if (Dist < WaypointReachRadiusCm)
        CurrentTarget = 1 - CurrentTarget;
    else
        AddMovementInput(Delta.GetSafeNormal2D());
}

#if WITH_AUTOMATION_TESTS
FVector APedestrianCharacter::Test_GetCurrentWaypoint() const
{
    return (CurrentTarget == 0) ? WaypointA : WaypointB;
}
#endif
