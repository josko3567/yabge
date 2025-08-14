#include "../module/common/ya_cli.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_io.h"
#include "../module/common/ya_string.h"
// #include "../module/common/ya_errors.h"

#include "../module/xmva/ya_array_init.h"
#include "../module/xmva/ya_cli_value_kind_body.h"
#include "../module/xmva/ya_ecgen_body.h"

#include <bits/floatn.h>
#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

YA_ECGEN_BODY(
    cli, CLI,
    UNSET_RESULT,                "Result variable was not set, but a error was thrown.",
    INVALID_PARAMETER,           "A function paramater was not meant to either be a nullptr or have a length of 0.",
    UNMATCHED_PREFIX,            "CLI prefix for a argument found did not match the namespace prefix.",
    INVALID_ARGUMENT_DEFINITION, "During some process, a defined argument was discovered to be invalid/incomplete.",
    INVALID_UNPARSED_ARGUMENT,   "Error occured while parsing a string (unparsed argument) into a parsed argument.",
    UNMATCHED_ARGUMENT,          "Fuzzy argument data did not match any known arguments.",
    MEMORY_ALLOCATION_FAILED,    "Allocator returned a nullptr."
)

YA_CLI_ARGUMENT_VALUE_KIND_BODY( "",
    FLAG,           bool,
    INTEGER,        int,
    FLOATING_POINT, double,
    STRING,         char*
)

