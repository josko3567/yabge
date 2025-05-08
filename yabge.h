/// Yet Another Brawler Game Engine - YABGE
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>

/// Sanity check for debug builds.
#define YA_DEBUG_SET_SAINTY_CHECK true

/// Simple sanity checks only used in debug builds because otherwise it would
/// slow down the program when compiling for release.
#define YA_DEBUG_SAINITY_CHECK    if(YA_DEBUG_SET_SAINTY_CHECK)

/// Kind of result we can recive, for
/// `YA_RESULT_ERROR` we return extra error data.
enum ya_result_kind {
    YA_RESULT_OK,
    YA_RESULT_ERROR
};

/// Extra data we give for errors.
struct ya_result_error_data {

    int32_t         code; // This code is used incase functions that
                          // return a error don't immediatly exit the program.
                          // Instead we see what kind of error occured
                          // to check if the program can still proceed.
                          // By default, if it is a negative value
                          // that means its NOT set, otherwise if its 
                          // a value from 0 to INT_MAX it means its set.
                          // There is no predefined values for this, only
                          // those you set in the code (INCEPTION).
                          // If you do set this (im talking to myself O_O) 
                          // MAKE SURE TO WRITE IT IN THE DOCUMENTATION (even
                          // without code but ESPECIALLY with codes)

    const char     *name; // Shorthand for message.
    const char  *message;
    const char *function;
    uint32_t        line;

};

/// This is the result every function that can fail with 
/// a error returns in this game engine.
///
/// Example
/// -------
/// ```C
/// // Returning is done through the arguments, we pass a
/// // pointer to where our actual return value will be
/// // written if `ya_result.kind == YA_RESULT_OK`.
/// ya_result my_func(int input1, float input2, char **output1, int *output2) {
///     ...
///     if(error_condition) {
///         // for errors that we DONT NEED a code for.
///         return YA_ERR("Error kind/name", "Error message")
///         // for error that we NEED a code for
///         return YA_ERR_CODED(ERR_CODE, "Error kind/name", "Error message")
///     } else {
///         // Set output variables here...
///         return YA_OK
///     }
/// }
/// // For errors that return a code, the best thing to do is to make
/// // a new enum with the name of the function suffixed by `_error_codes`.
/// enum ya_division_error_codes {
///     YA_DIVISION_ERROR_DIVISION_BY_ZERO
///     YA_DIVISION_ERROR_INFINITE_RESULT
///     YA_DIVISION_ERROR_NOT_A_NUMBER
/// }
/// 
/// ya_result ya_divison(float x, float y, float *res) {
///     if(x == 0 || y == 0) {
///         return YA_ERR_CODED(
///             YA_DIVISION_ERROR_DIVISION_BY_ZERO, 
///             "Divison by zero", 
///             "Arguments x or y were set to 0"
///         );
///     }
///     float z = x / y;
///     if(z == INFINITY) {
///         return YA_ERR_CODED(
///             YA_DIVISION_ERROR_INFINITE_RESULT, ...
///         );
///     }
///     if(z == SNANF) {
///         return YA_ERR_CODED(
///             YA_DIVISION_ERROR_NOT_A_NUMBER, ...
///         );
///     }
///     if(res != NULL) *res = z;
///     return YA_OK;
/// }
/// ```
typedef struct ya_result_st {

    enum   ya_result_kind         kind;
    struct ya_result_error_data on_err;

} ya_result;

/// Return a OK `ya_result`.
#define YA_OK (ya_result){.kind = YA_RESULT_OK}

/// Return a ERR `ya_result` without a code.
/// For detailed explanation check out `ya_result` documentation.
#define YA_ERR(err_name, err_message) (ya_result) { \
    .kind   = YA_RESULT_ERR, \
    .on_err = (struct ya_result_error_data) { \
        .code     =   INT32_MIN, \
        .name     =    err_kind, \
        .message  = err_message, \
        .function =    __func__, \
        .line     =    __LINE__  \
    } \
}

/// Return a ERR `ya_result` with a code.
/// For detailed explanation check out `ya_result` documentation.
#define YA_ERR_CODED(err_code, err_name, err_message) (ya_result) { \
    .kind   = YA_RESULT_ERR, \
    .on_err = (struct ya_result_error_data) { \
        .code     =    err_code, \
        .name     =    err_kind, \
        .message  = err_message, \
        .function =    __func__, \
        .line     =    __LINE__  \
    } \
}

#define YA_ECGEN__ERROR_MESSAGE_UNPARITY "ECGEN: [Argument unparity] Error code doesn't have its message pair."
#define YA_ECGEN__ERROR_MESSAGE_NO_ARGS  "ECGEN: [No members] No member was specified for this enum type."
#define YA_ECGEN__ERROR(message) static_assert(false, message)

#define YA_ECGEN__10_ARGS(NAME, a, b, c, d, e, f, g, h, i, j) a, b, c, d, e, f, g, h, i, j
#define YA_ECGEN__09_ARGS(NAME, a, b, c, d, e, f, g, h, i) YA_ECGEN__ERROR(YA_ECGEN__ERROR_MESSAGE_UNPARITY)
#define YA_ECGEN__08_ARGS(NAME, a, b, c, d, e, f, g, h) a, b, c, d, e, f, g, h
#define YA_ECGEN__07_ARGS(NAME, a, b, c, d, e, f, g) YA_ECGEN__ERROR(YA_ECGEN__ERROR_MESSAGE_UNPARITY)
#define YA_ECGEN__06_ARGS(NAME, a, b, c, d, e, f) a, b, c, d, e, f
#define YA_ECGEN__05_ARGS(NAME, a, b, c, d, e) YA_ECGEN__ERROR(YA_ECGEN__ERROR_MESSAGE_UNPARITY)
#define YA_ECGEN__04_ARGS(NAME, a, b, c, d) a, b, c, d
#define YA_ECGEN__03_ARGS(NAME, a, b, c) YA_ECGEN__ERROR(YA_ECGEN__ERROR_MESSAGE_UNPARITY)
#define YA_ECGEN__02_ARGS(NAME, a, b) YA_ERROR_ ##NAME## _ ##a
#define YA_ECGEN__01_ARGS(NAME, a) YA_ECGEN__ERROR(YA_ECGEN__ERROR_MESSAGE_UNPARITY)
#define YA_ECGEN__00_ARGS(NAME) YA_ECGEN__ERROR(YA_ECGEN__ERROR_MESSAGE_NO_ARGS)

