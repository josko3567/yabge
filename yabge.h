/// Yet Another Brawler Game Engine - YABGE
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>


#if defined(__STDC_VERSION__) && __STDC_VERSION__ < 202311L
#error Compiling only for --std=c2x or higher is available due to use of #embed and constexpr.
#endif

#include "module/common/ya_debug.h"
#include "module/common/ya_io.h"
#include "module/common/ya_log.h"
#include "module/common/ya_errors.h"
#include "module/common/ya_string.h"
#include "module/common/ya_cli.h"

#include "module/engine/ya_init.h"
