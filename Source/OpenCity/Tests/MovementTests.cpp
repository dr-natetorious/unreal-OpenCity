#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/TestWorldHelper.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Character/OpenCityCharacter.h"
#include "Vehicle/CarPawn.h"
#include "Character/CityCharacterAnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"

// Tier 3 — Movement tests. Runs headlessly; no rendering required.
// Auto-discovered by: Automation RunTests OpenCity
//
// All tests spawn their own temporary actors — no level content required.

static ACarPawn* SpawnTestCar(UWorld* W)
{
    FActorSpawnParameters P;
    P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    return W->SpawnActor<ACarPawn>(ACarPawn::StaticClass(),
        FVector(5000.f, 0.f, 100.f), FRotator::ZeroRotator, P);
}

// ── Enter car ────────────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCarEnterTest, "OpenCity.Movement.Car.EnterCar",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCarEnterTest::RunTest(const FString&)
{
    UWorld* W = GetTestWorld();
    if (!TestNotNull(TEXT("Game world exists"), W)) return false;

    APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
    if (!TestNotNull(TEXT("PlayerController"), PC)) return false;

    AOpenCityCharacter* Char = Cast<AOpenCityCharacter>(PC->GetPawn());
    if (!TestNotNull(TEXT("Player is AOpenCityCharacter"), Char)) return false;

    ACarPawn* Car = SpawnTestCar(W);
    if (!TestNotNull(TEXT("Test car spawned"), Car)) return false;

    Car->EnterCar(Char);

    TestTrue(TEXT("Car reports occupied after EnterCar"), Car->Test_IsOccupied());
    TestEqual(TEXT("PC now possesses car"), PC->GetPawn(), static_cast<APawn*>(Car));

    // Restore world state
    PC->Possess(Char);
    Char->SetActorHiddenInGame(false);
    Char->SetActorEnableCollision(true);
    Car->Destroy();

    return true;
}

// ── Exit car ─────────────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCarExitTest, "OpenCity.Movement.Car.ExitCar",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCarExitTest::RunTest(const FString&)
{
    UWorld* W = GetTestWorld();
    if (!TestNotNull(TEXT("Game world exists"), W)) return false;

    APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
    if (!TestNotNull(TEXT("PlayerController"), PC)) return false;

    AOpenCityCharacter* Char = Cast<AOpenCityCharacter>(PC->GetPawn());
    if (!TestNotNull(TEXT("Player is AOpenCityCharacter"), Char)) return false;

    ACarPawn* Car = SpawnTestCar(W);
    if (!TestNotNull(TEXT("Test car spawned"), Car)) return false;

    Car->EnterCar(Char);
    Car->Test_TriggerExit();

    TestFalse(TEXT("Car is unoccupied after exit"), Car->Test_IsOccupied());
    TestTrue(TEXT("PC re-possesses character after exit"),
        Cast<AOpenCityCharacter>(PC->GetPawn()) != nullptr);

    Car->Destroy();
    return true;
}

// ── Car moves on throttle ─────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCarMovesOnThrottle, "OpenCity.Movement.Car.MovesOnThrottle",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCarMovesOnThrottle::RunTest(const FString&)
{
    UWorld* W = GetTestWorld();
    if (!TestNotNull(TEXT("Game world exists"), W)) return false;

    APlayerController* PC = UGameplayStatics::GetPlayerController(W, 0);
    if (!TestNotNull(TEXT("PlayerController"), PC)) return false;

    AOpenCityCharacter* Char = Cast<AOpenCityCharacter>(PC->GetPawn());
    if (!TestNotNull(TEXT("Player is AOpenCityCharacter"), Char)) return false;

    ACarPawn* Car = SpawnTestCar(W);
    if (!TestNotNull(TEXT("Test car spawned"), Car)) return false;

    Car->EnterCar(Char);

    const FVector Before = Car->GetActorLocation();
    Car->Test_SetThrottle(1.0f);
    Car->Test_Tick(0.1f);  // 0.1 s at 1500 cm/s → ~150 cm forward
    const FVector After = Car->GetActorLocation();

    const float Moved = FVector::Dist(Before, After);
    TestTrue(FString::Printf(TEXT("Car moved %.1f cm (expected ~150 cm)"), Moved), Moved > 10.f);

    Car->Test_TriggerExit();
    Car->Destroy();
    return true;
}

// ── Character animation ───────────────────────────────────────────────────────
// These tests require ABP_CityCharacter to have UCityCharacterAnimInstance as
// its parent class (Class Settings → Parent Class in the editor).
// Until that editor step is done, the Cast below returns null and the test fails
// with a clear message — no silent skips.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharAnimSpeedZeroAtRest,
    "OpenCity.Movement.Character.AnimSpeedZeroAtRest",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCharAnimSpeedZeroAtRest::RunTest(const FString&)
{
    UWorld* W = GetTestWorld();
    if (!TestNotNull(TEXT("Game world exists"), W)) return false;

    AOpenCityCharacter* Char = Cast<AOpenCityCharacter>(
        UGameplayStatics::GetPlayerPawn(W, 0));
    if (!TestNotNull(TEXT("Player is AOpenCityCharacter"), Char)) return false;

    UCityCharacterAnimInstance* AI = Cast<UCityCharacterAnimInstance>(
        Char->GetMesh()->GetAnimInstance());
    if (!TestNotNull(
            TEXT("AnimInstance is UCityCharacterAnimInstance "
                 "(set ABP_CityCharacter parent class in editor)"), AI))
        return false;

    Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
    AI->UpdateAnimation(0.016f, false);

    TestTrue(FString::Printf(TEXT("Speed is ~0 at rest (got %.2f)"), AI->Speed),
             AI->Speed < 10.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharAnimSpeedNonZeroWhileMoving,
    "OpenCity.Movement.Character.AnimSpeedNonZeroWhileMoving",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCharAnimSpeedNonZeroWhileMoving::RunTest(const FString&)
{
    UWorld* W = GetTestWorld();
    if (!TestNotNull(TEXT("Game world exists"), W)) return false;

    AOpenCityCharacter* Char = Cast<AOpenCityCharacter>(
        UGameplayStatics::GetPlayerPawn(W, 0));
    if (!TestNotNull(TEXT("Player is AOpenCityCharacter"), Char)) return false;

    UCityCharacterAnimInstance* AI = Cast<UCityCharacterAnimInstance>(
        Char->GetMesh()->GetAnimInstance());
    if (!TestNotNull(
            TEXT("AnimInstance is UCityCharacterAnimInstance "
                 "(set ABP_CityCharacter parent class in editor)"), AI))
        return false;

    Char->GetCharacterMovement()->Velocity = FVector(300.f, 0.f, 0.f);
    AI->UpdateAnimation(0.016f, false);

    TestTrue(FString::Printf(TEXT("Speed > 0 while moving (got %.2f, injected 300 cm/s)"), AI->Speed),
             AI->Speed > 1.f);
    return true;
}
