/* The generator of cases: « generate <leaf> <count> [cases] », the seed (hexadecimal) on its input; writes /cases/cases
   (the judge's framing: « <u32 length><bytes> »…). For each leaf:
   - FIXED cases, at every draw: the quirks of the original that a reader of reference/tinyexpr.c names (a number
     read by hand, hexadecimal numbers, an exponent that needs digits, « -2^2 », « 2^3^2 », « !-x », a comma, a
     function with or without its parentheses, the depth bound of 512, a text one byte past what the leaf allows);
   - DRAWN cases: numbers of every shape and size, doubles of every kind (zero of either sign, infinities, NaN, the
     bounds of an unsigned int and of an unsigned long long, powers of ten), the names of the functions and their
     near misses, expressions of every operator and every nesting, then those same expressions with one byte
     deleted, changed or inserted so that most kinds of error are met, and text of any bytes.
   The order is drawn too. A wrong leaf that is accepted names a path these cases do not reach: add the case here.
   Each leaf's bound is its unit's « case_bytes » in bee/reference/project.json: no case is ever longer. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LONGEST = 1200 };

static unsigned long long state[2];

static unsigned long long next(void)
{
    unsigned long long a = state[0], b = state[1];
    state[0] = b;
    a ^= a << 23;
    state[1] = a ^ b ^ (a >> 17) ^ (b >> 26);
    return state[1] + b;
}

static size_t below(size_t n) { return (size_t)(next() % n); }

/* whether an expression may name x, y and z (it may not where the original is asked with no variable known, most often) */
static int use_vars = 1;

typedef struct { unsigned char bytes[LONGEST]; size_t length; } text;

static void put(text *t, int byte)
{
    if (t->length < LONGEST)
        t->bytes[t->length++] = (unsigned char)byte;
}

static void puts_in(text *t, const char *s)
{
    while (*s)
        put(t, *s++);
}

static void put_bits(text *t, unsigned long long bits)
{
    int i;
    for (i = 0; i < 8; i++)
        put(t, (int)((bits >> (8 * i)) & 255));
}

static void put_double(text *t, double d)
{
    unsigned long long bits;
    memcpy(&bits, &d, sizeof bits);
    put_bits(t, bits);
}

/* a double that the original treats differently from the others, or one of the commonest */
static double interesting(void)
{
    static const double list[] = {
        0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 2.0, -2.0, 3.0, 10.0, 100.0, 0.1, 0.2, 0.3, 3.14159, 1.5, 2.5, -2.5, 7.0, 12.0,
        20.0, 21.0, 22.0, 23.0, 25.0, 30.0, 50.0, 64.0, 65.0, 100000.0, 1e10, 1e15, 1e16, 1e22, 1e23, 1e100, 1e300, 1e308,
        -1e308, 1.7976931348623157e308, 2.2250738585072014e-308, 5e-324, 1e-300, 4294967295.0, 4294967296.0, 4294967294.0,
        4294967295.5, 18446744073709551615.0, 18446744073709551616.0, 9007199254740992.0, 2147483647.0, 2147483648.0,
        -2147483648.0, 255.0, 256.0, 65535.0, 65536.0, 1.0e-5, 123456789.0, 0.75, 1.0 / 3.0, 6.02214076e23};
    switch (below(10)) {
    case 0: return INFINITY;
    case 1: return -INFINITY;
    case 2: return NAN;
    case 3: return (double)below(25);
    case 4: return (double)((long long)below(2000001) - 1000000) / 1000.0;
    case 5: {
        unsigned long long bits = next();
        double d;
        memcpy(&d, &bits, sizeof d);
        return d;
    }
    case 6: return (double)below(4000);
    default: return list[below(sizeof list / sizeof *list)];
    }
}

static void digits(text *t, size_t most)
{
    size_t n = 1 + below(most), i;
    for (i = 0; i < n; i++)
        put(t, '0' + (int)below(10));
}

static void hex_digits(text *t, size_t most)
{
    static const char hex[] = "0123456789abcdefABCDEF";
    size_t n = 1 + below(most), i;
    for (i = 0; i < n; i++)
        put(t, hex[below(sizeof hex - 1)]);
}

