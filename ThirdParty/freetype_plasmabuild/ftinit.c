#include "../freetype/src/base/ftinit.c"

// This source is FreeType 2.13.3 and builds against the SDK's FreeType headers, so the two have to be the same version.
#if FREETYPE_MAJOR != 2 || FREETYPE_MINOR != 13 || FREETYPE_PATCH != 3
#  error "The SDK's FreeType headers are not 2.13.3, the version of the FreeType source in ThirdParty/freetype."
#endif
