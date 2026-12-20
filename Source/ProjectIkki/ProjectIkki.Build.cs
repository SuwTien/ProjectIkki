using UnrealBuildTool;

public class ProjectIkki : ModuleRules
{
	public ProjectIkki(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Les sous-dossiers (Core/, Flight/, ...) sont incluables directement.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"ProceduralMeshComponent",
			"Slate",
			"SlateCore",
			"OnlineSubsystem",
			"OnlineSubsystemUtils"
		});

		// Steam est chargé par le moteur selon Config/DefaultEngine.ini.
		DynamicallyLoadedModuleNames.Add("OnlineSubsystemSteam");
	}
}
