#include "../module/ya_cli.h"
#include "../module/ya_array_init.h"
#include "../module/ya_result.h"
#include <string.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wincompatible-pointer-types-discards-qualifiers" // this aint no c++

#define YA_CLI_ARGUMENT_MAX 1024

struct ya_cli_argument args[] = {
    (struct ya_cli_argument){
        .id    = YA_CLI_ARGUMENT_ID_LOG,
        .flags = YA_CLI_ARGUMENT_FLAG_IS_SHORT 
               | YA_CLI_ARGUMENT_FLAG_IS_LONG,
        .kind  = YA_CLI_ARGUMENT_KIND_FLAG,
        .sets  = YA_ARRAY_INIT_EMPTY(char*[], nullptr)
    },
    (struct ya_cli_argument){
        .id    = YA_CLI_ARGUMENT_ID_LOGFILE,
        .flags = YA_CLI_ARGUMENT_FLAG_IS_LONG,
        .kind  = YA_CLI_ARGUMENT_KIND_FLAG,
        .sets  = YA_ARRAY_INIT(char*[], nullptr, 
            YA_CLI_ARGUMENT_ID_LOG
        )
    },
};

// ya_result ya_cli_add_new_argument(
//     struct ya_cli_argument arg
// ){
//     struct ya_cli_argument* empty_arg = nullptr;
//     for(int i = 0; i < YA_CLI_ARGUMENT_MAX; i++) {
//         if(args[i].kind == YA_CLI_ARGUMENT_KIND_NONE) {
//             empty_arg = &args[i];
//             break;
//         }
//     }
//     if(empty_arg == nullptr) {
//         return YA_ERR("Argument array full", 
//             "Attempted to add a new argument to the argument "
//             "array, but it was full (more than YA_CLI_ARGUMENT_MAX members)."
//         );
//     }
//     memcpy(
//         (void*)empty_arg, (void*)&arg, 
//         sizeof(struct ya_cli_argument)
//     );
//     return YA_OK;
// }

