float x;

[[gnu::const]] int foo(int);

void callback(int a, int* b, int c)
{
    for (int i = 0; i < a; ++i) {
        int j = 0;
        ;
        // [[clang::assume(b[i])]];
        do {
            x = c;
            ++j;
        } while (j < b[i]);
    }
}
