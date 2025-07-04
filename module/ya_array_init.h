#define YA_ARRAY_INIT_ERROR(message) static_assert(false, message)
#define YA_ARRAY_INIT_ERROR_MESSAGE_UNPARITY "YA_ARRAY_INIT_: [Argument unparity]  Error code doesn't have its message pair."
#define YA_ARRAY_INIT_ERROR_MESSAGE_NO_ARGS "YA_ARRAY_INIT_: [No members] No member was specified for this enum type."
#define YA_ARRAY_INIT_EMPTY(type, terminator) ( type ){terminator}

#define YA_ARRAY_INIT___ARGS__0_0(type, terminator) YA_ARRAY_INIT_ERROR(YA_ARRAY_INIT_ERROR_MESSAGE_NO_ARGS);
#define YA_ARRAY_INIT___ARGS__0_1(type, terminator, __0__) ( type ){__0__, terminator}
#define YA_ARRAY_INIT___ARGS__0_2(type, terminator, __0__, __1__) ( type ){__0__, __1__, terminator}
#define YA_ARRAY_INIT___ARGS__0(__0__, __1__, __2__, __NAME__, ...) __NAME__
#define YA_ARRAY_INIT___GENERATOR__0(type, terminator, __GEN__, ...) __GEN__(type, terminator, __VA_ARGS__)

#define YA_ARRAY_INIT(type, terminator, ...) YA_ARRAY_INIT___GENERATOR__0(type, terminator, YA_ARRAY_INIT___ARGS__0("empty", ##__VA_ARGS__, YA_ARRAY_INIT___ARGS__0_2, YA_ARRAY_INIT___ARGS__0_1, YA_ARRAY_INIT___ARGS__0_0), __VA_ARGS__) 