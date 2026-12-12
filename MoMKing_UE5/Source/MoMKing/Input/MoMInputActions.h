#pragma once
#include "CoreMinimal.h"
#include "Settings/MoMTypes.h"

/**
 * Game action names + default keys, taken from the settings PPTX slides 7-10.
 * GUESS: the slides list the keys (O B P S M E F U T) and the actions but the pairing
 * is not 100% clear from the text, so check them in game. All are remappable.
 */
namespace MoMInput
{
	// Camera / map
	static const FName MoveUp      = TEXT("MoveUp");        // سهم فوق
	static const FName MoveDown    = TEXT("MoveDown");      // سهم تحت
	static const FName MoveLeft    = TEXT("MoveLeft");      // سهم يسار
	static const FName MoveRight   = TEXT("MoveRight");     // سهم يمين
	static const FName RotateLeft  = TEXT("RotateLeft");
	static const FName RotateRight = TEXT("RotateRight");
	static const FName ZoomIn      = TEXT("ZoomIn");        // تحكم بحجم الخريطة
	static const FName ZoomOut     = TEXT("ZoomOut");
	// Units
	static const FName Grab        = TEXT("Grab");          // إمساك الشخصية
	static const FName Command     = TEXT("Command");       // بأمر الشخصية
	static const FName GoToTower   = TEXT("GoToTower");     // الذهاب للأبراج
	static const FName GoToUnit    = TEXT("GoToUnit");      // الذهاب للشخصية
	// Game
	static const FName Settings    = TEXT("Settings");      // إعدادات
	static const FName Upgrade     = TEXT("Upgrade");       // تطوير
	static const FName Pause       = TEXT("Pause");         // توقيف اللعبة
	static const FName SummonElite = TEXT("SummonElite");   // إستدعاء مطور
	static const FName ArenaMonsters = TEXT("ArenaMonsters"); // وحوش الساحة
	static const FName Towers      = TEXT("Towers");        // أبراج
	static const FName SummonElements = TEXT("SummonElements"); // إستدعاء العناصر
	static const FName EndTurn     = TEXT("EndTurn");       // إنهاء الدور
	static const FName Screenshot  = TEXT("Screenshot");
	static const FName Confirm     = TEXT("Confirm");       // دخول / إختيار
	static const FName Back        = TEXT("Back");

	/** Ordered list for the remap screen, with Arabic labels. */
	struct FActionInfo { FName Name; const TCHAR* LabelAr; };
	MOMKING_API const TArray<FActionInfo>& GetRemappableActions();

	MOMKING_API TArray<FMoMKeyBinding> GetDefaultBindings();

	/** Label for a gamepad key in the chosen style (Xbox: A/B/X/Y, PlayStation: إكس/دائرة/مربع/مثلث). */
	MOMKING_API FText GetKeyLabel(const FKey& Key, EMoMGamepadType Style);
}
