#include "MeasureMath.h"

namespace
{
	constexpr double CentimetersPerMeter = 100.0;
}

FString MeasureMath::FormatLength(double Centimeters)
{
	const double Magnitude = FMath::Abs(Centimeters);
	if (Magnitude < CentimetersPerMeter)
	{
		return FString::Printf(TEXT("%.1f cm"), Centimeters);
	}
	return FString::Printf(TEXT("%.2f m"), Centimeters / CentimetersPerMeter);
}
