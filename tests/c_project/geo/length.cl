module geo;

static double sq(double v) { return v * v; }

double dist2(point a, point b) { return sq(a.x - b.x) + sq(a.y - b.y); }
