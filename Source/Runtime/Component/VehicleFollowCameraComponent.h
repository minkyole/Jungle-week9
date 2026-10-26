#pragma once
#include "ActorComponent.h"
#include "Math/Vector.h"

// 물리 갱신 후 위치와 Yaw를 부드럽게 추적하며 수평선을 유지하는 차량 카메라.
class UVehicleFollowCameraComponent : public UActorComponent
{
	DECLARE_CLASS(UVehicleFollowCameraComponent, UActorComponent)
	REFLECT_START(UVehicleFollowCameraComponent)
		PROPERTY(CameraOffset)
		PROPERTY(LookAtOffset)
		PROPERTY(RotationFollowSpeed)
		PROPERTY(PositionFollowSpeed)
		PROPERTY_RANGE(NormalFOV, 1.0f, 170.0f)
		PROPERTY_RANGE(BoostFOV, 1.0f, 170.0f)
		PROPERTY(FOVFollowSpeed)
	REFLECT_END()
public:
	UVehicleFollowCameraComponent();
	void BeginPlay() override;
	void TickComponent(float DeltaTime) override;
private:
	void UpdateCamera(float DeltaTime);
	FVector CameraOffset = FVector(-9.0f, 0.0f, 4.5f);
	FVector LookAtOffset = FVector(1.5f, 0.0f, 0.8f);
	float RotationFollowSpeed = 6.0f;
	float PositionFollowSpeed = 12.0f;
	float NormalFOV = 60.0f;
	float BoostFOV = 75.0f;
	float FOVFollowSpeed = 6.0f;
	float FollowYaw = 0.0f;
	FVector FollowPosition = FVector::ZeroVector;
	bool bInitialized = false;
};
