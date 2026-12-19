#pragma once
#include <stdint.h>
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include "ya_debug.h"

/// Kind of result we can recive, for
/// `YA_RESULT_ERROR` we return extra error data.
enum ya_result_kind_en {
    YA_RESULT_KIND_OK,
    YA_RESULT_KIND_ERROR
};

#define YA_RESULT_NAME_SIZE    192
#define YA_RESULT_MESSAGE_SIZE 512
#define YA_RESULT_STACK_DEPTH  16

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
struct ya_result_code_st {
    int32_t value;
    const char **name_conversion_table;
    const char **message_conversion_table;
};

#define YA_RESULT_CODE_VALUE_EMPTY INT32_MIN
#define YA_RESULT_CODE_EMPTY (struct ya_result_code_st){\
    .value = YA_RESULT_CODE_VALUE_EMPTY}

struct ya_result_stack_trace_st {
    const char *function;
    const char *file;
    size_t      line;
};

/// Extra data we give for errors.
struct ya_result_error_data_st {

    struct ya_result_code_st code; // Read the type documentation.

#if defined(YA_DEBUG_FAT_RESULT) && YA_DEBUG_FAT_RESULT == 1
    struct ya_result_stack_trace_st trace[YA_RESULT_STACK_DEPTH]; // Autofilled by macros.
    bool trace_overflow; // If we overflow the stack trace.
    char     name[YA_RESULT_NAME_SIZE]; // Name of the error, custom name not related to ECGEN.
    char  message[YA_RESULT_MESSAGE_SIZE];  // Message to give to the user, can be formated.
#endif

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

    enum   ya_result_kind_en       kind;
    struct ya_result_error_data_st on_err;

} ya_result_t;

/// Return a OK `ya_result`.
#define YA_OK (ya_result_t){.kind = YA_RESULT_KIND_OK}

/// Return a ERR `ya_result` without a code.
/// For detailed explanation check out `ya_result` documentation.

#if defined(YA_DEBUG_FAT_RESULT) && YA_DEBUG_FAT_RESULT == 1
    #define YA_ERR(err_name, err_message, ...) \
    ({ \
        __auto_type result = (ya_result_t) { \
            .kind   = YA_RESULT_KIND_ERROR, \
            .on_err = (struct ya_result_error_data_st) { \
                .code     = YA_RESULT_CODE_EMPTY, \
                .name     = {0}, \
                .message  = {0}, \
                .trace    = {0}, \
                .trace_overflow = false \
            } \
        }; \
        result.on_err.trace[0].function = __func__; \
        result.on_err.trace[0].file     = __FILE__; \
        result.on_err.trace[0].line     = __LINE__; \
        snprintf(result.on_err.name,    YA_RESULT_NAME_SIZE,    "%s", err_name); \
        snprintf(result.on_err.message, YA_RESULT_MESSAGE_SIZE, "%s", err_message); \
        result; \
    })

    /// Return a ERR `ya_result` without a code.
    /// For detailed explanation check out `ya_result` documentation.
    #define YA_ERR_FORMAT(err_name, err_message, ...) \
    ({ \
        __auto_type result = (ya_result_t) { \
            .kind   = YA_RESULT_KIND_ERROR, \
            .on_err = (struct ya_result_error_data_st) { \
                .code     = YA_RESULT_CODE_EMPTY, \
                .name     = {0}, \
                .message  = {0}, \
                .trace    = {0}, \
                .trace_overflow = false \
            } \
        }; \
        result.on_err.trace[0].function = __func__; \
        result.on_err.trace[0].file     = __FILE__; \
        result.on_err.trace[0].line     = __LINE__; \
        snprintf(result.on_err.name, YA_RESULT_NAME_SIZE, "%s", err_name); \
        snprintf(result.on_err.message, YA_RESULT_MESSAGE_SIZE, err_message, ##__VA_ARGS__ ); \
        result; \
    })

    /// Return a ERR `ya_result` with a code.
    /// For detailed explanation check out `ya_result` documentation.
    /// Use sparingly and keep in mind that this does leak memory unless you cleanup .message.
    #define YA_ERR_CODE_FORMAT(err_code, err_name, err_message, ...) \
    ({ \
        __auto_type result = (ya_result_t) { \
            .kind   = YA_RESULT_KIND_ERROR, \
            .on_err = (struct ya_result_error_data_st) { \
                .code     = err_code, \
                .name     = {0}, \
                .message  = {0}, \
                .trace    = {0}, \
                .trace_overflow = false \
            } \
        }; \
        result.on_err.trace[0].function = __func__; \
        result.on_err.trace[0].file     = __FILE__; \
        result.on_err.trace[0].line     = __LINE__; \
        snprintf(result.on_err.name,    YA_RESULT_NAME_SIZE,    "%s",        err_name); \
        snprintf(result.on_err.message, YA_RESULT_MESSAGE_SIZE, err_message, ##__VA_ARGS__ ); \
        result; \
    })


    #define YA_ERR_CODE(err_code, err_name, err_message) \
    ({ \
        __auto_type result = (ya_result_t) { \
            .kind   = YA_RESULT_KIND_ERROR, \
            .on_err = (struct ya_result_error_data_st) { \
                .code     = err_code, \
                .name     = {0}, \
                .message  = {0}, \
                .trace    = {0}, \
                .trace_overflow = false \
            } \
        }; \
        result.on_err.trace[0].function = __func__; \
        result.on_err.trace[0].file     = __FILE__; \
        result.on_err.trace[0].line     = __LINE__; \
        snprintf(result.on_err.name,    YA_RESULT_NAME_SIZE,    "%s", err_name); \
        snprintf(result.on_err.message, YA_RESULT_MESSAGE_SIZE, "%s", err_message); \
        result; \
    })


    #define YA_ERR_CODE_ONLY(err_code) \
    ({ \
        __auto_type result = (ya_result_t) { \
            .kind   = YA_RESULT_KIND_ERROR, \
            .on_err = (struct ya_result_error_data_st) { \
                .code     = err_code, \
                .name     = {0}, \
                .message  = {0}, \
                .trace    = {0}, \
                .trace_overflow = false \
            } \
        }; \
        result.on_err.trace[0].function = __func__; \
        result.on_err.trace[0].file     = __FILE__; \
        result.on_err.trace[0].line     = __LINE__; \
        result; \
    })


    #define YA_RESULT_APPEND_TRACE(result) ({ \
        if(YA_RESULT_IS_ERR(result)) { \
            size_t __i; \
            bool __found = false; \
            for(__i = 0; __i < YA_RESULT_STACK_DEPTH; __i++) { \
                if(result.on_err.trace[__i].function != nullptr) \
                    continue; \
                __found = true; \
                break; \
            } \
            if(!__found) { \
                result.on_err.trace_overflow = true; \
            } \
            result.on_err.trace[__i].function = __func__; \
            result.on_err.trace[__i].file = __FILE__; \
            result.on_err.trace[__i].line = __LINE__; \
        } \
        result; \
    })