struct ya_cli_argument_st
yabge_args[] = {
    (struct ya_cli_argument_st){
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
    (struct ya_cli_argument_st){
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

const size_t yabge_args_count = sizeof(yabge_args)/sizeof(struct ya_cli_argument_st); 

bool
ya_cli_is_symbol_character(char c) {
    return
        (c >= '!' && c <= '/') ||
        (c >= ':' && c <= '@') ||
        (c >= '[' && c <= '`') ||
        (c >= '{' && c <= '~') 
    ;
}

[[nodiscard]]
ya_cli_result_t
ya_cli_argument_is_valid(
    const struct ya_cli_argument_st *i_argument
) {

    if(
        i_argument->id == nullptr ||
        (i_argument->flags.prefix.use_full    == true && i_argument->symbols.prefix.full    == nullptr) ||
        (i_argument->flags.prefix.use_partial == true && i_argument->symbols.prefix.partial == nullptr) 
    ) {
        return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_ARGUMENT_DEFINITION);
    }

    return YA_OK;

}

/// Notes:
/// o_argument_value, o_argument_prefix && o_argument_name recives a malloced value.
[[nodiscard]]
ya_cli_result_t
ya_cli_fuzzy_argument_from_string(
    YA_IN const char *restrict i_string, // Necemo sds jer dobijemo char** iz main-a.
    YA_IN size_t i_string_size,
    YA_OUT sds *o_argument_prefix,
    YA_OUT sds *o_argument_name,
    YA_OUT sds *o_argument_raw_value
) {

    if(
        o_argument_prefix == nullptr ||
        o_argument_name   == nullptr ||
        o_argument_raw_value == nullptr
    ) 
    {return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_PARAMETER);}
    
    size_t string_section_start = 0;
    sds prefix = sdsnew("");
    sds name   = sdsnew("");
    sds value  = sdsnew("");
    ya_cli_result_t to_return = YA_OK;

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
        prefix = sdscatlen(prefix, i_string+i, sizeof(char));
    }

    if(sdslen(prefix) == i_string_size - string_section_start) {
        to_return = YA_ERR_CODE_FORMAT(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "Prefix matched only.", 
            "Entire string: `%s` (unparsed argument) is made out of symbol characters.",
            i_string
        );
        goto on_err;
    }

    if(sdslen(prefix) == 0) {
        to_return = YA_ERR_CODE_FORMAT(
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
        name = sdscatlen(name, i_string+i, sizeof(char));
    }

    if(sdslen(name) == 0) {
        to_return = YA_ERR_CODE_FORMAT(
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
        to_return = YA_ERR_CODE_FORMAT(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "Invalid delimiter.", 
            "String: `%s` contains a invalid delimiter on column %zu.",
            i_string, string_section_start+1
        );

        goto on_err;
    }

    value = sdscatlen(value, i_string+string_section_start, i_string_size-string_section_start);
    
    if(sdslen(value) == 0) {
        to_return = YA_ERR_CODE_FORMAT(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "No value found.", 
            "String: `%s` did not contain a value even though it has a delimiter '%c'.",
            i_string, 
            YA_CLI_ARGUMENT_DELIMITER_SYMBOL
        );

        goto on_err;
    }
    
on_success:

    *o_argument_name = name;
    *o_argument_prefix = prefix;
    if(sdslen(value) != 0) {
        *o_argument_raw_value = value;
    } else {
        sdsfree(value);
        *o_argument_raw_value = nullptr;
    }
    return YA_OK;

on_err:

    sdsfree(name);
    sdsfree(prefix);
    sdsfree(value);
    return to_return;

}

[[nodiscard]]
ya_cli_result_t
ya_cli_match_argument(
    YA_IN const sds i_prefix,
    YA_IN const sds i_name,
    YA_IN const struct ya_cli_argument_st *i_arguments,
    YA_IN size_t i_argument_count,
    YA_OUT size_t *o_matched_index
) {

    if(
        o_matched_index == nullptr ||
        i_arguments     == nullptr
    )
    {return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_PARAMETER);}


    for(size_t i = 0; i < i_argument_count; i++) {

        __auto_type arg = &(i_arguments[i]);
        
        YA_RESULT_ON_ERR_EXT(
            ya_cli_argument_is_valid(arg),
            result
        ) {return result;}

        if(
            ( // Check if it matches full.
                arg->flags.prefix.use_full == true &&
                (
                    strcmp(i_prefix, arg->symbols.prefix.full) == 0 &&
                    sdslen(i_prefix) == strlen(arg->symbols.prefix.full)
                ) 
                &&
                (
                    strcmp(i_name, arg->id) == 0 &&
                    sdslen(i_name) == strlen(arg->id)
                )
            )
            ||
            ( // Check if it matches partial.
                arg->flags.prefix.use_partial == true &&
                strlen(arg->id) > 0 && 
                sdslen(i_name) > 0 &&
                arg->id[0] == i_name[0] &&
                (
                    strcmp(i_prefix, arg->symbols.prefix.partial) == 0 &&
                    sdslen(i_prefix) == strlen(arg->symbols.prefix.partial)
                )
                
            )
        ) {
            *o_matched_index = i;
            return YA_OK;
        }

    }

    return YA_ERR_CODE_FORMAT(
        YA_CLI_ERROR_CODE_UNMATCHED_ARGUMENT, 
        "Fuzzy data did not match.", 
        "Fuzzy data (prefix: `%s` & name: `%s`) did not match any known argument from i_arguments.",
        i_prefix, i_name
    );

}


[[nodiscard]]
ya_cli_result_t
ya_cli_match_argument_for_sets(
    YA_IN const struct ya_cli_argument_symbols_st i_symbols,
    YA_IN const char *restrict i_name,
    YA_IN const struct ya_cli_argument_st *i_arguments,
    YA_IN size_t i_argument_count,
    YA_OUT size_t *o_matched_index
) {

    if(
        o_matched_index == nullptr ||
        i_arguments     == nullptr
    )
    {return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_PARAMETER);}


    for(size_t i = 0; i < i_argument_count; i++) {
;
        __auto_type arg = &(i_arguments[i]);

        YA_RESULT_ON_ERR_EXT(
            ya_cli_argument_is_valid(arg),
            result
        ) {return result;}

        if(
            (
                strcmp(i_name, arg->id) == 0 &&
                strlen(i_name) == strlen(arg->id)
            )
            &&
            (
                strcmp(i_symbols.prefix.full, arg->symbols.prefix.full) == 0 &&
                strlen(i_symbols.prefix.full) == strlen(arg->symbols.prefix.full)
            )
            &&
            (
                strcmp(i_symbols.prefix.partial, arg->symbols.prefix.partial) == 0 &&
                strlen(i_symbols.prefix.partial) == strlen(arg->symbols.prefix.partial)
            )
        ) {
            if(arg->value_kind != YA_CLI_ARGUMENT_VALUE_KIND_FLAG) {
                return YA_ERR_CODE( 
                    YA_CLI_ERROR_CODE_INVALID_ARGUMENT_DEFINITION,
                    "Invalid argument.sets value",
                    "argument.sets contains a id of a argument that is not a flag."
                );
            }
            *o_matched_index = i;
            return YA_OK;
        }

    }

    return YA_ERR_CODE_FORMAT(
        YA_CLI_ERROR_CODE_UNMATCHED_ARGUMENT, 
        "Fuzzy data did not match.", 
        "Fuzzy data (prefix: full -> `%s`, partial -> `%s` & name: `%s`) did not match any known argument from i_arguments.",
        i_symbols.prefix.full, i_symbols.prefix.partial, i_name
    );

}


