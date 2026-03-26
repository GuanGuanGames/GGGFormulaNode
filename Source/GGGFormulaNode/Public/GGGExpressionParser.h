// Copyright GuanGuanGames. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"

/** Maximum number of float variables a formula may reference. */
static constexpr int32 GGG_MAX_VARIABLE_COUNT = 8;

/** Maximum expression string length (characters). */
static constexpr int32 GGG_MAX_EXPRESSION_LENGTH = 256;

/**
 * Pure-static recursive-descent parser for simple float arithmetic.
 * Supported: numbers, named variables, + - * / ( )
 * No functions, no booleans, no comparisons.
 */
class GGGFORMULANODE_API FGGGExpressionParser
{
public:
	/**
	 * Scan the expression and return a sorted, deduplicated list of variable names.
	 * Also validates: length cap, allowed characters, and max variable count.
	 * Returns false and sets OutError on failure.
	 */
	static bool ExtractVariables(const FString& Expression, TArray<FString>& OutVariables, FString& OutError);

	/**
	 * Fully validate expression syntax by doing a dry-run evaluation with dummy values.
	 * Calls ExtractVariables first, then parses the expression to catch syntax errors.
	 * Returns false and sets OutError on failure.
	 */
	static bool Validate(const FString& Expression, FString& OutError);

	/**
	 * Evaluate the expression with the provided variable bindings.
	 * VarNames and VarValues must be parallel arrays (same length, sorted alphabetically).
	 * Sets bSuccess=false and OutError on evaluation errors (unknown var, div by zero, syntax).
	 */
	static float Evaluate(const FString& Expression, const TArray<FString>& VarNames,
		const TArray<float>& VarValues, bool& bSuccess, FString& OutError);
};

