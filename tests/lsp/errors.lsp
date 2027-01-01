# errors while typing: clc's own, then the C compiler's; each one in its
# file, and gone when it is mended
#lines
open page.c-l
edit page.c-l all.push(one); ==> all.push(one)
edit page.c-l all.push(one)\n ==> all.push(one, two);\n
edit page.c-l (one, two) ==> (one)
# many changes, one check
type page.c-l return count; ==> return coun;
type page.c-l return coun; ==> return cou
edit page.c-l return cou ==> return count;
# brackets that don't match; a name a module doesn't have
edit page.c-l q.area(), ==> q.area(,
edit page.c-l q.area(, ==> q.area(),
edit page.c-l shapes.total ==> shapes.totel
edit page.c-l shapes.totel ==> shapes.total
# two errors at once, far from each other
edit page.c-l count += by; ==> count += ;
edit page.c-l Spot *spot = &p; ==> Spot *spot = ;
edit page.c-l count += ; ==> count += by;
edit page.c-l Spot *spot = ; ==> Spot *spot = &p;
# a text that isn't ASCII before the error: columns in UTF-16
edit page.c-l after = one.side; ==> after = one.size;
edit page.c-l one.size; ==> one.side;
# in an import that is open and not saved
open shapes.c-l
edit shapes.c-l s.side *= n; ==> s.side *= m;
save shapes.c-l
close shapes.c-l
edit page.c-l #import shapes ==> #import shape
close page.c-l
request what/ever
