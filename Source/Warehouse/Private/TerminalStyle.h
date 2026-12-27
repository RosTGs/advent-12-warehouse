#pragma once
#include "CoreMinimal.h"

// Figma: Warehouse palette, address terminal 3:315. Values are authored in sRGB.
namespace WarehouseStyle
{
inline const FLinearColor Deck=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("06212B")));
inline const FLinearColor Shade=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("03191F")));
inline const FLinearColor Mint=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("94D8C8")));
inline const FLinearColor Ink=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("FFF8E6")));
inline const FLinearColor Gold=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("FFB627")));
inline const FLinearColor Sea=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("28545B")));
inline const FLinearColor Dim=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("88B3AF")));
inline const FLinearColor Warn=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("FF9663")));
inline const FLinearColor Check=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("74EAA0")));
}
