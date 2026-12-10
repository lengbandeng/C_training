/*
 * week02_char 手写字符串函数 —— 边界测试
 *
 * 设计要点：
 *   1. 每个用例单独编译进同一个 exe，但一次只跑一个（argv[1] = 用例名）。
 *      这样某个用例把程序打崩（空指针解引用）只会影响它自己，
 *      驱动脚本靠"进程退出码 + 有没有打印 RESULT 行"来判断崩溃。
 *   2. 缓冲区统一先填 0xAA 哨兵，调用后检查"不该写的字节有没有被写"，
 *      用来发现越界写 / 多写 NUL。
 *   3. 被测实现里的 main 在编译时用 -Dmain=zz_main_xxx 改名，避免和本文件冲突。
 *
 * 用法：
 *   boundary.exe --list      列出所有用例名
 *   boundary.exe <用例名>     跑一个用例，退出码 0=通过 1=失败
 *
 * 结果分四种：
 *   PASS  —— 通过
 *   FAIL  —— 真实缺陷
 *   XFAIL —— 已知差异（和标准库不一致但当前决定保留，见文件末尾 g_known_deviations）
 *   XPASS —— 那条已知差异这次居然通过了，说明代码改过，该把它从已知列表里删掉
 *
 * 期望值来源：C 标准语义 + 各函数源文件里注释写明的约定。
 */

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stddef.h>
#include <limits.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* ===================== 被测函数声明 ===================== */
size_t my_strlen1(const char *s);
size_t my_strlen2(const char *s);
char  *my_strcpy(char *dst, const char *src);
char  *my_strncpy(char *dst, const char *src, size_t n);
int    my_strcmp(const char *s1, const char *s2);
void  *my_memcpy(void *dst, const void *src, size_t n);
int    my_atoi(const char *s);
void   to_upper(char *s);
void   to_lower(char *s);
void   to_upper2(char *s);
void   to_lower2(char *s);
int    my_split(char *s, char sep, char *out[], int max);

/* 哨兵字节：缓冲区初始化值，用来发现越界写 */
#define CANARY 0xAAu

static int  g_fail;
static char g_detail[512];

static void d_reset(void) { g_detail[0] = '\0'; g_fail = 0; }

static void d_add(const char *fmt, ...)
{
    size_t used = strlen(g_detail);
    va_list ap;

    if (used >= sizeof(g_detail) - 1) return;
    va_start(ap, fmt);
    vsnprintf(g_detail + used, sizeof(g_detail) - used, fmt, ap);
    va_end(ap);
}

/* cond 为假时记录一条失败原因 */
static int check(int cond, const char *what)
{
    if (!cond) {
        g_fail = 1;
        d_add("%s%s", g_detail[0] ? "; " : "", what);
    }
    return cond;
}

/* p[0..n) 是否全部等于 v */
static int region_is(const unsigned char *p, size_t n, unsigned char v)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (p[i] != v) return 0;
    }
    return 1;
}

/* 把字节序列打成可读形式，非可打印字符用 \xHH */
static void d_bytes(const char *name, const unsigned char *p, size_t n)
{
    size_t i;
    d_add("%s=\"", name);
    for (i = 0; i < n; i++) {
        unsigned char c = p[i];
        if (c >= 0x20 && c < 0x7F && c != '\\' && c != '"') d_add("%c", c);
        else d_add("\\x%02X", (unsigned)c);
    }
    d_add("\"");
}

/* 字符串比较（独立于被测函数，用 libc） */
static int streq(const char *a, const char *b)
{
    return a && b && strcmp(a, b) == 0;
}

/* ===================== my_strlen ===================== */

static int t_strlen_empty(void)
{
    size_t a = my_strlen1("");
    size_t b = my_strlen2("");
    d_add("len1=%zu len2=%zu", a, b);
    check(a == 0, "my_strlen1(\"\") != 0");
    check(b == 0, "my_strlen2(\"\") != 0");
    return g_fail;
}

static int t_strlen_one(void)
{
    size_t a = my_strlen1("a");
    size_t b = my_strlen2("a");
    d_add("len1=%zu len2=%zu", a, b);
    check(a == 1, "my_strlen1(\"a\") != 1");
    check(b == 1, "my_strlen2(\"a\") != 1");
    return g_fail;
}

