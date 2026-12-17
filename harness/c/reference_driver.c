/* The reference's driver: « reference <leaf> [cases [answers]] » reads a file of cases (/cases/cases) and writes a
   file of answers (/answers/answers), one answer per case.
   It holds the ORIGINAL whole (reference/tinyexpr.c is included as it is, so that its internal functions are reached
   here) and says, leaf by leaf, what the input is and what the answer is: port/LEAVES.md says the same in words.
   Each leaf is made a total function: where the original may not be called, the driver refuses and does not call it.

   Framing (the judge's): cases « <u32 length><bytes> »…, answers « <u32 index><u8 status><u32 length><bytes> »…,
   little-endian; status 0 with the answer, or 1, a refusal, with nothing.

   A number is always given and answered as the 8 bytes of its IEEE 754 double, little-endian; every NaN is answered
   as the one NaN 0x7ff8000000000000 (the original's NaNs carry a sign and a payload nobody means). */
#include "../../reference/tinyexpr.c"

typedef int (*leaf_function)(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len);

static unsigned long u32_at(const unsigned char *p)
{
    return (unsigned long)p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24;
}

static void put_u32(FILE *f, unsigned long v)
{
    fputc((int)(v & 255), f);
    fputc((int)((v >> 8) & 255), f);
    fputc((int)((v >> 16) & 255), f);
    fputc((int)((v >> 24) & 255), f);
}

static double double_at(const unsigned char *p)
{
    unsigned long long bits = 0;
    double d;
    int i;
    for (i = 7; i >= 0; i--)
        bits = bits << 8 | p[i];
    memcpy(&d, &bits, sizeof d);
    return d;
}

static void put_double(unsigned char *out, double d)
{
    unsigned long long bits;
    int i;
    if (d != d)
        bits = 0x7ff8000000000000ULL;
    else
        memcpy(&bits, &d, sizeof bits);
    for (i = 0; i < 8; i++)
        out[i] = (unsigned char)(bits >> (8 * i));
}

/* the text of a case, with the zero byte a C string ends with: a case that holds a zero byte is refused */
static char *text_of(const unsigned char *in, size_t n)
{
    char *text;
    if (memchr(in, 0, n))
        return NULL;
    text = calloc(n + 8, 1);
    if (!text)
        exit(3);
    memcpy(text, in, n);
    return text;
}

/* number: the text of a number, from its first byte; the answer: the token's kind (0 a number, 1 an error), the
   number's 8 bytes, the count of bytes read (u32). */
static int leaf_number(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    state s;
    double value;
    char *text = n <= 64 && cap >= 13 ? text_of(in, n) : NULL;
    unsigned long used;
    if (!text)
        return 1;
    memset(&s, 0, sizeof s);
    s.next = text;
    value = parse_number(&s);
    used = (unsigned long)(s.next - text);
    out[0] = s.type == TOK_NUMBER ? 0 : 1;
    put_double(out + 1, value);
    out[9] = (unsigned char)used, out[10] = (unsigned char)(used >> 8), out[11] = (unsigned char)(used >> 16), out[12] = (unsigned char)(used >> 24);
    *len = 13;
    free(text);
    return 0;
}

/* combin: one byte (0 fac, 1 ncr, 2 npr) and two doubles (17 bytes); the answer, the double. fac reads the first. */
static int leaf_combin(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    double a, b, r;
    if (n != 17 || cap < 8 || in[0] > 2)
        return 1;
    a = double_at(in + 1);
    b = double_at(in + 9);
    r = in[0] == 0 ? fac(a) : in[0] == 1 ? ncr(a, b) : npr(a, b);
    put_double(out, r);
    *len = 8;
    return 0;
}

/* builtins: one byte (the place of a function in the original's table, 0 to 23) and two doubles (17 bytes); the
   answer, the double the function gives (the second is ignored by a function of fewer arguments). fac, ncr and npr
   are the leaf `combin`'s: refused here. */