// Ovdje radimo crnu magiju, u YA_RESULT_ECGEN__ARGS_OVERRIDE.
// Umjesto da objasnim sa svojim nekim "necu ni ja razumit na kraju"
// jezikom dat ću rađe primjer:
//
// Recimo da za YA_RESULT_ECGEN__ARGS_OVERRIDE dajemo 2 variadiktna argumenta
// (putem ...) neka budu vrijednosti 15 i 99 bilo kakvi samo za primjer.
//
// Kada unesemo __VA_ARGS__ (predefinirana varijabla u macro
// funkcijama sa "..." tj. variadiktni argumentima)
// sa ## operatorom (https://gcc.gnu.org/onlinedocs/cpp/Concatenation.html)
// ona ce imati ovakvu ekspanziju:
//
// YA_RESULT_ECGEN__ARGS_OVERRIDE("empty", 15, 99, YA__10_ARGS, YA__09_ARGS, itd. do YA__00_ARGS)
// 
// Gledajuci sad argumente ove funkcije, mozemo vidit da ce se samo vratiti NAME.
// NAME u ovom slucaju bi bio YA_RESULT_ECGEN__02_ARGS jer su nam ##__VA_ARGS__ 
// pomakli naš niz od YA__XX_ARGS.
// Vrijednosti poslje YA_RESULT_ECGEN__02_ARGS su dio variadiktni arugmenata.
// Vrijednosti prije su u poljima _0, _1 ... _10.
//
// Da smo imali jos jedan variadiktni argument onda bi name se vratio
// YA_RESULT_ECGEN__03_ARGS.
//
// Ovo je definitivno limitirajuće jer je maksimalni broj argumenata je hard coded
// i morali bi ponovo dodavati nove argumente i macro funkcije ako zelimo veci
// broj argumenata od trenutno dopustenog
//
// Dobra stvar je sto za ovo bi mogao napraviti generator ovog koda.
// Ali to cu napraviti ako ikad budem trebao vise od 10 mogucih error
// kodova, trenutno mogu 5.
#define YA_ECGEN__ARGS_OVERRIDE(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, NAME, ...) NAME

#define YA_ECGEN_REAL(name, NAME, enum_gen, ...) \
    enum ya_ ##name## _error_codes {\
        /* Variadic Macro Dispatch */ \
        enum_gen(NAME, __VA_ARGS__) \
    }


#define YA_ECGEN(name, NAME, ...) YA_ECGEN_REAL(\
    name, \
    NAME, \
    /* Macro Overloading by Arity */ \
    /* Variadic macro argument counting */ \
    YA_ECGEN__ARGS_OVERRIDE(\
        "empty",      \
        ##__VA_ARGS__,\
        YA_ECGEN__10_ARGS,\
        YA_ECGEN__09_ARGS,\
        YA_ECGEN__08_ARGS,\
        YA_ECGEN__07_ARGS,\
        YA_ECGEN__06_ARGS,\
        YA_ECGEN__05_ARGS,\
        YA_ECGEN__04_ARGS,\
        YA_ECGEN__03_ARGS,\
        YA_ECGEN__02_ARGS,\
        YA_ECGEN__01_ARGS,\
        YA_ECGEN__00_ARGS \
    ), \
    __VA_ARGS__ \
)















enum ya_id_kind {

    YA_ID_COMPONENT = 0, // The component in a ECS.
    YA_ID_ENTITY,        // The entity in a ECS.
    YA_ID_UNKNOWN        // Unknown type, unknown types are always last.

};

// Designated initalizer (GCC ekstenzija)
const char *yaid_types_string_list[] = {
    [YA_ID_COMPONENT] = "YA_ID_COMPONENT",
    [YA_ID_ENTITY]    = "YA_ID_ENTITY",
    [YA_ID_UNKNOWN]   = "YA_ID_UNKNOWN",
};

static_assert(
    sizeof(yaid_types_string_list) / sizeof(yaid_types_string_list[0]) == YA_ID_UNKNOWN+1,
    "yaid_types_string_list: "
    "YAID_TYPES was modified but string_conversion_list was not changed in accordance."
);


/// Convert a `ya_id -> type` into its string counterpart.
ya_result ya_id_type_to_string(
    int    type,
    char **output
) {

    YA_DEBUG_SAINITY_CHECK {
        assert(type >= 0 && type <= YA_ID_UNKNOWN);
    }


} 

struct ya_object_debug_info {
    
    const char *nmspc; // Namespace to avoid collisions with third party components/entities.
    const char  *kind; // The inner type of the object, since we have different types of components
                       // this is where we will differentiate them.
    uint32_t     type; // The type of the object this id is a part of, example: component
    uint32_t       id; // Unique value from 0 to UINT32_MAX.

};

typedef uint32_t ya_id;

typedef struct ya_component_st {

    const char *nmspc;
    const char  *name;
    void        *data;
    
} ya_component;

typedef struct ya_entity_st {

    

} ya_entity;