static int t_strlen_hello(void)
{
    const char *s = "hello";
    size_t a = my_strlen1(s);
    size_t b = my_strlen2(s);
    d_add("len1=%zu len2=%zu", a, b);
    check(a == 5, "my_strlen1(\"hello\") != 5");
    check(b == 5, "my_strlen2(\"hello\") != 5");
    return g_fail;
}

static int t_strlen_space(void)
{
    const char *s = "a b\tc";
    size_t a = my_strlen1(s);
    size_t b = my_strlen2(s);
    d_add("len1=%zu len2=%zu", a, b);
    check(a == 5, "空格和制表符应各算 1 个字符");
    check(b == 5, "空格和制表符应各算 1 个字符");
    return g_fail;
}

static int t_strlen_utf8(void)
{
    /* "中文" 的 UTF-8 编码，共 6 字节：strlen 数的是字节数，不是字数 */
    const char *s = "\xE4\xB8\xAD\xE6\x96\x87";
    size_t a = my_strlen1(s);
    size_t b = my_strlen2(s);
    d_add("len1=%zu len2=%zu (bytes, not chars)", a, b);
    check(a == 6, "UTF-8 中文应返回 6（字节数）");
    check(b == 6, "UTF-8 中文应返回 6（字节数）");
    return g_fail;
}

static int t_strlen_long(void)
{
    static char big[5000];
    size_t a;
    size_t b;

    memset(big, 'x', 4096);
    big[4096] = '\0';
    a = my_strlen1(big);
    b = my_strlen2(big);
    d_add("len1=%zu len2=%zu", a, b);
    check(a == 4096, "4096 长字符串计算错误");
    check(b == 4096, "4096 长字符串计算错误");
    return g_fail;
}

static int t_strlen_null(void)
{
    size_t a = my_strlen1(NULL);
    size_t b = my_strlen2(NULL);
    d_add("len1=%zu len2=%zu (NULL 约定: 返回 0)", a, b);
    check(a == 0, "my_strlen1(NULL) 约定返回 0（防御性判空）");
    check(b == 0, "my_strlen2(NULL) 约定返回 0（防御性判空）");
    return g_fail;
}

/* ===================== my_strcpy / my_strncpy ===================== */

static int t_strcpy_basic(void)
{
    unsigned char dst[16];
    char *ret;

    memset(dst, CANARY, sizeof dst);
    ret = my_strcpy((char *)dst, "abc");
    d_bytes("dst", dst, 8);
    check(ret == (char *)dst, "返回值应等于 dst");
    check(memcmp(dst, "abc", 3) == 0, "内容应为 abc");
    check(dst[3] == 0, "缺少结尾的 '\\0'");
    check(region_is(dst + 4, sizeof dst - 4, CANARY), "写到了字符串结尾之后");
    return g_fail;
}

static int t_strcpy_empty(void)
{
    unsigned char dst[8];
    char *ret;

    memset(dst, CANARY, sizeof dst);
    ret = my_strcpy((char *)dst, "");
    d_bytes("dst", dst, 8);
    check(ret == (char *)dst, "返回值应等于 dst");
    check(dst[0] == 0, "复制空串后 dst[0] 应为 '\\0'");
    check(region_is(dst + 1, sizeof dst - 1, CANARY), "空串只应写 1 个 '\\0'");
    return g_fail;
}

static int t_strcpy_overwrite(void)
{
    char dst[8] = "xyz";
    char *ret;

    ret = my_strcpy(dst, "a");
    d_bytes("dst", (const unsigned char *)dst, 8);
    check(ret == dst, "返回值应等于 dst");
    check(dst[0] == 'a', "dst[0] 应为 'a'");
    check(dst[1] == 0, "dst[1] 应为 '\\0'");
    check(dst[2] == 'z', "旧内容的残留 dst[2] 应保持 'z'（不该被清掉）");
    return g_fail;
}

static int t_strcpy_null_src(void)
{
    unsigned char dst[8];
    char *ret;

    memset(dst, CANARY, sizeof dst);
    ret = my_strcpy((char *)dst, NULL);
    check(ret == NULL, "src 为 NULL 时应返回 NULL");
    check(region_is(dst, sizeof dst, CANARY), "src 为 NULL 时不应写 dst");
    return g_fail;
}

