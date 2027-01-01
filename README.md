# bigtype

`bigtype.h` —— 单文件、header-only 的**理论无上限**大数库。

提供三个类型：`l_int`（任意精度有符号整数）、`l_float`（任意精度十进制浮点，小数位也无上限）、
`l_base<B>`（任意进制整数，B 取 2～36）。目标是让大数**像 `int`/`double` 一样到处能用**：
混合运算、流输出输入、`printf("%bi %bf")`、容器与哈希、`std::format`、序列化、随机数、
以及一整套和 `<cmath>` 同名的高精度数学函数。

- 最低要求：**C++11**，无第三方依赖，不需要编译（`#include` 即用）
- 已适配：GCC / Clang / Apple Clang / MSVC，C++11 / 14 / 17 / 20 / 23，32 位与 64 位，大小端无关
- 单头文件、UTF-8（含 BOM）、可直接放进自己的头文件目录

```cpp
#include "bigtype.h"

int main() {
    l_int  a("123456789012345678901234567890");
    l_int  b = 987654321;                  // int 直接赋值
    l_int  q = a / b;                      // 任意精度整除
    l_float pi = bigtype_pi(80);           // π 的 80 位有效数字

    printf("%bi\n", a.c_str());            // 123456789012345678901234567890
    printf("%bd  %bx  %bb\n", l_int(255), l_int(255), l_int(255));  // 255  0xff  0b11111111
    printf("%.60bf\n", pi.c_str());
    return 0;
}
```

---

## 目录

