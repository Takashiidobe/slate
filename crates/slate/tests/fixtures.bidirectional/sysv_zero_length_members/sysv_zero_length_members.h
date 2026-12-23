typedef struct {
    float a; int zero[0]; float b;
} int_between;

typedef struct {
    float a; int zero[0];
} int_after;

typedef struct {
    double c; float a; char zero[0]; float b;
} mixed_words;

typedef struct {
    float a; struct { float x, y; } zero[0][2]; float b;
} wide_rows;

typedef struct {
    float a; struct { short zero[0]; } inner; float b;
} nested;

typedef struct {
    float a; float zero[0]; float b;
} same_class;

#pragma pack(push, 2)
typedef struct {
    float a; int c; short d; float zero[0]; short e;
} packed_float;

typedef struct {
    float a; long long zero[0]; float b;
} packed_long;
#pragma pack(pop)

int take_int_between(int lead, int_between value, float tail, int last);
int_between make_int_between(float a);
int take_int_after(int lead, int_after value, float tail, int last);
int_after make_int_after(float a);
int take_mixed_words(int lead, mixed_words value, float tail, int last);
mixed_words make_mixed_words(float a);
int take_wide_rows(int lead, wide_rows value, float tail, int last);
wide_rows make_wide_rows(float a);
int take_nested(int lead, nested value, float tail, int last);
nested make_nested(float a);
int take_same_class(int lead, same_class value, float tail, int last);
same_class make_same_class(float a);
int take_packed_float(int lead, packed_float value, float tail, int last);
packed_float make_packed_float(float a);
int take_packed_long(int lead, packed_long value, float tail, int last);
packed_long make_packed_long(float a);
