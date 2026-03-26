// Copyright GuanGuanGames. All Rights Reserved.
#include "K2Node_GGGFormula.h"

// Runtime
#include "GGGExpressionParser.h"
#include "GGGExpressionLibrary.h"

// Blueprint graph
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CallFunction.h"
#include "K2Node_MakeArray.h"
#include "KismetCompiler.h"

#define LOCTEXT_NAMESPACE "K2Node_GGGFormula"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
namespace
{
	/** Name of the single output pin. */
	static const FName PN_Result(TEXT("Result"));
}

// ---------------------------------------------------------------------------
// AllocateDefaultPins
// ---------------------------------------------------------------------------
void UK2Node_GGGFormula::AllocateDefaultPins()
{
	// Result output — float
	UEdGraphPin* ResultPin = CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Real, UEdGraphSchema_K2::PC_Float, PN_Result);
	ResultPin->PinFriendlyName = LOCTEXT("ResultPinFriendly", "Result");

	// One input pin per variable found in the expression
	TArray<FString> Variables;
	FString Error;
	FGGGExpressionParser::ExtractVariables(Expression, Variables, Error);

	for (const FString& VarName : Variables)
	{
		UEdGraphPin* VarPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Real, UEdGraphSchema_K2::PC_Float, *VarName);
		VarPin->PinFriendlyName = FText::FromString(VarName);
		VarPin->DefaultValue = TEXT("0.0");
	}

	Super::AllocateDefaultPins();
}

// ---------------------------------------------------------------------------
// ExpandNode  — converts this node into a CallFunction at compile time
// ---------------------------------------------------------------------------
void UK2Node_GGGFormula::ExpandNode(FKismetCompilerContext& CompilerContext, UEdGraph* SourceGraph)
{
	Super::ExpandNode(CompilerContext, SourceGraph);

	// --- Guard ---------------------------------------------------------------
	if (Expression.IsEmpty())
	{
		CompilerContext.MessageLog.Error(TEXT("@@ GGG Formula: Expression is empty."), this);
		BreakAllNodeLinks();
		return;
	}

	TArray<FString> Variables;
	FString ParseError;
	if (!FGGGExpressionParser::ExtractVariables(Expression, Variables, ParseError))
	{
		CompilerContext.MessageLog.Error(
			*FString::Printf(TEXT("@@ GGG Formula: %s"), *ParseError), this);
		BreakAllNodeLinks();
		return;
	}

	// --- Spawn pure CallFunction node ----------------------------------------
	UK2Node_CallFunction* CallNode =
		CompilerContext.SpawnIntermediateNode<UK2Node_CallFunction>(this, SourceGraph);
	CallNode->FunctionReference.SetExternalMember(
		GET_FUNCTION_NAME_CHECKED(UGGGExpressionLibrary, GGGEvalFormula),
		UGGGExpressionLibrary::StaticClass());
	CallNode->bDefaultsToPureFunc = true;
	CallNode->AllocateDefaultPins();

	if (UEdGraphPin* ExprPin = CallNode->FindPin(TEXT("Expression")))
		ExprPin->DefaultValue = Expression;

	// --- Build VarNames and VarValues arrays ---------------------------------
	if (Variables.Num() > 0)
	{
		UEdGraphPin* VarNamesParam  = CallNode->FindPin(TEXT("VarNames"));
		UEdGraphPin* VarValuesParam = CallNode->FindPin(TEXT("VarValues"));

		// From UE 5.7 source: UK2Node_MakeContainer::GetPinName returns "[%d]"
		// (e.g. "[0]", "[1]") — NOT "0", "1".
		// AllocateDefaultPins creates the output + first element as PC_Wildcard.
		// AddInputPin inherits its type from the OUTPUT pin, so we must pre-type
		// the output BEFORE calling AddInputPin.

		// ---- VarNames: MakeArray<FString> -----------------------------------
		{
			UK2Node_MakeArray* NamesNode =
				CompilerContext.SpawnIntermediateNode<UK2Node_MakeArray>(this, SourceGraph);
			NamesNode->AllocateDefaultPins();  // output "Array" (wildcard) + "[0]" (wildcard)

			UEdGraphPin* NamesOut = NamesNode->GetOutputPin(); // named "Array"
			if (NamesOut)
			{
				// Pre-type output so AddInputPin creates string-typed pins
				NamesOut->PinType.PinCategory    = UEdGraphSchema_K2::PC_String;
				NamesOut->PinType.PinSubCategory = NAME_None;
				NamesOut->PinType.ContainerType  = EPinContainerType::Array;

				// Fix "[0]" — created as wildcard by AllocateDefaultPins
				if (UEdGraphPin* Elem0 = NamesNode->FindPin(TEXT("[0]")))
				{
					Elem0->PinType.PinCategory    = UEdGraphSchema_K2::PC_String;
					Elem0->PinType.PinSubCategory = NAME_None;
					Elem0->DefaultValue           = Variables[0];
				}

				// Add remaining pins — AddInputPin now uses PC_String from output
				for (int32 i = 1; i < Variables.Num(); ++i)
				{
					NamesNode->AddInputPin();
					if (UEdGraphPin* ElemPin = NamesNode->FindPin(*FString::Printf(TEXT("[%d]"), i)))
						ElemPin->DefaultValue = Variables[i];
				}

				if (VarNamesParam)
					NamesOut->MakeLinkTo(VarNamesParam);
			}
		}

		// ---- VarValues: MakeArray<float> ------------------------------------
		{
			UK2Node_MakeArray* ValuesNode =
				CompilerContext.SpawnIntermediateNode<UK2Node_MakeArray>(this, SourceGraph);
			ValuesNode->AllocateDefaultPins(); // output "Array" (wildcard) + "[0]" (wildcard)

			UEdGraphPin* ValuesOut = ValuesNode->GetOutputPin();
			if (ValuesOut)
			{
				// Pre-type output so AddInputPin creates float-typed pins
				ValuesOut->PinType.PinCategory    = UEdGraphSchema_K2::PC_Real;
				ValuesOut->PinType.PinSubCategory = UEdGraphSchema_K2::PC_Float;
				ValuesOut->PinType.ContainerType  = EPinContainerType::Array;

				// Fix "[0]" — created as wildcard by AllocateDefaultPins
				if (UEdGraphPin* Elem0 = ValuesNode->FindPin(TEXT("[0]")))
				{
					Elem0->PinType.PinCategory    = UEdGraphSchema_K2::PC_Real;
					Elem0->PinType.PinSubCategory = UEdGraphSchema_K2::PC_Float;

					if (UEdGraphPin* OurPin = FindPin(*Variables[0]))
					{
						// Copy default BEFORE MovePinLinksToIntermediate:
						// that call uses CopyPinLinks(bIgnoreDefaultValues=true)
						// and will NOT transfer DefaultValue on its own.
						Elem0->DefaultValue = OurPin->DefaultValue;
						CompilerContext.MovePinLinksToIntermediate(*OurPin, *Elem0);
					}
				}

				// Add remaining pins — AddInputPin now uses PC_Real/PC_Float
				for (int32 i = 1; i < Variables.Num(); ++i)
				{
					ValuesNode->AddInputPin();
					if (UEdGraphPin* ElemPin = ValuesNode->FindPin(*FString::Printf(TEXT("[%d]"), i)))
					{
						// AddInputPin inherits PinCategory/SubCategory from output ✓
						// but SetPinAutogeneratedDefaultValueBasedOnType sets "0.0",
						// so override with the actual user default.
						if (UEdGraphPin* OurPin = FindPin(*Variables[i]))
						{
							ElemPin->DefaultValue = OurPin->DefaultValue;
							CompilerContext.MovePinLinksToIntermediate(*OurPin, *ElemPin);
						}
					}
				}

				if (VarValuesParam)
					ValuesOut->MakeLinkTo(VarValuesParam);
			}
		}
	}

	// --- Wire Result ---------------------------------------------------------
	UEdGraphPin* OurResultPin  = FindPin(PN_Result);
	UEdGraphPin* FuncReturnPin = CallNode->GetReturnValuePin();
	if (OurResultPin && FuncReturnPin)
		CompilerContext.MovePinLinksToIntermediate(*OurResultPin, *FuncReturnPin);

	BreakAllNodeLinks();
}