static int t_strcpy_null_dst(void)
{
    char *ret = my_strcpy(NULL, "abc");
    check(ret == NULL, "dst 为 NULL 时应返回 NULL 而不是崩溃");
    return g_fail;
}

static int t_strncpy_partial(void)
{
    unsigned char dst[16];
    char *ret;

    /* n=3 < strlen("abcdef")：只写 3 字节，且按标准不补 '\\0' */
    memset(dst, CANARY, sizeof dst);
    ret = my_strncpy((char *)dst, "abcdef", 3);
    d_bytes("dst", dst, 8);
    check(ret == (char *)dst, "返回值应等于 dst");
    check(memcmp(dst, "abc", 3) == 0, "内容应为 abc");
    check(dst[3] == CANARY, "n < 源串长度时不应补 '\\0'（dst[3] 应保持哨兵）");
    return g_fail;
}

static int t_strncpy_pad(void)
{
    unsigned char dst[16];
    char *ret;

    /* n=5 > strlen("ab")：补足 5 字节，最后 3 个是 '\\0' */
    memset(dst, CANARY, sizeof dst);
    ret = my_strncpy((char *)dst, "ab", 5);
    d_bytes("dst", dst, 8);
    check(ret == (char *)dst, "返回值应等于 dst");
    check(memcmp(dst, "ab\0\0\0", 5) == 0, "应补足 '\\0' 到 n 字节");
    check(dst[5] == CANARY, "多写了 1 个字节（n 之后）");
    return g_fail;
}

static int t_strncpy_zero(void)
{
    unsigned char dst[8];
    char *ret;

    memset(dst, CANARY, sizeof dst);
    ret = my_strncpy((char *)dst, "abc", 0);
    d_bytes("dst", dst, 8);
    check(ret == (char *)dst, "返回值应等于 dst");
    check(region_is(dst, sizeof dst, CANARY), "n=0 时不应写任何字节");
    return g_fail;
}

static int t_strncpy_null_src(void)
{
    unsigned char dst[8];
    char *ret;

    memset(dst, CANARY, sizeof dst);
    ret = my_strncpy((char *)dst, NULL, 4);
    check(ret == NULL, "src 为 NULL 时应返回 NULL");
    check(region_is(dst, sizeof dst, CANARY), "src 为 NULL 时不应写 dst");
    return g_fail;
}

static int t_strncpy_null_dst(void)
{
    char *ret = my_strncpy(NULL, "abc", 3);
    check(ret == NULL, "dst 为 NULL 时应返回 NULL 而不是崩溃");
    return g_fail;
}

/* ===================== my_strcmp ===================== */

static int t_strcmp_equal(void)
{
    int r = my_strcmp("abc", "abc");
    d_add("ret=%d", r);
    check(r == 0, "\"abc\" 与 \"abc\" 应返回 0");
    return g_fail;
}

static int t_strcmp_less(void)
{
    int r = my_strcmp("abc", "abd");
    d_add("ret=%d", r);
    check(r == -1, "\"abc\" < \"abd\" 应返回 -1");
    return g_fail;
}

static int t_strcmp_greater(void)
{
    int r = my_strcmp("abd", "abc");
    d_add("ret=%d", r);
    check(r == 1, "\"abd\" > \"abc\" 应返回 1");
    return g_fail;
}

static int t_strcmp_prefix(void)
{
    int r = my_strcmp("ab", "abc");
    d_add("ret=%d", r);
    check(r == -1, "短串是长串前缀时应返回 -1");
    return g_fail;
}

static int t_strcmp_prefix_rev(void)
{
    int r = my_strcmp("abc", "ab");
    d_add("ret=%d", r);
    check(r == 1, "长串在前、短串是它前缀时应返回 1");
    return g_fail;
}

static int t_strcmp_empty(void)
{
    int r = my_strcmp("", "");
    d_add("ret=%d", r);
    check(r == 0, "\"\" 与 \"\" 应返回 0");
    return g_fail;
}

static int t_strcmp_empty_vs_a(void)
{
    int r1 = my_strcmp("", "a");
    int r2 = my_strcmp("a", "");
    d_add("(\"\",\"a\")=%d (\"a\",\"\")=%d", r1, r2);
    check(r1 == -1, "\"\" < \"a\" 应返回 -1");
    check(r2 == 1, "\"a\" > \"\" 应返回 1");
    return g_fail;
}