static int leaf_builtins(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    const size_t count = sizeof functions / sizeof *functions - 1;
    const te_variable *f;
    double a, b, r;
    if (n != 17 || cap < 8 || in[0] >= count)
        return 1;
    f = functions + in[0];
    if (!strcmp(f->name, "fac") || !strcmp(f->name, "ncr") || !strcmp(f->name, "npr"))
        return 1;
    a = double_at(in + 1);
    b = double_at(in + 9);
    switch (ARITY(f->type)) {
    case 0: r = ((double (*)(void))f->address)(); break;
    case 1: r = ((double (*)(double))f->address)(a); break;
    default: r = ((double (*)(double, double))f->address)(a, b); break;
    }
    put_double(out, r);
    *len = 8;
    return 0;
}

/* tokens: a text (at most 256 bytes); the answer: the tokens `next_token` reads from it one after the other, with
   the variables x, y and z known, up to the end or the first error (at most 300). Each token: its kind (one byte), the
   count of bytes read so far (u16), and: 5 a number: its 8 bytes; 6 a variable: 0, 1 or 2 for x, y or z; 7 an
   operator: its precedence, then its place in the list OPERATORS below; 8 a function: its place in the original's
   table. The kinds: 0 the end, 1 an error, 2 a comma, 3 « ( », 4 « ) ». */
static int leaf_tokens(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    double vars[3] = {0, 0, 0};
    te_variable lookup[3] = {{"x", &vars[0], TE_VARIABLE, 0}, {"y", &vars[1], TE_VARIABLE, 0}, {"z", &vars[2], TE_VARIABLE, 0}};
    const void *operators[15] = {(const void *)add, (const void *)sub, (const void *)mul, (const void *)divide,
                                 (const void *)pow, (const void *)fmod, (const void *)not_equal, (const void *)logical_not,
                                 (const void *)equal, (const void *)lower_eq, (const void *)lower, (const void *)greater_eq,
                                 (const void *)greater, (const void *)logical_and, (const void *)logical_or};
    state s;
    char *text = n <= 256 ? text_of(in, n) : NULL;
    size_t at = 0;
    int tokens;
    if (!text || cap < 12 * n + 64)
        return 1;
    memset(&s, 0, sizeof s);
    s.next = text;
    s.lookup = lookup;
    s.lookup_len = 3;
    for (tokens = 0; tokens < 300; tokens++) {
        unsigned long used;
        int kind, i;
        next_token(&s);
        used = (unsigned long)(s.next - text);
        switch (s.type) {
        case TOK_END: kind = 0; break;
        case TOK_ERROR: kind = 1; break;
        case TOK_SEP: kind = 2; break;
        case TOK_OPEN: kind = 3; break;
        case TOK_CLOSE: kind = 4; break;
        case TOK_NUMBER: kind = 5; break;
        case TOK_VARIABLE: kind = 6; break;
        case TOK_INFIX: kind = 7; break;
        default: kind = IS_FUNCTION(s.type) ? 8 : 255; break;
        }
        out[at++] = (unsigned char)kind;
        out[at++] = (unsigned char)used;
        out[at++] = (unsigned char)(used >> 8);
        if (kind == 5) {
            put_double(out + at, s.value);
            at += 8;
        } else if (kind == 6) {
            out[at++] = (unsigned char)(s.bound - vars);
        } else if (kind == 7) {
            out[at++] = (unsigned char)s.prec;
            for (i = 0; i < 15 && operators[i] != s.function; i++)
                ;
            out[at++] = (unsigned char)i;
        } else if (kind == 8) {
            for (i = 0; functions[i].name && functions[i].address != s.function; i++)
                ;
            out[at++] = (unsigned char)i;
        }
        if (kind == 0 || kind == 1 || kind == 255)
            break;
    }
    *len = at;
    free(text);
    return 0;
}