- [特性总览](#特性总览)
- [支持矩阵](#支持矩阵)
- [快速开始](#快速开始)
- [用法示例](#用法示例)
- [printf 格式](#printf-格式)
- [文件存取 save / get](#文件存取-save--get)
- [数学函数](#数学函数)
- [已知限制](#已知限制)
- [构建与测试](#构建与测试)
- [License](#license)

---

## 特性总览

**整数 `l_int`**

- 完整运算符：`+ - * / %`、`+= -= *= /= %=`、一元 `- +`、`++ --`、六个比较
- 位运算：`& | ^ ~ << >>` 及复合赋值（无限长二进制补码语义）
- 与 `int` / `long long` 等整型自然互通：隐式构造、赋值、比较、混合运算，结果取精度更高的一方
  （与 `double`/`float` 混用会在编译期报错，避免静默截断——浮点请用 `l_float`）
- `/` 与 `%` 是精确整数除法，向零截断，余数随被除数符号；`div(a,b)` 返回 `l_div_t{quot,rem}` 一次拿到商余

**浮点 `l_float`**

- 有效数字与小数位都不设上限，`x.div(y, prec)` 按需给出精度
- `floor / ceil / round / trunc / roundTo(prec)`、`fixed`/`scientific` 输出

**任意进制 `l_base<B>`**

- `l_base<2> = bit`、`l_base<8> = oct`、`l_base<10> = dec`、`l_base<16> = hex`、`l_base<36> = l_b36`
- 内部承载 `l_int`，输出保留自身进制：`hex(255).toString() == "0xff"`、`bit("0b1010")`、
  `oct(511) == "0o777"`；运算结果仍是同类型；`toString(true)` 大写字母，`toStringIn(10)` 临时换进制

**像内建类型一样使用**

| 场景 | 用法 |
| --- | --- |
| 流输出格式 | `std::cout << std::hex << std::showbase << std::setw(8) << std::setfill('0') << x` |
| 流输入 | `std::cin >> x`，认十进制与 `0x / 0b / 0o` 前缀，非法输入置 `failbit` |
| `printf` | `%bi` 系列 + `%bf`（见下文） |
| C++20 `std::format` | `std::format("{:#010x}", x)`、`std::format("{:.2f}", y)`、`"{:>10}"`、`"{:^9}"`、`"{:+}"` |
| 字符串拼接 | `"值=" + x`、`x + "!"`、`std::string s = x` |
| 容器与哈希 | `std::unordered_set<l_int>`、`std::unordered_map<l_int, T>`（`std::hash` 已特化） |
| 元信息 | `std::numeric_limits<l_int/l_float>`（`is_bounded == false`） |
| 交换 | `std::swap`（特化走移动，O(1)） |
| 随机数 | `bigtype_srand / bigtype_rand(lo,hi) / bigtype_rand_bits(n) / bigtype_rand_float(prec)` |
| 字节序列化 | `bigtype_to_bytes(x)` → `std::vector<unsigned char>`，`bigtype_from_bytes(v)` 还原（符号字节 + 大端绝对值） |
| 释放内存 | `x.del()`、`arr[i].del()` |
| 文件存取 | `x.save(file,"name",T)` / `get(file,"name",T)`，同名替换、异名追加 |

**数学**：`<cmath>` 里带 `int/float/double/long long` 参数的常用函数全部提供大数版本，
另外还有 `isqrt / icbrt / factorial / binom / gcd / lcm / popcount / bit_width / floor2 / ceil2`。

---

## 支持矩阵

| 项目 | 支持情况 |
| --- | --- |
| 语言标准 | C++11 / 14 / 17 / 20 / 23（`BIGTYPE_CPLUSPLUS` 已兼容 MSVC 的 `_MSVC_LANG`） |
| 编译器 | GCC 4.8+、Clang 3.4+、MSVC 2015(VS14)+、Apple Clang 6+ |
| 系统 | Windows（含先包含 `<windows.h>`、`min`/`max` 宏环境）、Linux、macOS、其他 POSIX |
| 架构 | x86 / x64 / ARM / ARM64 等，32 位与 64 位均可；大小端无关 |
| `std::format` | C++20 且实现提供 `<format>` 时自动启用（`__has_include` 探测） |
| `long double` | MSVC 上 `long double == double`，故 `toLongDouble()` 只有 17 位；`toLongLong()` 走纯整数路径，不受影响 |

编译期开关（在 `#include "bigtype.h"` 之前定义）：

| 宏 | 作用 |
| --- | --- |
| `BIGTYPE_NO_IOSTREAM` | 完全不引入 `<ostream>` / `<istream>`，连 `<iostream>` 依赖都不需要 |
| `BIGTYPE_NO_SHORT_ALIAS` | 不提供 `bit / oct / dec / hex` 短别名，只用 `l_bit / l_oct / l_dec / l_hex` |
| `BIGTYPE_NO_FORMAT` | 关闭 `std::format` 适配 |
| `BIGTYPE_MATH_PREC` | 数学函数默认有效数字位数（默认 50） |

标准宏 `BIGTYPE_VERSION`、`BIGTYPE_VERSION_MAJOR/MINOR/PATCH`、`BIGTYPE_CPLUSPLUS` 可用于运行时/编译期判断。

---

## 快速开始

只需要一个文件：把 `bigtype.h` 放到工程里（或任意 include 目录），然后 `#include "bigtype.h"`。

```bash
# GCC / Clang
g++ -std=c++17 -O2 -I. demo.cpp -o demo

# MSVC
cl /nologo /std:c++17 /EHsc /I. demo.cpp

# 使用 C++20 std::format 且是 MinGW 时，建议加 -static，否则运行期会报入口点缺失
g++ -std=c++20 -O2 -static -I. demo.cpp -o demo
```

CMake 集成：

```cmake
add_subdirectory(bigtype)          # 或 find_package(bigtype)
target_link_libraries(app PRIVATE bigtype::bigtype)
```

---

## 用法示例

### 1. 基础运算与混合类型

```cpp
l_int a("123456789012345678901234567890");
l_int b = 1000;                    // int -> l_int
l_int c = -7LL;                    // long long -> l_int

a + b; a - b; a * c; a / b; a % b; // 全部可用，结果仍是 l_int
a == 1000; a < 2000LL; 5000 > a;   // 混合比较
1 << 200;                          // l_int(1) << 200，任意位宽
(a & b) | (a ^ c); ~a;             // 位运算

a.pow(10);                         // 10 次方
a.gcd(b); a.lcm(b);
a.abs(); a.digitCount(); a.bitLength();
a.toLongLong();                    // 超出范围时饱和到 LLONG_MAX / LLONG_MIN
```

### 2. 任意进制

```cpp
hex h = 255;                       // toString() == "0xff"
bit bi = "0b1010";                 // 带前缀或不带都行
oct o = "777";                     // 按类型自身进制解析
hex h2 = h + 1;                    // 运算后仍是 hex，输出 "0x100"
h.toString(true);                  // "0XFF"（大写字母）
h.toStringIn(10);                  // "255"
h.digits();                        // "ff"（无前缀）
h.toLInt();                        // 取出内部 l_int
l_base<3> t = 10;                  // 任意进制，3 进制输出 "101"
```

### 3. 高精度浮点

```cpp
l_float x = 1;
l_float y = x.div(3, 100);         // 1/3，100 位有效数字
l_float z("3.14159");
z.roundTo(4);                      // 有效数字 4 位 -> "3.142"
y.floor(); y.ceil(); y.round();       // 成员版本
trunc(y);                             // 取整族同时提供全局函数版本（trunc / floor / ceil / round）
y.toDouble();                      // 近似 double
```

### 4. 输出与格式

```cpp
std::cout << std::hex << std::showbase << std::uppercase << l_int(255) << "\n";  // 0XFF
std::cout << std::dec << std::showpos << l_int(7) << "\n";                        // +7
std::cout << std::internal << std::setw(8) << std::setfill('0') << l_int(-42);   // -0000042
std::cout << std::fixed << std::setprecision(2) << l_float("3.14159");            // 3.14

std::cout << std::format("{:#010x}  {:.2f}  {:^9}", l_int(255), l_float("3.14159"), l_int(-255));

std::string s = "结果: " + l_int(42);   // 字符串拼接（l_int / l_float 均可）
// 注意 s += x 不可用（operator+= 是 std::string 的成员），请写 s = s + x
```

### 5. 容器 / 转换 / 随机 / 序列化

```cpp
std::unordered_set<l_int> seen;
seen.insert(l_int("123456789012345678901234567890"));

bigtype_srand(2027);
l_int dice = bigtype_rand(1, 6);         // [1,6]
l_int big  = bigtype_rand_bits(512);     // 512 位随机数
l_float u  = bigtype_rand_float(30);     // [0,1) 30 位有效数字

std::vector<unsigned char> raw = bigtype_to_bytes(big);
l_int back = bigtype_from_bytes(raw);    // back == big

std::swap(a, b);                          // O(1) 移动
```

---

## printf 格式

与 `printf` 家族无缝配合（`printf / fprintf / sprintf / snprintf` 均可，只要参数是 `l_int` / `l_float`）：

| 格式 | 含义 | 例子（值为 255 / 3.25） |
| --- | --- | --- |
| `%bi` | 十进制（`l_int`） | `255` |
| `%bd` | 十进制 | `255` |
| `%bx` / `%bX` | 十六进制（小写/大写，带 `0x`） | `0xff` / `0XFF` |
| `%bo` | 八进制（带 `0o`） | `0o377` |
| `%bb` | 二进制（带 `0b`） | `0b11111111` |
| `%bf` | 十进制浮点（`l_float`） | `3.25` |

```cpp
printf("%bi | %bx | %bf\n", l_int("123456789012345678"), l_int(255), l_float("3.25"));
// 123456789012345678 | 0xff | 3.25
```

`l_base<B>` 对象用 `%bi` 时会按**对象自带进制**输出。

---

## 文件存取 save / get

一个文件可以存多个变量：**不同变量名各占一行，同名只替换该行**（不是整文件覆盖）。

```cpp
l_int("987654321987654321").save("data.txt", "a", T_LINT);   // 追加/替换
l_float("3.5").save("data.txt", "b", T_LFLOAT);

l_int   a = get("data.txt", "a", T_LINT);
l_float b = get("data.txt", "b", T_LFLOAT);
```

`get()` 实际返回 `big_value`（含 `found` / `type` / `text`），赋值给 `l_int` / `l_float` 时自动转换；
需要判断键是否存在时用 `big_value v = get(...); if (v.found) ...`。

文件是纯文本（默认首行 `# bigtype storage v1`），格式为 `<变量名>\t<类型号>\t<值>`，
类型号 `1 = l_int`、`2 = l_float`，浮点值写成 `<尾数>e<指数>`，可跨平台、可人工查看与编辑。

---

## 数学函数

所有函数「参数里带大数类型就走高精度版本」，最后一个 `int` 参数是有效数字位数（可省略，默认 `BIGTYPE_MATH_PREC`）。

**常量**

```cpp
bigtype_pi(100)      bigtype_e(100)      bigtype_ln2()      bigtype_ln10()
bigtype_euler()      bigtype_sqrt2()     bigtype_sqrt1_2()  bigtype_log2e()
bigtype_log10e()     bigtype_pi_2()      bigtype_pi_4()     bigtype_1_pi()
bigtype_2_pi()       bigtype_2_sqrtpi()
```

**与 `<cmath>` 同名（参数为 `l_float`）**

```text
sqrt cbrt exp exp2 expm1 log log2 log10 log1p pow hypot
sin cos tan asin acos atan atan2
sinh cosh tanh asinh acosh atanh
floor ceil round trunc roundTo fmod remainder modf
ldexp scalbn frexp copysign fdim fmax fmin min max clamp
fabs abs lround llround lrint llrint nearbyint rint
fabsf fabsl labs llabs fma scalbln ilogb
erf erfc tgamma lgamma
isfinite isinf isnan signbit iszero  （bigtype_ 前缀版）
```

**整型专用**

```cpp
isqrt icbrt factorial(n) binom(n,k) gcd lcm abs pow
popcount bit_width has_single_bit floor2 ceil2 midpoint lerp
div / ldiv / lldiv  ->  l_div_t{d.quot, d.rem}
to_string(x)
```

```cpp
l_float r = sqrt(l_float(2), 100);      // 2 的平方根，100 位有效数字
l_float e = exp(l_float(1), 60);
l_int   q = isqrt(l_int("1000000000000000000000000"));   // 36 位整数开平方
```

精度超过 100 位时 π / e / ln2 / ln10 会自动改用级数自算，不设上限（速度随位数下降）。

---

## 已知限制

- `tgamma` 对非整数、非半整数使用 Lanczos 近似（约 15 位有效数字）；
  `bigtype_euler()`（欧拉常数）只有 100 位常量
- `exp` 的参数量级限制在 `|x| < 1e6`，越界会置错误标志，可用 `bigtype_last_error()` 查看最近一次错误文本
- 精度越高越慢；超大数除法为 Knuth D 算法，10 万位以上请注意性能
- `l_int::c_str()` / `l_float::c_str()` 每次调用都会重算内部缓存：
  **同一次 `printf` 里对同一个对象调两次 `c_str()` 会让前一个指针失效**
- 不往 `std` 放 `abs` 重载（`using namespace std;` 时会与内建 `abs` 撞成二义），`abs(x)` 靠 ADL 直接可用

---

## 构建与测试

仓库自带一个零依赖的自测程序（不引测试框架，返回非 0 表示失败）。

```bash
# 直接编译
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -I . tests/test_bigtype.cpp -o test_bigtype && ./test_bigtype

# 或 CMake（会生成 C++11/14/17/20/23 × -O0/-O2 的完整矩阵）
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

CI 覆盖：Linux 上 GCC 与 Clang 的 C++11/14/17/20/23（含 `-m32` 32 位）、
Windows 上 MSVC（`/std:c++14/17/20/latest`）、ASan/UBSan、以及先 `#include <windows.h>` 的宏冲突场景。

---

## License

MIT，见 [LICENSE](LICENSE)。