#else


    #define YA_ERR(err_name, err_message, ...) \
    (ya_result_t) { \
        .kind   = YA_RESULT_KIND_ERROR, \
        .on_err = (struct ya_result_error_data_st) { \
            .code = YA_RESULT_CODE_EMPTY \
        } \
    }

    #define YA_ERR_FORMAT(err_name, err_message, ...) \
    (ya_result_t) { \
        .kind   = YA_RESULT_KIND_ERROR, \
        .on_err = (struct ya_result_error_data_st) { \
            .code = YA_RESULT_CODE_EMPTY \
        } \
    }

    #define YA_ERR_CODE_FORMAT(err_code, err_name, err_message, ...) \
    (ya_result_t) { \
        .kind   = YA_RESULT_KIND_ERROR, \
        .on_err = (struct ya_result_error_data_st) { \
            .code = err_code \
        } \
    }

    #define YA_ERR_CODE(err_code, err_name, err_message) \
    (ya_result_t) { \
        .kind   = YA_RESULT_KIND_ERROR, \
        .on_err = (struct ya_result_error_data_st) { \
            .code = err_code \
        } \
    }

    #define YA_ERR_CODE_ONLY(err_code) \
    (ya_result_t) { \
        .kind   = YA_RESULT_KIND_ERROR, \
        .on_err = (struct ya_result_error_data_st) { \
            .code = err_code \
        } \
    }

    #define YA_RESULT_APPEND_TRACE(result) result

#endif

#define YA_RESULT_SET_OK(expr)   (expr.kind = YA_RESULT_KIND_OK)
#define YA_RESULT_SET_ERR(expr)  (expr.kind = YA_RESULT_KIND_ERROR)

#define YA_RESULT_IS_OK(expr)    (expr.kind == YA_RESULT_KIND_OK)
#define YA_RESULT_IS_ERR(expr)   (expr.kind == YA_RESULT_KIND_ERROR)
#define YA_RESULT_IS_CODE_EQUAL(__expr, __code) ( \
    __expr.on_err.code.name_conversion_table == __code.name_conversion_table && \
    __expr.on_err.code.message_conversion_table == __code.message_conversion_table && \
    __expr.on_err.code.value == __code.value )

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

void _ya_result_printer(ya_result_t result);