/* interp: one byte, the mode (0 `te_interp`: no variable is known; 1 `te_compile` with x, y and z known), six doubles
   (x, y, z, then x, y, z again: 48 bytes), then the expression (at most 1150 bytes). The answer: 1 and the error
   (an int, 4 bytes) when the original reports one (`te_interp` or `te_compile` sets one); else 0 and the value
   (the 8 bytes), and, in mode 1, the value again once x, y and z hold the second three. */
static int leaf_interp(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *len)
{
    double vars[3];
    te_variable lookup[3] = {{"x", &vars[0], TE_VARIABLE, 0}, {"y", &vars[1], TE_VARIABLE, 0}, {"z", &vars[2], TE_VARIABLE, 0}};
    int error = 12345, i;
    char *text;
    if (n < 49 || n > 1199 || in[0] > 1 || cap < 17)
        return 1;
    text = text_of(in + 49, n - 49);
    if (!text)
        return 1;
    for (i = 0; i < 3; i++)
        vars[i] = double_at(in + 1 + 8 * i);
    if (in[0] == 0) {
        double value = te_interp(text, &error);
        if (error) {
            out[0] = 1;
            memcpy(out + 1, &error, 4);
            *len = 5;
        } else {
            out[0] = 0;
            put_double(out + 1, value);
            *len = 9;
        }
    } else {
        te_expr *expr = te_compile(text, lookup, 3, &error);
        if (!expr) {
            out[0] = 1;
            memcpy(out + 1, &error, 4);
            *len = 5;
        } else {
            out[0] = 0;
            put_double(out + 1, te_eval(expr));
            for (i = 0; i < 3; i++)
                vars[i] = double_at(in + 25 + 8 * i);
            put_double(out + 9, te_eval(expr));
            *len = 17;
            te_free(expr);
        }
    }
    free(text);
    return 0;
}

int main(int argc, char **argv)
{
    static const struct { const char *name; leaf_function leaf; } leaves[] = {
        {"number", leaf_number}, {"combin", leaf_combin}, {"builtins", leaf_builtins}, {"tokens", leaf_tokens}, {"interp", leaf_interp}};
    leaf_function leaf = NULL;
    FILE *in, *out;
    unsigned char *cases;
    long size;
    size_t at = 0, i;
    unsigned long index = 0;
    for (i = 0; argc >= 2 && argc <= 4 && i < sizeof leaves / sizeof *leaves; i++)
        if (!strcmp(argv[1], leaves[i].name))
            leaf = leaves[i].leaf;
    if (!leaf)
        return 2;
    in = fopen(argc > 2 ? argv[2] : "/cases/cases", "rb");
    if (!in || fseek(in, 0, SEEK_END) || (size = ftell(in)) < 0 || fseek(in, 0, SEEK_SET))
        return 3;
    cases = malloc((size_t)size + 1);
    if (!cases || fread(cases, 1, (size_t)size, in) != (size_t)size)
        return 3;
    fclose(in);
    out = fopen(argc > 3 ? argv[3] : "/answers/answers", "wb");
    if (!out)
        return 3;
    while (at + 4 <= (size_t)size) {
        unsigned long n = u32_at(cases + at);
        size_t cap = 12 * n + 64, len = 0;
        unsigned char *copy, *buffer;
        int status;
        at += 4;
        if (n > (size_t)size - at)
            return 3;
        /* the case in a block of its own, of exactly its length, so that a read beyond it is seen by the sanitizer */
        copy = malloc(n ? n : 1);
        buffer = calloc(cap, 1);
        if (!copy || !buffer)
            return 3;
        memcpy(copy, cases + at, n);
        status = leaf(copy, n, buffer, cap, &len);
        if (status == 0 && len > cap)
            return 4;
        put_u32(out, index++);
        fputc(status, out);
        put_u32(out, status == 0 ? len : 0);
        if (status == 0)
            fwrite(buffer, 1, len, out);
        free(copy);
        free(buffer);
        at += n;
    }
    free(cases);
    return (at == (size_t)size && fclose(out) == 0) ? 0 : 3;
}
