# bigtype

> Languages: [中文](README.md) · **English**

`bigtype.h` — a single-file, header-only arbitrary-precision numeric library with **no theoretical upper limit**.

It provides three types: `l_int` (arbitrary-precision signed integer), `l_float` (arbitrary-precision
decimal floating point, with no upper limit on fractional digits either), and `l_base<B>` (integer in
any radix 2–36). The goal is to make big numbers **usable anywhere `int`/`double` is usable**:
mixed arithmetic, stream I/O, `printf("%bi %bf")`, containers and hashing, `std::format`,
serialization, random numbers, and a full set of high-precision math functions that share names
with `<cmath>`.

- Minimum requirement: **C++11**, no third-party dependencies, nothing to build (`#include` and go)
- Tested on: GCC / Clang / Apple Clang / MSVC, C++11 / 14 / 17 / 20 / 23, 32-bit and 64-bit, endian-agnostic
- One header, UTF-8 (with BOM), drop it straight into your own header directory

```cpp
#include "bigtype.h"

int main() {
    l_int  a("123456789012345678901234567890");
    l_int  b = 987654321;                  // assign from int
    l_int  q = a / b;                      // arbitrary-precision integer division
    l_float pi = bigtype_pi(80);           // pi to 80 significant digits

    printf("%bi\n", a.c_str());            // 123456789012345678901234567890
    printf("%bd  %bx  %bb\n", l_int(255), l_int(255), l_int(255));  // 255  0xff  0b11111111
    printf("%.60bf\n", pi.c_str());
    return 0;
}
```

---

## Contents

