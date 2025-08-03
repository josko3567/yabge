#pragma once
#include <stdint.h>
#include <assert.h>
#include <stddef.h>

// For ya_format.
#include "ya_string.h"

/// Kind of result we can recive, for
/// `YA_RESULT_ERROR` we return extra error data.
enum ya_result_kind {
    YA_RESULT_OK,
    YA_RESULT_ERROR
};

/// This code is used in case functions that return an error don't immediately
/// exit the program. Instead, we see what kind of error occurred to check if
/// the program can still proceed. 
///
/// Has a code or doesn't?
/// ----------------------
/// By default, if `error.code.conversion_table == NULL`, then there is no code.
/// Even if `value` is different from 0.
///
/// Warning
/// -------
/// If you do set this, write it in the documentation so people after you know
/// what to expect.
struct ya_result_code {
    int32_t value;
    const char **name_conversion_table;
    const char **message_conversion_table;
};

#define YA_RESULT_CODE_VALUE_EMPTY INT32_MIN
#define YA_RESULT_CODE_EMPTY (struct ya_result_code){\
    .value = YA_RESULT_CODE_VALUE_EMPTY}

/// Extra data we give for errors.
struct ya_result_error_data {

    struct ya_result_code code; // Read the type documentation.

    const char     *name; 
    char        *message; 
    const char *function; // Autofilled by macros.
    const char     *file; // Autofilled by macros.
    uint32_t        line; // Autofilled by macros.
    bool message_allocated;

};

/// This is the result every function that can fail with 
/// a error returns in this game engine.
///
/// Example
/// -------
/// ```C
/// ...
/// ya_result throw() {
///     return YA_ERR(
///         "Kewl name",
///         "Kewl message"
///     )
/// }
/// ```
typedef struct ya_result_st {

    enum   ya_result_kind         kind;
    struct ya_result_error_data on_err;

} ya_result;

/// Return a OK `ya_result`.
#define YA_OK (ya_result){.kind = YA_RESULT_OK}

/// Return a ERR `ya_result` without a code.
/// For detailed explanation check out `ya_result` documentation.
#define YA_ERR(err_name, err_message, ...) (ya_result) { \
    .kind   = YA_RESULT_ERROR, \
    .on_err = (struct ya_result_error_data) { \
        .code     = YA_RESULT_CODE_EMPTY, \
        .name     = err_name, \
        .message  = err_message, \
        .message_allocated = false, \
        .function = __func__, \
        .file     = __FILE__, \
        .line     = __LINE__  \
    } \
}

/// Return a ERR `ya_result` without a code.
/// For detailed explanation check out `ya_result` documentation.
#define YA_ERR_FORMAT(err_name, err_message, ...) (ya_result) { \
    .kind   = YA_RESULT_ERROR, \
    .on_err = (struct ya_result_error_data) { \
        .code     = YA_RESULT_CODE_EMPTY, \
        .name     = err_name, \
        .message  = ya_format(err_message, ##__VA_ARGS__), \
        .message_allocated = true, \
        .function = __func__, \
        .file     = __FILE__, \
        .line     = __LINE__  \
    } \
}

/// Return a ERR `ya_result` with a code.
/// For detailed explanation check out `ya_result` documentation.
/// Use sparingly and keep in mind that this does leak memory unless you cleanup .message.
#define YA_ERR_CODE_FORMAT(err_code, err_name, err_message, ...) (ya_result) { \
    .kind   = YA_RESULT_ERROR, \
    .on_err = (struct ya_result_error_data) { \
        .code     = err_code, \
        .name     = err_name, \
        .message  = ya_format(err_message, ##__VA_ARGS__), \
        .message_allocated = true, \
        .function = __func__, \
        .file     = __FILE__, \
        .line     = __LINE__  \
    } \
}

#define YA_ERR_CODE(err_code, err_name, err_message) (ya_result) { \
    .kind   = YA_RESULT_ERROR, \
    .on_err = (struct ya_result_error_data) { \
        .code     = err_code, \
        .name     = err_name, \
        .message  = err_message, \
        .message_allocated = false, \
        .function = __func__, \
        .file     = __FILE__, \
        .line     = __LINE__  \
    } \
}

#define YA_ERR_CODE_ONLY(err_code) (ya_result) { \
    .kind   = YA_RESULT_ERROR, \
    .on_err = (struct ya_result_error_data) { \
        .code     = err_code, \
        .name     = nullptr, \
        .message  = nullptr, \
        .message_allocated = false, \
        .function = __func__, \
        .file     = __FILE__, \
        .line     = __LINE__  \
    } \
}

#define YA_RESULT_CLEANUP(expr)  ({ \
    if(expr.on_err.message_allocated == true && expr.on_err.message != nullptr) { \
        free(expr.on_err.message); \
    } \
})

#define YA_RESULT_IS_OK(expr)    (expr.kind == YA_RESULT_OK)
#define YA_RESULT_IS_ERR(expr)   (expr.kind == YA_RESULT_ERROR)
#define YA_RESULT_SET_OK(expr)   (expr.kind =  YA_RESULT_OK)
#define YA_RESULT_SET_ERR(expr)  (expr.kind =  YA_RESULT_ERROR)
#define YA_RESULT_HAS_CODE(expr) (expr.on_err.code.value != YA_RESULT_CODE_VALUE_EMPTY)
#define YA_RESULT_GET_CODE(expr) (expr.on_err.code.value)

#define YA_RESULT_ON_OK(expr)  if(YA_RESULT_IS_OK(expr))
#define YA_RESULT_ON_ERR(expr) if(YA_RESULT_IS_ERR(expr))

// Read the result type that was returned.
#define YA_RESULT_ON_ERR_EXT(expr, result) \
    for(__auto_type result = expr; YA_RESULT_IS_ERR(result); YA_RESULT_SET_OK(result)) 


#ifndef YA_RESULT_PRINTER
#define YA_RESULT_PRINTER(result) _ya_result_printer(result)
#endif

void _ya_result_printer(ya_result result);