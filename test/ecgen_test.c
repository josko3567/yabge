#include "../yabge.h"

YA_ECGEN( division, DIVISION,
    INFINITY, "Division resulted in a infinity value",
         NAN, "Division resulted in a NaN value"
);

YA_DECL_NODISCARD
ya_division_result throw_it_back() {

    return YA_OK;
    return YA_ERR(
        "context name", 
        "context message"
    );
    return YA_ERR_CODE( 
        YA_DIVISION_ERROR_CODE_INFINITY, 
        "dividing {} and {} resulted in a failure...", 
        "O.O"
    );
    return YA_ERR_CODE_ONLY(
        YA_DIVISION_ERROR_CODE_NAN
    );

}

int throw_it_back_harder() {

    constexpr int x = 0;

    YA_RESULT_ON_ERR_EXT(throw_it_back(), result) 
    {
        switch(result.on_err.code.value) 
        {
            case YA_DIVISION_ERROR_CODE_VALUE_INFINITY: 
            {
                return 10000;
            }
            break;

            case YA_DIVISION_ERROR_CODE_VALUE_NAN:
            {
                return -1;
            }
            break;

            default:
            {
                return 0;
            }
            break;
        }
    }

    YA_RESULT_ON_OK(throw_it_back()) 
    {
        printf("Good job young man!");
        return 0;
    } 
    else 
    {
        return 1;
    }

    YA_RESULT_ON_ERR(throw_it_back()) 
    {
        printf("FUCK");
        return 1;
    } 
    else 
    {
        return 0;
    }

    


}
