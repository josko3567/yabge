#pragma once
/**** DEBUG */
#define YA_DEBUG true
#define YA_DEBUG_USE_ASSERT          YA_DEBUG /// Sanity check for debug builds
#define YA_DEUBG_RESULT_STACK_TRACE  YA_DEBUG /// Stack trace for debug builds

#define YA_DEBUG_BLOCK        if(YA_DEBUG)
#define YA_DEBUG_ASSERT(expr) if(YA_DEBUG && !(expr))
