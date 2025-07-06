#pragma once
#include <stdint.h>
#include "ya_flags.h"

#define YA_CLI_PARSER_SYMBOL_STARTER_SINGLE_DASH "y@-"
#define YA_CLI_PARSER_SYMBOL_STARTER_DOUBLE_DASH "y@--"
#define YA_CLI_PARSER_SYMBOL_VALUE_DELIMITER     '='

/// Flag's

YA_FLAGS(cli_argument, CLI_ARGUMENT,
    IS_SHORT, // Use the '-#' syntax, # is the first character of id.
    IS_LONG // Use the '--id' syntax.
)

/// Kind's

enum ya_cli_argument_value_kind {
    YA_CLI_ARGUMENT_VALUE_KIND_NONE,
    YA_CLI_ARGUMENT_VALUE_KIND_FLAG,
    YA_CLI_ARGUMENT_VALUE_KIND_SIGNED_INTEGER,
    YA_CLI_ARGUMENT_VALUE_KIND_UNSIGNED_INTEGER,
    YA_CLI_ARGUMENT_VALUE_KIND_FLOATING_POINT,
    YA_CLI_ARGUMENT_VALUE_KIND_STRING
};

/// ID's

#define YA_CLI_ARGUMENT_ID_LOG     "log"
#define YA_CLI_ARGUMENT_ID_LOGFILE "logfile"

struct ya_cli_argument {
    const char    *id; 
    const char  *help;
    const char **sets; // ID's of only YA_CLI_ARGUMENT_KIND_FLAG
                       // types of ya_cli_argument.
    enum ya_cli_argument_value_kind kind; // Basic types that can be read.
    uint64_t flags;
};


struct ya_cli_parsed_argument_value {
    void *data;
    enum ya_cli_argument_value_kind kind;
};

struct ya_cli_parsed_argument {
    struct ya_cli_argument *match;
    struct ya_cli_parsed_argument_value value;
};