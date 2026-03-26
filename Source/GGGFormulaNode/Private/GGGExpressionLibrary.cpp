// Copyright GuanGuanGames. All Rights Reserved.
#include "GGGExpressionLibrary.h"
#include "GGGExpressionParser.h"

float UGGGExpressionLibrary::GGGEvalFormula(const FString& Expression,
	const TArray<FString>& VarNames, const TArray<float>& VarValues)
{
	bool bSuccess = false;
	FString Error;
	const float Result = FGGGExpressionParser::Evaluate(Expression, VarNames, VarValues, bSuccess, Error);

	if (!bSuccess)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("GGGFormulaNode: Evaluation failed — %s  [Expression: \"%s\"]"),
			*Error, *Expression);
	}

	return Result;
}

