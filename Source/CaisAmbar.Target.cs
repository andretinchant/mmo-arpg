using UnrealBuildTool;
public class CaisAmbarTarget : TargetRules
{
 public CaisAmbarTarget(TargetInfo Target) : base(Target)
 {
  Type=TargetType.Game;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("CaisAmbar");
 }
}