[[nodiscard]]
ya_cli_result_t
ya_cli_match_argument_for_from_strings(
    YA_IN const struct ya_cli_argument_symbols_st i_symbols,
    YA_IN const char *restrict i_name,
    YA_IN const struct ya_cli_parsed_argument_st *i_parsed_arguments,
    YA_IN size_t i_parsed_argument_count,
    YA_OUT size_t *o_matched_index
) {

    
    if(
        o_matched_index    == nullptr ||
        i_parsed_arguments == nullptr
    )
    {return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_PARAMETER);}

    for(size_t i = 0; i < i_parsed_argument_count; i++) {

        __auto_type arg = i_parsed_arguments[i].match;

        YA_RESULT_ON_ERR_EXT(
            ya_cli_argument_is_valid(arg),
            result
        ) {return result;}

        if(
            (
                strcmp(i_name, arg->id) == 0 &&
                strlen(i_name) == strlen(arg->id)
            )
            &&
            (
                strcmp(i_symbols.prefix.full, arg->symbols.prefix.full) == 0 &&
                strlen(i_symbols.prefix.full) == strlen(arg->symbols.prefix.full)
            )
            &&
            (
                strcmp(i_symbols.prefix.partial, arg->symbols.prefix.partial) == 0 &&
                strlen(i_symbols.prefix.partial) == strlen(arg->symbols.prefix.partial)
            )
        ) {
            *o_matched_index = i;
            return YA_OK;
        }

    }

    return YA_ERR_CODE_FORMAT(
        YA_CLI_ERROR_CODE_UNMATCHED_ARGUMENT,
        "Fuzzy data did not match.", 
        "Fuzzy data (prefix: full -> `%s`, partial -> `%s` & name: `%s`) did not match any known argument from i_arguments.",
        i_symbols.prefix.full, i_symbols.prefix.partial, i_name
    );

}


