#define NDEBUG
#include <assert.h>
#include "assert_templates.h"

int ndebug_unit(int n) {
    return checked(n);
}
