#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"

// Lego-style character variant — torso color + leg color + optional hat/accessory.
// ApplyVariant() stamps color onto a set of mesh components via UMaterialInstanceDynamic.

enum class ECharacterHat  : uint8 { None, Cap, ConductorHat };
enum class ECharacterRole : uint8 { Civilian, Conductor, Student, UberDriver, Worker };

struct FCharacterVariant
{
    FLinearColor TorsoColor = FLinearColor(0.8f, 0.1f, 0.1f, 1.f); // red default
    FLinearColor LegColor   = FLinearColor(0.05f, 0.05f, 0.05f, 1.f); // dark
    FLinearColor HeadColor  = FLinearColor(1.f, 0.85f, 0.3f, 1.f);    // Lego yellow
    ECharacterHat Hat       = ECharacterHat::None;
};

struct FCharacterVariantLibrary
{
    // 6 Lego-palette torso colors
    static constexpr int32 NumColors = 6;
    static FLinearColor TorsoColors[NumColors];

    static FCharacterVariant FromSeed(uint32 Seed)
    {
        FCharacterVariant V;
        V.TorsoColor = TorsoColors[Seed % NumColors];
        return V;
    }

    static FCharacterVariant ForRole(ECharacterRole Role)
    {
        FCharacterVariant V;
        switch (Role)
        {
        case ECharacterRole::Conductor:
            V.TorsoColor = FLinearColor(0.05f, 0.05f, 0.4f, 1.f); // dark blue
            V.Hat        = ECharacterHat::ConductorHat;
            break;
        case ECharacterRole::Student:
            V.TorsoColor = FLinearColor(0.1f, 0.5f, 0.9f, 1.f);   // bright blue
            break;
        case ECharacterRole::UberDriver:
            V.TorsoColor = FLinearColor(0.05f, 0.05f, 0.05f, 1.f); // black
            break;
        case ECharacterRole::Worker:
            V.TorsoColor = FLinearColor(0.9f, 0.5f, 0.05f, 1.f);   // orange
            break;
        default: // Civilian — pick by hash
            V.TorsoColor = TorsoColors[1]; // blue
            break;
        }
        return V;
    }

    // Stamp BaseColor onto each mesh component via a dynamic material instance.
    static void ApplyColor(UStaticMeshComponent* Mesh, const FLinearColor& Color)
    {
        if (!Mesh) return;
        UMaterialInstanceDynamic* Mat = Mesh->CreateAndSetMaterialInstanceDynamic(0);
        if (Mat) Mat->SetVectorParameterValue(TEXT("BaseColor"), Color);
    }
};

inline FLinearColor FCharacterVariantLibrary::TorsoColors[FCharacterVariantLibrary::NumColors] = {
    FLinearColor(0.8f, 0.1f, 0.1f, 1.f),  // red
    FLinearColor(0.1f, 0.2f, 0.8f, 1.f),  // blue
    FLinearColor(0.9f, 0.8f, 0.05f, 1.f), // yellow
    FLinearColor(0.1f, 0.6f, 0.1f, 1.f),  // green
    FLinearColor(1.f,  1.f,  1.f,  1.f),  // white
    FLinearColor(0.9f, 0.4f, 0.05f, 1.f), // orange
};
