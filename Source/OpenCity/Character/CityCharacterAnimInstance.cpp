#include "Character/CityCharacterAnimInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void UCityCharacterAnimInstance::NativeUpdateAnimation(float /*DeltaSeconds*/)
{
    if (const ACharacter* Owner = Cast<ACharacter>(TryGetPawnOwner()))
        Speed = Owner->GetCharacterMovement()->Velocity.Size2D();
    else
        Speed = 0.f;
}
