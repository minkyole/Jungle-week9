#include "EnginePCH.h"
#include "AccelerationInputComponent.h"
#include "PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Collision/FPhysSceneChaos.h"
#include "Collision/FPBDRigidsSolver.h"
#include "Collision/Ray.h"
#include <algorithm>
#include <cmath>

UAccelerationInputComponent::UAccelerationInputComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = ETickingGroup::PrePhysics;
}

void UAccelerationInputComponent::TickComponent(float DeltaTime)
{
	Super::TickComponent(DeltaTime);
	bBoosting = false;
	SteeringInput = 0.0f;
	UPrimitiveComponent* Body = GetOwner() ? Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent()) : nullptr;
	if (!Body) return;
	// 뷰포트 포커스를 잃으면 Controller 입력이 초기화되는 기존 경로를 사용한다.
	const APlayerController* Controller = GetWorld() ? GetWorld()->GetPlayerController() : nullptr;
	const float ForwardAxis = Controller
		? float(Controller->IsInputKeyDown(EKeyCode::W)) - float(Controller->IsInputKeyDown(EKeyCode::S)) : 0.0f;
	const float SteeringAxis = Controller
		? float(Controller->IsInputKeyDown(EKeyCode::D)) - float(Controller->IsInputKeyDown(EKeyCode::A)) : 0.0f;
	FRotator Rotation = Body->GetWorldRotation();
	const FVector PreviousForward = FRotator(0.0f, Rotation.Yaw, 0.0f).Quaternion().GetForwardVector();
	FVector Velocity = FVector::ZeroVector;
	if (GetWorld())
		for (const auto& State : GetWorld()->GetPhysicsScene().GetSolver().GetResultTransforms())
			if (GetWorld()->GetPhysicsScene().FindPrimitive(State.BodyId) == Body) Velocity = State.LinearVelocity;
	const FVector HorizontalVelocity(Velocity.X, Velocity.Y, 0.0f);
	const float HorizontalSpeed = HorizontalVelocity.Length();
	const float SteeringScale = std::isfinite(SteeringSpeedScale) && SteeringSpeedScale > 0.0f
		? 1.0f / (1.0f + HorizontalSpeed / SteeringSpeedScale) : 1.0f;
	SteeringInput = SteeringAxis * SteeringScale;
	if (SteeringAxis != 0.0f && std::isfinite(SteeringRate) && std::isfinite(DeltaTime) && DeltaTime > 0.0f)
	{
		Rotation.Yaw = std::remainder(Rotation.Yaw + SteeringAxis * std::max(0.0f, SteeringRate) * SteeringScale * DeltaTime, 360.0f);
		Body->MoveComponent(FVector::ZeroVector, Rotation, false);
	}
	const FVector Forward = FRotator(0.0f, Rotation.Yaw, 0.0f).Quaternion().GetForwardVector();
	const FVector Direction = Forward * ForwardAxis;
	const bool bBoostDown = Controller && (Controller->IsInputKeyDown(EKeyCode::Shift)
		|| Controller->IsInputKeyDown(EKeyCode::LShift) || Controller->IsInputKeyDown(EKeyCode::RShift));
	const float BoostScale = bBoostDown && std::isfinite(BoostMultiplier) ? std::max(1.0f, BoostMultiplier) : 1.0f;
	bBoosting = ForwardAxis != 0.0f && BoostScale > 1.0f && std::isfinite(AccelerationRate) && AccelerationRate != 0.0f;
	// 수평 이동만 부스트한다. 아래에서 적용하는 점프의 수직 가속도는 그대로 유지한다.
	FVector Acceleration = Direction * (AccelerationRate * BoostScale);
	float VerticalVelocity = 0.0f;
	const bool bGrounded = IsGrounded(Body, VerticalVelocity);
	if (bGrounded && HorizontalSpeed > 0.001f && std::isfinite(GroundGrip) && GroundGrip > 0.0f
		&& std::isfinite(DeltaTime) && DeltaTime > 0.0f)
	{
		// 지면에서만 속도 방향을 서서히 정렬한다. 후진 부호와 수직 속도는 유지한다.
		const float Sign = HorizontalVelocity.Dot(PreviousForward) < 0.0f ? -1.0f : 1.0f;
		const FVector TargetVelocity = Forward * (HorizontalSpeed * Sign);
		const float Alpha = 1.0f - std::exp(-GroundGrip * DeltaTime);
		Acceleration += (TargetVelocity - HorizontalVelocity) * (Alpha / DeltaTime);
	}
	const bool bControlDown = Controller && (Controller->IsInputKeyDown(EKeyCode::Control)
		|| Controller->IsInputKeyDown(EKeyCode::LControl) || Controller->IsInputKeyDown(EKeyCode::RControl));
	if (bControlDown && !bWasControlDown && std::isfinite(DeltaTime) && DeltaTime > 0.0f
		&& std::isfinite(JumpSpeed) && JumpSpeed > 0.0f && Body->IsGravityEnabled()
		&& bGrounded)
	{
		// 임시 점프: 한 Step의 가속도로 수직 속도를 JumpSpeed까지 올린다. 적분은 기존 Solver가 담당한다.
		Acceleration.Z = std::max(0.0f, JumpSpeed - VerticalVelocity) / DeltaTime;
	}
	bWasControlDown = bControlDown;
	Body->SetAcceleration(Acceleration);
}

bool UAccelerationInputComponent::IsGrounded(const UPrimitiveComponent* Body, float& OutVerticalVelocity) const
{
	UWorld* World = GetWorld();
	if (!World || Body->GetMotionType() != EPhysicsMotionType::Dynamic) return false;
	auto& Physics = World->GetPhysicsScene();
	for (const auto& State : Physics.GetSolver().GetResultTransforms())
		if (Physics.FindPrimitive(State.BodyId) == Body) OutVerticalVelocity = State.LinearVelocity.Z;
	if (OutVerticalVelocity > 0.1f) return false;
	for (const auto& Contact : Physics.GetSolver().GetCollisionResults())
	{
		if (Contact.Response != ECollisionResponse::Block) continue;
		if ((Physics.FindPrimitive(Contact.BodyIdA) == Body && Contact.Normal.Z < -0.5f)
			|| (Physics.FindPrimitive(Contact.BodyIdB) == Body && Contact.Normal.Z > 0.5f)) return true;
	}
	// 첫 프레임이나 접촉 경계에서는 바닥 바로 위의 짧은 하향 Sweep으로 보완한다.
	const FBox Bounds = Body->CalcBounds();
	const FVector Position = Body->GetWorldLocation();
	FHitResult Hit;
	return World->SweepSingle(FRay{ FVector(Position.X, Position.Y, Bounds.Min.Z + 0.12f), FVector(0,0,-1) },
		0.22f, 0.04f, Hit, Body->GetOwner(), Body) && Hit.Normal.Z > 0.5f;
}

void UAccelerationInputComponent::ClearAcceleration()
{
	bWasControlDown = false;
	bBoosting = false;
	SteeringInput = 0.0f;
	if (auto* Body = GetOwner() ? Cast<UPrimitiveComponent>(GetOwner()->GetRootComponent()) : nullptr)
		Body->SetAcceleration(FVector::ZeroVector);
}

void UAccelerationInputComponent::EndPlay()
{
	ClearAcceleration();
	Super::EndPlay();
}

void UAccelerationInputComponent::OnUnregister()
{
	ClearAcceleration();
	Super::OnUnregister();
}