static int t_strcmp_null(void)
{
    int r1 = my_strcmp(NULL, "x");
    int r2 = my_strcmp("x", NULL);
    int r3 = my_strcmp(NULL, NULL);
    d_add("(NULL,\"x\")=%d (\"x\",NULL)=%d (NULL,NULL)=%d", r1, r2, r3);
    check(r1 == -1, "任一参数为 NULL 时应返回 -1");
    check(r2 == -1, "任一参数为 NULL 时应返回 -1");
    check(r3 == -1, "两个参数都为 NULL 时应返回 -1");
    return g_fail;
}

static int t_strcmp_highbyte(void)
{
    /* C 标准规定 strcmp 按 unsigned char 比较。
       0xFF 若当成有符号 char 是 -1，比 'a'(97) 小，就会判反。 */
    int r = my_strcmp("\xFF", "a");
    int ref = strcmp("\xFF", "a");
    d_add("ret=%d ref(libc)=%d", r, ref);
    check(r > 0, "0xFF 应按 unsigned char 解释为 255，大于 'a'，应返回 1");
    return g_fail;
}

/* ===================== my_memcpy ===================== */

static int t_memcpy_basic(void)
{
    unsigned char dst[8];
    const char src[] = {'h', 'e', 'l', 'l', 'o', '\0'};
    void *ret;

    memset(dst, CANARY, sizeof dst);
    ret = my_memcpy(dst, src, 6);
    d_bytes("dst", dst, 8);
    check(ret == dst, "返回值应等于 dst");
    check(memcmp(dst, src, 6) == 0, "6 字节内容应完全一致（含 '\\0'）");
    check(dst[6] == CANARY, "n 之后多写了字节");
    return g_fail;
}

static int t_memcpy_zero(void)
{
    unsigned char dst[8];
    void *ret;

    memset(dst, CANARY, sizeof dst);
    ret = my_memcpy(dst, "abc", 0);
    d_bytes("dst", dst, 8);
    check(ret == dst, "返回值应等于 dst");
    check(region_is(dst, sizeof dst, CANARY), "n=0 时不应写任何字节");
    return g_fail;
}

static int t_memcpy_null(void)
{
    void *r1;
    void *r2;
    unsigned char dst[8];

    memset(dst, CANARY, sizeof dst);
    r1 = my_memcpy(NULL, "abc", 3);
    r2 = my_memcpy(dst, NULL, 3);
    d_add("dst=NULL -> %s, src=NULL -> %s", r1 ? "非NULL" : "NULL", r2 ? "非NULL" : "NULL");
    check(r1 == NULL, "dst 为 NULL 时应返回 NULL");
    check(r2 == NULL, "src 为 NULL 时应返回 NULL");
    check(region_is(dst, sizeof dst, CANARY), "src 为 NULL 时不应写 dst");
    return g_fail;
}

static int t_memcpy_binary(void)
{
    unsigned char dst[8];
    const unsigned char src[4] = {0x00, 0x01, 0x7F, 0xFF};

    memset(dst, CANARY, sizeof dst);
    my_memcpy(dst, src, 4);
    d_add("dst=");
    for (int i = 0; i < 4; i++) d_add("%02X%s", dst[i], i < 3 ? " " : "");
    check(memcmp(dst, src, 4) == 0, "二进制数据（含 0x00/0xFF）应原样复制");
    check(dst[4] == CANARY, "n 之后多写了字节");
    return g_fail;
}

static int t_memcpy_large(void)
{
    static unsigned char src[2048];
    static unsigned char dst[2056];
    size_t i;

    for (i = 0; i < sizeof src; i++) src[i] = (unsigned char)(i & 0xFF);
    memset(dst, CANARY, sizeof dst);
    my_memcpy(dst, src, sizeof src);
    check(memcmp(dst, src, sizeof src) == 0, "2048 字节整块复制不一致");
    check(region_is(dst + sizeof src, 8, CANARY), "n 之后多写了字节");
    return g_fail;
}

/* ===================== my_atoi ===================== */

static int t_atoi_basic(void)
{
    int r = my_atoi("123");
    d_add("ret=%d", r);
    check(r == 123, "\"123\" 应返回 123");
    return g_fail;
}

static int t_atoi_neg(void)
{
    int r = my_atoi("-123");
    d_add("ret=%d", r);
    check(r == -123, "\"-123\" 应返回 -123");
    return g_fail;
}

