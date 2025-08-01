#pragma once
#include <stdint.h>
#include "ya_io.h"
#include "ya_result.h"
#include "xmva/ya_ecgen.h"
#include "xmva/ya_cli_value_kind_template.h"


#define YA_CLI_ARGUMENT_DELIMITER_SYMBOL '='

struct ya_cli_argument_symbols {
    struct {
        char *partial;
        char *full;
    } prefix;
};


#define YA_CLI_ARGUMENT_SYMBOLS_YABGE (struct ya_cli_argument_symbols) {\
    .prefix = { \
        .partial = "~", \
        .full = "~~" \
    } \
}

#define YA_CLI_ARGUMENT_SYMBOLS_REGULAR (struct ya_cli_argument_symbols) {\
    .prefix = { \
        .partial = "-", \
        .full = "--" \
    } \
}

YA_CLI_ARGUMENT_VALUE_KIND_TEMPLATE( "",
    FLAG,           bool,
    INTEGER,        int,
    FLOATING_POINT, double,
    STRING,         char*
)

#define YA_CLI_ARGUMENT_VALUE_KIND_FLAG_ALLOCATE
#define YA_CLI_ARGUMENT_VALUE_KIND_FLAG_INPUT(value) 
#define YA_CLI

/// Custom.
#define YA_CLI_ARGUMENT_ID_LOG     "log"
#define YA_CLI_ARGUMENT_ID_LOGFILE "logfile"

struct ya_cli_argument_flags {
    struct {
        bool use_partial;
        bool use_full;
    } prefix;
};

/// Structure used to define a argument the program can accept.
struct ya_cli_argument {
    const char    *id; 
    const char  *help;
    char **sets; // ID's of only YA_CLI_ARGUMENT_KIND_FLAG
                 // types of ya_cli_argument.
                 // Example: if we have a argument "logfile" that accepts
                 // a string and we set the `sets` value to (char**){"log"}.
                 // Whenever the "logfile" argument is given,
                 // it will find the argument "log" (defined argument)
                 // check if it is a flag (.kind == YA_CLI_ARGUMENT_KIND_FLAG)
                 // and set it (create a parsed argument that can be read).

    enum   ya_cli_argument_value_kind value_kind; // Basic types that can be read.
    struct ya_cli_argument_symbols    symbols; // Is it a argument for the yabge engine, or
                                               // the program you are making?
    struct ya_cli_argument_flags      flags; // Le flags
};

struct ya_cli_parsed_argument_value {
    void *data;
    enum ya_cli_argument_value_kind kind;
};

struct ya_cli_parsed_argument {
    struct ya_cli_argument *match; // Matched argument pointer.
    struct ya_cli_parsed_argument_value value; // Parsed value.
};

/// Can return multiple parsed arguments due to sets.
[[nodiscard]]
ya_result
ya_cli_parsed_arguments_from_string(
    YA_IN const char *restrict i_string,
    YA_IN const struct ya_cli_argument * i_arguments,
    YA_IN size_t i_argument_count,
    YA_OUT struct ya_cli_parsed_argument ** o_parsed_arguments
);

ya_result
ya_cli_fuzzy_argument_from_string(
    YA_IN const char *restrict i_string, // Necemo sds jer dobijemo char** iz main-a.
    YA_IN size_t i_string_size,
    YA_OUT sds *o_argument_prefix,
    YA_OUT sds *o_argument_name,
    YA_OUT sds *o_argument_raw_value
);