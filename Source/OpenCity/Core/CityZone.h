#pragma once
#include "CoreMinimal.h"
#include "Core/BuildingPlacer.h"

// City zone types — each district (DistrictSize x DistrictSize cells) gets one type.
// Origin district (0,0) is always Downtown.

enum class ECityZoneType : uint8 { Downtown, Suburb, Industrial, Park };

struct FCityZoneMap
{
    // How many cells per district side. 5 cells = 500m per district.
    static constexpr int32 DistrictSize = 5;

    static ECityZoneType GetZoneType(int32 CX, int32 CY)
    {
        const int32 DX = FMath::FloorToInt((float)CX / DistrictSize);
        const int32 DY = FMath::FloorToInt((float)CY / DistrictSize);

        // Origin district is always Downtown
        if (DX == 0 && DY == 0) return ECityZoneType::Downtown;

        // Hash district coord to zone type (3 non-Downtown types)
        const uint32 H = HashDistrict(DX, DY);
        switch (H % 3)
        {
        case 0:  return ECityZoneType::Suburb;
        case 1:  return ECityZoneType::Industrial;
        default: return ECityZoneType::Park;
        }
    }

    static FBuildingPlacerParams GetBuildingParams(ECityZoneType Zone)
    {
        FBuildingPlacerParams P;
        switch (Zone)
        {
        case ECityZoneType::Downtown:
            P.MinHeightM = 20.f;
            P.MaxHeightM = 120.f;
            P.MinWidthM  = 10.f;
            P.MaxWidthM  = 25.f;
            P.GapM       = 1.f;
            break;
        case ECityZoneType::Suburb:
            P.MinHeightM = 3.f;
            P.MaxHeightM = 10.f;
            P.MinWidthM  = 6.f;
            P.MaxWidthM  = 14.f;
            P.GapM       = 4.f;
            break;
        case ECityZoneType::Industrial:
            P.MinHeightM = 6.f;
            P.MaxHeightM = 20.f;
            P.MinWidthM  = 15.f;
            P.MaxWidthM  = 35.f;
            P.GapM       = 2.f;
            break;
        case ECityZoneType::Park:
            P.MinHeightM = 0.f;
            P.MaxHeightM = 0.f; // no buildings
            P.MinWidthM  = 0.f;
            P.MaxWidthM  = 0.f;
            break;
        }
        return P;
    }

private:
    static uint32 HashDistrict(int32 DX, int32 DY)
    {
        uint32 H = (uint32)(DX * 2654435761u) ^ (uint32)(DY * 2246822519u);
        H ^= H >> 16; H *= 0x45d9f3b; H ^= H >> 16;
        return H;
    }
};
