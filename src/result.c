#include "../module/common/ya_result.h"
#include <stdio.h>

void _ya_result_printer(
    ya_result_t result
) {

    if (YA_RESULT_IS_OK(result)) {

        printf("(ya_result) {\n\tkind: YA_RESULT_OK\n}\n");

    } else {

#if defined(YA_DEBUG_FAT_RESULT) && YA_DEBUG_FAT_RESULT == 1

        if(result.on_err.trace_overflow)
        {
            printf("Trace overflowed!\n");
        }

        for(int i = 0; result.on_err.trace[i].function != nullptr; i++)
        {
            __auto_type trace = result.on_err.trace[i];
            printf("On line %zu, in file '%s', in function '%s'...\n",
                trace.line,
                trace.file,
                trace.function
            );
        }

        if(YA_RESULT_HAS_CODE(result))
        {
            printf(
                "(ya_result) {\n"
                "\tkind    : YA_RESULT_ERR\n"
                "\tname    : `%s`\n"
                "\tmessage : `%s`\n"
                "\tcode    : %s {\n"
                "\t\t`%s`\n"
                "\t}\n"
                "}\n"
                ,
                result.on_err.name,
                result.on_err.message,
                result.on_err.code.name_conversion_table[result.on_err.code.value],
                result.on_err.code.message_conversion_table[result.on_err.code.value]
            );
        }
        else
        {
            printf(
                "(ya_result) {\n"
                "\tkind    : YA_RESULT_ERR\n"
                "\tname    : `%s`\n"
                "\tmessage : `%s`\n"
                "}\n"
                ,
                result.on_err.name,
                result.on_err.message
            );
        }


#else

    printf(
        "(ya_result) {\n"
        "\tkind    : YA_RESULT_ERR\n"
        "\tcode    : %s {\n"
        "\t\t`%s`\n"
        "\t}\n"
        "}\n"
        ,
        result.on_err.code.name_conversion_table[result.on_err.code.value],
        result.on_err.code.message_conversion_table[result.on_err.code.value]
    );

#endif

    }

    putchar('\n');
}
