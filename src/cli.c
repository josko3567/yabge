#include "../module/ya_cli.h"
#include "../module/ya_array_init.h"
#include "../module/ya_result.h"
#include "../module/ya_arg_io.h"
#include "../module/ya_common_error.h"

#include <string.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wincompatible-pointer-types-discards-qualifiers" // this aint no c++

YA_ECGEN(
    cli, CLI, 
    UNKNOWN_PREFIX, "CLI prefix for a argument found did not match any known prefix."
)

#define YA_CLI_ARGUMENT_MAX 1024

struct ya_cli_raw_argument {
    char *id;    // Never nullptr
    char *value; // nullptr if no value.
};

struct ya_cli_argument
args[] = {
    (struct ya_cli_argument){
        .id    = YA_CLI_ARGUMENT_ID_LOG,
        .flags = YA_CLI_ARGUMENT_FLAG_IS_SHORT 
               | YA_CLI_ARGUMENT_FLAG_IS_LONG,
        .kind  = YA_CLI_ARGUMENT_VALUE_KIND_FLAG,
        .sets  = YA_ARRAY_INIT_EMPTY(char*[], nullptr)
    },
    (struct ya_cli_argument){
        .id    = YA_CLI_ARGUMENT_ID_LOGFILE,
        .flags = YA_CLI_ARGUMENT_FLAG_IS_LONG,
        .kind  = YA_CLI_ARGUMENT_VALUE_KIND_FLAG,
        .sets  = YA_ARRAY_INIT(char*[], nullptr, 
            YA_CLI_ARGUMENT_ID_LOG
        )
    },
};

/// Returns weather the string starts with 'prefix' or not.
bool
ya_cli_string_starts_with(
    YA_IN const char *i_str, 
    YA_IN const char *i_prefix
) {

    size_t 
        s_len = strlen(i_str),
        p_len = strlen(i_prefix);
    
    if(s_len < p_len
    && strncmp(i_str, i_prefix, p_len) != 0)  
        return false;

    return false;

}

/// Returns the prefix kind, long or short. 
/// 
/// Errors
/// ------
/// If 'length' or 'str' is equal to nullptr, we throw a YA_COMMON_ERROR_CODE_NULL_PTR.
/// If no prefix was matched, we return a default non coded error.
ya_result
ya_cli_prefix_kind(
    YA_IN  const char *i_str,
    YA_OUT enum ya_cli_argument_flags *o_length
) {

    if(o_length == nullptr
    || i_str    == nullptr) 
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_NULL_PTR);

    if(
        ya_cli_string_starts_with(i_str, YA_CLI_PARSER_SYMBOL_STARTER_DOUBLE_DASH)
    ) {

        *o_length = YA_CLI_ARGUMENT_FLAG_IS_LONG;
        return YA_OK;

    } else if (
        ya_cli_string_starts_with(i_str, YA_CLI_PARSER_SYMBOL_STARTER_SINGLE_DASH)
    ) {

        *o_length =  YA_CLI_ARGUMENT_FLAG_IS_SHORT;
        return YA_OK;

    }

    return YA_ERR(
        "No prefix matched", 
        "The string \"%s\" didn't match any prefix",
        i_str
    );

}


ya_result
ya_cli_parse_string(
    YA_IN  const char *i_raw,
    YA_OUT struct ya_cli_parsed_argument *o_parsed
) {

    if(i_raw    == nullptr
    || o_parsed == nullptr) 
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_NULL_PTR);

    struct ya_cli_parsed_argument out = {0};
    enum ya_cli_argument_flags length = {0};

    YA_RESULT_ON_ERR_EXT(ya_cli_prefix_kind(i_raw, &length), result) {

        if(YA_RESULT_CODE_IS_EMPTY(result.on_err.code)) {
            return result;
        }

        return YA_ERR_CODE(
            YA_CLI_ERROR_CODE_UNKNOWN_PREFIX, 
            nullptr, 
            nullptr
        );

    }


    for(int i = 0; i_raw[i] == '\0'; i++) {
        char ch = i_raw[i];
        
        

    }
}

ya_result
ya_cli_parse(
    YA_IN  const char **i_raws,
    YA_OUT struct ya_cli_parsed_argument **o_parsed
) {
    


}

bool ya_cli_argument_set(
    const char *id
) {
    
}
