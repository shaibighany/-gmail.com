#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "MoMTypes.generated.h"

/** دقة الشاشة - Resolution presets from the settings PPTX (slide 2) */
UENUM(BlueprintType)
enum class EMoMResolution : uint8
{
	SD   UMETA(DisplayName = "SD (1280x720)"),
	FHD  UMETA(DisplayName = "FHD (1920x1080)"),
	UHD4K UMETA(DisplayName = "4K (3840x2160)"),
	UHD8K UMETA(DisplayName = "8K (7680x4320)")
};

/** التصوير: عادي أو تقنية النظارة (أحمر/أزرق) */
UENUM(BlueprintType)
enum class EMoMViewMode : uint8
{
	Normal3D   UMETA(DisplayName = "3D عادي"),
	Anaglyph   UMETA(DisplayName = "تقنية النظارة أحمر/أزرق")
};

/** Anaglyph colour style. HalfColor is gentler on the eyes (less retinal rivalry). */
UENUM(BlueprintType)
enum class EMoMAnaglyphStyle : uint8
{
	FullColor  UMETA(DisplayName = "ألوان كاملة"),
	HalfColor  UMETA(DisplayName = "نصف ألوان (مريح للعين)"),
	Gray       UMETA(DisplayName = "رمادي (أقل إجهاد)")
};

/** لقطات التصوير - camera shot presets (slides 3-4). Value = allowed orbit angle around the map. */
UENUM(BlueprintType)
enum class EMoMCameraShot : uint8
{
	Deg90   UMETA(DisplayName = "تصوير اللعبة 90"),
	Deg180  UMETA(DisplayName = "تصوير اللعبة 180"),
	Deg360  UMETA(DisplayName = "تصوير اللعبة 360"),
	Custom  UMETA(DisplayName = "مخصص")
};

/** أداة اللعب */
UENUM(BlueprintType)
enum class EMoMInputDevice : uint8
{
	KeyboardMouse UMETA(DisplayName = "لوحة المفاتيح والفأرة"),
	Gamepad       UMETA(DisplayName = "يد التحكم")
};

UENUM(BlueprintType)
enum class EMoMGamepadType : uint8
{
	Xbox        UMETA(DisplayName = "إكس بوكس"),
	PlayStation UMETA(DisplayName = "بلايستيشن")
};

/** One remappable binding. Action names are listed in MoMInputActions.h */
USTRUCT(BlueprintType)
struct FMoMKeyBinding
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite) FName Action;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite) FKey Key;
	/** true = this row belongs to the gamepad layout, false = keyboard/mouse layout */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite) bool bGamepad = false;

	FMoMKeyBinding() {}
	FMoMKeyBinding(FName InAction, FKey InKey, bool bInGamepad) : Action(InAction), Key(InKey), bGamepad(bInGamepad) {}
};
