// Undermined - player controller.

#include "Player/UMDPlayerController.h"
#include "Player/UMDAutoplayComponent.h"
#include "Feedback/UMDFeedbackComponent.h"
#include "UI/UMDHUDWidget.h"
#include "Core/UMDWorld.h"
#include "Undermined.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/LocalPlayer.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "FactoryKit/FactoryFlowSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"

AUMDPlayerController::AUMDPlayerController()
{
	HUDWidgetClass = UUMDHUDWidget::StaticClass();
	Feedback = CreateDefaultSubobject<UUMDFeedbackComponent>(TEXT("Feedback"));
	Autoplay = CreateDefaultSubobject<UUMDAutoplayComponent>(TEXT("Autoplay"));
}

bool AUMDPlayerController::IsBotDriving() const
{
	const IUMDMatchInfo* M = UMD::Match(this);
	return M && M->UMD_IsAutoplay();
}

bool AUMDPlayerController::IsPlaying() const
{
	return UMD::IsPlaying(this);
}

IUMDDefenderControls* AUMDPlayerController::Defender() const
{
	return GetPawn() ? Cast<IUMDDefenderControls>(GetPawn()) : nullptr;
}

void AUMDPlayerController::Light(FName Key, bool bSimulated)
{
	if (UUMDEventHub* Hub = UMD::Hub(this))
	{
		Hub->OnInput.Broadcast(Key, bSimulated);
	}
}

void AUMDPlayerController::BuildInput()
{
	if (Mapping)
	{
		return;
	}
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Undermined"));
	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, Name);
		A->ValueType = Type;
		return A;
	};
	// WASD -> 2D axis (X = right, Y = forward).
	MoveAction = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	{
		FEnhancedActionKeyMapping& W = Mapping->MapKey(MoveAction, EKeys::W);
		UInputModifierSwizzleAxis* SwizzleW = NewObject<UInputModifierSwizzleAxis>(this);
		SwizzleW->Order = EInputAxisSwizzle::YXZ;
		W.Modifiers.Add(SwizzleW);
		FEnhancedActionKeyMapping& S = Mapping->MapKey(MoveAction, EKeys::S);
		UInputModifierSwizzleAxis* SwizzleS = NewObject<UInputModifierSwizzleAxis>(this);
		SwizzleS->Order = EInputAxisSwizzle::YXZ;
		S.Modifiers.Add(SwizzleS);
		S.Modifiers.Add(NewObject<UInputModifierNegate>(this));
		Mapping->MapKey(MoveAction, EKeys::D);
		FEnhancedActionKeyMapping& A = Mapping->MapKey(MoveAction, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}
	LookAction = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	Mapping->MapKey(LookAction, EKeys::Mouse2D);
	BowlAction = MakeAction(TEXT("IA_Bowl"), EInputActionValueType::Boolean);
	Mapping->MapKey(BowlAction, EKeys::E);
	DigAction = MakeAction(TEXT("IA_Dig"), EInputActionValueType::Boolean);
	Mapping->MapKey(DigAction, EKeys::SpaceBar);
	RestartAction = MakeAction(TEXT("IA_Restart"), EInputActionValueType::Boolean);
	Mapping->MapKey(RestartAction, EKeys::R);
	ZoomAction = MakeAction(TEXT("IA_Zoom"), EInputActionValueType::Axis1D);
	Mapping->MapKey(ZoomAction, EKeys::MouseWheelAxis);
	SurveyAction = MakeAction(TEXT("IA_Survey"), EInputActionValueType::Boolean);
	Mapping->MapKey(SurveyAction, EKeys::RightMouseButton);
	MenuAction = MakeAction(TEXT("IA_Menu"), EInputActionValueType::Boolean);
	Mapping->MapKey(MenuAction, EKeys::Escape);
}

void AUMDPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	BuildInput();
	if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Sub->AddMappingContext(Mapping, 0);
	}
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUMDPlayerController::OnMove);
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AUMDPlayerController::OnLook);
		EIC->BindAction(BowlAction, ETriggerEvent::Started, this, &AUMDPlayerController::OnBowl);
		EIC->BindAction(DigAction, ETriggerEvent::Started, this, &AUMDPlayerController::OnDig);
		EIC->BindAction(RestartAction, ETriggerEvent::Started, this, &AUMDPlayerController::OnRestart);
		EIC->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AUMDPlayerController::OnZoom);
		EIC->BindAction(SurveyAction, ETriggerEvent::Started, this, &AUMDPlayerController::OnSurvey);
		EIC->BindAction(SurveyAction, ETriggerEvent::Completed, this, &AUMDPlayerController::OnSurveyEnd);
		EIC->BindAction(MenuAction, ETriggerEvent::Started, this, &AUMDPlayerController::OnMenu);
	}
}

void AUMDPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	SetControlRotation(FRotator(ReadyPitch, CameraYaw, 0.0f));
	WantArm = PlayArm;
	if (!HUDWidget && IsLocalController() && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UUMDHUDWidget>(this, HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport();
			UE_LOG(LogUMD, Display, TEXT("[UMD] HUD created and added to the viewport."));
		}
	}
}

void AUMDPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	// The camera keeps a high fixed pitch over the courtyard (lower during the countdown); only the yaw orbits.
	const IUMDMatchInfo* Match = UMD::Match(this);
	static const bool bPortrait = FParse::Param(FCommandLine::Get(), TEXT("UMDPortrait"));
	const FRotator R = GetControlRotation();
	float WantPitch = bPortrait ? -10.0f : (Match && Match->UMD_GetState() == EUMDState::Ready ? ReadyPitch : CameraPitch);
	// Never look through a wall: tilt steeper until the line from the defender to the camera is clear.
	// Survey: held by the player (right mouse), or by the bot while it stands reading rings.
	const UUMDAutoplayComponent* Bot = FindComponentByClass<UUMDAutoplayComponent>();
	const bool bBotSurvey = IsBotDriving() && Bot && Bot->WantsSurvey();
	if (bBotSurvey && !bBotSurveyLit)
	{
		Light(UMD::KeySurvey, true);
	}
	bBotSurveyLit = bBotSurvey;
	const bool bSurvey = !bPortrait && Match && Match->UMD_GetState() == EUMDState::Active && (bSurveyHeld || bBotSurvey);
	if (bSurvey)
	{
		WantPitch = SurveyPitch;
	}
	// Digging: push in close and flatter so the frame cuts above her boots (user 2026-11-12: "zoom in a little so foot
	// aren't visible while digging").
	const IUMDDefenderControls* DigDef = GetPawn() ? Cast<IUMDDefenderControls>(GetPawn()) : nullptr;
	const bool bDigView = !bPortrait && !bSurvey && DigDef && DigDef->UMD_IsDigging();
	if (bDigView)
	{
		WantPitch = DigPitch;
	}
	// The bot's camera swings behind its direction of travel, like a player steering with the mouse.
	FRotator Ctrl = R;
	if (IsBotDriving() && GetPawn() && GetPawn()->GetVelocity().Size2D() > BotYawFollowMinSpeed)
	{
		const float TargetYaw = GetPawn()->GetVelocity().Rotation().Yaw;
		Ctrl.Yaw = FMath::FixedTurn(R.Yaw, TargetYaw, FMath::Abs(FMath::FindDeltaAngleDegrees(R.Yaw, TargetYaw)) * FMath::Min(1.0f, BotYawFollowSpeed * DeltaTime));
	}
	else if (IsBotDriving() && GetPawn())
	{
		// Standing (digging, reading): if the camera behind the defender is blocked (her back to the keep), swing to the
		// clearest direction rather than letting the boom crush into her (video 50 s) or tilting steeply over the walls
		// (that tilt cost frame hitches in the glitch log).
		const USpringArmComponent* Arm = GetPawn()->FindComponentByClass<USpringArmComponent>();
		const float Len = Arm ? Arm->TargetArmLength : PlayArm;
		const FVector Pivot = GetPawn()->GetActorLocation() + FVector(0.0f, 0.0f, 70.0f);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(UMDBotCameraClear), false, GetPawn());
		auto Clearance = [&](float Yaw)
		{
			FHitResult Hit;
			const FVector End = Pivot - FRotator(WantPitch, Yaw, 0.0f).Vector() * Len;
			return GetWorld()->SweepSingleByChannel(Hit, Pivot, End, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(14.0f), Q) ? Hit.Distance : Len;
		};
		if (Clearance(R.Yaw) < Len * BotClearFraction)
		{
			float BestYaw = R.Yaw, Best = 0.0f;
			for (int32 k = 1; k < 8; ++k)
			{
				const float Yaw = R.Yaw + k * 45.0f;
				const float C = Clearance(Yaw);
				if (C > Best + 1.0f) { Best = C; BestYaw = Yaw; }
			}
			BotClearYaw = BestYaw;
			bBotClearYaw = true;
		}
		if (bBotClearYaw)
		{
			Ctrl.Yaw = FMath::FixedTurn(R.Yaw, BotClearYaw, BotClearTurnRate * DeltaTime);
			if (FMath::Abs(FMath::FindDeltaAngleDegrees(Ctrl.Yaw, BotClearYaw)) < 1.0f) { bBotClearYaw = false; }
		}
	}
	static const bool bNoTilt = FParse::Param(FCommandLine::Get(), TEXT("UMDNoTilt")); // QA A/B switch
	if (bTiltToClearWalls && !bNoTilt && !bPortrait && GetPawn())
	{
		const USpringArmComponent* Boom = GetPawn()->FindComponentByClass<USpringArmComponent>();
		const float Arm = Boom ? Boom->TargetArmLength : 2500.0f;
		const FVector Eye = GetPawn()->GetActorLocation() - FVector(0, 0, 70.0f);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(UMDCameraClear), false, GetPawn());
		for (float P = WantPitch; P >= MaxClearPitch; P -= 3.0f)
		{
			const FVector Cam = Eye - FRotator(P, R.Yaw, 0.0f).Vector() * Arm;
			FHitResult Hit;
			if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Cam, ECC_Camera, Q))
			{
				WantPitch = P;
				break;
			}
			WantPitch = P;
		}
	}
	const float Pitch = FMath::FInterpTo(FRotator::NormalizeAxis(R.Pitch), WantPitch, DeltaTime, bSurvey ? SurveyBlendSpeed : PitchBlendSpeed);
	// QA only: -UMDPortraitYaw=<deg> orbits the portrait camera to a fixed angle off the defender's facing.
	static float PortraitYaw = -1000.0f;
	static const bool bPortraitYaw = bPortrait && FParse::Value(FCommandLine::Get(), TEXT("UMDPortraitYaw="), PortraitYaw);
	const float UseYaw = (bPortraitYaw && GetPawn()) ? GetPawn()->GetActorRotation().Yaw + PortraitYaw : Ctrl.Yaw;
	SetControlRotation(FRotator(Pitch, UseYaw, 0.0f));
	if (USpringArmComponent* Boom = GetPawn() ? GetPawn()->FindComponentByClass<USpringArmComponent>() : nullptr)
	{
		const bool bReady = Match && Match->UMD_GetState() == EUMDState::Ready;
		const float Arm = bPortrait ? 320.0f : (bSurvey ? SurveyArm : (bReady ? ReadyArm : (bDigView ? DigArm : WantArm)));
		Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength, Arm, DeltaTime, bReady ? 6.0f : SurveyBlendSpeed);
	}
	MoveLightClock -= DeltaTime;
}