static int t_atoi_plus(void)
{
    int r = my_atoi("+123");
    d_add("ret=%d", r);
    check(r == 123, "\"+123\" 应返回 123");
    return g_fail;
}

static int t_atoi_empty(void)
{
    int r = my_atoi("");
    d_add("ret=%d", r);
    check(r == 0, "\"\" 应返回 0");
    return g_fail;
}

static int t_atoi_spaces_only(void)
{
    int r = my_atoi("   ");
    d_add("ret=%d", r);
    check(r == 0, "只有空格应返回 0");
    return g_fail;
}

static int t_atoi_null(void)
{
    int r = my_atoi(NULL);
    d_add("ret=%d (约定: -1)", r);
    check(r == -1, "NULL 约定返回 -1");
    return g_fail;
}

static int t_atoi_leading_space(void)
{
    int r = my_atoi("   42");
    d_add("ret=%d", r);
    check(r == 42, "\"   42\" 应返回 42");
    return g_fail;
}

static int t_atoi_space_then_sign(void)
{
    int r = my_atoi("  -7");
    d_add("ret=%d", r);
    check(r == -7, "\"  -7\" 应返回 -7（空格在符号之前）");
    return g_fail;
}

static int t_atoi_trailing_junk(void)
{
    int r = my_atoi("12abc");
    d_add("ret=%d", r);
    check(r == 12, "\"12abc\" 应返回 12（遇到非数字停止）");
    return g_fail;
}

static int t_atoi_junk(void)
{
    int r = my_atoi("abc");
    d_add("ret=%d", r);
    check(r == 0, "\"abc\" 应返回 0");
    return g_fail;
}

static int t_atoi_minus_only(void)
{
    int r = my_atoi("-");
    d_add("ret=%d", r);
    check(r == 0, "只有一个 '-' 应返回 0");
    return g_fail;
}

static int t_atoi_zeros(void)
{
    int r = my_atoi("000123");
    d_add("ret=%d", r);
    check(r == 123, "\"000123\" 应返回 123");
    return g_fail;
}

static int t_atoi_inner_space(void)
{
    int r = my_atoi("12 34");
    d_add("ret=%d", r);
    check(r == 12, "\"12 34\" 应返回 12（数字中间的空格终止解析）");
    return g_fail;
}

static int t_atoi_tab(void)
{
    /* atoi/strtol 会跳过所有空白字符（空格、\t、\n…），不只空格 */
    int r = my_atoi("\t42");
    d_add("ret=%d", r);
    check(r == 42, "\"\\t42\" 应返回 42（制表符也算前导空白）");
    return g_fail;
}

static int t_atoi_int_max(void)
{
    int r = my_atoi("2147483647");
    d_add("ret=%d", r);
    check(r == INT_MAX, "INT_MAX 边界值应精确返回 2147483647");
    return g_fail;
}

static int t_atoi_probe_min(void)
{
    /* 观察项：-2147483648 在 int 运算中会发生溢出（C 标准里是未定义行为），
       这里只记录实际结果，不判定通过或失败。 */
    int r = my_atoi("-2147483648");
    d_add("probe ret=%d (期望 %d，但计算过程已溢出 = UB，仅观察)", r, INT_MIN);
    return 0;
}

static int t_atoi_probe_overflow(void)
{
    /* 观察项：超出 int 范围时 C 标准未定义行为，记录实际值 */
    int r = my_atoi("2147483648");
    d_add("probe ret=%d (溢出，未定义行为，仅观察)", r);
    return 0;
}

/* ===================== case_conv ===================== */

static int t_conv_upper(void)
{
    char a[] = "AbC123";
    char b[] = "AbC123";

    to_upper(a);
    to_upper2(b);
    d_add("libc版=\"%s\" 手写版=\"%s\"", a, b);
    check(streq(a, "ABC123"), "to_upper 结果应为 ABC123");
    check(streq(b, "ABC123"), "to_upper2 结果应为 ABC123（数字不变）");
    return g_fail;
}

static int t_conv_lower(void)
{
    char a[] = "AbC123";
    char b[] = "AbC123";

    to_lower(a);
    to_lower2(b);
    d_add("libc版=\"%s\" 手写版=\"%s\"", a, b);
    check(streq(a, "abc123"), "to_lower 结果应为 abc123");
    check(streq(b, "abc123"), "to_lower2 结果应为 abc123（数字不变）");
    return g_fail;
}

