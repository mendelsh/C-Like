# the table hover and definition are answered from: right after an edit it is
# the old one, its places moved
+ open page.c-l
# (not read yet: the last of each kind is answered, when it is)
+ hover page.c-l co|unt += by
+ definition page.c-l spot = &|p;
hover page.c-l by|;
request clc/tables
# lines before, in the same line, right after a name
type page.c-l // Where things are. ==> // Where\n// things\n// are.
+ hover page.c-l one.big|ger
+ definition page.c-l co|unt += by
definition page.c-l one.big|ger
type page.c-l defer all.free(); ==> defer  all.free();
definition page.c-l al|l.free
type page.c-l return count; ==> return count + 1;
+ hover page.c-l return co|unt
hover page.c-l return co|unt
# a longer name is another one
type page.c-l spot.x); ==> spot.xy);
+ hover page.c-l spot.x|y
hover page.c-l spot.x|y
edit page.c-l spot.xy); ==> spot.x);
# its declaration is edited: what it was isn't said, where it is still is
type page.c-l static int count ==> static long count
+ hover page.c-l co|unt += by
+ definition page.c-l co|unt += by
hover page.c-l co|unt += by
# ... and gone
type page.c-l int after = one.side; ==> int later = one.side;
+ definition page.c-l next(aft|er)
definition page.c-l next(aft|er)
edit page.c-l int later = one.side; ==> int after = one.side;
# text that is taken away
type page.c-l all.push(one);\n    all.push(one.b ==> all.push(one.b
+ definition page.c-l one.big|ger
definition page.c-l spot = &|p;
# an edit in an open file that another one uses
open shapes.c-l
request clc/tables
type shapes.c-l // The area of s. ==> // The area\n// of s.
+ definition page.c-l q.ar|ea()
+ definition page.c-l shapes.PA|GE
definition shapes.c-l int s|um
# a closed file has none
close page.c-l
request clc/tables
close shapes.c-l
request clc/tables
# an edit in one while the table of the other is made
+ open page.c-l
+ open shapes.c-l
+ definition page.c-l q.ar|ea()
type shapes.c-l // The area of s. ==> // The area\n// of\n// s.
+ definition page.c-l shapes.PA|GE
definition page.c-l q.ar|ea()
close shapes.c-l
close page.c-l
