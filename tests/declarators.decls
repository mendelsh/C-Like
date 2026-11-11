7: key: K (a type name)  =>  K key
7: value: V (a type name)  =>  V value
8: a: T (a type name)  =>  T a
8: b: T (a type name)  =>  T b
11: f: array [3] of pointer to function (char) returning pointer to int
12: p: pointer to array [3] of int
13: fp: pointer to function (void) returning pointer to array [10] of pointer to char
14: handler: pointer to function (int, pointer to const char, ...) returning void
15: signal_like: function (int, pointer to function (int) returning void) returning pointer to function (int) returning void
16: deep: pointer to function (pointer to function (void) returning int, array of pointer to char) returning pointer to array [5] of int
17: table: array [2] of pointer to function (int) returning void
18: cmp_t: pointer to function (pointer to const void, pointer to const void) returning int
19: point_t: struct point
19: point_p: pointer to struct point
19: x: int
19: y: int
22: names: array of const pointer to const char
23: vp: volatile pointer to const char
24: pq: restrict pointer to volatile pointer to const pointer to int
25: cv: const volatile int
28: big: unsigned long int
28: bp: pointer to unsigned long int
28: bpp: pointer to pointer to unsigned long int
29: bytes: array [4 * 2 + 1] of unsigned char
29: more: array of array [2] of unsigned char
30: x: int
30: y: pointer to int
30: z: array [2] of int
31: weird: long long unsigned
35: next: pointer to struct node
36: bits: int
36: (no name): int
36: more: int
37: u: union
37: i: int
37: f: float
38: cb: pointer to function (pointer to void, int) returning int
40: c1: enum color
40: c2: pointer to enum color
41: anon: struct
41: a: int
41: inner: struct
41: b: int
44: add: function (int, const int) returning int
45: printf2: function (restrict pointer to const char, ...) returning int
46: unused_fn: function (void) returning int
47: arr_param: function (int, array [static 3] of int, array [n] of array [n] of int, array of pointer to char) returning int
48: with_default: function (function (int) returning int, function (size_t) returning int, int, int) returning int
49: noparams: function () returning int
52: aligned: int
53: same: typeof (aligned)
54: at1: int
54: at2: pointer to int
55: c23: int
58: r: [int, char *]record  =>  record__int__char_p r
59: pp: [[int]pair]pair  =>  pair__pair__int pp
60: cp: array [2] of const [int]pair  =>  const pair__int cp[2]
61: handlers: [void (*)(int)]pair  =>  pair__fn__void_of_int handlers
64: s: slice of int  =>  slice__int s
65: words: slice of pointer to const char  =>  slice__const_char_p words
66: grid: slice of slice of int  =>  slice__slice__int grid
67: rows: array [3] of slice of int  =>  slice__int rows[3]
68: of_arrays: slice of array [3] of int  =>  slice__int_3_ of_arrays
69: ps: pointer to slice of int  =>  slice__int *ps
70: pairs: slice of [int]pair  =>  slice__pair__int pairs
71: name: slice of const char  =>  static slice__const_char name
72: sum: function (slice of int, size_t) returning int  =>  int sum(slice__int s, size_t from)
75: get: function (void) returning slice of int  =>  slice__int get(void)
76: get_names: function (void) returning slice of pointer to const char  =>  slice__const_char_p get_names(void)
77: get_pointer: function (void) returning pointer to slice of int  =>  slice__int *get_pointer(void)
80: rest: function (slice of T (a type name), pointer to [T]pair) returning slice of T (a type name)  =>  slice__T rest(slice__T s, pair__T *q)
81: first: T (a type name)  =>  T first
82: both: [T[..]]pair  =>  pair__slice__T both
86: main: function (void) returning int
87: origin: const struct point
87: po: pointer to const struct point
88: n: int
89: vla: array [n + 1] of int
90: i: int
90: m: int
91: pt: point_t
91: (no name): point_t
92: pp2: pointer to struct point
92: (no name): pointer to struct point
93: v: pointer to void
93: (no name): pointer to function (int) returning void
94: parr: pointer to array [3] of int
94: (no name): pointer to array [3] of int
95: ap: va_list
96: t: slice of int  =>  slice__int t
96: k: int
97: (no name): int
97: (no name): unsigned long long
97: (no name): int
97: (no name): array [2] of pointer to char
98: (no name): int
98: (no name): slice of pointer to const char  =>  slice__const_char_p
98: (no name): int
98: (no name): [int]pair  =>  pair__int
99: (no name): int
99: (no name): slice of array [3] of int  =>  slice__int_3_
99: (no name): int
99: (no name): pointer to slice of int  =>  slice__int *