[[nodiscard]]
ya_cli_result_t
ya_cli_parsed_argument_value_from_string(
    YA_IN sds i_string,
    YA_IN enum ya_cli_argument_value_kind i_kind,
    YA_OUT struct ya_cli_parsed_argument_value_st **o_parsed_value
) {

    if(
        i_string == nullptr ||
        sdslen(i_string) <= 0
    ) 
    {return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_PARAMETER);}

    struct ya_cli_parsed_argument_value_st parsed_value = {
        .kind = i_kind
    };

    switch (i_kind) {

        case YA_CLI_ARGUMENT_VALUE_KIND_FLAG:
        {
            parsed_value.data = YA_CLI_ARGUMENT_VALUE_KIND_FLAG_ALLOCATOR();
            if(parsed_value.data == nullptr) 
                return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);
            YA_CLI_ARGUMENT_VALUE_KIND_FLAG_SET(parsed_value.data, true);
        }
        break;

        case YA_CLI_ARGUMENT_VALUE_KIND_INTEGER:
        {   
            parsed_value.data = YA_CLI_ARGUMENT_VALUE_KIND_INTEGER_ALLOCATOR();
            if(parsed_value.data == nullptr) 
                return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);
            __auto_type buffer = strtol(i_string, nullptr, 10);
            YA_CLI_ARGUMENT_VALUE_KIND_INTEGER_SET(parsed_value.data, (int)buffer);
        }
        break;

        case YA_CLI_ARGUMENT_VALUE_KIND_FLOATING_POINT:
        {
            parsed_value.data = YA_CLI_ARGUMENT_VALUE_KIND_FLOATING_POINT_ALLOCATOR();
            if(parsed_value.data == nullptr) 
                return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);
            __auto_type buffer = strtod(i_string, nullptr);
            YA_CLI_ARGUMENT_VALUE_KIND_FLOATING_POINT_SET(parsed_value.data, buffer);
        }
        break;

        case YA_CLI_ARGUMENT_VALUE_KIND_STRING:
        {
            parsed_value.data = YA_CLI_ARGUMENT_VALUE_KIND_STRING_ALLOCATOR();
            __auto_type buffer = ya_format("%s", i_string);
            if(
                parsed_value.data == nullptr ||
                buffer            == nullptr
            ) 
            {return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);}
            YA_CLI_ARGUMENT_VALUE_KIND_STRING_SET(parsed_value.data, buffer);
        }
        break;

        default:
            return YA_ERR_CODE(
                YA_CLI_ERROR_CODE_INVALID_PARAMETER, 
                "i_kind out of bounds.", 
                "i_kind is a value outside of ya_cli_argument_value_kind."
            );
        break;
    
    }

    struct ya_cli_parsed_argument_value_st *allocated_parsed_value = malloc(
        sizeof(struct ya_cli_parsed_argument_value_st)
    );

    if(allocated_parsed_value == nullptr) {
        free(parsed_value.data); 
        return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);
    }

    memcpy(allocated_parsed_value, &parsed_value, sizeof(struct ya_cli_parsed_argument_value_st));
    *o_parsed_value = allocated_parsed_value;
    
    return YA_OK;
    
}

