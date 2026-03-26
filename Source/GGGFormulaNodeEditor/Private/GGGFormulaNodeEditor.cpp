// Copyright GuanGuanGames. All Rights Reserved.
#include "GGGFormulaNodeEditor.h"

#define LOCTEXT_NAMESPACE "FGGGFormulaNodeEditorModule"

void FGGGFormulaNodeEditorModule::StartupModule()
{
	// UK2Node_GGGFormula self-registers via GetMenuActions() —
	// no explicit registration required here.
}

void FGGGFormulaNodeEditorModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FGGGFormulaNodeEditorModule, GGGFormulaNodeEditor)