/* the text of a number, as the original reads one (and some it reads in part) */
static void number(text *t)
{
    switch (below(14)) {
    case 0: case 1: digits(t, 4); break;
    case 2: digits(t, 20); break;
    case 3: digits(t, 6); put(t, '.'); digits(t, 6); break;
    case 4: put(t, '.'); digits(t, 8); break;
    case 5: digits(t, 5); put(t, '.'); break;
    case 6: digits(t, 3); put(t, below(2) ? 'e' : 'E'); if (below(2)) put(t, below(2) ? '+' : '-'); digits(t, 3); break;
    case 7: digits(t, 3); put(t, '.'); digits(t, 3); put(t, 'e'); put(t, below(2) ? '-' : '+'); digits(t, 2); break;
    case 8: puts_in(t, below(2) ? "0x" : "0X"); hex_digits(t, 10); break;
    case 9: digits(t, 3); put(t, 'e'); if (below(2)) put(t, '-'); put(t, '0' + (int)below(10)); put(t, '0' + (int)below(10)); break;
    case 10: puts_in(t, "0."); { size_t z = below(30), i; for (i = 0; i < z; i++) put(t, '0'); } digits(t, 5); break;
    case 11: digits(t, 3); put(t, 'e'); if (below(2)) put(t, below(2) ? '+' : '-'); break;      /* an exponent without digits */
    case 12: digits(t, 22); put(t, '.'); digits(t, 22); break;
    default: put(t, '0' + (int)below(10)); break;
    }
}

static const char *const NAMES0[] = {"e", "pi"};
static const char *const NAMES1[] = {"abs", "acos", "asin", "atan", "ceil", "cos", "cosh", "exp", "fac", "floor", "ln", "log",
                                      "log10", "sin", "sinh", "sqrt", "tan", "tanh"};
static const char *const NAMES2[] = {"atan2", "ncr", "npr", "pow"};
static const char *const NEAR[] = {"sinx", "si", "Sin", "SIN", "pii", "p", "exp2", "ex", "log1", "log100", "lg", "ncr2", "atan3", "ata",
                                    "a", "abs_", "x1", "x_", "_x", "xx", "X", "w", "t", "tanh2", "fac1", "floo", "ceill", "sqr", "pow2",
                                    "e1", "pi2", "ee", "e_", "z_z", "yz", "xyz", "cosh1", "ln2", "n", "nc", "npr1", "atan22"};

static void name(text *t)
{
    switch (below(8)) {
    case 0: puts_in(t, NAMES0[below(2)]); break;
    case 1: case 2: case 3: puts_in(t, NAMES1[below(sizeof NAMES1 / sizeof *NAMES1)]); break;
    case 4: puts_in(t, NAMES2[below(4)]); break;
    case 5: puts_in(t, NEAR[below(sizeof NEAR / sizeof *NEAR)]); break;
    case 6: put(t, "xyz"[below(3)]); break;
    default: put(t, 'a' + (int)below(26)); if (below(2)) put(t, '0' + (int)below(10)); break;
    }
}

static void blank(text *t)
{
    size_t n = below(5) == 0 ? 1 + below(3) : 0, i;
    for (i = 0; i < n; i++)
        put(t, " \t\n\r"[below(4)]);
}

static void op(text *t)
{
    static const char *const ops[] = {"+", "-", "*", "/", "^", "%", "==", "!=", "<", "<=", ">", ">=", "&&", "||",
                                      "+", "-", "*", "/", "^", "%"};
    blank(t);
    puts_in(t, ops[below(sizeof ops / sizeof *ops)]);
    blank(t);
}

