#include "../module/ya_cli.h"
#include "../module/ya_result.h"
#include "../module/ya_io.h"
#include "../module/ya_string.h"
#include "../module/ya_errors.h"

#include "../module/xmva/ya_array_init.h"
#include "../module/xmva/ya_cli_value_kind_body.h"
#include "../module/xmva/ya_ecgen.h"

#include <ctype.h>
#include <string.h>

YA_ECGEN(
    cli, CLI, 
    UNMATCHED_PREFIX, "CLI prefix for a argument found did not match the namespace prefix.",
    INVALID_ARGUMENT_DEFINITION, "During some process, a defined argument was discovered to be invalid/incomplete.",
    INVALID_UNPARSED_ARGUMENT, "Error occured while parsing a string (unparsed argument) into a parsed argument."
)

YA_CLI_ARGUMENT_VALUE_KIND_BODY( "",
    FLAG,           bool,
    INTEGER,        int,
    FLOATING_POINT, double,
    STRING,         char*
)

struct ya_cli_argument
yabge_args[] = {
    (struct ya_cli_argument){
        .id = YA_CLI_ARGUMENT_ID_LOG,
        .flags = {
            .prefix = {
                .use_full    = true,
                .use_partial = true
            }
        },
        .value_kind = YA_CLI_ARGUMENT_VALUE_KIND_FLAG,
        .sets = YA_ARRAY_INIT_EMPTY(char*[], nullptr),
        .symbols = YA_CLI_ARGUMENT_SYMBOLS_YABGE
    },
    (struct ya_cli_argument){
        .id = YA_CLI_ARGUMENT_ID_LOGFILE,
        .flags = {
            .prefix = {
                .use_full    = true,
                .use_partial = false
            }
        },
        .value_kind = YA_CLI_ARGUMENT_VALUE_KIND_STRING,
        .sets = YA_ARRAY_INIT(char*[], nullptr, 
            (char*)YA_CLI_ARGUMENT_ID_LOG
        ),
        .symbols = YA_CLI_ARGUMENT_SYMBOLS_YABGE
    }
};

bool
ya_cli_is_symbol_character(char c) {
    return
        (c >= '!' && c <= '/') ||
        (c >= ':' && c <= '@') ||
        (c >= '[' && c <= '`') ||
        (c >= '{' && c <= '~') 
    ;
}

ya_result
ya_cli_fuzzy_argument_cleanup(YA_IN struct ya_cli_argument * i_fuzzy_argument)
{
    return YA_OK;
}

/// Notes:
/// o_argument_value recives a malloced value.
ya_result
ya_cli_parsed_argument_value_from_string(
    YA_IN const char *restrict i_string,
    YA_IN size_t i_string_size,
    YA_OUT struct ya_cli_parsed_argument_value **o_argument_value
) {
    return YA_OK;
}

