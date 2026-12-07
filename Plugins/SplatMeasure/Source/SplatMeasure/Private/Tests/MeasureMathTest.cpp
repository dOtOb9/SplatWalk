#include "MeasureMath.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeasureFormatLengthTest, "SplatWalk.Measure.FormatLength", EAutomationTestFlags::EngineFilter | EAutomationTestFlags_ApplicationContextMask)

bool FMeasureFormatLengthTest::RunTest(const FString&)
{
	TestEqual(TEXT("short spans read in centimeters"), MeasureMath::FormatLength(45.67), FString(TEXT("45.7 cm")));
	TestEqual(TEXT("one meter switches to meters"), MeasureMath::FormatLength(100.0), FString(TEXT("1.00 m")));
	TestEqual(TEXT("long spans read in meters"), MeasureMath::FormatLength(1234.0), FString(TEXT("12.34 m")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeasureSpanTest, "SplatWalk.Measure.Span", EAutomationTestFlags::EngineFilter | EAutomationTestFlags_ApplicationContextMask)

bool FMeasureSpanTest::RunTest(const FString&)
{
	const FMeasureSpan Span{ FVector(0, 0, 0), FVector(300, 400, 120) };
	TestEqual(TEXT("length is the straight-line distance"), Span.LengthCm(), FVector(300, 400, 120).Size());
	TestEqual(TEXT("horizontal ignores height"), Span.HorizontalCm(), 500.0);
	TestEqual(TEXT("vertical is the height difference"), Span.VerticalCm(), 120.0);
	TestEqual(TEXT("midpoint is halfway"), Span.Midpoint(), FVector(150, 200, 60));
	return true;
}

#endif
