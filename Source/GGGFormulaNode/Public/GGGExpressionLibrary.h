// Copyright GuanGuanGames. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GGGExpressionLibrary.generated.h"

/**
 * Blueprint function library that exposes the GGG formula evaluator.
 * The K2Node_GGGFormula editor node calls GGGEvalFormula at compile time
 * via ExpandNode — callers should use the custom node, not this function directly.
 */
UCLASS()
class GGGFORMULANODE_API UGGGExpressionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Evaluate a simple float arithmetic expression with named variable bindings.
	 * VarNames and VarValues must be parallel arrays (same length).
	 * Supported operators: + - * / ( )
	 * Returns 0 and logs a warning on any evaluation error.
	 */
	UFUNCTION(BlueprintPure, Category="GGG|Formula",
		meta=(DisplayName="GGG Evaluate Formula", Keywords="math formula expression float evaluate",
		      BlueprintThreadSafe, BlueprintInternalUseOnly="true"))
	static float GGGEvalFormula(const FString& Expression,
		const TArray<FString>& VarNames, const TArray<float>& VarValues);
};

