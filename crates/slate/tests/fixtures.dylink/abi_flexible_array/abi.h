struct packet {
  double value;
  unsigned char data[];
};

typedef int (*check_fn)(struct packet, double);
typedef struct packet (*make_fn)(double);
