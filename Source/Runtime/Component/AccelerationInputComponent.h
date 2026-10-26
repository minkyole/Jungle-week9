#pragma once

#include "ActorComponent.h"

// 테스트 차량의 전후 가속, Yaw 조향, 부스트와 점프 입력.
class UAccelerationInputComponent : public UActorComponent
{
	DECLARE_CLASS(UAccelerationInputComponent, UActorComponent)
	REFLECT_START(UAccelerationInputComponent)
		PROPERTY(AccelerationRate)
		PROPERTY(SteeringRate)
		PROPERTY(GroundGrip)
		PROPERTY(SteeringSpeedScale)
		PROPERTY(BoostMultiplier)
		PROPERTY(JumpSpeed)
	REFLECT_END()
public:
	UAccelerationInputComponent();
	~UAccelerationInputComponent() override { UnregisterComponent(); }
	void TickComponent(float DeltaTime) override;
	void EndPlay() override;
	void OnUnregister() override;
	bool IsBoosting() const { return bBoosting; }
	float GetSteeringInput() const { return SteeringInput; }
private:
	void ClearAcceleration();
	bool IsGrounded(const class UPrimitiveComponent* Body, float& OutVerticalVelocity) const;
	float AccelerationRate = 8.0f;
	float SteeringRate = 90.0f; // 초당 회전 각도(도).
	float GroundGrip = 10.0f; // 지면에서 진행 속도를 차량 전방으로 정렬하는 강도.
	float SteeringSpeedScale = 25.0f; // 고속 조향을 완화하는 기준 속도. 0이면 완화하지 않는다.
	float BoostMultiplier = 2.0f;
	float JumpSpeed = 7.0f;
	bool bWasControlDown = false;
	bool bBoosting = false;
	float SteeringInput = 0.0f;
};
