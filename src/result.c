#include "../module/common/ya_result.h"
#include <stdio.h>

void _ya_result_printer(
    ya_result result
) {

    if (YA_RESULT_IS_OK(result)) {

        printf("(ya_result) {\n\tkind: YA_RESULT_OK\n}\n");

    } else {

        printf(
            "On line %d, in file '%s', in function '%s', ...\n"
            "(ya_result) {\n"
            "\tkind    : YA_RESULT_ERR\n"
            "\tname    : `%s`\n"
            "\tmessage : `%s`\n"
            "\tcode    : %s {\n"
            "\t\t`%s`\n"
            "\t}\n"
            "}\n"
            , 
            result.on_err.line, 
            result.on_err.file     ? result.on_err.file     : "(unknown)", 
            result.on_err.function ? result.on_err.function : "(unknown)",
            result.on_err.name     ? result.on_err.name     : "(no name)",
            result.on_err.message  ? result.on_err.message  : "(no message)",
            result.on_err.code.name_conversion_table[result.on_err.code.value],
            result.on_err.code.message_conversion_table[result.on_err.code.value]
        );

    }

    putchar('\n');
}