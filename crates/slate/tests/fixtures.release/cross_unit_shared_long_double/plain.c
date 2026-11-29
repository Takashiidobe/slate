#include <string.h>

struct LongDouble {
    int value;
};

int plain_value(struct LongDouble **record, const char *name);

int plain_record(const char *name) {
    struct LongDouble record = {3};
    struct LongDouble *ref = &record;
    return plain_value(&ref, name);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::[[LONGDOUBLE_0:LongDouble_[0-9]+]] as LongDouble;
// CHECK-NEXT: use crate::__slate_unit_value::plain_value;
// CHECK-EMPTY:
// CHECK-NEXT: pub fn plain_record(name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     let mut record: LongDouble = LongDouble { value: 3 };
// CHECK-NEXT:     let r#ref: *mut LongDouble = core::ptr::addr_of_mut!(record);
// CHECK-NEXT:     plain_value(&r#ref, name)
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
