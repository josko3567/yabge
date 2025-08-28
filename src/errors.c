#include "../module/common/ya_errors.h"
#include "../module/xmva/ya_ecgen_body.h"

YA_ECGEN_BODY(
    common, COMMON,
    UNKNOWN,
        "An undefined failure occured.",
    ALLOCATION_FAILED,
        "A allocator (malloc, calloc, ...) returned a nullptr.",
    INVALID_ARGUMENT_DATA,
        "Data given via. function arguments was invalid.",
    SDL3_FAILURE,
        "A SDL3 function failed.",
    IMPOSSIBLE_ENUM_VALUE,
        "A enum had a value that did not match any defined members."
)