// ---------------------------------------------------------------------------
// ValidateNodeDuringCompilation — all errors here, none at runtime
// ---------------------------------------------------------------------------
void UK2Node_GGGFormula::ValidateNodeDuringCompilation(FCompilerResultsLog& MessageLog) const
{
	Super::ValidateNodeDuringCompilation(MessageLog);

	if (Expression.IsEmpty())
	{
		MessageLog.Error(TEXT("@@ GGG Formula: Expression is empty."), this);
		return;
	}

	FString Error;
	if (!FGGGExpressionParser::Validate(Expression, Error))
	{
		MessageLog.Error(*FString::Printf(TEXT("@@ GGG Formula: %s"), *Error), this);
	}
}

// ---------------------------------------------------------------------------
// PostEditChangeProperty — rebuild pins when Expression changes
// ---------------------------------------------------------------------------
void UK2Node_GGGFormula::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (HasAnyFlags(RF_ClassDefaultObject))
		return;

	if (PropertyChangedEvent.Property &&
		PropertyChangedEvent.Property->GetFName() ==
			GET_MEMBER_NAME_CHECKED(UK2Node_GGGFormula, Expression))
	{
		ReconstructNode();
	}
}

// ---------------------------------------------------------------------------
// Visual / palette metadata
// ---------------------------------------------------------------------------
FText UK2Node_GGGFormula::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (TitleType == ENodeTitleType::MenuTitle)
		return LOCTEXT("MenuTitle", "GGG Formula");

	if (Expression.IsEmpty())
		return LOCTEXT("TitleEmpty", "GGG Formula");

	return FText::Format(LOCTEXT("TitleWithExpr", "GGG Formula\n{0}"), FText::FromString(Expression));
}

FText UK2Node_GGGFormula::GetTooltipText() const
{
	return LOCTEXT("Tooltip",
		"Evaluates a float arithmetic expression with named input variables.\n"
		"Supported operators: + - * / ( )\n"
		"Edit the 'Expression' property in the Details panel.\n"
		"Maximum 8 variables, 256 characters.");
}

FText UK2Node_GGGFormula::GetMenuCategory() const
{
	return LOCTEXT("MenuCategory", "GGG|Formula");
}

FLinearColor UK2Node_GGGFormula::GetNodeTitleColor() const
{
	// Teal — visually distinct from standard math / cast nodes
	return FLinearColor(0.0f, 0.55f, 0.75f);
}

void UK2Node_GGGFormula::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* Spawner = UBlueprintNodeSpawner::Create(GetClass());
		ActionRegistrar.AddBlueprintAction(ActionKey, Spawner);
	}
}

#undef LOCTEXT_NAMESPACE