static int t_conv_empty(void)
{
    char a[] = "";
    char b[] = "";

    to_upper(a);
    to_lower(b);
    d_add("upper=\"%s\" lower=\"%s\"", a, b);
    check(streq(a, ""), "空串转大写应仍为空串");
    check(streq(b, ""), "空串转小写应仍为空串");
    return g_fail;
}

static int t_conv_already(void)
{
    char a[] = "ABC";
    char b[] = "abc";

    to_upper(a);
    to_lower(b);
    d_add("upper=\"%s\" lower=\"%s\"", a, b);
    check(streq(a, "ABC"), "已经是全大写时不应改变");
    check(streq(b, "abc"), "已经是全小写时不应改变");
    return g_fail;
}

static int t_conv_null(void)
{
    /* 只验证"不崩"：判空生效就能顺利执行到最后一行 */
    to_upper(NULL);
    to_lower(NULL);
    to_upper2(NULL);
    to_lower2(NULL);
    d_add("4 个函数传 NULL 均安全返回");
    return 0;
}

static int t_conv_nonascii(void)
{
    /* 0xC3 0xA9 = UTF-8 的 'é'。C locale 里它不属于 a-z/A-Z，应原样保留；
       把 char 当有符号数传给 islower/isupper 是未定义行为（负值越界查表）。 */
    char a[] = "\xC3\xA9z";
    char b[] = "\xC3\xA9z";

    to_upper(a);    /* 走 ctype */
    to_upper2(b);   /* 走手写范围判断 */
    d_bytes("ctype版", (const unsigned char *)a, 3);
    d_bytes("手写版", (const unsigned char *)b, 3);
    check(memcmp(a, "\xC3\xA9Z", 3) == 0, "非 ASCII 字节应原样保留，只把 z 转成 Z");
    check(memcmp(b, "\xC3\xA9Z", 3) == 0, "非 ASCII 字节应原样保留，只把 z 转成 Z");
    return g_fail;
}

/* ===================== my_split ===================== */

static int segs_match(char *out[], int n, const char *exp[], int en)
{
    int i;
    if (n != en) return 0;
    for (i = 0; i < n; i++) {
        if (out[i] == NULL || strcmp(out[i], exp[i]) != 0) return 0;
    }
    return 1;
}

static void d_segs(char *out[], int n)
{
    int i;
    d_add("n=%d [", n);
    for (i = 0; i < n && i < 8; i++) d_add("%s%s", i ? "|" : "", out[i] ? out[i] : "(null)");
    d_add("]");
}

static int t_split_basic(void)
{
    char s[] = "a,b,c";
    char *out[10];
    const char *exp[] = {"a", "b", "c"};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 3), "应切成 a|b|c 共 3 段");
    return g_fail;
}

static int t_split_empty(void)
{
    char s[] = "";
    char *out[10];
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_add("n=%d", n);
    check(n == 0, "空串应返回 0 段");
    return g_fail;
}

static int t_split_null(void)
{
    char *out[10];
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(NULL, ',', out, 10);
    d_add("n=%d", n);
    check(n == -1, "s 为 NULL 应返回 -1");
    return g_fail;
}

static int t_split_no_sep(void)
{
    char s[] = "abc";
    char *out[10];
    const char *exp[] = {"abc"};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 1), "没有分隔符时应返回 1 段，内容为整串");
    return g_fail;
}

static int t_split_leading_sep(void)
{
    char s[] = ",a";
    char *out[10];
    const char *exp[] = {"", "a"};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 2), "开头是分隔符时应得到 空段|a 共 2 段");
    return g_fail;
}

static int t_split_trailing_sep(void)
{
    char s[] = "a,";
    char *out[10];
    const char *exp[] = {"a", ""};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 2), "结尾是分隔符时应得到 a|空段 共 2 段（保留空段）");
    return g_fail;
}

static int t_split_consecutive(void)
{
    char s[] = "a,,b";
    char *out[10];
    const char *exp[] = {"a", "", "b"};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 3), "连续分隔符应得到 a|空段|b 共 3 段");
    return g_fail;
}

