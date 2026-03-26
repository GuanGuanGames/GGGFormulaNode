// Copyright GuanGuanGames. All Rights Reserved.
#include "GGGExpressionParser.h"

// ---------------------------------------------------------------------------
// Internal recursive-descent parse context
// ---------------------------------------------------------------------------
struct FGGGParseContext
{
	const FString& Str;
	int32 Pos;
	const TArray<FString>& VarNames;
	const TArray<float>& VarValues;
	bool bHasError;
	FString Error;

	FGGGParseContext(const FString& InStr, const TArray<FString>& InNames, const TArray<float>& InValues)
		: Str(InStr), Pos(0), VarNames(InNames), VarValues(InValues), bHasError(false)
	{}

	void SkipWS()
	{
		while (Pos < Str.Len() && FChar::IsWhitespace(Str[Pos]))
			++Pos;
	}

	TCHAR Peek()
	{
		SkipWS();
		return (Pos < Str.Len()) ? Str[Pos] : TEXT('\0');
	}

	// Grammar:
	//   expr    := term (('+' | '-') term)*
	//   term    := unary (('*' | '/') unary)*
	//   unary   := ('-' | '+')? primary
	//   primary := number | identifier | '(' expr ')'

	float ParseExpr();
	float ParseTerm();
	float ParseUnary();
	float ParsePrimary();
};

float FGGGParseContext::ParseExpr()
{
	float Left = ParseTerm();
	if (bHasError) return 0.f;

	while (true)
	{
		const TCHAR C = Peek();
		if (C != TEXT('+') && C != TEXT('-')) break;
		++Pos;
		const float Right = ParseTerm();
		if (bHasError) return 0.f;
		Left = (C == TEXT('+')) ? Left + Right : Left - Right;
	}
	return Left;
}

float FGGGParseContext::ParseTerm()
{
	float Left = ParseUnary();
	if (bHasError) return 0.f;

	while (true)
	{
		const TCHAR C = Peek();
		if (C != TEXT('*') && C != TEXT('/')) break;
		++Pos;
		const float Right = ParseUnary();
		if (bHasError) return 0.f;
		if (C == TEXT('/') && FMath::IsNearlyZero(Right))
		{
			Error = TEXT("Division by zero");
			bHasError = true;
			return 0.f;
		}
		Left = (C == TEXT('*')) ? Left * Right : Left / Right;
	}
	return Left;
}

float FGGGParseContext::ParseUnary()
{
	const TCHAR C = Peek();
	if (C == TEXT('-')) { ++Pos; float V = ParsePrimary(); return bHasError ? 0.f : -V; }
	if (C == TEXT('+')) { ++Pos; }
	return ParsePrimary();
}

float FGGGParseContext::ParsePrimary()
{
	const TCHAR C = Peek();

	if (C == TEXT('\0'))
	{
		Error = TEXT("Unexpected end of expression");
		bHasError = true;
		return 0.f;
	}

	// Parenthesised sub-expression
	if (C == TEXT('('))
	{
		++Pos;
		const float Val = ParseExpr();
		if (bHasError) return 0.f;
		SkipWS();
		if (Pos >= Str.Len() || Str[Pos] != TEXT(')'))
		{
			Error = TEXT("Missing closing ')'");
			bHasError = true;
			return 0.f;
		}
		++Pos;
		return Val;
	}

	// Numeric literal  (digits and optional single dot)
	if (FChar::IsDigit(C) || C == TEXT('.'))
	{
		const int32 Start = Pos;
		bool bHasDot = false;
		while (Pos < Str.Len())
		{
			const TCHAR D = Str[Pos];
			if (FChar::IsDigit(D))         { ++Pos; }
			else if (D == TEXT('.') && !bHasDot) { bHasDot = true; ++Pos; }
			else                           { break; }
		}
		return FCString::Atof(*Str.Mid(Start, Pos - Start));
	}

	// Variable identifier
	if (FChar::IsAlpha(C) || C == TEXT('_'))
	{
		const int32 Start = Pos;
		while (Pos < Str.Len() && (FChar::IsAlnum(Str[Pos]) || Str[Pos] == TEXT('_')))
			++Pos;

		const FString Name = Str.Mid(Start, Pos - Start);
		const int32 Index = VarNames.IndexOfByKey(Name);
		if (Index == INDEX_NONE)
		{
			Error = FString::Printf(TEXT("Unknown variable '%s'"), *Name);
			bHasError = true;
			return 0.f;
		}
		if (!VarValues.IsValidIndex(Index))
		{
			Error = FString::Printf(TEXT("No value provided for variable '%s'"), *Name);
			bHasError = true;
			return 0.f;
		}
		return VarValues[Index];
	}

	Error = FString::Printf(TEXT("Unexpected character '%c'"), C);
	bHasError = true;
	return 0.f;
}

