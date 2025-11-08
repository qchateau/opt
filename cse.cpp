
extern "C" {

extern int y[255];
static bool cond(int v)
{
    return y[v];
}

extern float s[255];
static void sink(int v)
{
    s[v] = v;
}

// BAD:
// 1 call to cond(1) but still 2 calls to cond(2)
// 3 stores
int bad1()
{
    if (cond(1) && cond(2))
        sink(1);
    if (cond(10) && cond(11))
        sink(2);
    if (cond(1) && cond(2))
        sink(1);
    return 0;
}

// BAD:
// 3 stores
extern const bool cond1;
extern const bool cond2;
int bad2()
{
    if (cond1)
        sink(1);
    if (cond2)
        sink(2);
    if (cond1)
        sink(1);
    return 0;
}

// Written like this, clang recognize the pattern
// Only 2 stores at most
int ok1()
{
    if (cond1) {
        sink(1);
        if (cond2)
            sink(2);
        if (cond1)
            sink(1);
    }
    else {
        if (cond2)
            sink(2);
        if (cond1)
            sink(1);
    }
    return 0;
}
}
