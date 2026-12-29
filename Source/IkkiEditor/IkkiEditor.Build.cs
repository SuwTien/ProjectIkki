using UnrealBuildTool;

// Outils de l'éditeur seulement (jamais dans la release).
public class IkkiEditor : ModuleRules
{
	public IkkiEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "Foliage", "Landscape", "UnrealEd" });
	}
}
