#include "Input/MoMInputActions.h"
#include "InputCoreTypes.h"

namespace MoMInput
{
const TArray<FActionInfo>& GetRemappableActions()
{
	static const TArray<FActionInfo> List = {
		{ MoveUp, TEXT("سهم فوق") }, { MoveDown, TEXT("سهم تحت") },
		{ MoveLeft, TEXT("سهم يسار") }, { MoveRight, TEXT("سهم يمين") },
		{ RotateLeft, TEXT("تدوير الكاميرا يسار") }, { RotateRight, TEXT("تدوير الكاميرا يمين") },
		{ ZoomIn, TEXT("تكبير الخريطة") }, { ZoomOut, TEXT("تصغير الخريطة") },
		{ Grab, TEXT("إمساك الشخصية") }, { Command, TEXT("بأمر الشخصية") },
		{ GoToTower, TEXT("الذهاب للأبراج") }, { GoToUnit, TEXT("الذهاب للشخصية") },
		{ Settings, TEXT("إعدادات") }, { Upgrade, TEXT("تطوير") }, { Pause, TEXT("توقيف اللعبة") },
		{ SummonElite, TEXT("إستدعاء مطور") }, { ArenaMonsters, TEXT("وحوش الساحة") },
		{ Towers, TEXT("أبراج") }, { SummonElements, TEXT("إستدعاء العناصر") },
		{ EndTurn, TEXT("إنهاء الدور") }, { Screenshot, TEXT("لقطة شاشة") },
		{ Confirm, TEXT("دخول / إختيار") }, { Back, TEXT("رجوع") },
	};
	return List;
}

TArray<FMoMKeyBinding> GetDefaultBindings()
{
	TArray<FMoMKeyBinding> B;
	auto K = [&B](FName A, const FKey& Key) { B.Emplace(A, Key, false); };
	auto G = [&B](FName A, const FKey& Key) { B.Emplace(A, Key, true); };

	// Keyboard + mouse (slides 6, 9, 10)
	K(MoveUp, EKeys::W);  K(MoveDown, EKeys::S);  K(MoveLeft, EKeys::A);  K(MoveRight, EKeys::D);
	K(RotateLeft, EKeys::Z); K(RotateRight, EKeys::C);
	K(ZoomIn, EKeys::MouseScrollUp); K(ZoomOut, EKeys::MouseScrollDown);
	K(Grab, EKeys::LeftMouseButton); K(Command, EKeys::RightMouseButton);
	K(GoToTower, EKeys::ThumbMouseButton); K(GoToUnit, EKeys::ThumbMouseButton2);
	K(Settings, EKeys::O); K(Upgrade, EKeys::U); K(Pause, EKeys::P);
	K(SummonElite, EKeys::B); K(ArenaMonsters, EKeys::M); K(Towers, EKeys::T);
	K(SummonElements, EKeys::E); K(EndTurn, EKeys::F);
	K(Screenshot, EKeys::F12); K(Confirm, EKeys::Enter); K(Back, EKeys::Escape);

	// Gamepad (slides 7-8). Left stick moves the camera too (fixed, not remappable).
	G(MoveUp, EKeys::Gamepad_DPad_Up); G(MoveDown, EKeys::Gamepad_DPad_Down);
	G(MoveLeft, EKeys::Gamepad_DPad_Left); G(MoveRight, EKeys::Gamepad_DPad_Right);
	G(RotateLeft, EKeys::Gamepad_LeftTrigger); G(RotateRight, EKeys::Gamepad_RightTrigger);
	G(ZoomIn, EKeys::Gamepad_RightThumbstick); G(ZoomOut, EKeys::Gamepad_LeftThumbstick);
	G(Grab, EKeys::Gamepad_FaceButton_Bottom); G(Command, EKeys::Gamepad_FaceButton_Right);
	G(GoToTower, EKeys::Gamepad_LeftShoulder); G(GoToUnit, EKeys::Gamepad_RightShoulder);
	G(Settings, EKeys::Gamepad_Special_Left); G(Pause, EKeys::Gamepad_Special_Right);
	G(Upgrade, EKeys::Gamepad_FaceButton_Top); G(SummonElements, EKeys::Gamepad_FaceButton_Left);
	G(EndTurn, EKeys::Invalid); G(SummonElite, EKeys::Invalid);
	G(ArenaMonsters, EKeys::Invalid); G(Towers, EKeys::Invalid);
	G(Confirm, EKeys::Gamepad_FaceButton_Bottom); G(Back, EKeys::Gamepad_FaceButton_Right);
	return B;
}

FText GetKeyLabel(const FKey& Key, EMoMGamepadType Style)
{
	if (!Key.IsValid()) { return FText::FromString(TEXT("—")); }
	const bool bPS = Style == EMoMGamepadType::PlayStation;
	struct FPair { FKey K; const TCHAR* Xbox; const TCHAR* PS; };
	static const FPair Map[] = {
		{ EKeys::Gamepad_FaceButton_Bottom, TEXT("A"), TEXT("إكس ✕") },
		{ EKeys::Gamepad_FaceButton_Right,  TEXT("B"), TEXT("دائرة ○") },
		{ EKeys::Gamepad_FaceButton_Left,   TEXT("X"), TEXT("مربع □") },
		{ EKeys::Gamepad_FaceButton_Top,    TEXT("Y"), TEXT("مثلث △") },
		{ EKeys::Gamepad_LeftShoulder,      TEXT("LB"), TEXT("L1") },
		{ EKeys::Gamepad_RightShoulder,     TEXT("RB"), TEXT("R1") },
		{ EKeys::Gamepad_LeftTrigger,       TEXT("LT"), TEXT("L2") },
		{ EKeys::Gamepad_RightTrigger,      TEXT("RT"), TEXT("R2") },
		{ EKeys::Gamepad_LeftThumbstick,    TEXT("LS"), TEXT("L3") },
		{ EKeys::Gamepad_RightThumbstick,   TEXT("RS"), TEXT("R3") },
		{ EKeys::Gamepad_Special_Left,      TEXT("View"), TEXT("Create") },
		{ EKeys::Gamepad_Special_Right,     TEXT("Menu"), TEXT("Options") },
	};
	for (const FPair& P : Map)
	{
		if (P.K == Key) { return FText::FromString(bPS ? P.PS : P.Xbox); }
	}
	return Key.GetDisplayName();
}
}
