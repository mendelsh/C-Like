// Valid C that clc can't read yet (#ifdef inside { }): clc skips this
// header quietly; the C compiler still uses it.
static const int weird_table[] = {
#ifdef NOT_SET
    1,
#endif
    2
};