/// Notes:
/// o_argument_value, o_argument_prefix && o_argument_name recives a malloced value.
ya_cli_result
ya_cli_fuzzy_argument_from_string(
    YA_IN const char *restrict i_string, // Necemo sds jer dobijemo char** iz main-a.
    YA_IN size_t i_string_size,
    YA_OUT sds *o_argument_prefix,
    YA_OUT sds *o_argument_name,
    YA_OUT sds *o_argument_raw_value
) {

    
    size_t string_section_start = 0;
    sds prefix = sdsempty();
    sds name   = sdsempty();
    sds value  = sdsempty();
    ya_cli_result to_return = YA_OK;

    if(
        prefix == nullptr ||
        name   == nullptr ||
        value  == nullptr
    ) 
    {return YA_ERR("Invalid allocation", "Allocator returned a nullptr!");}

    // Parse until we reach first non symbol character.
    for(
        size_t i = string_section_start; 
            (i < i_string_size || i_string[i] == '\0') 
            && ya_cli_is_symbol_character(i_string[i]);
        i += sizeof(char)
    ) {
        sdscatlen(prefix, i_string+i, sizeof(char));
    }

    if(sdslen(prefix) == i_string_size - string_section_start) {
        to_return = YA_ERR_CODE(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "Prefix matched only.", 
            "Entire string: `%s` (unparsed argument) is made out of symbol characters.",
            i_string
        );
        goto on_err;
    }

    if(sdslen(prefix) == 0) {
        to_return = YA_ERR_CODE(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "No prefix found.", 
            "String: `%s` did not contain a prefix.",
            i_string
        );
        goto on_err;
    }

    string_section_start += sdslen(prefix);

    for(
        size_t i = string_section_start; 
            (i < i_string_size || i_string[i] == '\0') 
            && isalnum(i_string[i]);
        i += sizeof(char)
    ) {
        sdscatlen(name, i_string+i, sizeof(char));
    }

    if(sdslen(name) == 0) {
        to_return = YA_ERR_CODE(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "No name found.", 
            "String: `%s` did not contain a name.",
            i_string
        );
        goto on_err;
    }

    // If we matched the entierty of the string with name.
    if(sdslen(name) == i_string_size - string_section_start) {
        goto on_success;
    }

    string_section_start += sdslen(name);

    if(i_string[string_section_start] == YA_CLI_ARGUMENT_DELIMITER_SYMBOL) {
        string_section_start++;
    } else {
        to_return = YA_ERR_CODE(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "Invalid delimiter.", 
            "String: `%s` contains a invalid delimiter on column %zu.",
            i_string, string_section_start+1
        );

        goto on_err;
    }

    sdscatlen(value, i_string+string_section_start, i_string_size-string_section_start);
    
    if(sdslen(value) == 0) {
        
        to_return = YA_ERR_CODE(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "No value found.", 
            "String: `%s` did not contain a value even though it has a delimiter '%c'.",
            i_string, YA_CLI_ARGUMENT_DELIMITER_SYMBOL
        );

        goto on_err;
    }
    
on_success:

    *o_argument_name = name;
    *o_argument_prefix = prefix;
    if(sdslen(value) != 0) {
        *o_argument_raw_value = value;
    } else {
        *o_argument_raw_value = nullptr;
    }
    return YA_OK;

on_err:

    sdsfree(name);
    sdsfree(prefix);
    sdsfree(value);
    return to_return;

}

void
ya_cli_match_argument(
    YA_IN const sds i_prefix,
    YA_IN const sds i_name,
    YA_IN const struct ya_cli_argument *i_arguments,
    YA_IN size_t i_argument_count,
    YA_OUT size_t *o_matched_index
) {

    for(size_t i = 0; i < i_argument_count; i++) {

        if(
            (
                strcmp(i_prefix, i_arguments[i].id) == 0 &&
                sdslen(i_prefix) == strlen(i_arguments[i].id)
            )


        )

    }

}

[[nodiscard]]
ya_result
ya_cli_parsed_arguments_from_string(
    YA_IN const char *restrict i_string,
    YA_IN const struct ya_cli_argument * i_arguments,
    YA_IN size_t i_argument_count,
    YA_OUT struct ya_cli_parsed_argument ** o_parsed_arguments
) {

    size_t string_size;
    if(
        i_string == nullptr ||
        i_arguments == nullptr ||
        o_parsed_arguments == nullptr ||
        (string_size = strlen(i_string)) <= 0
    ) {
        return YA_ERR(
            "Invalid arguments", 
            "Recived arguments with nullptrs, or strings with length of 0 or less."
        );
    }

    sds
        prefix    = nullptr,
        name      = nullptr,
        raw_value = nullptr;

    YA_RESULT_ON_ERR_EXT(
        ya_cli_fuzzy_argument_from_string(
            i_string, 
            string_size, 
            &prefix,
            &name,
            &raw_value
        ), 
        result
    ) {
        return result;
    }

    
    
    


    return YA_OK;


}