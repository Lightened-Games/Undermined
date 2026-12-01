// Undermined - player controller. Runtime Enhanced Input (no template Input folder): WASD move, mouse X orbits the
// camera, E bowl, Space dig, R restart on the end screens. Creates the HUD in OnPossess. The autoplay bot drives the
// same calls (Bot*), and every input (human or bot) lights its legend row through the event hub.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/UMDInterfaces.h"
#include "UMDPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class UUMDHUDWidget;
class UUMDFeedbackComponent;
class UUMDAutoplayComponent;
struct FInputActionValue;

UCLASS()
class UNDERMINED_API AUMDPlayerController : public APlayerController, public IUMDBotInput
{
	GENERATED_BODY()

public:
	AUMDPlayerController();

	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void PlayerTick(float DeltaTime) override;

	// IUMDBotInput: bot entry points (same effect as the keys).
	virtual void UMD_BotMove(const FVector& WorldDirection, float Scale) override;
	virtual bool UMD_BotBowl() override;
	virtual bool UMD_BotDig() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MouseYawSensitivity = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CameraPitch = -14.0f; // over the shoulder, above the knees (C1 default)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ReadyPitch = -14.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float CameraYaw = 90.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float PitchBlendSpeed = 3.0f;
	/** Arm length during the countdown (a wide establishing view of the castle) and the zoom range in play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ReadyArm = 430.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float PlayArm = 430.0f; // over the shoulder (D1-A, user 2026-11-09)
	/** Hold right mouse: the camera rises behind the defender so several rings can be read at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SurveyArm = 1350.0f;
	/** Close dig framing: waist-up, boots out of frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DigArm = 230.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float DigPitch = -6.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SurveyPitch = -40.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float SurveyBlendSpeed = 4.0f;
	/** While the bot drives, the camera swings behind its direction of travel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BotYawFollowSpeed = 2.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BotYawFollowMinSpeed = 120.0f;
	/** Bot standing still: if less than this fraction of the arm is clear behind her, swing to the clearest yaw. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BotClearFraction = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float BotClearTurnRate = 120.0f;
	/** Optional: tilt the camera steeply over walls behind the defender (off: it cost frame hitches; the bot swings yaw instead). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") bool bTiltToClearWalls = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MinArm = 320.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MaxArm = 750.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float ZoomStep = 60.0f;
	/** Steepest the camera tilts to see over a wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tuning") float MaxClearPitch = -72.0f;
	UPROPERTY(EditAnywhere, Category = "UI") TSubclassOf<UUMDHUDWidget> HUDWidgetClass;

private:
	void BuildInput();
	bool IsBotDriving() const;
	bool IsPlaying() const;
	class IUMDDefenderControls* Defender() const;
	void Light(FName Key, bool bSimulated);

	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnBowl(const FInputActionValue& Value);
	void OnDig(const FInputActionValue& Value);
	void OnRestart(const FInputActionValue& Value);
	void OnZoom(const FInputActionValue& Value);
	void OnSurvey(const FInputActionValue& Value);
	void OnSurveyEnd(const FInputActionValue& Value);
	void OnMenu(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UUMDFeedbackComponent> Feedback;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UUMDAutoplayComponent> Autoplay;
	UPROPERTY() TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> LookAction;
	UPROPERTY() TObjectPtr<UInputAction> BowlAction;
	UPROPERTY() TObjectPtr<UInputAction> DigAction;
	UPROPERTY() TObjectPtr<UInputAction> RestartAction;
	UPROPERTY() TObjectPtr<UInputAction> ZoomAction;
	UPROPERTY() TObjectPtr<UInputAction> SurveyAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuAction;
	float WantArm = 430.0f;
	bool bSurveyHeld = false;
	bool bBotClearYaw = false;
	float BotClearYaw = 0.0f;
	bool bBotSurveyLit = false;
	UPROPERTY() TObjectPtr<UUMDHUDWidget> HUDWidget;
	float MoveLightClock = 0.0f;
};
