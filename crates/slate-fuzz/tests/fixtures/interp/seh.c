// INTERP-ONLY
// INTERP-ARGS: --flavor=msvc -target x86_64-pc-windows-msvc
typedef unsigned long DWORD;
typedef unsigned long long ULONG_PTR;
typedef struct Record {
  DWORD code, flags;
  struct Record *next;
  void *address;
  DWORD count;
  ULONG_PTR information[15];
} Record;
typedef struct Pointers {
  Record *record;
  void *context;
} Pointers;
__declspec(dllimport) void __stdcall RaiseException(DWORD, DWORD, DWORD, const ULONG_PTR *);

static int order;
static void step(int digit) { order = order * 10 + digit; }
static int note(int digit, int disposition) {
  step(digit);
  return disposition;
}
static void raise(DWORD code) { RaiseException(code, 0, 0, 0); }

int no_exception(void) {
  int r = 1;
  __try {
    r = 2;
  } __except (1) {
    r = 3;
  }
  return r;
}
int code_in_handler(void) {
  __try {
    raise(0xE0000042);
    return 1;
  } __except (_exception_code() == 0xE0000042) {
    return (int)(_exception_code() & 0xff);
  }
  return 2;
}
int filters_run_before_finally(void) {
  order = 0;
  __try {
    __try {
      __try {
        raise(5);
      } __finally {
        step(3 + _abnormal_termination());
      }
    } __except (note(1, 0)) {
      step(9);
    }
  } __except (note(2, 1)) {
    step(5);
  }
  return order;
}
int filter_sees_locals_of_its_function(void) {
  int seen = 0, value = 7;
  __try {
    value = 8;
    raise(1);
  } __except (seen = value, 1) {
    return seen * 10 + value;
  }
  return 0;
}
int continues_execution(void) {
  int r = 0;
  __try {
    raise(1);
    r = 5;
  } __except (r += 1, -1) {
    r = 9;
  }
  return r;
}
static int parameters(Pointers *p, int *out) {
  *out = (int)(p->record->information[0] * 10 + p->record->information[1]) + (int)p->record->count * 100;
  return 1;
}
int exception_parameters(void) {
  ULONG_PTR values[2] = {4, 2};
  int r = 0;
  __try {
    RaiseException(1, 0, 2, values);
  } __except (parameters(_exception_info(), &r)) {
    return r;
  }
  return 0;
}
static int unwinding_callee(int n) {
  int local = n;
  __try {
    if (n == 0)
      raise(3);
    return unwinding_callee(n - 1) + local;
  } __finally {
    step(n + 1);
  }
}
int unwinds_calls(void) {
  order = 0;
  __try {
    unwinding_callee(3);
  } __except (1) {
    step(9);
  }
  return order;
}
int normal_and_abnormal_finally(void) {
  order = 0;
  __try {
    step(1);
  } __finally {
    step(2 + _abnormal_termination());
  }
  __try {
    __leave;
  } __finally {
    step(4 + _abnormal_termination());
  }
  for (int i = 0; i < 1; i++) {
    __try {
      continue;
    } __finally {
      step(6 + _abnormal_termination());
    }
  }
  return order;
}
static int returns_through_finally(void) {
  __try {
    return order;
  } __finally {
    order = 8;
  }
}
int return_value_is_computed_first(void) {
  order = 3;
  int r = returns_through_finally();
  return r * 10 + order;
}
int finally_replaces_exception(void) {
  int r = 0;
  __try {
    __try {
      __try {
        raise(0x11);
      } __finally {
        __try {
          raise(0x22);
        } __except (1) {
          r = _exception_code();
        }
      }
    } __finally {
      r++;
    }
  } __except (1) {
    return r * 100 + (int)_exception_code();
  }
  return 0;
}
int raises_in_handler(void) {
  __try {
    __try {
      raise(1);
    } __except (1) {
      raise(2);
    }
  } __except (1) {
    return _exception_code();
  }
  return 0;
}
int raises_inside_expression(void) {
  int r = 1;
  __try {
    r = r + unwinding_callee(0);
  } __except (1) {
    r = r + 1;
  }
  return r;
}
int noncontinuable(void) {
  int r = 0;
  __try {
    __try {
      RaiseException(7, 1, 0, 0);
    } __except (r++, _exception_code() == 7 ? -1 : 0) {
      return 1;
    }
  } __except (_exception_code() == 0xC0000025) {
    return r * 10 + 5;
  }
  return 0;
}
int leaves_loop(void) {
  int r = 0;
  while (1) {
    __try {
      r++;
      if (r == 3)
        break;
    } __except (1) {
      return -1;
    }
  }
  return r;
}

int unhandled(void) {
  __try {
    raise(0xE0000001);
  } __finally {
    step(1);
  }
  return 0;
}

// CHECK: @no_exception: return i32 2
// CHECK-NEXT: @code_in_handler: return i32 66
// CHECK-NEXT: @filters_run_before_finally: return i32 1245
// CHECK-NEXT: @filter_sees_locals_of_its_function: return i32 88
// CHECK-NEXT: @continues_execution: return i32 5
// CHECK-NEXT: @exception_parameters: return i32 242
// CHECK-NEXT: @unwinds_calls: return i32 12349
// CHECK-NEXT: @normal_and_abnormal_finally: return i32 1247
// CHECK-NEXT: @returns_through_finally: return i32 0
// CHECK-NEXT: @return_value_is_computed_first: return i32 38
// CHECK-NEXT: @finally_replaces_exception: return i32 3517
// CHECK-NEXT: @raises_in_handler: return i32 2
// CHECK-NEXT: @raises_inside_expression: return i32 2
// CHECK-NEXT: @noncontinuable: return i32 25
// CHECK-NEXT: @leaves_loop: return i32 3
// CHECK-NEXT: @unhandled: unhandled exception 0xe0000001