/* a whole expression, from the original's grammar, of about `room` bytes at most */
static void expr(text *t, int depth, size_t room)
{
    int r;
    if (t->length >= room || depth <= 0)
        r = (int)below(4);
    else
        r = (int)below(16);
    blank(t);
    switch (r) {
    case 0: case 1: number(t); break;
    case 2: if (use_vars) put(t, "xyz"[below(3)]); else number(t); break;
    case 3: puts_in(t, NAMES0[below(2)]); if (below(3) == 0) puts_in(t, "()"); break;
    case 4: case 5: case 6: case 7:
        expr(t, depth - 1, room); op(t); expr(t, depth - 1, room); break;
    case 8: {
        size_t n = 1 + below(3), i;
        for (i = 0; i < n; i++) put(t, "-+!"[below(3)]);
        expr(t, depth - 1, room);
        break;
    }
    case 9: put(t, '('); expr(t, depth - 1, room); put(t, ')'); break;
    case 10: case 11:
        puts_in(t, NAMES1[below(sizeof NAMES1 / sizeof *NAMES1)]);
        if (below(2)) { put(t, '('); expr(t, depth - 1, room); put(t, ')'); } else { put(t, ' '); expr(t, depth - 1, room); }
        break;
    case 12: case 13:
        puts_in(t, NAMES2[below(4)]);
        put(t, '('); expr(t, depth - 1, room); put(t, ','); expr(t, depth - 1, room); put(t, ')');
        break;
    case 14: put(t, '('); expr(t, depth - 1, room); put(t, ','); expr(t, depth - 1, room); put(t, ')'); break;
    default: puts_in(t, NAMES1[below(sizeof NAMES1 / sizeof *NAMES1)]); put(t, ' '); expr(t, depth - 1, room); op(t); expr(t, depth - 1, room); break;
    }
    blank(t);
}

/* a text broken in one or two places, from `from` on */
static void mutate(text *t, size_t from)
{
    size_t times = 1 + below(2), k;
    for (k = 0; k < times && t->length > from; k++) {
        size_t at = from + below(t->length - from), i;
        switch (below(4)) {
        case 0: for (i = at; i + 1 < t->length; i++) t->bytes[i] = t->bytes[i + 1]; t->length--; break;
        case 1: t->bytes[at] = "()+-*/^%,!=<>&|.eE x1 \t$#@'\"\\_09ab"[below(36)]; break;
        case 2:
            if (t->length < LONGEST) {
                for (i = t->length; i > at; i--) t->bytes[i] = t->bytes[i - 1];
                t->bytes[at] = (unsigned char)"()+-*/^%,!=<>&|.eE x1 \t$#@'\"\\_09ab"[below(36)];
                t->length++;
            }
            break;
        default: t->length = at; break;                    /* cut short */
        }
    }
}

static void junk(text *t, size_t most)
{
    size_t n = below(most + 1), i;
    for (i = 0; i < n; i++)
        put(t, below(4) == 0 ? (int)below(256) : 32 + (int)below(95));
}

/* ---- the leaves ---- */

static void number_case(text *t)
{
    switch (below(6)) {
    case 0: junk(t, 12); break;
    case 1: number(t); junk(t, 6); break;
    default: number(t); if (below(3) == 0) { put(t, " +-*/x"[below(6)]); number(t); } break;
    }
}

static void combin_case(text *t)
{
    double a, b;
    put(t, (int)below(3));
    switch (below(5)) {
    case 0: a = (double)below(30); b = (double)below(30); break;
    case 1: a = (double)below(100); b = (double)below((size_t)a + 1); break;
    case 2: a = (double)(4294967290ULL + below(10)); b = (double)below(20); break;
    case 3: a = (double)below(70) + (double)below(2) * 0.5; b = (double)below(70); break;
    default: a = interesting(); b = interesting(); break;
    }
    put_double(t, a);
    put_double(t, b);
}

static void builtins_case(text *t)
{
    static const int allowed[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 17, 18, 19, 20, 21, 22, 23};
    put(t, allowed[below(sizeof allowed / sizeof *allowed)]);
    put_double(t, interesting());
    put_double(t, interesting());
}

