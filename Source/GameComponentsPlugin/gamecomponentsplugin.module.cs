using System.IO;
using PlasmaBuild.Core.Configuration;
using PlasmaBuild.Core.Rules;

public class GameComponentsPluginModule : ModuleRules
{
    public GameComponentsPluginModule(BuildContext context) : base(context)
    {
        PlasmaPackageSdk.ConfigurePackageModule(this, context, "Source/GameComponentsPlugin",
            "GameComponentsPCH.h", "BUILDSYSTEM_BUILDING_GAMECOMPONENTSPLUGIN_LIB");

        // FreeType (vendored by RmlUi) reads the glyph outlines that plTextMeshComponent extrudes
        // into a mesh. Read out of the SDK rather than vendored: the engine keeps this copy anyway.
        var freetype = Path.Combine(PlasmaPackageSdk.Root, "Code", "ThirdParty", "FreeType");
        PrivateIncludePaths.Add(Path.Combine(freetype, "include"));

        ConfigureForPlatform(TargetPlatform.Windows, () =>
        {
            PrivateLibraries.Add(Path.Combine(freetype, "win", "x64", "freetype.lib"));
            PlasmaPackageFreetype.StageRuntime(context);
        });
        ConfigureForPlatform(TargetPlatform.Linux, () =>
        {
            // the system FreeType, as the engine's EditorUi links it
            PublicSystemLibraries.Add("freetype");
        });
        ConfigureForPlatform(TargetPlatform.Mac, () =>
        {
            // the SDK's static FreeType for Apple silicon
            PrivateLibraries.Add(Path.Combine(freetype, "mac", "arm64", "libfreetype.a"));
        });

        // The SDK has no Android FreeType library, so the package's FreeType source is compiled into the plugin.
        ConfigureForPlatform(TargetPlatform.Android, () =>
        {
            PrivateDependencies.Add("FreetypeModule");
            PlasmaPackageFreetype.StageRuntime(context);
        });
    }
}
