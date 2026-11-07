module shapes;

#define PI_ISH 3.0

enum kind { CIRCLE, SQUARE };

typedef struct {
    kind kind;
    double size;
} t;

t circle(double r) { return (t){CIRCLE, r}; }
t square_of(double side) { return (t){SQUARE, side}; }
