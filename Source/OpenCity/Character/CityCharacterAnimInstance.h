#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CityCharacterAnimInstance.generated.h"

/**
 * C++ base for ABP_CityCharacter.
 *
 * Owns the locomotion state that the AnimGraph reads.
 * Set ABP_CityCharacter's parent class to this in:
 *   Class Settings → Parent Class → CityCharacterAnimInstance
 * Then delete all EventGraph nodes — NativeUpdateAnimation() handles it.
 */
UCLASS()
class OPENCITY_API UCityCharacterAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    /** Horizontal speed in cm/s, read by the BlendSpace1D X axis. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OpenCity|Animation")
    float Speed = 0.f;

protected:
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};