[[nodiscard]]
ya_cli_result_t
ya_cli_parsed_arguments_from_string(
    YA_IN const char *restrict i_string,
    YA_IN const struct ya_cli_argument_st *i_arguments,
    YA_IN size_t i_argument_count,
    YA_OUT struct ya_cli_parsed_argument_st **o_parsed_arguments,
    YA_OUT size_t *o_parsed_argument_count
) {

    ya_cli_result_t returns = YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_UNSET_RESULT); 

    sds
        prefix    = nullptr,
        name      = nullptr,
        raw_value = nullptr;

    size_t 
        string_size   = 0,
        matched_index = 0,
        parsed_argument_count = 0;

    struct ya_cli_parsed_argument_value_st *parsed_value = nullptr;
    struct ya_cli_parsed_argument_st       *parsed       = nullptr;
    struct ya_cli_parsed_argument_st       *parsed_sets  = nullptr;


    if(
        i_string                == nullptr ||
        i_arguments             == nullptr ||
        o_parsed_arguments      == nullptr ||
        o_parsed_argument_count == nullptr ||
        (string_size = strlen(i_string)) <= 0
    ) 
    {return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_PARAMETER);}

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
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        ya_cli_match_argument(
            prefix,
            name,
            i_arguments,
            i_argument_count,
            &matched_index
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    __auto_type matched = i_arguments[matched_index];

    if(
        raw_value          == nullptr &&
        matched.value_kind != YA_CLI_ARGUMENT_VALUE_KIND_FLAG
    ) {
        returns = YA_ERR_CODE_FORMAT(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "No raw value", 
            "No raw value was found, but the matched argument is not a flag. id: `%s`",
            matched.id
        );
        goto on_err;
    }

    if(
        raw_value != nullptr && 
        matched.value_kind == YA_CLI_ARGUMENT_VALUE_KIND_FLAG
    ) {
        returns = YA_ERR_CODE(
            YA_CLI_ERROR_CODE_INVALID_UNPARSED_ARGUMENT, 
            "Raw value found", 
            "Raw value was found, but the matched argument was a flag."
        );
        goto on_err;
    }

    parsed = calloc(1, sizeof(struct ya_cli_parsed_argument_st));
    
    if(parsed == nullptr) {
        returns = YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);
        goto on_err;
    }

    parsed->match = &(i_arguments[matched_index]);

    if(matched.value_kind != YA_CLI_ARGUMENT_VALUE_KIND_FLAG) {

        YA_RESULT_ON_ERR_EXT(
            ya_cli_parsed_argument_value_from_string(
                raw_value, 
                matched.value_kind, 
                &parsed_value
            ), 
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        parsed->value.data = parsed_value->data;
        parsed->value.kind = parsed_value->kind;
    } 
    else 
    {
        parsed->value.data = nullptr;
        parsed->value.kind = matched.value_kind;
    }

    parsed_argument_count++;

    if(matched.sets != nullptr) 
    {
        size_t 
            set_matched_indexes[YA_CLI_ARGUMENT_SETS_MAX_COUNT] = {0}, 
            set_matched_indexes_used = 0;

        for(size_t i = 0; matched.sets[i] != nullptr && set_matched_indexes_used < YA_CLI_ARGUMENT_SETS_MAX_COUNT; i++) 
        {
            
            size_t set_matched_index = 0;
            __auto_type set = matched.sets[i];

            {
                ya_result_t result = ya_cli_match_argument_for_sets(
                    matched.symbols,
                    set,
                    i_arguments,
                    i_argument_count,
                    &set_matched_index
                );

                YA_RESULT_ON_ERR(result) 
                {

                    switch(YA_RESULT_GET_CODE(result)) 
                    {

                        case YA_CLI_ERROR_CODE_VALUE_UNMATCHED_ARGUMENT:
                        continue;
                        break;

                        default:
                        returns = YA_RESULT_APPEND_TRACE(result);
                        goto on_err;
                        
                    }

                } 
                else 
                {
                    set_matched_indexes[set_matched_indexes_used++] = set_matched_index;
                }
            }

        }

        // Create a array of parsed arguments, fill first with the original and the rest with the "sets".
        parsed_sets = malloc(sizeof(struct ya_cli_parsed_argument_st) * (set_matched_indexes_used+1));     

        if(parsed_sets == nullptr) {
            returns = YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);
            goto on_err;
        }

        memcpy(parsed_sets, parsed, sizeof(struct ya_cli_parsed_argument_st));
        free(parsed);

        for(size_t i = 0; i < set_matched_indexes_used; i++) {

            __auto_type matched = &(i_arguments[set_matched_indexes[i]]);
            __auto_type destination = &(parsed_sets[i+1]);

            destination->match = matched;
            destination->value.data = nullptr;
            destination->value.kind = matched->value_kind;
        }

        parsed = parsed_sets;
        parsed_argument_count += set_matched_indexes_used;

    }

on_success:

    free(parsed_value);
    sdsfree(prefix);
    sdsfree(name);
    sdsfree(raw_value);
    *o_parsed_argument_count = parsed_argument_count;
    *o_parsed_arguments      = parsed;

    return YA_OK;

on_err:

    if(parsed_value) 
        free(parsed_value);

    if(parsed) 
        free(parsed);

    if(parsed_sets) 
        free(parsed_sets);

    if(prefix) 
        sdsfree(prefix);

    if(name) 
        sdsfree(name);

    if(raw_value) 
        sdsfree(raw_value);

    return YA_RESULT_APPEND_TRACE(returns);

}

