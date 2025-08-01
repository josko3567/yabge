#include "../yabge.h"
#include "../module/xmva/ya_array_init.h"

struct ya_cli_argument
yippe_args[] = {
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
    },
};

int main() {

    const char *str = "~~s=ssd2234";
    sds prefix, name, raw_value;
    YA_RESULT_ON_ERR_EXT(ya_cli_fuzzy_argument_from_string(
        str, 
        strlen(str), 
        &prefix, 
        &name, 
        &raw_value
    ), result) 
    {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    printf("prefix: '%s'\nname: '%s'\nraw_value: '%s'\n", prefix, name, raw_value);
    return 0;


}