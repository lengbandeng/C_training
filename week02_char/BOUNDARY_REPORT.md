# 第二周（手写字符串函数）边界测试验收报告

- 验收日期：2026-12-10
- 被测代码：`E:\C Trainning\week02_char\*.c`（7 个文件，共 13 个函数）
- 测试代码：`E:\C Trainning\week02_char\tests\test_boundary.c`（68 个用例）
- 驱动脚本：`E:\C Trainning\week02_char\tests\run_tests.ps1`
- 编译器：gcc 16.2.0（MinGW-w64，x86_64-w64-mingw32），`-std=c11 -Wall -Wextra -Wpedantic`
- 运行环境：Windows + Windows PowerShell 5.1（本机没有 pwsh 7）
- 笔记文档见[[bug]]

## 一句话结论

第一次跑：**68 个用例，60 通过 / 4 失败 / 4 崩溃**，4 个崩溃全是空指针解引用。

修复 4 处判空、1 处容量检查、2 条编译告警之后复测：
**66 通过 / 2 已知差异（XFAIL）/ 0 失败 / 0 崩溃**，脚本退出码 0。
剩下 2 条是"和标准库语义不一致"（D5 只跳空格、D6 有符号 char 比较），按你的决定**保留不改**，
在测试里标成 XFAIL，不算回归。

结论：**边界这一层现在有自动化门禁了**。以后再改这 7 个函数，跑一遍脚本就知道有没有退化。

## 1. 怎么复现

```powershell
# 在仓库根目录 E:\C Trainning 下
powershell -NoProfile -ExecutionPolicy Bypass -File .\week02_char\tests\run_tests.ps1
```

脚本会做三件事：

1. 把 7 个实现文件和测试文件一起编译（用 `-Dmain=zz_main_xxx` 把各文件自带的 `main` 改名，
   避免和测试的 `main` 冲突），顺带把 `-Wall -Wextra -Wpedantic` 的告警打出来；
2. **每个用例单独开一个进程**跑。这样空指针用例把程序打崩时，只会记一条
   `CRASH(0xC0000005)`，不会中断整轮测试；
3. 按用例、按函数两个维度汇总。

编译产物全部在 `%TEMP%\week02_boundary_build`，不污染仓库；删掉整个目录即可清理。
单个用例可以单独跑：

```powershell
& "$env:TEMP\week02_boundary_build\boundary.exe" strcpy_null_dst
```

结果有四种：`PASS` 通过、`FAIL` 真实缺陷、`XFAIL` 已知差异（不算回归）、
`XPASS` 已知差异这次通过了（说明实现改了，该把它从 `g_known_deviations` 里删掉）。

## 2. 总览（修复前后对照）

| 函数 | 用例数 | 修复前 | 修复后 |
| --- | --- | --- | --- |
| my_strlen1 / my_strlen2 | 7 | 全通过 | 全通过 |
| my_strcpy / my_strncpy | 10 | 2 崩溃 | 全通过 |
| my_strcmp | 9 | 1 失败 | 1 XFAIL（D6 保留） |
| my_memcpy | 5 | 全通过（1 条告警） | 全通过，无告警 |
| my_atoi | 17 | 1 失败 | 1 XFAIL（D5 保留） |
| to_upper / to_lower / to_upper2 / to_lower2 | 6 | 1 崩溃 | 全通过 |
| my_split | 14 | 3 失败/崩溃 | 全通过 |

修复前失败的 8 条（留作记录）：

```
[CRASH 0xC0000005] strcpy_null_dst
[CRASH 0xC0000005] strncpy_null_dst
[CRASH 0xC0000005] conv_null
[CRASH 0xC0000005] split_out_null
[FAIL] strcmp_highbyte    ret=-1  ref(libc)=1
[FAIL] atoi_tab           ret=0   "\t42" 期望 42
[FAIL] split_max_zero     n=1，且 out[0] 被写
[FAIL] split_max_negative n=1，且 out[0] 被写
```

## 3. 缺陷清单

### D1（严重 · 已修）`my_strcpy` 只判了 src，没判 dst → 崩溃

- 位置：`week02_char/my_strcpy.c:3` 定义的 `my_strcpy`（崩溃点在第 15 行 `(*dst)=(*src);`）
- 证据：gdb 栈帧（修复前的构建）
  ```
  Thread 1 received signal SIGSEGV
  #0  my_strcpy (dst=0x0, ...) at week02_char/my_strcpy.c:15
  ```