static void tokens_case(text *t)
{
    int dirty = below(10) < 3;                  /* seven in ten are texts the original reads whole, to the end */
    size_t pieces = 1 + below(30), i;
    for (i = 0; i < pieces && t->length < 240; i++) {
        switch (below(10)) {
        case 0: case 1: number(t); break;
        case 2:
            if (dirty) name(t);
            else switch (below(3)) {
            case 0: put(t, "xyz"[below(3)]); break;
            case 1: puts_in(t, NAMES1[below(sizeof NAMES1 / sizeof *NAMES1)]); break;
            default: puts_in(t, (const char *[]){"e", "pi", "atan2", "ncr", "npr", "pow"}[below(6)]); break;
            }
            break;
        case 3: case 4:
            puts_in(t, (const char *[]){"+", "-", "*", "/", "^", "%", "!", "!=", "==", "<", "<=", ">", ">=", "&&", "||", "=", "&", "|"}[below(dirty ? 18 : 15)]);
            break;
        case 5: put(t, "(),"[below(3)]); break;
        case 6: put(t, " \t\n\r"[below(4)]); break;
        case 7: if (dirty && below(4) == 0) put(t, (int)below(256)); else number(t); break;
        default:
            if (dirty && below(2) == 0) put(t, "$#@'\"\\;:?[]{}~`"[below(15)]);
            else puts_in(t, (const char *[]){"+", "-", "*", "/", "^", "%", "<", ">"}[below(8)]);
            break;
        }
        if (below(3) == 0) put(t, ' ');
    }
    if (dirty && below(4) == 0) mutate(t, 0);
}

static void interp_case(text *t)
{
    size_t room;
    int depth;
    use_vars = below(10) < 7;
    put(t, use_vars ? 1 : 0);
    if (!use_vars && below(10) == 0)
        use_vars = 1;                                      /* an unknown name, in the original's own words */
    {
        int i;
        for (i = 0; i < 6; i++) {
            if (below(3) == 0) put_double(t, interesting());
            else put_double(t, (double)((long long)below(401) - 200) / (double)(1 + below(8)));
        }
    }
    switch (below(10)) {
    case 0: junk(t, 40); return;
    case 1: room = 700, depth = 18; break;
    case 2: room = 120, depth = 6; break;
    default: room = 200, depth = 8; break;
    }
    expr(t, depth, 49 + room);
    if (below(10) < 3) mutate(t, 49);
}

/* ---- the fixed cases ---- */

static const char *const FIXED_NUMBER[] = {"", ".", "..", "0", "00", "007", "1", "12.5", ".5", "5.", "1.5.5", "0x", "0X", "0x1", "0xg", "0xFF", "0Xab", "0x1F.8",
    "0xffffffffffffffffffffffff", "1e", "1e+", "1e-", "1E5", "1e5", "1e05", "1e+5", "1e-5", "1e22", "1e23", "1e-22", "1e-23", "1e100000000", "1e999999999999",
    "0e999999999999", "0.0e5", "1e400", "1e-400", "123456789012345678901234567890", "0.1", "0.30000000000000004", "9007199254740993", "4.35", "1.7976931348623157e308",
    "1.7976931348623159e308", "2.2250738585072014e-308", "5e-324", "x", "e", "-1", "+1", " 1", "1 ", "1a", "1_", "1x2", "3.14159265358979323846", "0.000000000000000000001"};

static const char *const FIXED_TOKENS[] = {"", " ", "1", "1+1", "x", "y z", "w", "sin", "sin(", "sinx", "si", "Sin", "pi", "pi()", "e", "e2", "exp", "ex", "log", "log10", "log1",
    "atan2", "atan", "ata", "ncr", "npr", "fac", "abs", "tanh", "tan", "a", "abs_", "_x", "x_1", "!", "!=", "!!", "=", "==", "===", "<", "<=", ">", ">=", "&", "&&", "|", "||", "(", ")", ",",
    "()", "1,2", "-", "- -", "*/%^+", "1e", "1e+", "0x1F", ".5.5", "$", "1 $", "\t1\n+\r2", "((1))", "sin x + cos y", "x*y/z%x^y", "ln(x)", "z", "zz", "y1", "xyz", "xx", "Pi", "PI", "E"};

