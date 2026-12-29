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
			"AudioExtensions",
			"InputCore",
			"EnhancedInput",
			"ProceduralMeshComponent",
			"Landscape",
			"Slate",
			"SlateCore",
			"OnlineSubsystem",
			"OnlineSubsystemUtils"
		});

		// Steam est chargé par le moteur selon Config/DefaultEngine.ini.
		DynamicallyLoadedModuleNames.Add("OnlineSubsystemSteam");

		// Listes d'objets (CSV Excel) : hors de Content/ pour que l'éditeur
		// ne propose pas de les importer ; copiées telles quelles dans la release.
		RuntimeDependencies.Add("$(ProjectDir)/Data/Objets/*.csv", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/*.csv", StagedFileType.NonUFS);
		// Images des icônes (game-icons.net, CC BY 3.0 : voir CREDITS.md).
		RuntimeDependencies.Add("$(ProjectDir)/Data/Icones/*.png", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Icones/grands/*.png", StagedFileType.NonUFS);
		// Formes et police de l'interface (Chakra Petch, licence OFL : voir CREDITS.md).
		RuntimeDependencies.Add("$(ProjectDir)/Data/Interface/*", StagedFileType.NonUFS);
		// Sons (liste : Data/Sons.csv).
		RuntimeDependencies.Add("$(ProjectDir)/Data/Sons/*.wav", StagedFileType.NonUFS);
	}
}
