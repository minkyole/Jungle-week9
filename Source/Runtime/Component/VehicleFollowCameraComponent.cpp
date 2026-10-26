#include "EnginePCH.h"
#include "VehicleFollowCameraComponent.h"
#include "AccelerationInputComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include <algorithm>
#include <cmath>

UVehicleFollowCameraComponent::UVehicleFollowCameraComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = ETickingGroup::PostPhysics;
}

void UVehicleFollowCameraComponent::BeginPlay()
{
	Super::BeginPlay();
	bInitialized = false;
	UpdateCamera(0.0f);
}

void UVehicleFollowCameraComponent::TickComponent(float DeltaTime)
{
	Super::TickComponent(DeltaTime);
	UpdateCamera(DeltaTime);
}

void UVehicleFollowCameraComponent::UpdateCamera(float DeltaTime)
{
	AActor* Vehicle = GetOwner();
	APawn* CameraPawn = GetWorld() ? GetWorld()->GetPlayerPawn() : nullptr;
	if (!Vehicle || !Vehicle->GetRootComponent() || !CameraPawn) return;
	const FVector Position = Vehicle->GetRootComponent()->GetWorldLocation();
	const float TargetYaw = Vehicle->GetRootComponent()->GetWorldRotation().Yaw;
	bool bBoosting = false;
	for (UActorComponent* Component : Vehicle->GetComponents())
		if (const auto* Input = Cast<UAccelerationInputComponent>(Component))
			bBoosting |= Input->IsActive() && Input->IsComponentTickEnabled() && Input->IsBoosting();
	auto FollowAlpha = [DeltaTime](float Speed)
	{
		if (!std::isfinite(Speed) || Speed <= 0.0f) return 1.0f;
		return std::isfinite(DeltaTime) && DeltaTime > 0.0f ? 1.0f - std::exp(-Speed * DeltaTime) : 0.0f;
	};
	if (!bInitialized) FollowYaw = TargetYaw;
	else FollowYaw = std::remainder(FollowYaw + std::remainder(TargetYaw - FollowYaw, 360.0f) * FollowAlpha(RotationFollowSpeed), 360.0f);
	// 차량의 Pitch/Roll은 따라가지 않아 점프나 경사에서도 카메라가 기울지 않는다.
	const FQuat Rotation = FRotator(0.0f, FollowYaw, 0.0f).Quaternion();
	const FVector TargetPosition = Position + Rotation.RotateVector(CameraOffset);
	if (!bInitialized) FollowPosition = TargetPosition;
	else FollowPosition += (TargetPosition - FollowPosition) * FollowAlpha(PositionFollowSpeed);
	const FVector Direction = Position + Rotation.RotateVector(LookAtOffset) - FollowPosition;
	const FRotator ViewRotation(FMath::RadiansToDegrees(std::atan2(-Direction.Z,
		std::sqrt(Direction.X * Direction.X + Direction.Y * Direction.Y))),
		FMath::RadiansToDegrees(std::atan2(Direction.Y, Direction.X)), 0.0f);
	for (UActorComponent* Component : CameraPawn->GetComponents())
	{
		if (auto* Camera = Cast<UCameraComponent>(Component))
		{
			const float BaseFOV = std::isfinite(NormalFOV) ? std::clamp(NormalFOV, 1.0f, 170.0f) : 60.0f;
			const float TargetFOV = bBoosting && std::isfinite(BoostFOV) ? std::clamp(BoostFOV, BaseFOV, 170.0f) : BaseFOV;
			const float CurrentFOV = bInitialized && std::isfinite(Camera->GetFieldOfView()) ? Camera->GetFieldOfView() : BaseFOV;
			Camera->SetFieldOfView(CurrentFOV + (TargetFOV - CurrentFOV) * FollowAlpha(FOVFollowSpeed));
			Camera->SetExternalInputManaged(true);
			Camera->SetWorldLocation(FollowPosition);
			const USceneComponent* Parent = Camera->GetAttachParent();
			Camera->SetRelativeRotation(Parent
				? (Parent->GetWorldRotation().Quaternion().Inverse() * ViewRotation.Quaternion()).ToFRotator() : ViewRotation);
			bInitialized = true;
			return;
		}
	}
}