static const char *const FIXED_INTERP[] = {"", " ", "1", "1+1", "1 + 2 * 3", "(1+2)*3", "2^3^2", "-2^2", "(-2)^2", "--2", "-+-2", "!0", "!1", "!!5", "!-5", "-!5", "-!!5", "!x", "-x^2", "2^-1", "2^-1^2",
    "2^+3", "-2^-2", "1,2", "(1,2)", "(1,2,3)", "1(", ")", "()", "(", "((1)", "(1))", "1 2", "1+", "+", "*1", "1**2", "sin", "sin()", "sin 1", "sin 1 2", "sin(1,2)", "sin(1", "sin 1)", "sin sin 1", "sin -1",
    "sin 1^2", "sin 1 + 2", "abs -x", "pi", "pi()", "pi 1", "pi(1)", "e", "e()", "e2", "e e", "1e", "1e+", "1e5", ".5", "5.", ".", "0x", "0x1F", "0XfF", "x", "y", "z", "w", "x+y*z", "x y",
    "1&2", "1&&0", "1||0", "0||0", "1=1", "1==1", "1!=1", "1<2", "2<=2", "3>2", "2>=3", "1<2<3", "5%3", "5%0", "-5%3", "5.5%2", "1/0", "-1/0", "0/0", "0*(1/0)", "ncr(5,2)", "ncr(5)", "ncr(2,5)", "npr(5,2)",
    "fac 5", "fac(21)", "fac(-1)", "ncr(0,0)", "atan2(1,2)", "atan2 1,2", "atan2(1)", "pow(2,10)", "pow(2)", "2^0.5", "sqrt -1", "sqrt(4)", "ln 0", "log(0)", "log 1000", "ln(e)", "sin(x)^2 + cos(x)^2",
    "1e400", "1e-400", "99999999999999999999999999", "0.1+0.2", "1e308*10", "-1e308*10", "(1e308*10)-(1e308*10)", "$", "1 $", "1\t+\n2", "x,y", "x^y^z", "(x,y)", "floor(x)+ceil(y)", "tan(pi/2)", "tanh(1000)", "exp(710)",
    "abs(x)<=1 && y>0", "x>y||y>z", "a", "sinh 1", "cosh 1", "asin 2", "acos 2", "atan 1e308", "e^pi", "pi^e", "2*x*y*z", "x/y/z", "x-y-z", "x%y%z", "(((((((((((((((((((((((((((((((1)))))))))))))))))))))))))))))))"};

static int fixed_text(text *t, const char *const *list, size_t n, size_t i, int interp)
{
    if (i >= n)
        return 0;
    if (interp) {
        int k;
        put(t, i % 2 == 0 ? 1 : 0);
        for (k = 0; k < 6; k++)
            put_double(t, (double[]){3.0, -2.5, 0.5, 7.0, 0.0, -1.0}[k]);
        puts_in(t, list[i / 2]);
        return 1;
    }
    puts_in(t, list[i]);
    return 1;
}