void AUMDPlayerController::OnMove(const FInputActionValue& Value)
{
	if (IsBotDriving() || !IsPlaying())
	{
		return;
	}
	const IUMDDefenderControls* D = Defender();
	if (D && D->UMD_IsBusy())
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	if (MoveLightClock <= 0.0f && !Axis.IsNearlyZero())
	{
		MoveLightClock = 0.2f;
		Light(UMD::KeyMove, false);
	}
	if (APawn* P = GetPawn())
	{
		const FRotator Yaw(0.0f, GetControlRotation().Yaw, 0.0f);
		P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis.Y);
		P->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
	}
}

void AUMDPlayerController::OnZoom(const FInputActionValue& Value)
{
	WantArm = FMath::Clamp(WantArm - Value.Get<float>() * ZoomStep, MinArm, MaxArm);
}

void AUMDPlayerController::OnSurvey(const FInputActionValue& Value)
{
	if (IsBotDriving())
	{
		return;
	}
	bSurveyHeld = true;
	Light(UMD::KeySurvey, false);
}

void AUMDPlayerController::OnSurveyEnd(const FInputActionValue& Value)
{
	bSurveyHeld = false;
}

void AUMDPlayerController::OnMenu(const FInputActionValue& Value)
{
	if (UFactoryFlowSubsystem* Flow = UFactoryFlowSubsystem::Get(this))
	{
		Flow->ReturnToMenu();
	}
}

void AUMDPlayerController::OnLook(const FInputActionValue& Value)
{
	if (IsBotDriving())
	{
		return;
	}
	AddYawInput(Value.Get<FVector2D>().X * MouseYawSensitivity * UFactoryFlowSubsystem::GetMouseSensitivity());
}

void AUMDPlayerController::OnBowl(const FInputActionValue& Value)
{
	if (IsBotDriving() || !IsPlaying())
	{
		return;
	}
	Light(UMD::KeyBowl, false);
	if (IUMDDefenderControls* D = Defender())
	{
		D->UMD_UseBowl();
	}
}

void AUMDPlayerController::OnDig(const FInputActionValue& Value)
{
	if (IsBotDriving() || !IsPlaying())
	{
		return;
	}
	Light(UMD::KeyDig, false);
	if (IUMDDefenderControls* D = Defender())
	{
		D->UMD_StartDig();
	}
}

void AUMDPlayerController::OnRestart(const FInputActionValue& Value)
{
	if (IsBotDriving())
	{
		return; // unattended runs restart on their own; stray keys must not interrupt them
	}
	IUMDMatchInfo* Match = UMD::Match(this);
	if (Match && (Match->UMD_GetState() == EUMDState::Victory || Match->UMD_GetState() == EUMDState::Defeat))
	{
		Light(UMD::KeyRestart, false);
		Match->UMD_RequestRestart();
	}
}

void AUMDPlayerController::UMD_BotMove(const FVector& WorldDirection, float Scale)
{
	APawn* P = GetPawn();
	const IUMDDefenderControls* D = Defender();
	if (!P || !IsPlaying() || Scale <= 0.01f || (D && D->UMD_IsBusy()))
	{
		return;
	}
	P->AddMovementInput(FVector(WorldDirection.X, WorldDirection.Y, 0.0f).GetSafeNormal(), Scale);
	if (MoveLightClock <= 0.0f)
	{
		MoveLightClock = 0.2f;
		Light(UMD::KeyMove, true);
	}
}

bool AUMDPlayerController::UMD_BotBowl()
{
	Light(UMD::KeyBowl, true);
	IUMDDefenderControls* D = Defender();
	return D && IsPlaying() && D->UMD_UseBowl();
}

bool AUMDPlayerController::UMD_BotDig()
{
	Light(UMD::KeyDig, true);
	IUMDDefenderControls* D = Defender();
	return D && IsPlaying() && D->UMD_StartDig();
}
