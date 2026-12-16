FreeType 2.13.3
===============

`src/` is the unmodified FreeType 2.13.3 library source - the module folders of the default build, `.c` and `.h` files
only - from https://download.savannah.gnu.org/releases/freetype/freetype-2.13.3.tar.xz
(SHA-256 0550350666d427c74daeb85d5ac7bb353acba5f76956395995311a9c6f063289). The licence files beside it come from the
same archive.

`freetype.module.cs` compiles it, through the one-line wrappers in `../freetype_plasmabuild`, into plGameComponentsPlugin
on Android, where the SDK has no FreeType library. It builds against the SDK's FreeType headers
(`Code/ThirdParty/RmlUi/Dependencies/freetype/include`), the ones the plugin includes, and the build stops if those are
not 2.13.3. Windows links the SDK's prebuilt freetype.dll instead.
