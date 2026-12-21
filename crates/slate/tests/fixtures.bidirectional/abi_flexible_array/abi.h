struct packet {
  double value;
  unsigned char data[];
};

struct pair {
  double x, y;
  unsigned char data[0];
};

struct packet add(struct packet p, double delta);
struct pair shift(struct pair p, double delta);

struct triple {
  double x, y, z;
  unsigned char data[];
};

struct triple rotate(struct triple p);
