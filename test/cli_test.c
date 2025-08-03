#include "../yabge.h"
#include <string.h>
#include "../module/xmva/ya_array_init.h"

#define YA_CLI_ARGUMENT_TEST_ID_HELLO_WORLD    "helloworld"
#define YA_CLI_ARGUMENT_TEST_ID_INTEGER        "integer"
#define YA_CLI_ARGUMENT_TEST_ID_FLOATING_POINT "floating"

#define YA_CLI_ARGUMENT_TEST_HELLO_WORLD_VALUE    "Hello, world!"
#define YA_CLI_ARGUMENT_TEST_INTEGER_VALUE        69
#define YA_CLI_ARGUMENT_TEST_FLOATING_POINT_VALUE 4.20

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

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
    (struct ya_cli_argument){
        .id = YA_CLI_ARGUMENT_TEST_ID_HELLO_WORLD,
        .flags = {
            .prefix = {
                .use_full    = true,
                .use_partial = true
            }
        },
        .value_kind = YA_CLI_ARGUMENT_VALUE_KIND_STRING,
        .sets = YA_ARRAY_INIT_EMPTY(char*[], nullptr),
        .symbols = YA_CLI_ARGUMENT_SYMBOLS_YABGE
    },
    (struct ya_cli_argument){
        .id = YA_CLI_ARGUMENT_TEST_ID_INTEGER,
        .flags = {
            .prefix = {
                .use_full    = true,
                .use_partial = false
            }
        },
        .value_kind = YA_CLI_ARGUMENT_VALUE_KIND_INTEGER,
        .sets = YA_ARRAY_INIT_EMPTY(char*[], nullptr),
        .symbols = YA_CLI_ARGUMENT_SYMBOLS_YABGE
    },
    (struct ya_cli_argument){
        .id = YA_CLI_ARGUMENT_TEST_ID_FLOATING_POINT,
        .flags = {
            .prefix = {
                .use_full    = true,
                .use_partial = false
            }
        },
        .value_kind = YA_CLI_ARGUMENT_VALUE_KIND_FLOATING_POINT,
        .sets = YA_ARRAY_INIT_EMPTY(char*[], nullptr),
        .symbols = YA_CLI_ARGUMENT_SYMBOLS_YABGE
    }
};

int main() {

    const char *str[] = {
        "~~" YA_CLI_ARGUMENT_TEST_ID_INTEGER "=" TOSTRING(YA_CLI_ARGUMENT_TEST_INTEGER_VALUE),
        "~h=h", 
        "~~" YA_CLI_ARGUMENT_ID_LOGFILE "=" "file",
        "~l",
        "~~" YA_CLI_ARGUMENT_TEST_ID_FLOATING_POINT "=" TOSTRING(YA_CLI_ARGUMENT_TEST_FLOATING_POINT_VALUE),
        "~~" YA_CLI_ARGUMENT_TEST_ID_HELLO_WORLD "=" YA_CLI_ARGUMENT_TEST_HELLO_WORLD_VALUE,
        "--hello"
    };

    struct ya_cli_parsed_argument *parsed = nullptr;
    size_t count = 0;

    YA_RESULT_ON_ERR_EXT(
        ya_cli_parsed_arguments_from_strings_skip_unmatched(
            str, 
            sizeof(str)/sizeof(char*),
            yippe_args,
            sizeof(yippe_args)/sizeof(struct ya_cli_argument), 
            &parsed,
            &count
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        YA_RESULT_CLEANUP(result);
        return 1;
    }

    int matched = 0; 

    free(ya_format("ssss"));

    for(int i = 0; i < count; i++) {

        struct ya_cli_parsed_argument *argument = &(parsed[i]);
        // __builtin_dump_struct(argument->match, printf);

        if(
            strcmp(argument->match->id, YA_CLI_ARGUMENT_ID_LOGFILE) == 0 && 
            strlen(argument->match->id) == strlen(YA_CLI_ARGUMENT_ID_LOGFILE)
        ) {
            __auto_type x = YA_CLI_ARGUMENT_VALUE_KIND_STRING_GET(argument->value.data);
            if(
                strcmp(x, "file") == 0 && 
                strlen(x) == strlen("file")
            ) {
                printf(YA_CLI_ARGUMENT_ID_LOGFILE " matched \t-- ");
                matched++;
            } 
            else 
            {
                return 2;
            }
            printf("value: `%s`", x);
            free(x);
            putchar('\n');
        }

        if(
            strcmp(argument->match->id, YA_CLI_ARGUMENT_TEST_ID_HELLO_WORLD) == 0 && 
            strlen(argument->match->id) == strlen(YA_CLI_ARGUMENT_TEST_ID_HELLO_WORLD)
        ) {
            __auto_type x = YA_CLI_ARGUMENT_VALUE_KIND_STRING_GET(argument->value.data);
            if(
                strcmp(x, YA_CLI_ARGUMENT_TEST_HELLO_WORLD_VALUE) == 0 && 
                strlen(x) == strlen(YA_CLI_ARGUMENT_TEST_HELLO_WORLD_VALUE)
            ) {
                printf(YA_CLI_ARGUMENT_TEST_ID_HELLO_WORLD " matched \t-- ");
                matched++;
            } 
            else 
            {
                return 2;
            }
            printf("value: `%s`", x);
            free(x);
            putchar('\n');
        }

        if(
            strcmp(argument->match->id, YA_CLI_ARGUMENT_ID_LOG) == 0 && 
            strlen(argument->match->id) == strlen(YA_CLI_ARGUMENT_ID_LOG)
        ) {
            printf(YA_CLI_ARGUMENT_ID_LOG " matched \t\t-- value: set");
            matched++;
            putchar('\n');
        }

        if(
            strcmp(argument->match->id, YA_CLI_ARGUMENT_TEST_ID_INTEGER) == 0 && 
            strlen(argument->match->id) == strlen(YA_CLI_ARGUMENT_TEST_ID_INTEGER)
        ) {
            __auto_type x = YA_CLI_ARGUMENT_VALUE_KIND_INTEGER_GET(argument->value.data);
            if(x == YA_CLI_ARGUMENT_TEST_INTEGER_VALUE) {
                printf(YA_CLI_ARGUMENT_TEST_ID_INTEGER " matched \t-- ");
                matched++;
            }
            printf("value: %d", x);
            putchar('\n');
        }

        if(
            strcmp(argument->match->id, YA_CLI_ARGUMENT_TEST_ID_FLOATING_POINT) == 0 && 
            strlen(argument->match->id) == strlen(YA_CLI_ARGUMENT_TEST_ID_FLOATING_POINT)
        ) {
            __auto_type x = YA_CLI_ARGUMENT_VALUE_KIND_FLOATING_POINT_GET(argument->value.data);
            if(x == YA_CLI_ARGUMENT_TEST_FLOATING_POINT_VALUE) {
                printf(YA_CLI_ARGUMENT_TEST_ID_FLOATING_POINT " matched \t-- ");
                matched++;
            } 
            printf("value: %lf", x);
            putchar('\n');
        }

        // if(argument->value.data) 
        free(argument->value.data);

    }

    free(parsed);

    printf("s: %d\n", matched);

    if(matched == 5)
        return 0;
    
    return 1;

}