[[nodiscard]]
ya_cli_result_t
ya_cli_parsed_arguments_from_strings_skip_unmatched(
    YA_IN const char ** i_strings,
    YA_IN size_t i_string_count,
    YA_IN const struct ya_cli_argument_st *i_arguments,
    YA_IN size_t i_argument_count,
    YA_OUT struct ya_cli_parsed_argument_st **o_parsed_arguments,
    YA_OUT size_t *o_parsed_argument_count
) {

    if(
        i_strings == nullptr ||
        i_arguments == nullptr ||
        i_argument_count == 0 ||
        o_parsed_arguments == nullptr ||
        o_parsed_argument_count == nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_INVALID_PARAMETER);
    }


    ya_cli_result_t returns = YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_UNSET_RESULT);
    size_t 
        parsed_argument_count         = 0,
        global_parsed_arguments_count = 0;

    struct ya_cli_parsed_argument_st
        *global_parsed_arguments = malloc(sizeof(struct ya_cli_parsed_argument_st) * YA_CLI_ARGUMENT_PARSED_MAX_COUNT),
        *parsed_arguments = nullptr;
    
    if(global_parsed_arguments == nullptr) 
        return YA_ERR_CODE_ONLY(YA_CLI_ERROR_CODE_MEMORY_ALLOCATION_FAILED);    
    
    for(size_t i = 0; i < i_string_count; i++)
    {
        __auto_type string = i_strings[i];
        parsed_arguments = nullptr;
        parsed_argument_count = 0;

        YA_RESULT_ON_ERR(ya_cli_parsed_arguments_from_string(
            string,
            i_arguments,
            i_argument_count,
            &parsed_arguments,
            &parsed_argument_count
        )) {
            continue;
        }

         

        // YA_RESULT_ON_ERR_EXT(
        //     ya_cli_parsed_arguments_from_string(
        //         string,
        //         i_arguments,
        //         i_argument_count,
        //         &parsed_arguments,
        //         &parsed_argument_count
        //     ), 
        //     result
        // ) {
        //     // if(YA_RESULT_GET_CODE(result) != YA_CLI_ERROR_CODE_VALUE_UNMATCHED_ARGUMENT) {
        //     //     returns = result;
        //     //     goto on_err;
        //     // }
        //     goto not_found_main;
        // }

        for(size_t j = 0; j < parsed_argument_count && global_parsed_arguments_count < YA_CLI_ARGUMENT_PARSED_MAX_COUNT; j++) {

            size_t matched_index = 0;

            YA_RESULT_ON_ERR_EXT(
                ya_cli_match_argument_for_from_strings(
                    parsed_arguments[j].match->symbols,
                    parsed_arguments[j].match->id,
                    global_parsed_arguments,
                    global_parsed_arguments_count,
                    &matched_index
                ), 
                result
            ) {
                if(YA_RESULT_GET_CODE(result) != YA_CLI_ERROR_CODE_VALUE_UNMATCHED_ARGUMENT) {
                    returns = YA_RESULT_APPEND_TRACE(result);
                    goto on_err;
                }
                goto not_found_sets;
            }

            if(global_parsed_arguments[matched_index].value.data)
                free(global_parsed_arguments[matched_index].value.data);

            memcpy(
                &(global_parsed_arguments[matched_index]), 
                &(parsed_arguments[j]),
                sizeof(struct ya_cli_parsed_argument_st)
            );

            continue;


            not_found_sets: 
            
            memcpy(
                &(global_parsed_arguments[global_parsed_arguments_count++]), 
                &(parsed_arguments[j]),
                sizeof(struct ya_cli_parsed_argument_st)
            );            
            
            not_found_main: continue;

        }


        free(parsed_arguments);
        
    }

on_success:

    *o_parsed_arguments = global_parsed_arguments;
    *o_parsed_argument_count = global_parsed_arguments_count;

    return YA_OK;


on_err:
    if(global_parsed_arguments)
        free(global_parsed_arguments);

    if(parsed_arguments)
        free(parsed_arguments);

    return returns;

}