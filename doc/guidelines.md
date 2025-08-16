# Naming conventions:

Rules:
1. Suffix everything with `ya_`
2. Structures have a prefix `_st`
    - If the structure is used for function arguments (intended only for more
    verbose arguments) prefix with `_ast`
3. Enums have a prefix of `_en`
4. Functions do not have a prefix.
5. Typedef data has a prefix of `_t`.
6. Header file structure:
    - Includes (#include <...>)
    - ECGEN_TEMPLATE if has any (YA_ECGEN_TEMPLATE(name, NAME, ...))
    - Enums (ya_name_kind_en)
    - Structs and typedef's (typedef struct ya_name_data_st {...} ya_name_data_t)
    - Init structs along side function templates. (ya_result_t ya_hello_world(...))