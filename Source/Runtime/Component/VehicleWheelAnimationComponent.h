#pragma once

#include "ActorComponent.h"
#include "Container/Map.h"
#include "Math/Quat.h"

// 중심 피벗으로 분리한 Vehicle_Wheel_* 메시의 시각적 회전만 담당한다.
class UVehicleWheelAnimationComponent : public UActorComponent
{
	DECLARE_CLASS(UVehicleWheelAnimationComponent, UActorComponent)
	REFLECT_START(UVehicleWheelAnimationComponent)
		PROPERTY_RANGE(MaxSteerAngle, 0.0f, 60.0f)
		PROPERTY(SteeringFollowSpeed)
	REFLECT_END()
public:
	UVehicleWheelAnimationComponent();
	~UVehicleWheelAnimationComponent() override { UnregisterComponent(); }
	void TickComponent(float DeltaTime) override;
	void EndPlay() override;
	void OnUnregister() override;
private:
	void RestoreWheels();
	struct FWheelState
	{
		FQuat BaseRotation;
		float Spin = 0.0f;
	};
	TMap<FString, FWheelState> WheelStates;
	float MaxSteerAngle = 25.0f;
	float SteeringFollowSpeed = 12.0f;
	float SteeringAngle = 0.0f;
};
