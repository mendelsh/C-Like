// A C header that only names its struct: the module defines it.
typedef struct Counter Counter;
Counter *counter_new(int start);
int counter_bump(Counter *c);
void counter_free(Counter *c);
