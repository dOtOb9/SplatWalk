#pragma once

#include "CoreMinimal.h"

struct FMeasureSpan
{
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;

	double LengthCm() const { return FVector::Distance(Start, End); }
	double HorizontalCm() const { return FVector::Dist2D(Start, End); }
	double VerticalCm() const { return FMath::Abs(End.Z - Start.Z); }
	FVector Midpoint() const { return (Start + End) * 0.5; }
};

namespace MeasureMath
{
	SPLATMEASURE_API FString FormatLength(double Centimeters);
}