// ---------------------------------------------------------------------------
// FGGGExpressionParser — public API
// ---------------------------------------------------------------------------

bool FGGGExpressionParser::ExtractVariables(const FString& Expression, TArray<FString>& OutVariables, FString& OutError)
{
	OutVariables.Empty();

	if (Expression.IsEmpty())
	{
		OutError = TEXT("Expression is empty");
		return false;
	}

	if (Expression.Len() > GGG_MAX_EXPRESSION_LENGTH)
	{
		OutError = FString::Printf(TEXT("Expression exceeds maximum length of %d characters"), GGG_MAX_EXPRESSION_LENGTH);
		return false;
	}

	TSet<FString> Seen;
	int32 Pos = 0;

	while (Pos < Expression.Len())
	{
		const TCHAR C = Expression[Pos];

		// Allowed non-identifier characters
		if (FChar::IsWhitespace(C) ||
			C == TEXT('+') || C == TEXT('-') ||
			C == TEXT('*') || C == TEXT('/') ||
			C == TEXT('(') || C == TEXT(')'))
		{
			++Pos;
			continue;
		}

		// Numeric literal — skip over it
		if (FChar::IsDigit(C) || C == TEXT('.'))
		{
			while (Pos < Expression.Len() && (FChar::IsDigit(Expression[Pos]) || Expression[Pos] == TEXT('.')))
				++Pos;
			continue;
		}

		// Identifier (variable name)
		if (FChar::IsAlpha(C) || C == TEXT('_'))
		{
			const int32 Start = Pos;
			while (Pos < Expression.Len() && (FChar::IsAlnum(Expression[Pos]) || Expression[Pos] == TEXT('_')))
				++Pos;

			FString Name = Expression.Mid(Start, Pos - Start);
			if (!Seen.Contains(Name))
			{
				Seen.Add(Name);
				OutVariables.Add(MoveTemp(Name));
			}
			continue;
		}

		OutError = FString::Printf(TEXT("Invalid character '%c' in expression"), C);
		return false;
	}

	// Sort for stable, deterministic pin order
	OutVariables.Sort();

	if (OutVariables.Num() > GGG_MAX_VARIABLE_COUNT)
	{
		OutError = FString::Printf(TEXT("Too many variables (%d). Maximum allowed is %d."),
			OutVariables.Num(), GGG_MAX_VARIABLE_COUNT);
		return false;
	}

	return true;
}

bool FGGGExpressionParser::Validate(const FString& Expression, FString& OutError)
{
	TArray<FString> Variables;
	if (!ExtractVariables(Expression, Variables, OutError))
		return false;

	// Dry-run with dummy values of 1.0 to catch syntax errors
	TArray<float> DummyValues;
	DummyValues.Init(1.0f, Variables.Num());

	bool bSuccess = false;
	Evaluate(Expression, Variables, DummyValues, bSuccess, OutError);
	return bSuccess;
}

float FGGGExpressionParser::Evaluate(const FString& Expression, const TArray<FString>& VarNames,
	const TArray<float>& VarValues, bool& bSuccess, FString& OutError)
{
	FGGGParseContext Ctx(Expression, VarNames, VarValues);
	const float Result = Ctx.ParseExpr();

	if (Ctx.bHasError)
	{
		OutError = Ctx.Error;
		bSuccess = false;
		return 0.f;
	}

	// Check for trailing garbage after a valid expression
	Ctx.SkipWS();
	if (Ctx.Pos < Expression.Len())
	{
		OutError = FString::Printf(TEXT("Unexpected token '%c' at position %d"), Expression[Ctx.Pos], Ctx.Pos);
		bSuccess = false;
		return 0.f;
	}

	bSuccess = true;
	return Result;
}

