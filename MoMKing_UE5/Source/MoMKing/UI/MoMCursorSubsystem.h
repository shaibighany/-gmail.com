#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MoMCursorSubsystem.generated.h"

/**
 * Hardware mouse cursors from the 5 cursor sets (repo assets/cursors, staged to
 * Content/Slate/Cursors/<set>/<context>.png by Tools/stage_assets.sh).
 * Contexts: default busy grab cast fortify attack attack-alt defend spellbook help explore target move ...
 */
UCLASS()
class MOMKING_API UMoMCursorSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Re-applies the cursor set chosen in settings. Call once the viewport exists. */
	UFUNCTION(BlueprintCallable, Category = "MoM|Cursor") void ApplyCursorSet();

	/** Switch the main pointer to a context, e.g. "attack" when hovering an enemy. */
	UFUNCTION(BlueprintCallable, Category = "MoM|Cursor") void SetContext(FName Context);

	UFUNCTION(BlueprintPure, Category = "MoM|Cursor") static TArray<FName> GetCursorSets();

private:
	bool SetCursor(EMouseCursor::Type Type, FName Context);
	FName CurrentContext = TEXT("default");
};