static int t_split_max_1(void)
{
    char s[] = "a,b,c";
    char *out[10];
    const char *exp[] = {"a,b,c"};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 1);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 1), "max=1 时应只返回 1 段（整串不切）");
    return g_fail;
}

static int t_split_max_2(void)
{
    char s[] = "a,b,c";
    char *out[10];
    const char *exp[] = {"a", "b,c"};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 2);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 2), "max=2 时应返回 a|b,c 共 2 段（剩余部分整段保留）");
    check(out[2] == NULL, "max=2 时不应写 out[2]");
    return g_fail;
}

static int t_split_max_zero(void)
{
    char s[] = "a,b";
    char *out[4];
    char *sentinel = (char *)"<untouched>";
    int n;
    int i;

    for (i = 0; i < 4; i++) out[i] = sentinel;
    n = my_split(s, ',', out, 0);
    d_add("n=%d out[0]=%s", n, out[0] == sentinel ? "untouched" : out[0]);
    check(n <= 0, "max=0（容量为 0）时应返回 0 或 -1，不能返回正数");
    check(out[0] == sentinel, "max=0 时不应写 out[0]（越界写）");
    return g_fail;
}

static int t_split_max_negative(void)
{
    char s[] = "a,b";
    char *out[4];
    char *sentinel = (char *)"<untouched>";
    int n;
    int i;

    for (i = 0; i < 4; i++) out[i] = sentinel;
    n = my_split(s, ',', out, -1);
    d_add("n=%d out[0]=%s", n, out[0] == sentinel ? "untouched" : out[0]);
    check(n <= 0, "max 为负数时应返回 0 或 -1");
    check(out[0] == sentinel, "max 为负数时不应写 out[0]（越界写）");
    return g_fail;
}

static int t_split_out_null(void)
{
    char s[] = "a,b";
    int n = my_split(s, ',', NULL, 10);
    check(n == -1, "out 为 NULL 时应返回 -1 而不是崩溃");
    return g_fail;
}

static int t_split_sep_only(void)
{
    char s[] = ",";
    char *out[10];
    const char *exp[] = {"", ""};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 2), "只有一个分隔符时应得到两个空段");
    return g_fail;
}

static int t_split_all_sep(void)
{
    char s[] = ",,,";
    char *out[10];
    const char *exp[] = {"", "", "", ""};
    int n;

    for (int i = 0; i < 10; i++) out[i] = NULL;
    n = my_split(s, ',', out, 10);
    d_segs(out, n > 0 && n <= 10 ? n : 0);
    check(segs_match(out, n, exp, 4), "3 个连续分隔符应切出 4 个空段");
    return g_fail;
}

/* ===================== 用例表 ===================== */

typedef struct {
    const char *name;
    int (*fn)(void);
} tcase;

