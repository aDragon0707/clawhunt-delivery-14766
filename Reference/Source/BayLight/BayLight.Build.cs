using UnrealBuildTool;
public class BayLight : ModuleRules
{
    public BayLight(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        FPSemantics = FPSemanticsMode.Precise;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "RHI", "RenderCore" });
    }
}
