// Copyright GuanGuanGames. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "K2Node.h"
#include "K2Node_GGGFormula.generated.h"

/**
 * Blueprint K2 Node — GGG Formula
 *
 * A pure, dynamic-pin formula node that evaluates a user-supplied float
 * arithmetic expression.  Input pins are generated automatically from the
 * variable names found in the expression.
 *
 * Supported operators: + - * / ( )
 * Max 8 float variables, max 256-character expression.
 *
 * Edit the 'Expression' property in the Details panel to change the formula.
 * The node rebuilds its pins automatically on every edit.
 */
UCLASS()
class UK2Node_GGGFormula : public UK2Node
{
	GENERATED_BODY()

public:

	/** The arithmetic expression to evaluate, e.g. "(A + B) * C" */
	UPROPERTY(EditAnywhere, Category="GGG Formula")
	FString Expression;

	// -----------------------------------------------------------------------
	// UK2Node interface
	// -----------------------------------------------------------------------
	virtual void AllocateDefaultPins() override;
	virtual void ExpandNode(FKismetCompilerContext& CompilerContext, UEdGraph* SourceGraph) override;
	virtual void ValidateNodeDuringCompilation(FCompilerResultsLog& MessageLog) const override;
	virtual bool IsNodePure() const override { return true; }

	/** Show Expression (and any other UPROPERTYs) in the Blueprint Details panel. */
	virtual bool ShouldShowNodeProperties() const override { return true; }
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FText GetTooltipText() const override;
	virtual FText GetMenuCategory() const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual void GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const override;

	// -----------------------------------------------------------------------
	// UObject interface
	// -----------------------------------------------------------------------
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
};

