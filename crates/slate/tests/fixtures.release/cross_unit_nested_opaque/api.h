struct state;
struct left;
struct right;
struct split;

struct state *make(void);
int get(struct state *state);
int top(struct state *state);
int named(struct state *state, const char *name);

struct left *make_left(void);
int left_value(struct left *left);
int right_value(struct left *left);

struct split *make_split(void);
int split_value(struct split *split);
