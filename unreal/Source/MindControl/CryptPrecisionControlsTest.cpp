#include "CryptPrecisionControls.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCryptPrecisionControlsTest,"MindControl.Controls.Precision",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCryptPrecisionControlsTest::RunTest(const FString& Parameters)
{
 using namespace CryptPrecision;
 TestTrue(TEXT("Centered stick is zero"),RadialStick(FVector2D(.02,.02)).IsNearlyZero());
 TestTrue(TEXT("Tiny deliberate input is preserved"),RadialStick(FVector2D(.15,0)).X>0.);
 TestTrue(TEXT("Full input reaches full speed"),FMath::IsNearlyEqual(RadialStick(FVector2D(1,0)).Size(),1.));
 TestTrue(TEXT("Diagonal input cannot exceed full speed"),RadialStick(FVector2D(1,1)).Size()<=1.+KINDA_SMALL_NUMBER);
 TestTrue(TEXT("Diagonal direction is preserved"),FMath::IsNearlyEqual(RadialStick(FVector2D(.4,.4)).X,RadialStick(FVector2D(.4,.4)).Y));
 TestTrue(TEXT("Camera is symmetric"),FMath::IsNearlyEqual(CameraAxis(-.5f),-CameraAxis(.5f)));
 TestTrue(TEXT("Camera centered"),CameraAxis(.02f)==0.f);
 return true;
}
#endif
