// Copyright GuanGuanGames. All Rights Reserved.

using UnrealBuildTool;

public class GGGFormulaNode : ModuleRules
{
	public GGGFormulaNode(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
		});
		Type = ModuleType.CPlusPlus;
	}
}