/* the deep and the long ones, whose texts are built */
static int built(text *t, const char *leaf, size_t i)
{
    size_t k, depth;
    if (!strcmp(leaf, "interp")) {
        static const size_t depths[] = {100, 255, 256, 400, 510, 511, 512, 513, 514, 570};
        static const size_t chain[] = {50, 300, 600, 1000};
        if (i < 10) {                                              /* nested parentheses, around the bound of 512 */
            depth = depths[i];
            put(t, 1);
            for (k = 0; k < 6; k++) put_double(t, 1.5 * (double)k);
            for (k = 0; k < depth; k++) put(t, '(');
            put(t, '1');
            for (k = 0; k < depth; k++) put(t, ')');
            return 1;
        }
        if (i < 14) {                                              /* a chain of signs, and of functions */
            put(t, 1);
            for (k = 0; k < 6; k++) put_double(t, 0.25 * (double)k);
            for (k = 0; k < chain[i - 10]; k++) put(t, "-!+-"[i - 10]);
            puts_in(t, "x");
            return 1;
        }
        if (i < 18) {                                              /* many functions, one in the other */
            depth = (i - 14 + 1) * 70;
            put(t, 0);
            for (k = 0; k < 6; k++) put_double(t, 0.0);
            for (k = 0; k < depth && t->length < LONGEST - 8; k++) puts_in(t, "abs ");
            put(t, '1');
            return 1;
        }
        if (i < 20) {                                              /* the longest case: a sum as long as the bound */
            put(t, 1);
            for (k = 0; k < 6; k++) put_double(t, (double)k);
            while (t->length < LONGEST - 2) { puts_in(t, i == 18 ? "1+" : "x*"); }
            put(t, 'x');
            return 1;
        }
    }
    if (!strcmp(leaf, "tokens")) {
        if (i < 2) {                                               /* the longest: a run of single tokens */
            while (t->length < 256) put(t, i == 0 ? '(' : "1+"[t->length % 2]);
            return 1;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    char seed[72] = {0};
    void (*draw)(text *) = NULL;
    const char *const *fixed = NULL;
    size_t known = 0, count, i, bound, extra = 0;
    int interp = 0;
    text *cases;
    FILE *out;
    if (argc < 3 || argc > 4 || (count = strtoul(argv[2], NULL, 10)) < 1)
        return 2;
    if (!strcmp(argv[1], "number")) draw = number_case, fixed = FIXED_NUMBER, known = sizeof FIXED_NUMBER / sizeof *FIXED_NUMBER, bound = 64;
    else if (!strcmp(argv[1], "combin")) draw = combin_case, bound = 17;
    else if (!strcmp(argv[1], "builtins")) draw = builtins_case, bound = 17;
    else if (!strcmp(argv[1], "tokens")) draw = tokens_case, fixed = FIXED_TOKENS, known = sizeof FIXED_TOKENS / sizeof *FIXED_TOKENS, bound = 256, extra = 2;
    else if (!strcmp(argv[1], "interp")) draw = interp_case, fixed = FIXED_INTERP, known = 2 * (sizeof FIXED_INTERP / sizeof *FIXED_INTERP), bound = 1199, interp = 1, extra = 20;
    else return 2;
    if (!fgets(seed, sizeof seed, stdin) || strlen(seed) < 32)
        return 2;
    for (i = 0; i < 32; i++)
        state[i / 16] = state[i / 16] * 16 + (unsigned long long)(seed[i] <= '9' ? seed[i] - '0' : (seed[i] | 32) - 'a' + 10);
    state[0] |= 1;
    cases = calloc(count, sizeof *cases);
    if (!cases)
        return 3;
    for (i = 0; i < count; i++) {
        size_t k = i;
        if (k < known && fixed_text(&cases[i], fixed, known, k, interp))
            ;
        else if (k >= known && k - known < extra && built(&cases[i], argv[1], k - known))
            ;
        else if (!strcmp(argv[1], "combin") && i < 6) {            /* the fixed ones of the factorial: 0, 20, 21, and the bounds of an unsigned int */
            static const double a[] = {0.0, 20.0, 21.0, 4294967295.0, 4294967296.0, -1.0};
            put(&cases[i], 0), put_double(&cases[i], a[i]), put_double(&cases[i], 0.0);
        } else if (!strcmp(argv[1], "combin") && i < 12) {
            static const double a[] = {5.0, 67.0, 68.0, 4294967295.0, 2.0, 100.0}, b[] = {2.0, 33.0, 34.0, 1.0, 3.0, 50.0};
            put(&cases[i], (int)(1 + i % 2)), put_double(&cases[i], a[i - 6]), put_double(&cases[i], b[i - 6]);
        } else
            draw(&cases[i]);
        if (cases[i].length > bound)
            cases[i].length = bound;                                 /* (a case cut at the bound is a case too) */
    }
    if (count >= 2 && strcmp(argv[1], "combin") && strcmp(argv[1], "builtins")) {
        /* a refusal at every draw, for the units that refuse (the manifest says so, and the judge wants one among the cases):
           a text with a zero byte, which the original takes as the end of a C string and the leaves refuse; for `interp`, too short */
        cases[count - 1].length = 0;
        put(&cases[count - 1], '1');
        put(&cases[count - 1], 0);
    }
    for (i = count - 1; i > 0; i--) {
        size_t other = below(i + 1);
        text kept = cases[i];
        cases[i] = cases[other];
        cases[other] = kept;
    }
    out = fopen(argc > 3 ? argv[3] : "/cases/cases", "wb");
    if (!out)
        return 3;
    for (i = 0; i < count; i++) {
        unsigned char b[4];
        b[0] = (unsigned char)cases[i].length, b[1] = (unsigned char)(cases[i].length >> 8), b[2] = 0, b[3] = 0;
        fwrite(b, 1, 4, out);
        fwrite(cases[i].bytes, 1, cases[i].length, out);
    }
    return fclose(out) == 0 ? 0 : 3;
}
