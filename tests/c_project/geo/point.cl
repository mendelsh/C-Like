// geo is a folder module: point.cl and length.cl
module geo;

struct point { double x, y; };

point at(double x, double y) { return (point){x, y}; }
