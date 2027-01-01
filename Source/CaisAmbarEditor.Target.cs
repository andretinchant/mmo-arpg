using UnrealBuildTool;
public class CaisAmbarEditorTarget : TargetRules
{
 public CaisAmbarEditorTarget(TargetInfo Target) : base(Target)
 {
  Type=TargetType.Editor;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("CaisAmbar");
 }
}