static const tcase g_cases[] = {
    {"strlen_empty",            t_strlen_empty},
    {"strlen_one",              t_strlen_one},
    {"strlen_hello",            t_strlen_hello},
    {"strlen_space",            t_strlen_space},
    {"strlen_utf8",             t_strlen_utf8},
    {"strlen_long",             t_strlen_long},
    {"strlen_null",             t_strlen_null},

    {"strcpy_basic",            t_strcpy_basic},
    {"strcpy_empty",            t_strcpy_empty},
    {"strcpy_overwrite",        t_strcpy_overwrite},
    {"strcpy_null_src",         t_strcpy_null_src},
    {"strcpy_null_dst",         t_strcpy_null_dst},

    {"strncpy_partial",         t_strncpy_partial},
    {"strncpy_pad",             t_strncpy_pad},
    {"strncpy_zero",            t_strncpy_zero},
    {"strncpy_null_src",        t_strncpy_null_src},
    {"strncpy_null_dst",        t_strncpy_null_dst},

    {"strcmp_equal",            t_strcmp_equal},
    {"strcmp_less",             t_strcmp_less},
    {"strcmp_greater",          t_strcmp_greater},
    {"strcmp_prefix",           t_strcmp_prefix},
    {"strcmp_prefix_rev",       t_strcmp_prefix_rev},
    {"strcmp_empty",            t_strcmp_empty},
    {"strcmp_empty_vs_a",       t_strcmp_empty_vs_a},
    {"strcmp_null",             t_strcmp_null},
    {"strcmp_highbyte",         t_strcmp_highbyte},

    {"memcpy_basic",            t_memcpy_basic},
    {"memcpy_zero",             t_memcpy_zero},
    {"memcpy_null",             t_memcpy_null},
    {"memcpy_binary",           t_memcpy_binary},
    {"memcpy_large",            t_memcpy_large},

    {"atoi_basic",              t_atoi_basic},
    {"atoi_neg",                t_atoi_neg},
    {"atoi_plus",               t_atoi_plus},
    {"atoi_empty",              t_atoi_empty},
    {"atoi_spaces_only",        t_atoi_spaces_only},
    {"atoi_null",               t_atoi_null},
    {"atoi_leading_space",      t_atoi_leading_space},
    {"atoi_space_then_sign",    t_atoi_space_then_sign},
    {"atoi_trailing_junk",      t_atoi_trailing_junk},
    {"atoi_junk",               t_atoi_junk},
    {"atoi_minus_only",         t_atoi_minus_only},
    {"atoi_zeros",              t_atoi_zeros},
    {"atoi_inner_space",        t_atoi_inner_space},
    {"atoi_tab",                t_atoi_tab},
    {"atoi_int_max",            t_atoi_int_max},
    {"atoi_probe_min",          t_atoi_probe_min},
    {"atoi_probe_overflow",     t_atoi_probe_overflow},

    {"conv_upper",              t_conv_upper},
    {"conv_lower",              t_conv_lower},
    {"conv_empty",              t_conv_empty},
    {"conv_already",            t_conv_already},
    {"conv_null",               t_conv_null},
    {"conv_nonascii",           t_conv_nonascii},

    {"split_basic",             t_split_basic},
    {"split_empty",             t_split_empty},
    {"split_null",              t_split_null},
    {"split_no_sep",            t_split_no_sep},
    {"split_leading_sep",       t_split_leading_sep},
    {"split_trailing_sep",      t_split_trailing_sep},
    {"split_consecutive",       t_split_consecutive},
    {"split_max_1",             t_split_max_1},
    {"split_max_2",             t_split_max_2},
    {"split_max_zero",          t_split_max_zero},
    {"split_max_negative",      t_split_max_negative},
    {"split_out_null",          t_split_out_null},
    {"split_sep_only",          t_split_sep_only},
    {"split_all_sep",           t_split_all_sep},
};

#define NCASES (sizeof g_cases / sizeof g_cases[0])

/* 已知差异：和标准库语义不一致、但当前决定保留不改的用例。
   它们失败记为 XFAIL（不算回归）；哪天改了实现变成通过，会报 XPASS 提醒把它从这里删掉。 */
static const char *const g_known_deviations[] = {
    "atoi_tab",        /* 只跳空格，不跳 \t\n 等空白 —— 见报告 D5 */
    "strcmp_highbyte", /* 用有符号 char 比较 —— 见报告 D6 */
};

static int is_known_deviation(const char *name)
{
    size_t i;
    for (i = 0; i < sizeof g_known_deviations / sizeof g_known_deviations[0]; i++) {
        if (strcmp(name, g_known_deviations[i]) == 0) return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    size_t i;

#ifdef _WIN32
    /* 崩溃类用例（空指针解引用）本来就会崩，这里只是让系统别弹
       "程序已停止工作" 对话框、也别启动 WerFault 拖 3 秒，
       这样驱动脚本能立刻拿到退出码 0xC0000005。 */
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#endif

    if (argc < 2) {
        fprintf(stderr, "usage: %s --list | <case>\n", argv[0]);
        return 2;
    }
    if (strcmp(argv[1], "--list") == 0) {
        for (i = 0; i < NCASES; i++) puts(g_cases[i].name);
        return 0;
    }
    for (i = 0; i < NCASES; i++) {
        if (strcmp(argv[1], g_cases[i].name) == 0) {
            int rc;
            const char *verdict;

            d_reset();
            rc = g_cases[i].fn();
            verdict = rc ? "FAIL" : "PASS";
            if (is_known_deviation(g_cases[i].name)) verdict = rc ? "XFAIL" : "XPASS";
            /* 关键：先把结果打出来再退出，驱动脚本靠这行判断有没有崩 */
            printf("RESULT %s %s | %s\n", g_cases[i].name, verdict, g_detail);
            fflush(stdout);
            return rc ? 1 : 0;
        }
    }
    fprintf(stderr, "unknown case: %s\n", argv[1]);
    return 2;
}
