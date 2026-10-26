#include "EnginePCH.h"
#include "VehicleWheelAnimationComponent.h"
#include "AccelerationInputComponent.h"
#include "StaticMeshComponent.h"
#include "Collision/FPhysSceneChaos.h"
#include "Collision/FPBDRigidsSolver.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include <algorithm>
#include <cmath>

UVehicleWheelAnimationComponent::UVehicleWheelAnimationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = ETickingGroup::PostPhysics;
}

void UVehicleWheelAnimationComponent::TickComponent(float DeltaTime)
{
	Super::TickComponent(DeltaTime);
	AActor* Vehicle = GetOwner();
	USceneComponent* Root = Vehicle ? Vehicle->GetRootComponent() : nullptr;
	if (!Root || !GetWorld() || !std::isfinite(DeltaTime) || DeltaTime <= 0.0f) return;
	FVector Velocity = FVector::ZeroVector;
	auto& Physics = GetWorld()->GetPhysicsScene();
	for (const auto& State : Physics.GetSolver().GetResultTransforms())
		if (Physics.FindPrimitive(State.BodyId) == Root) Velocity = State.LinearVelocity;
	const FVector Forward = FRotator(0.0f, Root->GetWorldRotation().Yaw, 0.0f).Quaternion().GetForwardVector();
	const float ForwardSpeed = Velocity.Dot(Forward);
	if (!std::isfinite(ForwardSpeed)) return;
	float SteeringInput = 0.0f;
	for (UActorComponent* Component : Vehicle->GetComponents())
		if (const auto* Input = Cast<UAccelerationInputComponent>(Component))
			if (Input->IsActive() && Input->IsComponentTickEnabled()) SteeringInput = Input->GetSteeringInput();
	const float TargetSteer = SteeringInput * (std::isfinite(MaxSteerAngle) ? std::clamp(MaxSteerAngle, 0.0f, 60.0f) : 25.0f);
	const float Alpha = std::isfinite(SteeringFollowSpeed) && SteeringFollowSpeed > 0.0f
		? 1.0f - std::exp(-SteeringFollowSpeed * DeltaTime) : 1.0f;
	SteeringAngle += (TargetSteer - SteeringAngle) * Alpha;
	for (UActorComponent* Component : Vehicle->GetComponents())
	{
		auto* Wheel = Cast<UStaticMeshComponent>(Component);
		if (!Wheel || !Wheel->GetName().starts_with("Vehicle_Wheel_") || !Wheel->GetMeshData()) continue;
		const FBox& Bounds = Wheel->GetMeshData()->AABB;
		// 원본 바퀴의 축은 로컬 Y. 실제 월드 크기를 반영해 이동 거리 / 반지름으로 회전한다.
		const float Radius = (Bounds.Max.Z - Bounds.Min.Z) * 0.5f * std::abs(Wheel->GetWorldScale3D().Z);
		if (!std::isfinite(Radius) || Radius <= 0.001f) continue;
		const FString Name = Wheel->GetName();
		if (!WheelStates.Contains(Name)) WheelStates.Add(Name, { Wheel->GetRelativeRotationQuat(), 0.0f });
		FWheelState& State = WheelStates[Name];
		State.Spin = std::remainder(State.Spin - ForwardSpeed * DeltaTime / Radius, 2.0f * PI);
		const FQuat Spin = FQuat::MakeFromAxisAngle(FVector(0,1,0), State.Spin);
		const FQuat Steer = FQuat::MakeFromAxisAngle(FVector(0,0,1),
			Name.starts_with("Vehicle_Wheel_Front") ? FMath::DegreesToRadians(SteeringAngle) : 0.0f);
		Wheel->SetRelativeRotation((Steer * State.BaseRotation * Spin).Normalized().ToFRotator());
	}
}

void UVehicleWheelAnimationComponent::RestoreWheels()
{
	if (GetOwner())
		for (UActorComponent* Component : GetOwner()->GetComponents())
			if (auto* Wheel = Cast<UStaticMeshComponent>(Component))
				if (const FWheelState* State = WheelStates.Find(Wheel->GetName()))
					Wheel->SetRelativeRotation(State->BaseRotation.ToFRotator());
	WheelStates.Reset();
	SteeringAngle = 0.0f;
}

void UVehicleWheelAnimationComponent::EndPlay()
{
	RestoreWheels();
	Super::EndPlay();
}

void UVehicleWheelAnimationComponent::OnUnregister()
{
	RestoreWheels();
	Super::OnUnregister();
}