- 根因：`if(src==NULL) return 0;` 只挡了源串，`dst==NULL` 时直接往 0 地址写。
- 修法：`if(dst==NULL || src==NULL) return 0;`

### D2（严重 · 已修）`my_strncpy` 同样漏判 dst

- 位置：`week02_char/my_strcpy.c:24` 定义的 `my_strncpy`（崩溃点在第 35 行）
- 证据：`#0  my_strncpy (dst=0x0, ..., n=3) at week02_char/my_strcpy.c:35`
- 修法：同 D1。

### D3（严重 · 已修）`my_split` 在判容量之前就写了 `out[0]`

- 位置：`week02_char/my_split.c:13`（`out[count]=s;`）
- 证据 A（崩溃，修复前的构建）：`#0  my_split (..., out=0x0, max=10) at week02_char/my_split.c:12`
- 证据 B（越界写）：`split_max_zero` / `split_max_negative` 修复前显示 `n=1 out[0]=a,b`，
  即 `max=0` / `max=-1` 时函数仍然写 `out[0]` 并返回 1。
- 根因：容量检查 `count<max` 只出现在 while 条件里，第 12 行的写入是**无条件**的。
  调用方按 `max` 只分配 0 个槽位时就是越界写（这次测试内存恰好可写，属于"靠运气没炸"）。
- 修法：入口统一挡掉
  ```c
  if(s==NULL || out==NULL || max<=0) { printf("invalid input\n"); return -1; }
  ```
  顺带补了那行 `printf` 缺的 `\n`。

### D4（严重 · 已修）`case_conv` 四个函数都没有判空 → 崩溃

- 位置：`week02_char/case_conv.c` 的 `to_upper`(4)、`to_lower`(22)、`to_upper2`(40)、`to_lower2`(58)
- 证据：`#0  to_upper (s=0x0) at week02_char/case_conv.c:7`
  （`while(s[i] != '\0')` 读 0 地址）
- 根因：其它文件都做了防御性判空，这四个函数一个都没有，风格不一致。
- 修法：每个函数开头 `if(s==NULL) { return; }`

### D5（中 · 保留）`atoi` 只跳过空格，不跳过 `\t` 等空白

- 位置：`week02_char/my_atoi.c:10`（`while(*s==' ')`）
- 证据：`atoi_tab`：`my_atoi("\t42")` 返回 0，libc 的 `atoi` 返回 42。
- 说明：标准里 `atoi` 跳过的是 `isspace()` 为真的所有字符（空格、`\t`、`\n`、`\v`、`\f`、`\r`）。
  只处理空格不算语法错误，但和标准库不一致。**当前决定保留**，测试里标 XFAIL。
- 要改的话：`while(*s==' '||*s=='\t'||*s=='\n'||*s=='\r'||*s=='\v'||*s=='\f') s++;`

### D6（中 · 保留）`my_strcmp` 用有符号 `char` 比较，高位字符判断反了

- 位置：`week02_char/my_strcmp.c:19-26`
- 证据：`strcmp_highbyte`：`my_strcmp("\xFF","a")` 返回 -1，libc 返回 1。
- 根因：C 标准规定 `strcmp` 按 `unsigned char` 比较；本机 `char` 有符号，0xFF 变成 -1，比 'a'(97) 小。
- 影响：只影响非 ASCII 字节（中文、二进制数据），纯英文场景看不出来。**当前决定保留**，测试里标 XFAIL。
- 要改的话：`(unsigned char)*s1 < (unsigned char)*s2`。

### D7（轻 · 已修）`my_memcpy` 循环变量符号不一致

- 位置：`week02_char/my_memcpy.c:16`
- 证据：`warning: comparison of integer expressions of different signedness: 'int' and 'size_t'`
- 修法：`for(size_t i=0;i<n;i++)`，告警消失。

### D8（轻 · 已修）`case_conv.c` 的 `main` 没有 `return 0;`

- 位置：`week02_char/case_conv.c` 末尾
- 证据：`warning: control reaches end of non-void function [-Wreturn-type]`
- 修法：补 `return 0;`，告警消失。

## 4. 顺手发现的问题（不在边界测试范围，但影响"自测有效性"）

1. **`my_strcpy.c` 的自测 `main` 打印错了对象**：
   复制完之后 `printf("%s\n", str1)` 打印的是**源字符串**，不是目标 `d1`。
   所以这个自测无论 `my_strcpy` 写对写错，输出都一样，等于没测。
   `my_strncpy(d2,str2,5)` 之后打印的也是 `str2`。
   → 这条是本轮最值得改的"学习习惯"问题：**自测要断言结果，不能只打印**。
