// Copyright GuanGuanGames. All Rights Reserved.

using UnrealBuildTool;

public class GGGFormulaNodeEditor : ModuleRules
{
	public GGGFormulaNodeEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CoreUObject",
			"Engine",
			"UnrealEd",
			"BlueprintGraph",
			"KismetCompiler",
			"GraphEditor",
			"GGGFormulaNode",
		});
	}
}

