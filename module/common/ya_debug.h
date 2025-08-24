#pragma once
/**** DEBUG */

#ifndef YA_DEBUG
#define YA_DEBUG 1
#endif

#ifndef YA_DEBUG_USE_BLOCKS
#define YA_DEBUG_USE_BLOCKS YA_DEBUG /// Debug blocks
#endif

#ifndef YA_DEBUG_USE_ASSERT
#define YA_DEBUG_USE_ASSERT YA_DEBUG /// Sanity check for debug builds
#endif

#ifndef YA_DEBUG_FAT_RESULT
#define YA_DEBUG_FAT_RESULT YA_DEBUG /// Stack trace for debug builds
#endif

#define YA_DEBUG_BLOCK        if(YA_DEBUG_USE_BLOCKS)
#define YA_DEBUG_ASSERT(expr) if(YA_DEBUG_USE_ASSERT && !(expr))