2. `my_strlen.c` 的自测只覆盖了空串（`char str[]=""`），非空串、NULL 都没测。
3. **`my_strcmp.c`、`my_memcpy.c`、`my_atoi.c` 没有 `main`**，单独编译会报
   `undefined reference to 'WinMain'`（已实测），不能 F5 直接跑，只能靠 `tests\` 统一链接验证。
4. `my_split.c` 的 `printf("invalid input")` 少了 `\n`，和下一行输出会粘在一起（已修）。

## 5. 这个测试覆盖了哪些边界

| 类型 | 具体用例 |
| --- | --- |
| 空串 / 空指针 | `strlen_empty` `strlen_null` `strcpy_empty` `strcpy_null_src/dst` `atoi_empty` `atoi_null` `split_empty` `split_null` `split_out_null` `conv_null` |
| 长度边界 n | `strncpy_zero`(n=0) `strncpy_partial`(n<源长) `strncpy_pad`(n>源长) `memcpy_zero` |
| 容量边界 max | `split_max_1` `split_max_2` `split_max_zero` `split_max_negative` |
| 分隔符位置 | `split_leading_sep` `split_trailing_sep` `split_consecutive` `split_sep_only` `split_all_sep` `split_no_sep` |
| 返回值 / 越界写 | 所有 strcpy/strncpy/memcpy/split 用例都检查**返回值**和**缓冲区哨兵**（多余的字节有没有被写） |
| 数值边界 | `atoi_int_max`(2147483647) `atoi_probe_min` `atoi_probe_overflow` |
| 非 ASCII | `strlen_utf8` `strcmp_highbyte` `conv_nonascii` |
| 规模 | `strlen_long`(4096) `memcpy_large`(2048) |

**没有覆盖**（会直接踩坏内存，没法在单进程里安全断言，属于调用方契约）：

- `dst` 缓冲区比源串短（`my_strcpy` 会越界写）—— 只能靠调用方保证，或者改用带 n 的版本；
- `my_strncpy` 的 `n` 大于目标缓冲区大小；
- 源和目标重叠的 `my_memcpy`（那种情况本来就该用 `memmove`）。

另外 `atoi` 的溢出（`"2147483648"`）在 C 标准里是未定义行为，所以只做成"观察项"
（`atoi_probe_min` / `atoi_probe_overflow`），记录实际返回值，不判定通过失败。
实测 `"2147483648"` 返回 -2147483648（补码绕回），符合没有溢出保护的预期。

## 6. 修复记录

| 编号 | 文件 | 改动 | 复测 |
| --- | --- | --- | --- |
| D1 | `my_strcpy.c` | `my_strcpy` 加判 `dst` | PASS |
| D2 | `my_strcpy.c` | `my_strncpy` 加判 `dst` | PASS |
| D3 | `my_split.c` | 入口加 `out==NULL \|\| max<=0` 挡板 | PASS ×2 |
| D4 | `case_conv.c` | 4 个函数各加判空 | PASS |
| D7 | `my_memcpy.c` | `int i` → `size_t i` | 告警消失 |
| D8 | `case_conv.c` | `main` 补 `return 0;` | 告警消失 |
| D5/D6 | — | 不改，标 XFAIL | XFAIL ×2 |

复测证据（2026-12-10）：

```
合计 68 个用例：PASS 66 / FAIL 0 / XFAIL 2(已知差异) / CRASH 0
按函数汇总：strlen ok / strcpy ok / strncpy ok / strcmp ok / memcpy ok / atoi ok / conv ok / split ok
脚本退出码：0
```

另外把 7 个文件各自单独 `gcc -Wall -Wextra` 编译过一遍：4 个带 `main` 的编译零告警，
3 个没 `main` 的（`my_strcmp` / `my_memcpy` / `my_atoi`）如预期报 `undefined reference to 'WinMain'`。

## 7. 还没做的 / 建议

1. 把 `my_strcmp.c` / `my_memcpy.c` / `my_atoi.c` 补一个最小 `main`，
   让每个文件都能独立 F5 跑——这比补测试更影响日常练习效率。
2. 修 `my_strcpy.c` 那个"打印源串当结果"的自测（第 58-59 行），改成打印目标缓冲区。
3. D5/D6 要不要对标标准库，等你课程要求明确了再定；那时候改实现 + 从
   `test_boundary.c` 的 `g_known_deviations` 删掉对应两行即可。
