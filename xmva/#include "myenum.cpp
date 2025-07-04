#include "myenum.h"

MY_ENUM(
    foo, FOO, // ime  u lowercase i uppercase
    BAR, // članovi enuma
    BOO,
    FAR
)

// Se pretvori u...

enum foo {
    FOO_BAR,
    FOO_BOO,
    FOO_FAR
}

const char* foo_to_string(enum foo value) {...}