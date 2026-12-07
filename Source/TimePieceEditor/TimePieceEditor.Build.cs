using UnrealBuildTool;

public class TimePieceEditor : ModuleRules
{
	public TimePieceEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UnrealEd",
			"MovieScene",
			"LevelSequence",
			"Sequencer",
			"TakeMovieScene",
			"TakeRecorder",
			"TimePiece"
		});
	}
}