- [Feature overview](#feature-overview)
- [Support matrix](#support-matrix)
- [Quick start](#quick-start)
- [Usage examples](#usage-examples)
- [printf formats](#printf-formats)
- [File storage: save / get](#file-storage-save--get)
- [Math functions](#math-functions)
- [Known limitations](#known-limitations)
- [Build and test](#build-and-test)
- [License](#license)

---

## Feature overview

**Integer `l_int`**

- Complete operator set: `+ - * / %`, `+= -= *= /= %=`, unary `- +`, `++ --`, all six comparisons
- Bit operations: `& | ^ ~ << >>` plus compound assignments (infinite-width two's-complement semantics)
- Natural interop with `int` / `long long` and other integral types: implicit construction, assignment,
  comparison, mixed arithmetic, result takes the higher-precision side
  (mixing with `double`/`float` is a compile-time error to prevent silent truncation — use `l_float` for floating point)
- `/` and `%` are exact integer division truncated toward zero, remainder follows the dividend's sign;
  `div(a,b)` returns `l_div_t{quot,rem}` to get both at once

**Floating point `l_float`**

- Neither significant digits nor fractional digits are capped; `x.div(y, prec)` gives the precision you ask for
- `floor / ceil / round / trunc / roundTo(prec)`, `fixed`/`scientific` output

**Any radix `l_base<B>`**

- `l_base<2> = bit`, `l_base<8> = oct`, `l_base<10> = dec`, `l_base<16> = hex`, `l_base<36> = l_b36`
- Wraps an `l_int` and keeps its own radix on output: `hex(255).toString() == "0xff"`, `bit("0b1010")`,
  `oct(511) == "0o777"`; results of arithmetic stay in the same type; `toString(true)` for uppercase letters,
  `toStringIn(10)` to render temporarily in another radix

**Behaves like a built-in type**

| Scenario | Usage |
| --- | --- |
| Stream output formatting | `std::cout << std::hex << std::showbase << std::setw(8) << std::setfill('0') << x` |
| Stream input | `std::cin >> x`, accepts decimal and `0x / 0b / 0o` prefixes, sets `failbit` on invalid input |
| `printf` | the `%bi` family plus `%bf` (see below) |
| C++20 `std::format` | `std::format("{:#010x}", x)`, `std::format("{:.2f}", y)`, `"{:>10}"`, `"{:^9}"`, `"{:+}"` |
| String concatenation | `"value=" + x`, `x + "!"`, `std::string s = x` |
| Containers and hashing | `std::unordered_set<l_int>`, `std::unordered_map<l_int, T>` (`std::hash` is specialized) |
| Type traits | `std::numeric_limits<l_int/l_float>` (`is_bounded == false`) |
| Swapping | `std::swap` (specialized, move-based, O(1)) |
| Random numbers | `bigtype_srand / bigtype_rand(lo,hi) / bigtype_rand_bits(n) / bigtype_rand_float(prec)` |
| Byte serialization | `bigtype_to_bytes(x)` → `std::vector<unsigned char>`, restored by `bigtype_from_bytes(v)` (sign byte + big-endian magnitude) |
| Releasing memory | `x.del()`, `arr[i].del()` |
| File storage | `x.save(file,"name",T)` / `get(file,"name",T)`; same name replaces, new name appends |

**Math**: every commonly used `<cmath>` function that takes `int/float/double/long long` parameters has a
big-number version here, plus `isqrt / icbrt / factorial / binom / gcd / lcm / popcount / bit_width / floor2 / ceil2`.

---

## Support matrix

| Item | Support |
| --- | --- |
| Language standard | C++11 / 14 / 17 / 20 / 23 (`BIGTYPE_CPLUSPLUS` also handles MSVC's `_MSVC_LANG`) |
| Compiler | GCC 4.8+, Clang 3.4+, MSVC 2015 (VS14)+, Apple Clang 6+ |
| OS | Windows (including `<windows.h>` included first, with `min`/`max` macros), Linux, macOS, other POSIX |
| Architecture | x86 / x64 / ARM / ARM64 etc., 32-bit and 64-bit; endian-agnostic |
| `std::format` | Enabled automatically on C++20 when `<format>` is available (`__has_include` probe) |
| `long double` | On MSVC `long double == double`, so `toLongDouble()` yields only 17 digits; `toLongLong()` uses a pure-integer path and is unaffected |

Compile-time switches (define before `#include "bigtype.h"`):

| Macro | Effect |
| --- | --- |
| `BIGTYPE_NO_IOSTREAM` | Skip `<ostream>` / `<istream>` entirely, not even an `<iostream>` dependency |
| `BIGTYPE_NO_SHORT_ALIAS` | Drop the short aliases `bit / oct / dec / hex`, use only `l_bit / l_oct / l_dec / l_hex` |
| `BIGTYPE_NO_FORMAT` | Turn off the `std::format` adapter |
| `BIGTYPE_MATH_PREC` | Default number of significant digits for math functions (50) |

Standard macros `BIGTYPE_VERSION`, `BIGTYPE_VERSION_MAJOR/MINOR/PATCH` and `BIGTYPE_CPLUSPLUS` are available for
runtime or compile-time checks.

---

## Quick start

One file is all you need: put `bigtype.h` into your project (or any include directory) and
`#include "bigtype.h"`.

```bash
# GCC / Clang
g++ -std=c++17 -O2 -I. demo.cpp -o demo

# MSVC
cl /nologo /std:c++17 /EHsc /I. demo.cpp

# With C++20 std::format on MinGW, add -static to avoid a missing entry point at runtime
g++ -std=c++20 -O2 -static -I. demo.cpp -o demo
```

CMake integration:

```cmake
add_subdirectory(bigtype)          # or find_package(bigtype)
target_link_libraries(app PRIVATE bigtype::bigtype)
```

---

## Usage examples

### 1. Basic arithmetic and mixed types

```cpp
l_int a("123456789012345678901234567890");
l_int b = 1000;                    // int -> l_int
l_int c = -7LL;                    // long long -> l_int

a + b; a - b; a * c; a / b; a % b; // all valid, results are still l_int
a == 1000; a < 2000LL; 5000 > a;   // mixed comparisons
1 << 200;                          // l_int(1) << 200, arbitrary width
(a & b) | (a ^ c); ~a;             // bit operations

a.pow(10);                         // raise to the 10th power
a.gcd(b); a.lcm(b);
a.abs(); a.digitCount(); a.bitLength();
a.toLongLong();                    // saturates to LLONG_MAX / LLONG_MIN when out of range
```

### 2. Any radix

```cpp
hex h = 255;                       // toString() == "0xff"
bit bi = "0b1010";                 // with or without the prefix
oct o = "777";                    // parsed in the type's own radix
hex h2 = h + 1;                    // still hex after arithmetic, prints "0x100"
h.toString(true);                  // "0XFF" (uppercase letters)
h.toStringIn(10);                  // "255"
h.digits();                        // "ff" (no prefix)
h.toLInt();                        // extract the underlying l_int
l_base<3> t = 10;                  // any radix; base 3 prints "101"
```

### 3. High-precision floating point

```cpp
l_float x = 1;
l_float y = x.div(3, 100);         // 1/3 to 100 significant digits
l_float z("3.14159");
z.roundTo(4);                      // 4 significant digits -> "3.142"
y.floor(); y.ceil(); y.round();       // member versions
trunc(y);                             // the integer family also has global versions (trunc / floor / ceil / round)
y.toDouble();                      // approximate double
```

### 4. Output and formatting

```cpp
std::cout << std::hex << std::showbase << std::uppercase << l_int(255) << "\n";  // 0XFF
std::cout << std::dec << std::showpos << l_int(7) << "\n";                        // +7
std::cout << std::internal << std::setw(8) << std::setfill('0') << l_int(-42);   // -0000042
std::cout << std::fixed << std::setprecision(2) << l_float("3.14159");            // 3.14

std::cout << std::format("{:#010x}  {:.2f}  {:^9}", l_int(255), l_float("3.14159"), l_int(-255));

std::string s = "value: " + l_int(42);   // string concatenation (l_int and l_float both)
// note: s += x does not work (operator+= is a std::string member), write s = s + x
```

### 5. Containers / conversion / random / serialization

```cpp
std::unordered_set<l_int> seen;
seen.insert(l_int("123456789012345678901234567890"));

bigtype_srand(2027);
l_int dice = bigtype_rand(1, 6);         // [1,6]
l_int big  = bigtype_rand_bits(512);     // 512-bit random number
l_float u  = bigtype_rand_float(30);     // [0,1) with 30 significant digits

std::vector<unsigned char> raw = bigtype_to_bytes(big);
l_int back = bigtype_from_bytes(raw);    // back == big

std::swap(a, b);                          // O(1) move
```

---

## printf formats

Works seamlessly with the `printf` family (`printf / fprintf / sprintf / snprintf` all work, as long as
the argument is `l_int` / `l_float`):

| Format | Meaning | Example (value 255 / 3.25) |
| --- | --- | --- |
| `%bi` | decimal (`l_int`) | `255` |
| `%bd` | decimal | `255` |
| `%bx` / `%bX` | hexadecimal (lower/uppercase, with `0x`) | `0xff` / `0XFF` |
| `%bo` | octal (with `0o`) | `0o377` |
| `%bb` | binary (with `0b`) | `0b11111111` |
| `%bf` | decimal floating point (`l_float`) | `3.25` |

```cpp
printf("%bi | %bx | %bf\n", l_int("123456789012345678"), l_int(255), l_float("3.25"));
// 123456789012345678 | 0xff | 3.25
```

Passing an `l_base<B>` object to `%bi` prints it in **the object's own radix**.

---

## File storage: save / get

One file can hold many variables: **each distinct name occupies one line, and storing an existing name
replaces only that line** (not the whole file).

```cpp
l_int("987654321987654321").save("data.txt", "a", T_LINT);   // append or replace
l_float("3.5").save("data.txt", "b", T_LFLOAT);

l_int   a = get("data.txt", "a", T_LINT);
l_float b = get("data.txt", "b", T_LFLOAT);
```

The file is plain text (first line defaults to `# bigtype storage v1`) with the format
`<name>\t<type-id>\t<value>`, where type id `1 = l_int`, `2 = l_float`; floating-point values are stored as
`<mantissa>e<exponent>`. It is portable and can be inspected or edited by hand.

---

## Math functions

Every function switches to the high-precision version when an argument is a big-number type; the trailing
`int` argument is the number of significant digits (optional, defaults to `BIGTYPE_MATH_PREC`).

**Constants**

```cpp
bigtype_pi(100)      bigtype_e(100)      bigtype_ln2()      bigtype_ln10()
bigtype_euler()      bigtype_sqrt2()     bigtype_sqrt1_2()  bigtype_log2e()
bigtype_log10e()     bigtype_pi_2()      bigtype_pi_4()     bigtype_1_pi()
bigtype_2_pi()       bigtype_2_sqrtpi()
```

**Same names as `<cmath>` (arguments are `l_float`)**

```text
sqrt cbrt exp exp2 expm1 log log2 log10 log1p pow hypot
sin cos tan asin acos atan atan2
sinh cosh tanh asinh acosh atanh
floor ceil round trunc roundTo fmod remainder modf
ldexp scalbn frexp copysign fdim fmax fmin min max clamp
fabs abs lround llround lrint llrint nearbyint rint
fabsf fabsl labs llabs fma scalbln ilogb
erf erfc tgamma lgamma
isfinite isinf isnan signbit iszero  (bigtype_-prefixed variants)
```

**Integer-specific**

```cpp
isqrt icbrt factorial(n) binom(n,k) gcd lcm abs pow
popcount bit_width has_single_bit floor2 ceil2 midpoint lerp
div / ldiv / lldiv  ->  l_div_t{d.quot, d.rem}
to_string(x)
```

```cpp
l_float r = sqrt(l_float(2), 100);      // square root of 2 to 100 significant digits
l_float e = exp(l_float(1), 60);
l_int   q = isqrt(l_int("1000000000000000000000000"));   // square root of a 36-digit integer
```

Beyond 100 digits, π / e / ln2 / ln10 are recomputed from series with no upper bound (slower as digits grow).

---

## Known limitations

- `tgamma` uses a Lanczos approximation for non-integer, non-half-integer arguments (about 15 significant digits);
  `bigtype_euler()` (Euler's constant) has only a 100-digit constant
- `exp` limits the argument magnitude to `|x| < 1e6`; out of range sets the error flag, and
  `bigtype_last_error()` returns the most recent error text
- Higher precision is slower; huge divisions use Knuth D, so watch performance beyond 100k digits
- `l_int::c_str()` / `l_float::c_str()` recompute an internal cache on every call:
  **calling `c_str()` twice on the same object inside one `printf` invalidates the first pointer**
- No `abs` overload is added to `std` (it would be ambiguous with the built-in `abs` under `using namespace std;`);
  `abs(x)` works directly through ADL

---

## Build and test

The repository ships a dependency-free self-test (no test framework; a non-zero exit code means failure).

```bash
# build directly
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -I . tests/test_bigtype.cpp -o test_bigtype && ./test_bigtype

# or CMake (generates the full C++11/14/17/20/23 x -O0/-O2 matrix)
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

CI coverage: GCC and Clang on Linux for C++11/14/17/20/23 (including `-m32` 32-bit), MSVC on Windows
(`/std:c++14/17/20/latest`), ASan/UBSan, and the macro-clash scenario where `<windows.h>` is included first.

---

## License

MIT, see [LICENSE](LICENSE).
