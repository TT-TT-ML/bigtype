// ============================================================================
//  bigtype.h  —  理论无上限的大整数 / 大浮点类型（header-only, C++11 及以上）
//
//  类型：
//      l_int      任意精度有符号整数      （位数仅受内存限制）
//      l_float    任意精度有符号十进制浮点（有效数字与小数位仅受内存限制）
//      l_base<B>  任意进制整数（B 取 2..36），内部就是 l_int，输出按自己的进制
//                 l_base<2> = bit    l_base<8> = oct    l_base<10> = dec
//                 l_base<16> = hex   l_base<36> = l_b36
//
//  能力总览：
//      · 与 int / long long 等整型自然互通：
//            int i=123;  l_int j=i;          // 隐式构造
//            l_int k=0;                      // 0 也直接可用（不会与字符串重载冲突）
//            a==5   a<100LL   a+7   5-a     // 混合比较 / 混合运算，全部可用
//        (整数与 double/float 混用时会在编译期报错，避免静默截断；浮点请用 l_float)
//      · 完整运算符：+ - * / % 与 += -= *= /= %=、一元 -/+、++/--、六个比较
//      · 任意精度除法：l_int 的 / 与 % 为精确整数除法（向零截断，余数随被除数符号）
//      · l_float 除法需精度：x.div(y, prec) 保留 prec 位有效数字（默认 60），四舍五入
//      · 位运算：& | ^ ~ << >> 及复合赋值，无限长二进制补码语义
//      · 其它：abs / pow / gcd / floor / ceil / round / toIntTrunc / toDouble ...
//
//  各进制类型（l_base<B>，别名 bit / oct / dec / hex）：
//      bit a = "0b1010";        // a.toString() == "0b1010"
//      hex b = "0xff";          // b.toString() == "0xff"
//      oct c = 511;             // c.toString() == "0o777"
//      bit d = "1010";          // 不写前缀也可以，按类型自身进制解析
//      hex e = 255;             // 与整型、字符串、l_int 直接互通
//      a+1  a*2  a/3  a%7  a<<4  ~a  a&b  a|b  a^b     // 运算结果仍是同类型
//      a.toString(true)         // 字母大写（0XFF）
//      a.toStringIn(10)         // 临时按别的进制输出
//      a.digits()               // 只要数字部分，无前缀
//      a.toDecimal()            // 十进制文本；a.toLInt() 取内部 l_int
//      l_int n = a.toLInt();    // 类型之间互转；hex h = l_int(255);
//      printf：%bi 按对象自带进制，%bx 十六进制、%bX 大写十六进制、%bo 八进制、%bb 二进制、%bd 十进制
//
//  释放内存：x.del()；数组或容器元素 arr[i].del() 各自独立释放
//  文件存取：x.save("file","name",T) 追加写入（不同 name 各占一行，同名只替换该行）
//            l_int back = get("file","name",T_LINT);
//
//  <cmath> 适配（全部按任意精度计算，最后一个 int 参数=有效数字位数，可省略）：
//      常量：bigtype_pi(50) bigtype_e() bigtype_ln2() bigtype_ln10() bigtype_euler()
//            bigtype_sqrt2() bigtype_sqrt1_2() bigtype_log2e() bigtype_log10e()
//            bigtype_pi_2() bigtype_pi_4() bigtype_1_pi() bigtype_2_pi() bigtype_2_sqrtpi()
//      函数（与 <cmath> 同名，参数是 l_float 就走高精度版本）：
//            sqrt cbrt exp exp2 expm1 log log2 log10 log1p pow hypot
//            sin cos tan asin acos atan atan2
//            sinh cosh tanh asinh acosh atanh
//            fabs/abs floor ceil round trunc fmod remainder modf
//            ldexp scalbn frexp copysign fdim fmax fmin min max clamp
//            erf erfc tgamma lgamma
//            isqrt icbrt factorial binom gcd lcm（l_int 版）
//      例：l_float r = sqrt(l_float(2), 100);        // 2 的平方根，100 位有效数字
//          l_float e = exp(l_float(1), 60);
//          l_int q = isqrt(l_int("1000000000000000000000"));
//      默认精度：BIGTYPE_MATH_PREC（50），可在包含本头文件前 #define 覆盖
//      精度上限：π / e / ln2 / ln10 超过 100 位时自动改用级数自算（任意位）
//                bigtype_euler() 只有 100 位常量；tgamma 对非整数/非半整数用 Lanczos（约 15 位）
//      分类：bigtype_isfinite / bigtype_isinf / bigtype_isnan / bigtype_signbit / bigtype_iszero
//            （l_float 没有 inf/nan，故不用 <cmath> 里同名的宏）
//
//  其他常用函数（同样按"参数带上大数类型就走大数版本"的规则）：
//      取整族：lround llround lrint llrint nearbyint rint   -> 返回 l_int（.5 进位远离零）
//      绝对值：labs llabs（l_int 版）、fabsf fabsl（l_float 版）
//      融合乘加：fma(a,b,c,prec) = a*b+c，只舍入一次
//      指数缩放：scalbln(x,long n,prec)、ilogb(x) -> int
//      商余结构：l_div_t{d.quot,d.rem}；div / ldiv / lldiv（向零截断，余数随被除数符号）
//      插值：lerp(a,b,t,prec)、midpoint(a,b) = a+(b-a)/2
//      位技巧（C++20 <bit>）：popcount bit_width has_single_bit floor2 ceil2
//      转字符串：to_string(l_int) / to_string(l_float)，与 std::to_string 重载共存不冲突
//      std 适配：numeric_limits<l_int> / numeric_limits<l_float>（无上界，max/min 返回 0）
//                hash<l_int> / hash<l_float>，可直接用于 unordered_set / unordered_map
//      例：std::unordered_set<l_int> us;  us.insert(l_int("123456789012345678901234567890"));
//          l_int q2 = popcount(l_int(255));        // 8
//          l_int p2 = ceil2(l_int(1000));          // 1024（不小于 1000 的最小 2 的幂）
//
//  通用适配层（非数学：让大数像内建类型一样到处能用）
//      流格式：std::setw / setfill / left / right / internal / hex / oct /
//              showbase / uppercase / showpos；l_float 还支持 fixed / scientific / precision
//          std::cout<<std::hex<<std::showbase<<std::setw(8)<<std::setfill('0')<<x;   // 0x0000ff
//          std::cout<<std::fixed<<std::setprecision(2)<<y;                        // 2 位小数
//      流输入：std::cin>>x; 认十进制、0x / 0b / 0o 前缀与正负号；非法输入置 failbit
//      字符串：std::string s = "值="+x;  s = x+"!";  s = "n:"+x;   （l_int / l_float 均可）
//              s += x 不能用（operator+= 是 std::string 的成员），请写 s = s + x
//      随机数：bigtype_srand(seed) bigtype_rand(lo,hi) bigtype_rand_bits(位数)
//              bigtype_rand64() bigtype_rand_float(有效位数)   同一 seed 序列可复现
//      字节序：bigtype_to_bytes(x) / bigtype_from_bytes(v)（首字节 0/1 表符号，其后大端绝对值）
//      std：swap（特化走移动，O(1)）、numeric_limits、hash（可直接进 unordered_set/map）
//      C++20 std::format：std::format("{:#010x}",x)、std::format("{:.2f}",y)、"{:>10}"、"{:^9}"、"{:+}"
//          （编译器提供 <format> 就自动开启；如需关闭在包含本头前 #define BIGTYPE_NO_FORMAT）
//      注意：abs 只在全局提供（abs(x) 由 ADL 直接可用），不往 std 放重载，
//            否则 using namespace std; 时 abs(x) 会与内建 abs 撞成二义
//
//  @ 文件格式（纯文本）：
//      # bigtype storage v1
//      <变量名><TAB><类型号><TAB><值>
//      1 = l_int   值 = 十进制整数（bit/hex/oct 等也以十进制存放）
//      2 = l_float 值 = “<尾数>e<十进制指数>”，即 尾数 x 10^指数
// ============================================================================

#ifndef BIGTYPE_H_INCLUDED
#define BIGTYPE_H_INCLUDED

// ============================================================================
//  编译器 / 语言标准 / 平台探测（跨版本、跨系统适配）
// ============================================================================
// MSVC 默认不把 __cplusplus 更新成实际标准（除非加 /Zc:__cplusplus），用它自带的
// _MSVC_LANG 兜底，保证下面的版本判断在 MSVC 上也正确。
#if defined(_MSVC_LANG)
#  define BIGTYPE_CPLUSPLUS _MSVC_LANG
#else
#  define BIGTYPE_CPLUSPLUS __cplusplus
#endif

// 版本号（与仓库 tag 对应）
#define BIGTYPE_VERSION_MAJOR 1
#define BIGTYPE_VERSION_MINOR 0
#define BIGTYPE_VERSION_PATCH 0
#define BIGTYPE_VERSION "1.0.0"

// Windows：<windows.h> 会把 min/max 变成宏，导致本库的 min/max 函数被破坏。
// 这里先定义 NOMINMAX（已包含过 windows.h 的场景另有 push_macro 保护）。
#if defined(_WIN32) && !defined(NOMINMAX)
#  define NOMINMAX 1
#endif

// snprintf：MSVC 2013 及更早只有 _snprintf
#if defined(_MSC_VER) && _MSC_VER < 1900
#  define BIGTYPE_SNPRINTF _snprintf
#else
#  define BIGTYPE_SNPRINTF std::snprintf
#endif

// C++17 起允许 inline 变量；用于 numeric_limits 特化里的常量，避免 C++11 的 ODR 隐患
#if BIGTYPE_CPLUSPLUS >= 201703L
#  define BIGTYPE_INLINE_VAR inline
#else
#  define BIGTYPE_INLINE_VAR
#endif

// 支持矩阵：
//   GCC 4.8+ / Clang 3.4+ / MSVC 2015(VS14)+ / Apple Clang 6+  —— 最低 C++11
//   C++14 / 17 / 20 / 23 自动适配；std::format 仅在 C++20 且实现提供 <format> 时启用
//   32/64 位、大小端均无关（内部是 10^9 进制的十进制 limb）
//   MSVC 的 long double 与 double 相同，故 toLongDouble 精度只有 17 位（toLongLong 走整数路径不受影响）

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <type_traits>
#include <limits>
#include <functional>
#include <utility>
#include <ctime>

// C++20 std::format 适配（编译器提供了 <format> 就自动开启）
// 需要关闭时在包含本头文件前 #define BIGTYPE_NO_FORMAT
#if !defined(BIGTYPE_NO_FORMAT) && defined(__has_include)
#  if __has_include(<format>) && (BIGTYPE_CPLUSPLUS >= 202002L)
#    include <format>
#    define BIGTYPE_HAS_FORMAT 1
#  endif
#endif

// 流输出支持（std::cout / std::ostringstream 等）。
// 只用 <ostream>，不引入 <fstream>，避免与本机 MinGW 在 -O2 下的文件流问题。
// 需要彻底不依赖任何 iostream 头时，编译前 #define BIGTYPE_NO_IOSTREAM
#ifndef BIGTYPE_NO_IOSTREAM
#include <ostream>
#include <istream>
#endif

// ---------------------------------------------------------------- 类型标记
enum BigType {
    T_LINT   = 1,
    T_LFLOAT = 2,
    T_INT    = T_LINT,      // 别名
    T_FLOAT  = T_LFLOAT
};

// ---------------------------------------------------------------- 内部实现
namespace bigtype_detail {

static const uint32_t BASE = 1000000000u;   // 1e9，一个 limb 装 9 位十进制
static const int      BASE_DIGITS = 9;

typedef std::vector<uint32_t> mag_t;        // 小端序：mag[0] 为最低位

inline std::string& lastErrorBuf() {
    static std::string err;
    return err;
}
inline void setError(const char* msg) { lastErrorBuf() = msg ? msg : ""; }
inline void clearError() { lastErrorBuf().clear(); }

inline void trimMag(mag_t& m) {
    while(!m.empty()&&m.back()==0) m.pop_back();
}

inline int cmpMag(const mag_t& a,const mag_t& b) {
    if(a.size()!=b.size()) return a.size()<b.size() ? -1 : 1;
    for(size_t i=a.size();i-->0;) {
        if(a[i]!=b[i]) return a[i]<b[i] ? -1 : 1;
    }
    return 0;
}

inline void addMag(const mag_t& a,const mag_t& b,mag_t& r) {
    mag_t tmp;
    size_t n=a.size()>b.size() ? a.size() : b.size();
    tmp.assign(n,0u);
    uint32_t carry=0;
    for(size_t i=0;i<n;++i) {
        uint32_t s=carry;
        if(i<a.size()) s+=a[i];
        if(i<b.size()) s+=b[i];
        if(s>=BASE) { s-=BASE; carry=1; } else carry=0;
        tmp[i]=s;
    }
    if(carry) tmp.push_back(1u);
    r.swap(tmp);
}

inline void subMag(const mag_t& a,const mag_t& b,mag_t& r) {
    mag_t tmp;
    tmp.assign(a.size(),0u);
    int64_t borrow=0;
    for(size_t i=0;i<a.size();++i) {
        int64_t cur=(int64_t)a[i]-borrow;
        if(i<b.size()) cur-=(int64_t)b[i];
        if(cur<0) { cur+=(int64_t)BASE; borrow=1; } else borrow=0;
        tmp[i]=(uint32_t)cur;
    }
    trimMag(tmp);
    r.swap(tmp);
}

inline void mulMag(const mag_t& a,const mag_t& b,mag_t& r) {
    if(a.empty()||b.empty()) { mag_t().swap(r); return; }
    mag_t tmp;
    tmp.assign(a.size()+b.size(),0u);
    for(size_t i=0;i<a.size();++i) {
        uint64_t carry=0;
        uint64_t ai=(uint64_t)a[i];
        for(size_t j=0;j<b.size();++j) {
            uint64_t cur=(uint64_t)tmp[i+j]+carry+ai*(uint64_t)b[j];
            tmp[i+j]=(uint32_t)(cur%BASE);
            carry=cur/BASE;
        }
        size_t k=i+b.size();
        while(carry) {
            if(k>=tmp.size()) tmp.push_back(0u);
            uint64_t cur=(uint64_t)tmp[k]+carry;
            tmp[k]=(uint32_t)(cur%BASE);
            carry=cur/BASE;
            ++k;
        }
    }
    trimMag(tmp);
    r.swap(tmp);
}

inline void mulSmallMag(mag_t& a,uint32_t m) {
    if(m==0u) { mag_t().swap(a); return; }
    uint64_t carry=0;
    for(size_t i=0;i<a.size();++i) {
        uint64_t cur=(uint64_t)a[i]*(uint64_t)m+carry;
        a[i]=(uint32_t)(cur%BASE);
        carry=cur/BASE;
    }
    while(carry) { a.push_back((uint32_t)(carry%BASE)); carry/=BASE; }
}

// a += v（v < 1e9）
inline void addSmallMag(mag_t& a,uint32_t v) {
    if(v==0u) return;
    uint64_t carry=(uint64_t)v;
    for(size_t i=0;i<a.size()&&carry;++i) {
        uint64_t cur=(uint64_t)a[i]+carry;
        a[i]=(uint32_t)(cur%BASE);
        carry=cur/BASE;
    }
    while(carry) { a.push_back((uint32_t)(carry%BASE)); carry/=BASE; }
}

inline void divSmallMag(mag_t& a,uint32_t d) {    if(d<=1u) return;
    uint64_t rem=0;
    for(size_t i=a.size();i-->0;) {
        uint64_t cur=rem*(uint64_t)BASE+(uint64_t)a[i];
        a[i]=(uint32_t)(cur/d);
        rem=cur%d;
    }
    trimMag(a);
}

inline uint32_t modSmallMag(const mag_t& a,uint32_t d) {
    if(d<=1u) return 0u;
    uint64_t rem=0;
    for(size_t i=a.size();i-->0;) {
        rem=(rem*(uint64_t)BASE+(uint64_t)a[i])%d;
    }
    return (uint32_t)rem;
}

static const uint32_t P10[9]={1u,10u,100u,1000u,10000u,100000u,1000000u,10000000u,100000000u};

// 无符号除法：q = u/v，r = u%v（Knuth Algorithm D）
inline void divmodMag(const mag_t& u,const mag_t& v,mag_t& q,mag_t& r) {
    if(v.empty()) { mag_t().swap(q); mag_t().swap(r); return; }
    int c=cmpMag(u,v);
    if(c<0) { mag_t().swap(q); r=u; return; }
    if(c==0) { q.assign(1u,1u); mag_t().swap(r); return; }
    if(v.size()==1u) {                                  // 单 limb 快路径
        uint64_t d=(uint64_t)v[0];
        mag_t qq;
        qq.assign(u.size(),0u);
        uint64_t rem=0;
        for(size_t i=u.size();i-->0;) {
            uint64_t cur=rem*(uint64_t)BASE+(uint64_t)u[i];
            qq[i]=(uint32_t)(cur/d);
            rem=cur%d;
        }
        trimMag(qq);
        q.swap(qq);
        r.clear();
        if(rem) r.push_back((uint32_t)rem);
        return;
    }

    const size_t n=v.size();
    const size_t m=u.size();
    uint32_t d=(uint32_t)((uint64_t)BASE/((uint64_t)v.back()+1u));   // 归一化因子
    mag_t un=u;
    mag_t vn=v;
    mulSmallMag(un,d);
    mulSmallMag(vn,d);
    if(un.size()<=m) un.resize(m+1,0u);                 // Knuth 需要额外一位高位

    mag_t qq;
    qq.assign(m-n+1,0u);
    for(size_t j=m-n+1;j-->0;) {
        uint64_t num=(uint64_t)un[j+n]*(uint64_t)BASE+(uint64_t)un[j+n-1];
        uint64_t qhat=num/(uint64_t)vn[n-1];
        uint64_t rhat=num%(uint64_t)vn[n-1];
        while(qhat>=BASE||qhat*(uint64_t)vn[n-2]>rhat*(uint64_t)BASE+(uint64_t)un[j+n-2]) {
            --qhat;
            rhat+=(uint64_t)vn[n-1];
            if(rhat>=BASE) break;
        }
        // un[j .. j+n] -= qhat * vn
        int64_t borrow=0;
        uint64_t carry=0;
        for(size_t i=0;i<n;++i) {
            uint64_t p=qhat*(uint64_t)vn[i]+carry;
            carry=p/BASE;
            uint64_t sub=p%BASE;
            int64_t cur=(int64_t)un[j+i]-(int64_t)sub-borrow;
            if(cur<0) { cur+=(int64_t)BASE; borrow=1; } else borrow=0;
            un[j+i]=(uint32_t)cur;
        }
        int64_t hi=(int64_t)un[j+n]-(int64_t)carry-borrow;
        if(hi<0) {                                      // 估商偏大，加回一次
            --qhat;
            uint64_t c2=0;
            for(size_t i=0;i<n;++i) {
                uint64_t s=(uint64_t)un[j+i]+(uint64_t)vn[i]+c2;
                if(s>=BASE) { un[j+i]=(uint32_t)(s-BASE); c2=1; } else { un[j+i]=(uint32_t)s; c2=0; }
            }
            un[j+n]=(uint32_t)((uint64_t)un[j+n]+c2);
        } else {
            un[j+n]=(uint32_t)hi;
        }
        qq[j]=(uint32_t)qhat;
    }
    trimMag(qq);
    q.swap(qq);
    r.assign(un.begin(),un.begin()+n);
    trimMag(r);
    divSmallMag(r,d);                                   // 还原归一化
}

// ------------------------------------------------ 按变量名存取（文本文件）
struct Record {
    std::string name;
    int         type;
    std::string value;
};

inline bool fileExists(const char* path) {
    if(!path||!*path) return false;
    std::FILE* fp=std::fopen(path,"rb");
    if(!fp) return false;
    std::fclose(fp);
    return true;
}

inline bool readAll(const char* path,std::vector<Record>& out) {
    out.clear();
    if(!path||!*path) { setError("bigtype: bad file path"); return false; }
    std::FILE* fp=std::fopen(path,"rb");
    if(!fp) return true;                        // 文件不存在 = 空表
    std::string line;
    for(;;) {
        int c=std::fgetc(fp);
        if(c!=EOF&&c!='\n') { line.push_back((char)c); continue; }
        bool lastLine=(c==EOF);
        if(!line.empty()&&line[line.size()-1]=='\r') line.erase(line.size()-1);
        if(!line.empty()&&line[0]!='#') {
            size_t p1=line.find('\t');
            size_t p2=(p1==std::string::npos) ? std::string::npos : line.find('\t',p1+1);
            if(p1!=std::string::npos&&p2!=std::string::npos) {
                Record r;
                r.name=line.substr(0,p1);
                r.type=std::atoi(line.c_str()+p1+1);   // atoi 遇 tab 停止
                r.value=line.substr(p2+1);
                out.push_back(r);
            }
        }
        line.clear();
        if(lastLine) break;
    }
    std::fclose(fp);
    return true;
}

inline bool writeAll(const char* path,const std::vector<Record>& in) {
    std::FILE* fp=std::fopen(path,"wb");
    if(!fp) { setError("bigtype: cannot open file for writing"); return false; }
    std::fputs("# bigtype storage v1\n",fp);
    for(size_t i=0;i<in.size();++i) {
        std::fputs(in[i].name.c_str(),fp);
        std::fputc('\t',fp);
        std::fprintf(fp,"%d",in[i].type);
        std::fputc('\t',fp);
        std::fputs(in[i].value.c_str(),fp);
        std::fputc('\n',fp);
    }
    if(std::fclose(fp)!=0) { setError("bigtype: write failed"); return false; }
    return true;
}

inline bool saveRecord(const char* path,const char* name,int type,const std::string& value) {
    if(!path||!*path) { setError("bigtype.save: bad file path"); return false; }
    if(!name||!*name) { setError("bigtype.save: empty variable name"); return false; }
    for(const char* p=name;*p;++p) {
        if(*p=='\t'||*p=='\n'||*p=='\r') {
            setError("bigtype.save: variable name must not contain tab/newline");
            return false;
        }
    }
    std::vector<Record> recs;
    if(!readAll(path,recs)) return false;
    bool replaced=false;
    for(size_t i=0;i<recs.size();++i) {
        if(recs[i].name==name) { recs[i].type=type; recs[i].value=value; replaced=true; }
    }
    if(!replaced) {
        Record r;
        r.name=name; r.type=type; r.value=value;
        recs.push_back(r);
    }
    return writeAll(path,recs);
}

inline bool findRecord(const char* path,const char* name,int& type,std::string& value) {
    std::vector<Record> recs;
    if(!readAll(path,recs)) return false;
    if(!name) return false;
    for(size_t i=0;i<recs.size();++i) {
        if(recs[i].name==name) { type=recs[i].type; value=recs[i].value; return true; }
    }
    return false;
}

} // namespace bigtype_detail

// ---------------------------------------------------------------- 大整数
class l_int {
    friend class l_float;
public:
    l_int() : sign_(0) {}

    // 任意整型都能隐式构造：int / long long / unsigned / short / char / bool ...
    template<typename T, typename std::enable_if<std::is_integral<T>::value,int>::type = 0>
    l_int(T v) : sign_(0) { setIntegral(v); }

    l_int(const char* s) : sign_(0) { if(!fromString(s)) reset(); }
    l_int(const std::string& s) : sign_(0) { if(!fromString(s)) reset(); }

    // ---------------- 状态 ----------------
    bool isZero() const { return sign_==0; }
    bool isNeg() const { return sign_<0; }
    bool isEven() const { return mag_.empty()||(mag_[0]%2u)==0u; }
    int  sgn() const { return sign_; }

    // ---------------- 解析 / 赋值 ----------------
    bool fromString(const char* s) {
        if(!s) { bigtype_detail::setError("l_int::fromString: null pointer"); return false; }
        return fromString(std::string(s));
    }

    bool fromString(const std::string& str) {
        bigtype_detail::clearError();
        reset();
        size_t i=0,n=str.size();
        while(i<n&&std::isspace((unsigned char)str[i])) ++i;
        int sg=1;
        if(i<n&&(str[i]=='+'||str[i]=='-')) { if(str[i]=='-') sg=-1; ++i; }
        size_t e=n;
        while(e>i&&std::isspace((unsigned char)str[e-1])) --e;
        if(i>=e) { bigtype_detail::setError("l_int::fromString: empty number"); return false; }
        for(size_t k=i;k<e;++k) {
            if(!std::isdigit((unsigned char)str[k])) {
                bigtype_detail::setError("l_int::fromString: invalid character");
                return false;
            }
        }
        while(i<e&&str[i]=='0') ++i;
        if(i==e) return true;
        size_t len=e-i;
        size_t limbs=(len+bigtype_detail::BASE_DIGITS-1)/bigtype_detail::BASE_DIGITS;
        mag_.assign(limbs,0u);
        size_t pos=e;
        for(size_t j=0;j<limbs;++j) {
            size_t start=(pos-i>bigtype_detail::BASE_DIGITS)
                        ? pos-bigtype_detail::BASE_DIGITS : i;
            uint32_t v=0;
            for(size_t k=start;k<pos;++k) v=v*10u+(uint32_t)(str[k]-'0');
            mag_[j]=v;
            pos=start;
        }
        sign_=sg;
        trim();
        return true;
    }

    void assign(long long v) { bigtype_detail::clearError(); sign_=0; mag_.clear(); assignInt(v); }
    void assign(unsigned long long v) { bigtype_detail::clearError(); assignUInt(v); }

    // ---------------- 输出 ----------------
    std::string toString() const {
        if(sign_==0||mag_.empty()) return std::string("0");
        std::string r;
        if(sign_<0) r+='-';
        r+=std::to_string((unsigned long long)mag_.back());
        for(size_t j=mag_.size()-1;j-->0;) {
            std::string t=std::to_string((unsigned long long)mag_[j]);
            r.append(9-t.size(),'0');
            r+=t;
        }
        return r;
    }
    std::string str() const { return toString(); }
    std::string to_string() const { return toString(); }

    // ---------------- 任意进制转换（只转换这段文本，不改变对象状态） ----------------
    // 只有数字部分；base 取 2..36，upper 控制 10 以上字母的大小写
    std::string digitsRadix(int base,bool upper=false) const {
        if(base<2||base>36) base=10;
        if(sign_==0||mag_.empty()) return std::string("0");
        uint32_t chunkBase=1;
        int k=0;
        while((long long)chunkBase*(long long)base<=1000000000LL) { chunkBase*=(uint32_t)base; ++k; }
        if(k<1) { chunkBase=(uint32_t)base; k=1; }
        bigtype_detail::mag_t cur=mag_;
        std::vector<uint32_t> chunks;
        while(!cur.empty()) {
            chunks.push_back(bigtype_detail::modSmallMag(cur,chunkBase));
            bigtype_detail::divSmallMag(cur,chunkBase);
        }
        std::string body;
        for(size_t idx=chunks.size();idx-->0;) {
            uint32_t v=chunks[idx];
            std::string part;
            if(v==0) part.assign(1,'0');
            else {
                while(v) {
                    part.insert(part.begin(),radixChar((int)(v%(uint32_t)base),upper));
                    v/=(uint32_t)base;
                }
            }
            if(idx+1==chunks.size()) body+=part;
            else {
                body.append((size_t)k-part.size(),'0');
                body+=part;
            }
        }
        return body;
    }

    // 带前缀的完整文本：16→0x/0X、2→0b、8→0o，其它进制不加前缀；负数形如 -0xff
    std::string toRadix(int base,bool upper=false) const {
        std::string r;
        if(sign_<0) r+='-';
        if(base==16) r+=(upper? "0X":"0x");
        else if(base==2) r+="0b";
        else if(base==8) r+="0o";
        r+=digitsRadix(base,upper);
        return r;
    }
    std::string toHex() const { return toRadix(16); }
    std::string toBin() const { return toRadix(2); }
    std::string toOct() const { return toRadix(8); }

    // 按任意进制解析（2..36）；字符串里的 0x/0b/0o 前缀会被跳过
    bool fromRadix(const char* s,int base) {
        if(!s) { bigtype_detail::setError("l_int::fromRadix: null pointer"); return false; }
        return fromRadix(std::string(s),base);
    }

    bool fromRadix(const std::string& str,int base) {
        bigtype_detail::clearError();
        reset();
        if(base<2||base>36) { bigtype_detail::setError("l_int::fromRadix: base must be 2..36"); return false; }
        size_t i=0,n=str.size();
        while(i<n&&std::isspace((unsigned char)str[i])) ++i;
        int sg=1;
        if(i<n&&(str[i]=='+'||str[i]=='-')) { if(str[i]=='-') sg=-1; ++i; }
        size_t e=n;
        while(e>i&&std::isspace((unsigned char)str[e-1])) --e;
        if(i>=e) { bigtype_detail::setError("l_int::fromRadix: empty number"); return false; }
        if(i+1<e&&str[i]=='0') {
            char c=str[i+1];
            if(c=='x'||c=='X'||c=='b'||c=='B'||c=='o'||c=='O') i+=2;
        }
        if(i>=e) { bigtype_detail::setError("l_int::fromRadix: no digits"); return false; }
        uint32_t chunkBase=1;
        int k=0;
        while((long long)chunkBase*(long long)base<=1000000000LL) { chunkBase*=(uint32_t)base; ++k; }
        if(k<1) { chunkBase=(uint32_t)base; k=1; }
        size_t total=e-i;
        size_t firstLen=total%(size_t)k;
        if(firstLen==0) firstLen=(size_t)k;
        l_int acc(0);
        size_t pos=i;
        while(pos<e) {
            size_t len=(pos==i)? firstLen : (size_t)k;
            long long cv=0,mul=1;
            for(size_t t=0;t<len;++t) {
                int d=radixValue(str[pos+t]);
                if(d<0||d>=base) { bigtype_detail::setError("l_int::fromRadix: invalid character"); return false; }
                cv=cv*(long long)base+d;
                mul*=(long long)base;
            }
            acc*=l_int(mul);
            acc+=l_int(cv);
            pos+=len;
        }
        if(sg<0) acc=-acc;
        mag_.swap(acc.mag_);
        sign_=acc.sign_;
        trim();
        return true;
    }

    static l_int parseRadix(const char* s,int base) { l_int v; if(!v.fromRadix(s,base)) v.del(); return v; }
    static l_int parseRadix(const std::string& s,int base) { l_int v; if(!v.fromRadix(s,base)) v.del(); return v; }

    // printf 直接用：printf("%s", x.c_str())
    // 返回对象内部缓存的指针，下一次在本对象上调用 c_str() 会失效；
    // 同一次 printf 里取多个不同对象的 c_str() 安全（各用自己的缓存）。
    const char* c_str() const { cache_=toString(); return cache_.c_str(); }

    // ---------------- 内存 ----------------
    void del() { bigtype_detail::mag_t().swap(mag_); sign_=0; }
    void clear() { del(); }
    void reserve(size_t limbCount) { mag_.reserve(limbCount); }
    size_t limbCount() const { return mag_.size(); }
    long long digitCount() const {
        if(mag_.empty()) return 1;
        uint32_t hi=mag_.back();
        int d=0;
        while(hi) { hi/=10; ++d; }
        return (long long)(mag_.size()-1)*9+d;
    }

    // ---------------- 算术 ----------------
    l_int& operator+=(const l_int& o) {
        if(o.sign_==0) return *this;
        if(sign_==0) { sign_=o.sign_; mag_=o.mag_; return *this; }
        if(sign_==o.sign_) {
            bigtype_detail::addMag(mag_,o.mag_,mag_);
        } else {
            int c=bigtype_detail::cmpMag(mag_,o.mag_);
            if(c==0) { sign_=0; mag_.clear(); }
            else if(c>0) bigtype_detail::subMag(mag_,o.mag_,mag_);
            else { bigtype_detail::subMag(o.mag_,mag_,mag_); sign_=o.sign_; }
        }
        return *this;
    }

    l_int& operator-=(const l_int& o) {
        l_int t=o;
        t.sign_=-t.sign_;
        return *this+=t;
    }

    l_int& operator*=(const l_int& o) {
        if(sign_==0||o.sign_==0) { sign_=0; mag_.clear(); return *this; }
        bigtype_detail::mulMag(mag_,o.mag_,mag_);
        sign_=sign_*o.sign_;
        return *this;
    }

    // 精确除法：向零截断；r 与被除数同号。除数为 0 时返回 false
    bool divmod(const l_int& o,l_int& q,l_int& r) const {
        if(o.sign_==0) {
            bigtype_detail::setError("l_int: division by zero");
            q.del();
            r.del();
            return false;
        }
        bigtype_detail::mag_t qm,rm;
        bigtype_detail::divmodMag(mag_,o.mag_,qm,rm);
        q.mag_.swap(qm);
        q.sign_=q.mag_.empty() ? 0 : sign_*o.sign_;
        r.mag_.swap(rm);
        r.sign_=r.mag_.empty() ? 0 : sign_;
        return true;
    }

    l_int& operator/=(const l_int& o) {
        l_int q,r;
        divmod(o,q,r);
        *this=q;
        return *this;
    }

    l_int& operator%=(const l_int& o) {
        l_int q,r;
        divmod(o,q,r);
        *this=r;
        return *this;
    }

    l_int operator-() const { l_int t=*this; t.sign_=-t.sign_; return t; }
    l_int operator+() const { return *this; }

    l_int& operator++() { *this+=l_int(1); return *this; }
    l_int& operator--() { *this-=l_int(1); return *this; }
    l_int operator++(int) { l_int t=*this; *this+=l_int(1); return t; }
    l_int operator--(int) { l_int t=*this; *this-=l_int(1); return t; }

    friend l_int operator+(l_int a,const l_int& b) { a+=b; return a; }
    friend l_int operator-(l_int a,const l_int& b) { a-=b; return a; }
    friend l_int operator*(l_int a,const l_int& b) { a*=b; return a; }
    friend l_int operator/(const l_int& a,const l_int& b) { l_int q,r; a.divmod(b,q,r); return q; }
    friend l_int operator%(const l_int& a,const l_int& b) { l_int q,r; a.divmod(b,q,r); return r; }

    // 十进制移位
    void mulPow10(long long k) {
        if(sign_==0||k<=0) return;
        long long q=k/bigtype_detail::BASE_DIGITS;
        if(q>0) mag_.insert(mag_.begin(),(size_t)q,0u);
        uint32_t r=(uint32_t)(k%bigtype_detail::BASE_DIGITS);
        if(r) bigtype_detail::mulSmallMag(mag_,bigtype_detail::P10[r]);
    }
    void divPow10Trunc(long long k) {
        if(sign_==0||k<=0) return;
        long long q=k/bigtype_detail::BASE_DIGITS;
        if(q>=(long long)mag_.size()) { sign_=0; mag_.clear(); return; }
        if(q>0) mag_.erase(mag_.begin(),mag_.begin()+(size_t)q);
        uint32_t r=(uint32_t)(k%bigtype_detail::BASE_DIGITS);
        if(r) bigtype_detail::divSmallMag(mag_,bigtype_detail::P10[r]);
        trim();
    }

    // ---------------- 数学函数 ----------------
    l_int abs() const { l_int t=*this; if(t.sign_<0) t.sign_=1; return t; }

    l_int pow(long long e) const {
        if(e<0) { bigtype_detail::setError("l_int::pow: negative exponent"); return l_int(); }
        l_int base=*this;
        l_int result(1);
        while(e>0) {
            if(e&1LL) result*=base;
            e>>=1;
            if(e) base*=base;
        }
        return result;
    }

    l_int gcd(const l_int& o) const {
        l_int a=abs();
        l_int b=o.abs();
        while(!b.isZero()) {
            l_int q,r;
            a.divmod(b,q,r);
            a=b;
            b=r;
        }
        return a;
    }

    l_int lcm(const l_int& o) const {
        if(isZero()||o.isZero()) return l_int();
        l_int g=gcd(o);
        l_int t=(*this/g)*o;
        return t.abs();
    }

    // ---------------- 位运算（二进制补码语义，与 int 完全一致） ----------------
    // 内部按 10^9 进制存十进制；做位运算时临时转成 2^32 进制位向量，
    // 负数按“无限长二进制补码”处理，因此 ~x==-x-1、x&-1==x、-1>>1==-1。
    // 混合类型：a & 0xFF / a | 5 / a ^ 1LL 均可（int 隐式转 l_int，结果仍是 l_int）
    l_int& operator&=(const l_int& o) { *this=bitAnd(o); return *this; }
    l_int& operator|=(const l_int& o) { *this=bitOr(o); return *this; }
    l_int& operator^=(const l_int& o) { *this=bitXor(o); return *this; }

    l_int bitAnd(const l_int& o) const { return bitOp(*this,o,'&'); }
    l_int bitOr(const l_int& o) const  { return bitOp(*this,o,'|'); }
    l_int bitXor(const l_int& o) const { return bitOp(*this,o,'^'); }

    l_int operator~() const {
        l_int t=*this;
        t+=l_int(1);
        t.sign_=-t.sign_;
        return t;
    }

    friend l_int operator&(const l_int& a,const l_int& b) { return bitOp(a,b,'&'); }
    friend l_int operator|(const l_int& a,const l_int& b) { return bitOp(a,b,'|'); }
    friend l_int operator^(const l_int& a,const l_int& b) { return bitOp(a,b,'^'); }

    // 二进制移位
    void mulPow2(long long k) {
        if(sign_==0||k<=0) return;
        long long q=k/29;
        uint32_t r=(uint32_t)(k%29);
        for(long long i=0;i<q;++i) bigtype_detail::mulSmallMag(mag_,536870912u);   // x2^29
        if(r) bigtype_detail::mulSmallMag(mag_,1u<<r);
    }

    bool divPow2Trunc(long long k) {                 // mag_ /= 2^k，返回是否整除
        if(k<=0||sign_==0) return true;
        bool exact=true;
        long long q=k/29;
        uint32_t r=(uint32_t)(k%29);
        for(long long i=0;i<q;++i) {
            if(bigtype_detail::modSmallMag(mag_,536870912u)!=0u) exact=false;
            bigtype_detail::divSmallMag(mag_,536870912u);
            if(mag_.empty()) { sign_=0; return exact; }
        }
        if(r) {
            uint32_t d=1u<<r;
            if(bigtype_detail::modSmallMag(mag_,d)!=0u) exact=false;
            bigtype_detail::divSmallMag(mag_,d);
        }
        if(mag_.empty()) sign_=0;
        return exact;
    }

    friend l_int operator<<(l_int a,long long k) {
        if(k<0) return a>>(-k);
        a.mulPow2(k);
        return a;
    }

    // 算术右移：向负无穷取整，与 int 一致（-5>>1==-3，-1>>1==-1）
    friend l_int operator>>(l_int a,long long k) {
        if(k<0) return a<<(-k);
        if(a.sign_>=0) {
            a.divPow2Trunc(k);
        } else {
            bool exact=a.divPow2Trunc(k);
            if(!exact) bigtype_detail::addSmallMag(a.mag_,1u);
            if(a.mag_.empty()) a.sign_=0;
            else a.sign_=-1;
        }
        return a;
    }

    l_int& operator<<=(long long k) { *this=*this<<k; return *this; }
    l_int& operator>>=(long long k) { *this=*this>>k; return *this; }

    // 有效二进制位数（0 返回 0，-5 返回 3）
    long long bitLength() const {
        if(sign_==0) return 0;
        bin_t b;
        decToBin(mag_,b);
        if(b.empty()) return 0;
        uint32_t hi=b.back();
        int cnt=0;
        while(hi) { hi>>=1; ++cnt; }
        return (long long)(b.size()-1)*32+cnt;
    }

    // ---------------- 比较 ----------------
    int compare(const l_int& o) const {
        if(sign_!=o.sign_) return sign_<o.sign_ ? -1 : 1;
        if(sign_==0) return 0;
        int c=bigtype_detail::cmpMag(mag_,o.mag_);
        return sign_>0 ? c : -c;
    }

    friend bool operator==(const l_int& a,const l_int& b) { return a.compare(b)==0; }
    friend bool operator!=(const l_int& a,const l_int& b) { return a.compare(b)!=0; }
    friend bool operator<(const l_int& a,const l_int& b)  { return a.compare(b)<0; }
    friend bool operator>(const l_int& a,const l_int& b)  { return a.compare(b)>0; }
    friend bool operator<=(const l_int& a,const l_int& b) { return a.compare(b)<=0; }
    friend bool operator>=(const l_int& a,const l_int& b) { return a.compare(b)>=0; }

    // ---------------- 转换 ----------------
    long double toLongDouble() const {
        long double r=0.0L;
        for(size_t i=mag_.size();i-->0;) r=r*(long double)bigtype_detail::BASE+(long double)mag_[i];
        return sign_<0 ? -r : r;
    }
    double toDouble() const { return (double)toLongDouble(); }
    long long toLongLong() const {
        // 纯整数路径：不受 long double 精度影响（MSVC 的 long double 与 double 相同）
        if(sign_==0) return 0;
        const unsigned long long umax=9223372036854775807ULL;
        unsigned long long u=0;
        bool over=false;
        for(std::size_t i=mag_.size();i-->0;) {          // mag_ 为小端序，这里从最高 limb 往低遍历
            unsigned long long limb=(unsigned long long)mag_[i];
            if(u>(umax-limb)/(unsigned long long)bigtype_detail::BASE) { over=true; break; }
            u=u*(unsigned long long)bigtype_detail::BASE+limb;
        }
        if(sign_<0) {
            const unsigned long long nlim=9223372036854775808ULL;   // 2^63
            if(over||u>nlim) return (-9223372036854775807LL-1);
            if(u==nlim) return (-9223372036854775807LL-1);
            return -(long long)u;
        }
        if(over) return 9223372036854775807LL;
        return (long long)u;
    }
    int toInt() const { return (int)toLongLong(); }

    // 显式转换（避免隐式转换引起运算符歧义；需要时写 (long long)x）
    explicit operator long long() const { return toLongLong(); }
    explicit operator int() const { return toInt(); }
    explicit operator double() const { return toDouble(); }
    explicit operator bool() const { return sign_!=0; }

    // ---------------- 文件存取 ----------------
    bool save(const char* file,const char* name,BigType t) const {
        if(t!=T_LINT) {
            bigtype_detail::setError("l_int.save: type mismatch (need T_LINT)");
            return false;
        }
        return bigtype_detail::saveRecord(file,name,(int)T_LINT,toString());
    }
    static bool load(const char* file,const char* name,l_int& out) {
        int t=0;
        std::string v;
        if(!bigtype_detail::findRecord(file,name,t,v)) return false;
        return out.fromString(v);
    }

private:
    int sign_;
    bigtype_detail::mag_t mag_;
    mutable std::string cache_;                       // c_str() 用，惰性填充

    typedef std::vector<uint32_t> bin_t;             // 2^32 进制位向量（小端）

    static int radixValue(char c) {
        if(c>='0'&&c<='9') return c-'0';
        if(c>='a'&&c<='z') return c-'a'+10;
        if(c>='A'&&c<='Z') return c-'A'+10;
        return -1;
    }

    static char radixChar(int d,bool upper) {
        if(d<10) return (char)('0'+d);
        return (char)((upper? 'A':'a')+(d-10));
    }

    // 十进制幅值 -> 二进制幅值：out = out*1e9 + limb，从高位往低位累积
    static void decToBin(const bigtype_detail::mag_t& dec,bin_t& out) {
        out.clear();
        for(size_t i=dec.size();i-->0;) {
            uint64_t carry=(uint64_t)dec[i];
            for(size_t j=0;j<out.size();++j) {
                uint64_t cur=(uint64_t)out[j]*(uint64_t)bigtype_detail::BASE+carry;
                out[j]=(uint32_t)(cur&0xFFFFFFFFULL);
                carry=cur>>32;
            }
            while(carry) {
                out.push_back((uint32_t)(carry&0xFFFFFFFFULL));
                carry>>=32;
            }
        }
        while(!out.empty()&&out.back()==0u) out.pop_back();
    }

    // 二进制幅值 -> 十进制幅值：反复除以 1e9 取余
    static void binToDec(const bin_t& in,bigtype_detail::mag_t& out) {
        out.clear();
        bin_t cur=in;
        while(!cur.empty()) {
            uint64_t rem=0;
            for(size_t i=cur.size();i-->0;) {
                uint64_t v=(rem<<32)|(uint64_t)cur[i];
                cur[i]=(uint32_t)(v/bigtype_detail::BASE);
                rem=v%bigtype_detail::BASE;
            }
            while(!cur.empty()&&cur.back()==0u) cur.pop_back();
            out.push_back((uint32_t)rem);
        }
        bigtype_detail::trimMag(out);
    }

    // 幅值 -> n 位补码（负数：取反加一）
    static void toTwos(bin_t& v,size_t n,bool neg) {
        v.resize(n,0u);
        if(!neg) return;
        for(size_t i=0;i<n;++i) v[i]=~v[i];
        uint64_t carry=1;
        for(size_t i=0;i<n&&carry;++i) {
            uint64_t cur=(uint64_t)v[i]+carry;
            v[i]=(uint32_t)cur;
            carry=cur>>32;
        }
    }

    // n 位补码 -> 幅值，返回是否为负
    static bool fromTwos(bin_t& v,size_t n) {
        bool neg=(v[n-1]&0x80000000u)!=0u;
        if(!neg) return false;
        for(size_t i=0;i<n;++i) v[i]=~v[i];
        uint64_t carry=1;
        for(size_t i=0;i<n&&carry;++i) {
            uint64_t cur=(uint64_t)v[i]+carry;
            v[i]=(uint32_t)cur;
            carry=cur>>32;
        }
        return true;
    }

    static l_int makeFromTwos(bin_t bits,size_t n) {
        bool neg=fromTwos(bits,n);
        while(!bits.empty()&&bits.back()==0u) bits.pop_back();
        l_int res;
        if(!bits.empty()) {
            bigtype_detail::mag_t m;
            binToDec(bits,m);
            res.mag_.swap(m);
        }
        res.sign_=res.mag_.empty() ? 0 : (neg ? -1 : 1);
        return res;
    }

    static l_int bitOp(const l_int& a,const l_int& b,char op) {
        bin_t ba,bb;
        decToBin(a.mag_,ba);
        decToBin(b.mag_,bb);
        size_t n=(ba.size()>bb.size() ? ba.size() : bb.size())+1;   // 多留 1 位放符号
        toTwos(ba,n,a.sign_<0);
        toTwos(bb,n,b.sign_<0);
        bin_t r;
        r.assign(n,0u);
        for(size_t i=0;i<n;++i) {
            if(op=='&') r[i]=ba[i]&bb[i];
            else if(op=='|') r[i]=ba[i]|bb[i];
            else r[i]=ba[i]^bb[i];
        }
        return makeFromTwos(r,n);
    }

    void reset() { sign_=0; mag_.clear(); }
    void trim() {
        bigtype_detail::trimMag(mag_);
        if(mag_.empty()) sign_=0;
    }

    void assignInt(long long v) {
        sign_=0;
        mag_.clear();
        if(v==0) return;
        unsigned long long u;
        if(v<0) u=(unsigned long long)(-(v+1))+1ULL;
        else    u=(unsigned long long)v;
        while(u) { mag_.push_back((uint32_t)(u%bigtype_detail::BASE)); u/=bigtype_detail::BASE; }
        sign_=v<0 ? -1 : 1;
    }

    void assignUInt(unsigned long long u) {
        sign_=0;
        mag_.clear();
        if(u==0) return;
        while(u) { mag_.push_back((uint32_t)(u%bigtype_detail::BASE)); u/=bigtype_detail::BASE; }
        sign_=1;
    }

    template<typename T>
    void setIntegral(T v) {
        setIntegralDispatch(v,std::integral_constant<bool,std::is_signed<T>::value>());
    }
    template<typename T>
    void setIntegralDispatch(T v,std::true_type) { assignInt((long long)v); }
    template<typename T>
    void setIntegralDispatch(T v,std::false_type) { assignUInt((unsigned long long)v); }
};

// ---------------------------------------------------------------- 大浮点
// 值 = mant_ x 10^expo_，mant_ 为整数；normalize 后尾数不带末尾 0
class l_float {
public:
    l_float() : expo_(0) {}

    l_float(const l_int& v) : mant_(v),expo_(0) { normalize(); }

    template<typename T, typename std::enable_if<std::is_integral<T>::value,int>::type = 0>
    l_float(T v) : mant_(v),expo_(0) { normalize(); }

    l_float(double v) : expo_(0) {
        char buf[64];
        BIGTYPE_SNPRINTF(buf,sizeof(buf),"%.17g",v);
        if(!fromString(buf)) { mant_.del(); expo_=0; }
    }

    l_float(const char* s) : expo_(0) { if(!fromString(s)) { mant_.del(); expo_=0; } }
    l_float(const std::string& s) : expo_(0) { if(!fromString(s)) { mant_.del(); expo_=0; } }

    // ---------------- 状态 ----------------
    bool isZero() const { return mant_.isZero(); }
    bool isNeg() const { return mant_.isNeg(); }
    int  sgn() const { return mant_.sgn(); }
    const l_int& mantissa() const { return mant_; }
    long long exponent() const { return expo_; }

    // ---------------- 解析 ----------------
    bool fromString(const char* s) {
        if(!s) { bigtype_detail::setError("l_float::fromString: null pointer"); return false; }
        return fromString(std::string(s));
    }

    bool fromString(const std::string& str) {
        bigtype_detail::clearError();
        mant_.del();
        expo_=0;
        size_t i=0,n=str.size();
        while(i<n&&std::isspace((unsigned char)str[i])) ++i;
        int sg=1;
        if(i<n&&(str[i]=='+'||str[i]=='-')) { if(str[i]=='-') sg=-1; ++i; }
        std::string digits;
        long long fracDigits=0;
        bool anyDigit=false;
        while(i<n&&std::isdigit((unsigned char)str[i])) { digits+=(char)str[i]; ++i; anyDigit=true; }
        if(i<n&&str[i]=='.') {
            ++i;
            while(i<n&&std::isdigit((unsigned char)str[i])) {
                digits+=(char)str[i]; ++i; ++fracDigits; anyDigit=true;
            }
        }
        if(!anyDigit) { bigtype_detail::setError("l_float::fromString: no digits"); return false; }
        long long ex=0;
        if(i<n&&(str[i]=='e'||str[i]=='E')) {
            ++i;
            int esg=1;
            if(i<n&&(str[i]=='+'||str[i]=='-')) { if(str[i]=='-') esg=-1; ++i; }
            bool anyExp=false;
            long long v=0;
            while(i<n&&std::isdigit((unsigned char)str[i])) {
                if(v<1000000000000000000LL) v=v*10+(str[i]-'0');
                ++i; anyExp=true;
            }
            if(!anyExp) { bigtype_detail::setError("l_float::fromString: bad exponent"); return false; }
            ex=esg*v;
        }
        while(i<n&&std::isspace((unsigned char)str[i])) ++i;
        if(i!=n) { bigtype_detail::setError("l_float::fromString: trailing characters"); return false; }

        std::string body=(sg<0 ? "-" : "")+digits;
        if(!mant_.fromString(body)) return false;
        expo_=ex-fracDigits;
        normalize();
        return true;
    }

    void assign(const l_int& v) { mant_=v; expo_=0; normalize(); }
    void assign(long long v) { mant_.assign(v); expo_=0; normalize(); }

    // ---------------- 输出 ----------------
    std::string toString() const {
        if(mant_.isZero()) return std::string("0");
        std::string s=mant_.toString();
        bool neg=false;
        if(!s.empty()&&s[0]=='-') { neg=true; s.erase(0,1); }
        std::string out;
        if(neg) out+='-';
        long long len=(long long)s.size();
        if(expo_>=0) {
            out+=s;
            out.append((size_t)expo_,'0');
        } else {
            long long pointPos=len+expo_;
            if(pointPos>0) {
                out+=s.substr(0,(size_t)pointPos);
                out+='.';
                out+=s.substr((size_t)pointPos);
            } else {
                out+="0.";
                out.append((size_t)(-pointPos),'0');
                out+=s;
            }
        }
        return out;
    }
    std::string str() const { return toString(); }
    std::string to_string() const { return toString(); }

    // printf 直接用：printf("%s", x.c_str())
    const char* c_str() const { cache_=toString(); return cache_.c_str(); }

    std::string toSciString() const {
        if(mant_.isZero()) return std::string("0e0");
        return mant_.toString()+"e"+std::to_string(expo_);
    }

    // ---------------- 内存 ----------------
    void del() { mant_.del(); expo_=0; }
    void clear() { del(); }

    // ---------------- 算术 ----------------
    l_float& operator+=(const l_float& o) {
        if(o.mant_.isZero()) return *this;
        if(mant_.isZero()) { mant_=o.mant_; expo_=o.expo_; return *this; }
        long long e=expo_<o.expo_ ? expo_ : o.expo_;
        l_int a=mant_;
        l_int b=o.mant_;
        if(expo_>e) a.mulPow10(expo_-e);
        if(o.expo_>e) b.mulPow10(o.expo_-e);
        a+=b;
        mant_=a;
        expo_=e;
        if(mant_.isZero()) expo_=0;
        else normalize();
        return *this;
    }

    l_float& operator-=(const l_float& o) {
        l_float t=o;
        t.mant_.sign_=-t.mant_.sign_;
        return *this+=t;
    }

    l_float& operator*=(const l_float& o) {
        mant_*=o.mant_;
        expo_+=o.expo_;
        if(mant_.isZero()) expo_=0;
        else normalize();
        return *this;
    }

    // 除法：结果保留 prec 位有效数字（四舍五入）
    l_float div(const l_float& o,int prec) const {
        if(o.mant_.isZero()) {
            bigtype_detail::setError("l_float: division by zero");
            return l_float();
        }
        if(mant_.isZero()) return l_float();
        if(prec<1) prec=1;

        l_int ma=mant_;
        l_int mb=o.mant_;
        int sga=ma.sign_;
        int sgb=mb.sign_;
        ma.sign_=1;
        mb.sign_=1;
        long long da=ma.digitCount();
        long long db=mb.digitCount();
        long long shift=(long long)prec+db-da;        // 使商的整数部分恰好 prec 位有效数字
        if(shift<0) shift=0;
        ma.mulPow10(shift);

        l_int q,r;
        ma.divmod(mb,q,r);
        l_int twice=r;
        twice*=l_int(2);
        if(twice.compare(mb)>=0) q+=l_int(1);          // 四舍五入

        l_float res;
        res.mant_=q;
        res.expo_=expo_-o.expo_-shift;
        res.mant_.sign_=q.isZero() ? 0 : sga*sgb;
        if(res.mant_.isZero()) res.expo_=0;
        else res.normalize();
        return res;
    }

    l_float& operator/=(const l_float& o) {
        *this=div(o,60);
        return *this;
    }

    l_float operator-() const {
        l_float t=*this;
        t.mant_.sign_=-t.mant_.sign_;
        return t;
    }
    l_float operator+() const { return *this; }

    friend l_float operator+(l_float a,const l_float& b) { a+=b; return a; }
    friend l_float operator-(l_float a,const l_float& b) { a-=b; return a; }
    friend l_float operator*(l_float a,const l_float& b) { a*=b; return a; }
    friend l_float operator/(const l_float& a,const l_float& b) { return a.div(b,60); }

    // ---------------- 比较 ----------------
    int compare(const l_float& o) const {
        if(mant_.isZero()&&o.mant_.isZero()) return 0;
        if(mant_.sign_!=o.mant_.sign_) return mant_.sign_<o.mant_.sign_ ? -1 : 1;
        if(mant_.sign_==0) return 0;
        long long d1=mant_.digitCount()+expo_;
        long long d2=o.mant_.digitCount()+o.expo_;
        int s=mant_.sign_>0 ? 1 : -1;
        if(d1!=d2) return (d1<d2 ? -1 : 1)*s;
        long long e=expo_<o.expo_ ? expo_ : o.expo_;
        l_int a=mant_;
        l_int b=o.mant_;
        a.mulPow10(expo_-e);
        b.mulPow10(o.expo_-e);
        return a.compare(b);
    }

    friend bool operator==(const l_float& a,const l_float& b) { return a.compare(b)==0; }
    friend bool operator!=(const l_float& a,const l_float& b) { return a.compare(b)!=0; }
    friend bool operator<(const l_float& a,const l_float& b)  { return a.compare(b)<0; }
    friend bool operator>(const l_float& a,const l_float& b)  { return a.compare(b)>0; }
    friend bool operator<=(const l_float& a,const l_float& b) { return a.compare(b)<=0; }
    friend bool operator>=(const l_float& a,const l_float& b) { return a.compare(b)>=0; }

    // ---------------- 数学函数 ----------------
    l_float abs() const { l_float t=*this; if(t.mant_.isNeg()) t.mant_.sign_=1; return t; }

    bool hasFraction() const {
        if(expo_>=0||mant_.isZero()) return false;
        l_int t=mant_;
        t.divPow10Trunc(-expo_);
        t.mulPow10(-expo_);
        return !(t==mant_);
    }

    l_int toIntTrunc() const {
        if(expo_>=0) { l_int t=mant_; t.mulPow10(expo_); return t; }
        l_int t=mant_;
        t.divPow10Trunc(-expo_);
        return t;
    }
    l_int floor() const {
        l_int t=toIntTrunc();
        if(mant_.isNeg()&&hasFraction()) t-=l_int(1);
        return t;
    }
    l_int ceil() const {
        l_int t=toIntTrunc();
        if(!mant_.isNeg()&&hasFraction()) t+=l_int(1);
        return t;
    }
    l_int round() const {
        l_float half("0.5");
        if(mant_.isNeg()) return (*this-half).ceil();
        return (*this+half).floor();
    }

    l_float pow(long long e) const {
        bool neg=e<0;
        unsigned long long ue=neg ? (unsigned long long)(-(e+1))+1ULL : (unsigned long long)e;
        l_float base=*this;
        l_float r(l_int(1));
        while(ue>0ULL) {
            if(ue&1ULL) r*=base;
            ue>>=1;
            if(ue) base*=base;
        }
        if(neg) r=l_float(l_int(1)).div(r,60);
        return r;
    }

    // ---------------- cmath 适配用的小工具 ----------------
    // 直接设置尾数与指数（值 = mant * 10^expo），随后规范化
    void setParts(const l_int& mant,long long expo) {
        mant_=mant;
        expo_=expo;
        if(mant_.isZero()) expo_=0;
        else normalize();
    }
    // 十进制数量级：返回 d 使 |x| 落在 [10^(d-1),10^d)（零返回 0）
    long long magnitude() const { return mant_.isZero()? 0 : mant_.digitCount()+expo_; }
    // 四舍五入到 prec 位有效数字（原地）
    l_float& roundTo(int prec) {
        if(prec<1) prec=1;
        if(mant_.isZero()) { expo_=0; return *this; }
        long long d=mant_.digitCount();
        long long k=d-(long long)prec;
        if(k<=0) return *this;
        l_int p10=l_int(10).pow(k);
        l_int q,r;
        mant_.divmod(p10,q,r);
        l_int twice=r.abs();
        twice*=l_int(2);
        if(twice.compare(p10)>=0) {
            if(q.isNeg()) q-=l_int(1);
            else q+=l_int(1);
        }
        mant_=q;
        expo_+=k;
        if(mant_.isZero()) expo_=0;
        else normalize();
        return *this;
    }

    // ---------------- 转换 ----------------
    double toDouble() const { return (double)mant_.toLongDouble()*std::pow(10.0,(double)expo_); }
    long double toLongDouble() const { return mant_.toLongDouble()*std::pow(10.0L,(long double)expo_); }
    explicit operator double() const { return toDouble(); }
    explicit operator bool() const { return !mant_.isZero(); }

    // ---------------- 文件存取 ----------------
    bool save(const char* file,const char* name,BigType t) const {
        if(t!=T_LFLOAT) {
            bigtype_detail::setError("l_float.save: type mismatch (need T_LFLOAT)");
            return false;
        }
        return bigtype_detail::saveRecord(file,name,(int)T_LFLOAT,toSciString());
    }
    static bool load(const char* file,const char* name,l_float& out) {
        int t=0;
        std::string v;
        if(!bigtype_detail::findRecord(file,name,t,v)) return false;
        return out.fromString(v);
    }

private:
    l_int     mant_;
    long long expo_;
    mutable std::string cache_;                       // c_str() 用，惰性填充

    void normalize() {
        if(mant_.isZero()) { expo_=0; return; }
        while(!mant_.mag_.empty()&&mant_.mag_[0]==0u) {
            mant_.mag_.erase(mant_.mag_.begin());
            expo_+=bigtype_detail::BASE_DIGITS;
        }
        while(!mant_.mag_.empty()&&(mant_.mag_[0]%10u)==0u) {
            bigtype_detail::divSmallMag(mant_.mag_,10u);
            expo_+=1;
        }
        if(mant_.mag_.empty()) { mant_.sign_=0; expo_=0; }
    }
};

// ---------------------------------------------------------------- 任意进制整数
// l_base<B>：固定 B 进制（2..36）的整数，内部用 l_int 存值，输出按自己的进制。
//     l_base<2>  -> 0b1010      l_base<8>  -> 0o777
//     l_base<16> -> 0xff        l_base<36> -> 0..9a..z（不加前缀）
// 运算与 l_int 一致：+ - * / %、位运算、比较、自增自减、pow/gcd 等，结果仍是本类型。
// 与 int / long long 直接混算；与 l_int 互转用 toLInt() 和 l_base(l_int)。
template<int B>
class l_base {
    static_assert(B>=2&&B<=36,"l_base: base must be between 2 and 36");
public:
    enum { radix = B };

    l_base() : v_(0) {}
    l_base(const l_int& v) : v_(v) {}
    template<typename T, typename std::enable_if<std::is_integral<T>::value,int>::type = 0>
    l_base(T v) : v_(v) {}
    l_base(const char* s) : v_(0) { if(!v_.fromRadix(s,B)) v_.del(); }
    l_base(const std::string& s) : v_(0) { if(!v_.fromRadix(s,B)) v_.del(); }
    template<int C>
    l_base(const l_base<C>& o) : v_(o.toLInt()) {}

    // ---------------- 值 ----------------
    const l_int& value() const { return v_; }
    l_int& value() { return v_; }
    l_int toLInt() const { return v_; }
    explicit operator l_int() const { return v_; }

    bool isZero() const { return v_.isZero(); }
    bool isNeg() const { return v_.isNeg(); }
    bool isEven() const { return v_.isEven(); }
    int  sgn() const { return v_.sgn(); }
    long long digitCount() const { return v_.digitCount(); }

    // ---------------- 解析 / 输出 ----------------
    bool parse(const char* s) { return s? v_.fromRadix(s,B) : false; }
    bool parse(const std::string& s) { return v_.fromRadix(s,B); }
    bool fromString(const char* s) { return parse(s); }
    bool fromString(const std::string& s) { return parse(s); }

    // 本类型进制输出（带前缀；upper 控制 10 以上字母大小写）
    std::string toString(bool upper=false) const { return v_.toRadix(B,upper); }
    std::string str() const { return toString(); }
    std::string to_string() const { return toString(); }
    std::string digits(bool upper=false) const { return v_.digitsRadix(B,upper); }
    // 临时换别的进制输出（不改自身）
    std::string toStringIn(int base,bool upper=false) const { return v_.toRadix(base,upper); }
    std::string digitsIn(int base,bool upper=false) const { return v_.digitsRadix(base,upper); }
    // 十进制文本
    std::string toDecimal() const { return v_.toString(); }
    const char* c_str() const { cache_=toString(); return cache_.c_str(); }

    // ---------------- 内存 ----------------
    void del() { v_.del(); }
    void clear() { v_.del(); }
    void reserve(size_t n) { v_.reserve(n); }

    // ---------------- 算术 ----------------
    l_base& operator+=(const l_base& o) { v_+=o.v_; return *this; }
    l_base& operator-=(const l_base& o) { v_-=o.v_; return *this; }
    l_base& operator*=(const l_base& o) { v_*=o.v_; return *this; }
    l_base& operator/=(const l_base& o) { v_/=o.v_; return *this; }
    l_base& operator%=(const l_base& o) { v_%=o.v_; return *this; }
    l_base& operator&=(const l_base& o) { v_&=o.v_; return *this; }
    l_base& operator|=(const l_base& o) { v_|=o.v_; return *this; }
    l_base& operator^=(const l_base& o) { v_^=o.v_; return *this; }
    l_base& operator<<=(long long n) { v_<<=n; return *this; }
    l_base& operator>>=(long long n) { v_>>=n; return *this; }

    l_base operator-() const { return l_base(-v_); }
    l_base operator+() const { return *this; }
    l_base operator~() const { return l_base(~v_); }

    l_base& operator++() { v_+=l_int(1); return *this; }
    l_base& operator--() { v_-=l_int(1); return *this; }
    l_base operator++(int) { l_base t=*this; v_+=l_int(1); return t; }
    l_base operator--(int) { l_base t=*this; v_-=l_int(1); return t; }

    friend l_base operator+(l_base a,const l_base& b) { a+=b; return a; }
    friend l_base operator-(l_base a,const l_base& b) { a-=b; return a; }
    friend l_base operator*(l_base a,const l_base& b) { a*=b; return a; }
    friend l_base operator/(const l_base& a,const l_base& b) {
        l_base q,r;
        a.v_.divmod(b.v_,q.v_,r.v_);
        return q;
    }
    friend l_base operator%(const l_base& a,const l_base& b) {
        l_base q,r;
        a.v_.divmod(b.v_,q.v_,r.v_);
        return r;
    }
    friend l_base operator&(const l_base& a,const l_base& b) { return l_base(a.v_ & b.v_); }
    friend l_base operator|(const l_base& a,const l_base& b) { return l_base(a.v_ | b.v_); }
    friend l_base operator^(const l_base& a,const l_base& b) { return l_base(a.v_ ^ b.v_); }
    friend l_base operator<<(l_base a,long long n) { a.v_<<=n; return a; }
    friend l_base operator>>(l_base a,long long n) { a.v_>>=n; return a; }

    l_base abs() const { return l_base(v_.abs()); }
    l_base pow(long long e) const { return l_base(v_.pow(e)); }
    l_base gcd(const l_base& o) const { return l_base(v_.gcd(o.v_)); }

    // ---------------- 比较 ----------------
    friend bool operator==(const l_base& a,const l_base& b) { return a.v_==b.v_; }
    friend bool operator!=(const l_base& a,const l_base& b) { return a.v_!=b.v_; }
    friend bool operator<(const l_base& a,const l_base& b) { return a.v_<b.v_; }
    friend bool operator>(const l_base& a,const l_base& b) { return a.v_>b.v_; }
    friend bool operator<=(const l_base& a,const l_base& b) { return a.v_<=b.v_; }
    friend bool operator>=(const l_base& a,const l_base& b) { return a.v_>=b.v_; }

    // ---------------- 转换 ----------------
    long long toLongLong() const { return v_.toLongLong(); }
    int toInt() const { return v_.toInt(); }
    double toDouble() const { return v_.toDouble(); }
    long double toLongDouble() const { return v_.toLongDouble(); }

    // ---------------- 文件存取（以十进制存放，读回仍是本类型） ----------------
    bool save(const char* file,const char* name,BigType t) const { return v_.save(file,name,t); }
    static bool load(const char* file,const char* name,l_base& out) {
        int t=0;
        std::string s;
        if(!bigtype_detail::findRecord(file,name,t,s)) return false;
        if(t!=(int)T_LINT) {
            bigtype_detail::setError("l_base.load: type mismatch (need T_LINT)");
            return false;
        }
        return out.v_.fromString(s);
    }

private:
    l_int v_;
    mutable std::string cache_;
};

typedef l_base<2>  l_bit;
typedef l_base<8>  l_oct;
typedef l_base<10> l_dec;
typedef l_base<16> l_hex;
typedef l_base<36> l_b36;

// ---- 不同进制类型混算：结果取左操作数的进制（hex + bit -> hex） ----
template<int A,int C>
inline l_base<A> operator+(const l_base<A>& x,const l_base<C>& y) { return l_base<A>(x.toLInt()+y.toLInt()); }
template<int A,int C>
inline l_base<A> operator-(const l_base<A>& x,const l_base<C>& y) { return l_base<A>(x.toLInt()-y.toLInt()); }
template<int A,int C>
inline l_base<A> operator*(const l_base<A>& x,const l_base<C>& y) { return l_base<A>(x.toLInt()*y.toLInt()); }
template<int A,int C>
inline l_base<A> operator/(const l_base<A>& x,const l_base<C>& y) {
    l_base<A> q,r;
    x.toLInt().divmod(y.toLInt(),q.value(),r.value());
    return q;
}
template<int A,int C>
inline l_base<A> operator%(const l_base<A>& x,const l_base<C>& y) {
    l_base<A> q,r;
    x.toLInt().divmod(y.toLInt(),q.value(),r.value());
    return r;
}
template<int A,int C>
inline l_base<A> operator&(const l_base<A>& x,const l_base<C>& y) { return l_base<A>(x.toLInt()&y.toLInt()); }
template<int A,int C>
inline l_base<A> operator|(const l_base<A>& x,const l_base<C>& y) { return l_base<A>(x.toLInt()|y.toLInt()); }
template<int A,int C>
inline l_base<A> operator^(const l_base<A>& x,const l_base<C>& y) { return l_base<A>(x.toLInt()^y.toLInt()); }

template<int A,int C>
inline bool operator==(const l_base<A>& x,const l_base<C>& y) { return x.toLInt()==y.toLInt(); }
template<int A,int C>
inline bool operator!=(const l_base<A>& x,const l_base<C>& y) { return x.toLInt()!=y.toLInt(); }
template<int A,int C>
inline bool operator<(const l_base<A>& x,const l_base<C>& y) { return x.toLInt()<y.toLInt(); }
template<int A,int C>
inline bool operator>(const l_base<A>& x,const l_base<C>& y) { return x.toLInt()>y.toLInt(); }
template<int A,int C>
inline bool operator<=(const l_base<A>& x,const l_base<C>& y) { return x.toLInt()<=y.toLInt(); }
template<int A,int C>
inline bool operator>=(const l_base<A>& x,const l_base<C>& y) { return x.toLInt()>=y.toLInt(); }

#ifndef BIGTYPE_NO_SHORT_ALIAS
typedef l_bit  bit;      // 0b1010
typedef l_oct  oct;      // 0o777
typedef l_dec  dec;      // 不用前缀
typedef l_hex  hex;      // 0xff
#endif


// ============================================================================
//  <cmath> 适配层：常量 + 函数（l_int / l_float 版）
//  · 每个函数的最后一个 int 参数是"有效数字位数"，可省略（默认 BIGTYPE_MATH_PREC）
//  · 内部一律按十进制任意精度计算，最后四舍五入到指定位数
//  · 与 <cmath> 的同名函数并存（参数类型不同，互不冲突）
//  · isnan/isinf/isfinite/signbit 在 C 里是宏，故用 bigtype_* 前缀
// ============================================================================

#ifndef BIGTYPE_MATH_PREC
#define BIGTYPE_MATH_PREC 50            // 默认有效数字位数，可在包含前 #define 覆盖
#endif

namespace bigmath_detail {

// ---------------- 常量文本（100 位小数） ----------------
inline const char* btPiText() {
    return "3.14159265358979323846264338327950288419716939937510"
           "58209749445923078164062862089986280348253421170679";
}
inline const char* btEText() {
    return "2.71828182845904523536028747135266249775724709369995"
           "95749669676277240766303535475945713821785251664274";
}
inline const char* btLn2Text() {
    return "0.69314718055994530941723212145817656807550013436025"
           "52541206800094933936219696947156058633269964186875";
}
inline const char* btLn10Text() {
    return "2.30258509299404568401799145468436420760110148862877"
           "29760333279009675726096773524802359972050895982983";
}
inline const char* btEulerText() {
    return "0.57721566490153286060651209008240243104215933593992"
           "35988057672348848677267776646709369470632917467495";
}
inline const char* btSqrt10Text() {
    return "3.16227766016837933199889354443271853371955513932521"
           "68268575048527925944386392382213442481083793002951";
}
inline const char* btSqrt2Text() {
    return "1.41421356237309504880168872420969807856967187537694"
           "80731766797379907324784621070388503875343276415727";
}

// ---------------- 小工具 ----------------
inline l_float btR(const l_float& x,int p) {
    l_float t=x;
    t.roundTo(p);
    return t;
}
inline l_float btMul(const l_float& a,const l_float& b,int p) {
    l_float t=a*b;
    t.roundTo(p);
    return t;
}
inline bool btTiny(const l_float& x,int p) {
    return x.isZero()||x.magnitude()<=-p;
}
inline l_float btPow10(long long e) {
    std::string s="1e"+std::to_string(e);
    return l_float(s.c_str());
}
inline l_float btPow2(long long n,int p) {
    if(n>=0) return l_float(l_int(2).pow(n));
    l_float d(l_int(2).pow(-n));
    return l_float(1).div(d,p);
}
inline l_int btFact(long long n) {
    l_int r(1);
    for(long long i=2;i<=n;++i) r*=l_int(i);
    return r;
}
inline l_float btSqrt2v(int p) {
    l_float v(btSqrt2Text());
    v.roundTo(p);
    return v;
}

// ---------------- π（Machin：π/4 = 4·atan(1/5) - atan(1/239)） ----------------
inline l_float btAtanInv(long long n,int p) {
    l_float x=l_float(1).div(l_float(n),p);
    l_float x2=btMul(x,x,p);
    l_float term=x,sum=x;
    long long k=1;
    while(k<4000000) {
        term=btMul(term,x2,p);
        l_float c=term.div(l_float(2*k+1),p);
        if(k&1LL) sum-=c;
        else sum+=c;
        if(btTiny(term,p+5)) break;
        ++k;
    }
    return sum;
}
inline l_float btPiCalc(int prec) {
    int p=prec+15;
    l_float a=btAtanInv(5,p);
    l_float b=btAtanInv(239,p);
    l_float r=btMul(a,l_float(16),p)-btMul(b,l_float(4),p);
    r.roundTo(prec);
    return r;
}
inline l_float btPiFor(int prec) {
    if(prec<=100) {
        l_float v(btPiText());
        v.roundTo(prec);
        return v;
    }
    return btPiCalc(prec);
}

// ---------------- sqrt / cbrt ----------------
inline l_float btSqrtCalc(const l_float& x,int prec) {
    if(x.isZero()) return l_float();
    if(x.isNeg()) {
        bigtype_detail::setError("bigtype sqrt: negative argument");
        return l_float();
    }
    int p=prec+15;
    long long E=x.magnitude()-1;
    if(E&1LL) --E;
    l_float t=x.div(btPow10(E),p);
    l_float y;
    double d=t.toDouble();
    if(d>0.0&&d<1e300) {
        char buf[64];
        BIGTYPE_SNPRINTF(buf,sizeof(buf),"%.17g",std::sqrt(d));
        y=l_float(buf);
    } else y=l_float("5");
    for(int i=0;i<400;++i) {
        l_float ny=(y+t.div(y,p)).div(l_float(2),p);
        if(ny.compare(y)==0) { y=ny; break; }
        y=ny;
    }
    l_float r=btMul(y,btPow10(E/2),p);
    r.roundTo(prec);
    return r;
}

inline l_float btCbrtCalc(const l_float& x,int prec) {
    if(x.isZero()) return l_float();
    bool neg=x.isNeg();
    l_float a=x.abs();
    int p=prec+15;
    long long E=a.magnitude()-1;
    while(E%3!=0) --E;
    l_float t=a.div(btPow10(E),p);
    l_float y;
    double d=t.toDouble();
    if(d>0.0&&d<1e300) {
        char buf[64];
        BIGTYPE_SNPRINTF(buf,sizeof(buf),"%.17g",std::cbrt(d));
        y=l_float(buf);
    } else y=l_float("10");
    for(int i=0;i<400;++i) {
        l_float y2=btMul(y,y,p);
        l_float ny=(btMul(y,l_float(2),p)+t.div(y2,p)).div(l_float(3),p);
        if(ny.compare(y)==0) { y=ny; break; }
        y=ny;
    }
    l_float r=btMul(y,btPow10(E/3),p);
    r.roundTo(prec);
    if(neg) r=-r;
    return r;
}

// ---------------- 指数 / 对数 ----------------
// ln2 = 2·atanh(1/3)，ln10 = 3·ln2 + 2·atanh(1/9)：超过 100 位时自算，避免被常量精度卡住
inline l_float btLn2ExactCalc(int p) {
    l_float x=l_float(1).div(l_float(3),p);
    l_float x2=btMul(x,x,p);
    l_float term=x,sum=x;
    long long k=1;
    while(k<4000000) {
        term=btMul(term,x2,p);
        sum+=term.div(l_float(2*k+1),p);
        if(btTiny(term,p+5)) break;
        ++k;
    }
    return btMul(sum,l_float(2),p);
}
inline l_float btLn10ExactCalc(int p) {
    l_float a=btLn2ExactCalc(p);
    l_float x=l_float(1).div(l_float(9),p);
    l_float x2=btMul(x,x,p);
    l_float term=x,sum=x;
    long long k=1;
    while(k<4000000) {
        term=btMul(term,x2,p);
        sum+=term.div(l_float(2*k+1),p);
        if(btTiny(term,p+5)) break;
        ++k;
    }
    l_float b=btMul(sum,l_float(2),p);
    return btMul(a,l_float(3),p)+b;
}
inline l_float btLn2v(int p) {
    if(p<=100) {
        l_float v(btLn2Text());
        v.roundTo(p);
        return v;
    }
    return btLn2ExactCalc(p);
}
inline l_float btLn10v(int p) {
    if(p<=100) {
        l_float v(btLn10Text());
        v.roundTo(p);
        return v;
    }
    return btLn10ExactCalc(p);
}

inline l_float btExpCalc(const l_float& x,int prec) {
    if(x.isZero()) return l_float(1);
    if(x.magnitude()>6) {
        bigtype_detail::setError("bigtype exp: argument too large");
        return l_float();
    }
    int p=prec+15;
    l_float ln2v=btLn2v(p);
    l_int n=x.div(ln2v,p).round();
    if(n.abs()>l_int(100000)) {
        bigtype_detail::setError("bigtype exp: argument too large");
        return l_float();
    }
    l_float r=x-l_float(n)*ln2v;
    r.roundTo(p);
    l_float sum(1),term(1);
    long long k=1;
    while(k<4000000) {
        term=btMul(term,r,p);
        term=term.div(l_float(k),p);
        sum+=term;
        if(btTiny(term,p+5)) break;
        ++k;
    }
    sum.roundTo(p);
    l_float res=sum*btPow2(n.toLongLong(),p);
    res.roundTo(prec);
    return res;
}

inline l_float btLnCalc(const l_float& x,int prec) {
    if(x.isZero()||x.isNeg()) {
        bigtype_detail::setError("bigtype log: argument must be positive");
        return l_float();
    }
    if(x==l_float(1)) return l_float();
    int p=prec+15;
    long long E=x.magnitude()-1;
    l_float m=x.div(btPow10(E),p);
    l_float sq10 = (p<=100)? l_float(btSqrt10Text()) : btSqrtCalc(l_float(10),p);
    if(!(m<sq10)) {
        m=m.div(l_float(10),p);
        E+=1;
    }
    // ln m = 2·atanh((m-1)/(m+1))
    l_float z=(m-l_float(1)).div(m+l_float(1),p);
    l_float z2=btMul(z,z,p);
    l_float term=z,sum=z;
    long long k=1;
    while(k<4000000) {
        term=btMul(term,z2,p);
        l_float c=term.div(l_float(2*k+1),p);
        sum+=c;
        if(btTiny(term,p+5)) break;
        ++k;
    }
    l_float lnm=btMul(sum,l_float(2),p);
    l_float res=lnm+btMul(l_float(E),btLn10v(p),p);
    res.roundTo(prec);
    return res;
}

// ---------------- 三角 ----------------
inline l_float btSinCalc(const l_float& x,int prec) {
    if(x.isZero()) return l_float();
    int p=prec+15;
    l_float twopi=btMul(btPiFor(p),l_float(2),p);
    l_int n=x.div(twopi,p).round();
    l_float r=x-l_float(n)*twopi;
    r.roundTo(p);
    l_float r2=btMul(r,r,p);
    l_float term=r,sum=r;
    long long k=1;
    while(k<4000000) {
        term=btMul(term,r2,p);
        term=term.div(l_float((2*k)*(2*k+1)),p);
        if(k&1LL) sum-=term;
        else sum+=term;
        if(btTiny(term,p+5)) break;
        ++k;
    }
    sum.roundTo(prec);
    return sum;
}

inline l_float btCosCalc(const l_float& x,int prec) {
    int p=prec+15;
    l_float twopi=btMul(btPiFor(p),l_float(2),p);
    l_int n=x.div(twopi,p).round();
    l_float r=x-l_float(n)*twopi;
    r.roundTo(p);
    l_float r2=btMul(r,r,p);
    l_float term(1),sum(1);
    long long k=1;
    while(k<4000000) {
        term=btMul(term,r2,p);
        term=term.div(l_float((2*k-1)*(2*k)),p);
        if(k&1LL) sum-=term;
        else sum+=term;
        if(btTiny(term,p+5)) break;
        ++k;
    }
    sum.roundTo(prec);
    return sum;
}

inline l_float btAtanCalc(const l_float& x,int prec) {
    if(x.isZero()) return l_float();
    int p=prec+15;
    bool neg=x.isNeg();
    l_float a=x.abs();
    bool invert=false;
    if(a>l_float(1)) {
        a=l_float(1).div(a,p);
        invert=true;
    }
    int doubling=0;
    while(!(a<l_float("0.001"))&&doubling<80) {
        l_float s=btSqrtCalc(l_float(1)+btMul(a,a,p),p);
        a=a.div(l_float(1)+s,p);
        ++doubling;
    }
    l_float a2=btMul(a,a,p);
    l_float term=a,sum=a;
    long long k=1;
    while(k<4000000) {
        term=btMul(term,a2,p);
        l_float c=term.div(l_float(2*k+1),p);
        if(k&1LL) sum-=c;
        else sum+=c;
        if(btTiny(term,p+5)) break;
        ++k;
    }
    if(doubling>0) sum=btMul(sum,l_float(l_int(2).pow(doubling)),p);
    if(invert) sum=btMul(btPiFor(p),l_float("0.5"),p)-sum;
    if(neg) sum=-sum;
    sum.roundTo(prec);
    return sum;
}

inline l_float btAsinCalc(const l_float& x,int prec) {
    int p=prec+15;
    if(x.abs()>l_float(1)) {
        bigtype_detail::setError("bigtype asin: argument out of [-1,1]");
        return l_float();
    }
    if(x.abs()==l_float(1)) {
        l_float hp=btMul(btPiFor(p),l_float("0.5"),p);
        hp.roundTo(prec);
        return x.isNeg()? -hp : hp;
    }
    l_float t=l_float(1)-btMul(x,x,p);
    l_float s=btSqrtCalc(t,p);
    l_float r=btAtanCalc(x.div(s,p),prec+5);
    r.roundTo(prec);
    return r;
}

inline l_float btAtan2Calc(const l_float& y,const l_float& x,int prec) {
    int p=prec+10;
    if(x.isZero()) {
        if(y.isZero()) return l_float();
        l_float hp=btMul(btPiFor(p),l_float("0.5"),p);
        hp.roundTo(prec);
        return y.isNeg()? -hp : hp;
    }
    l_float a=btAtanCalc(y.div(x,p),p);
    if(x.isNeg()) {
        l_float pi=btPiFor(p);
        a = y.isNeg() ? (a-pi) : (a+pi);
    }
    a.roundTo(prec);
    return a;
}

// ---------------- Γ 的 Lanczos 近似（double，约 15 位） ----------------
inline double btLanczos(double z) {
    static const double c[9]={
        0.99999999999980993,676.5203681218851,-1259.1392167224028,
        771.32342877765313,-176.61502916214059,12.507343278686905,
        -0.13857109526572012,9.9843695780195716e-6,1.5056327351493116e-7};
    z-=1.0;
    double r=c[0];
    for(int i=1;i<9;++i) r+=c[i]/(z+i);
    double t=z+7.5;
    return std::sqrt(2.0*3.14159265358979323846)*std::pow(t,z+0.5)*std::exp(-t)*r;
}

} // namespace bigmath_detail

// ============================================================================
//  常量
// ============================================================================
inline l_float bigtype_pi(int prec=BIGTYPE_MATH_PREC) { return bigmath_detail::btPiFor(prec); }
inline l_float bigtype_e(int prec=BIGTYPE_MATH_PREC) {
    if(prec<=100) {
        l_float v(bigmath_detail::btEText());
        v.roundTo(prec);
        return v;
    }
    return bigmath_detail::btExpCalc(l_float(1),prec);
}
inline l_float bigtype_ln2(int prec=BIGTYPE_MATH_PREC) { return bigmath_detail::btLn2v(prec); }
inline l_float bigtype_ln10(int prec=BIGTYPE_MATH_PREC) { return bigmath_detail::btLn10v(prec); }
inline l_float bigtype_euler(int prec=BIGTYPE_MATH_PREC) {
    l_float v(bigmath_detail::btEulerText());
    v.roundTo(prec);
    return v;
}
inline l_float bigtype_sqrt2(int prec=BIGTYPE_MATH_PREC) {
    if(prec<=100) {
        l_float v(bigmath_detail::btSqrt2Text());
        v.roundTo(prec);
        return v;
    }
    return bigmath_detail::btSqrtCalc(l_float(2),prec);
}
inline l_float bigtype_sqrt1_2(int prec=BIGTYPE_MATH_PREC) {
    l_float s = (prec+10<=100)? bigmath_detail::btSqrt2v(prec+10)
                              : bigmath_detail::btSqrtCalc(l_float(2),prec+10);
    return bigmath_detail::btMul(s,l_float("0.5"),prec);
}
inline l_float bigtype_log2e(int prec=BIGTYPE_MATH_PREC) {
    return l_float(1).div(bigmath_detail::btLn2v(prec+10),prec);
}
inline l_float bigtype_log10e(int prec=BIGTYPE_MATH_PREC) {
    return l_float(1).div(bigmath_detail::btLn10v(prec+10),prec);
}
inline l_float bigtype_pi_2(int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btMul(bigmath_detail::btPiFor(prec+10),l_float("0.5"),prec);
}
inline l_float bigtype_pi_4(int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btMul(bigmath_detail::btPiFor(prec+10),l_float("0.25"),prec);
}
inline l_float bigtype_1_pi(int prec=BIGTYPE_MATH_PREC) {
    return l_float(1).div(bigmath_detail::btPiFor(prec+10),prec);
}
inline l_float bigtype_2_pi(int prec=BIGTYPE_MATH_PREC) {
    return l_float(2).div(bigmath_detail::btPiFor(prec+10),prec);
}
inline l_float bigtype_2_sqrtpi(int prec=BIGTYPE_MATH_PREC) {
    l_float s=bigmath_detail::btSqrtCalc(bigmath_detail::btPiFor(prec+10),prec+10);
    return l_float(2).div(s,prec);
}

// ============================================================================
//  l_float 版函数
// ============================================================================
inline l_float sqrt(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btSqrtCalc(x,prec);
}
inline l_float cbrt(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btCbrtCalc(x,prec);
}
inline l_float exp(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btExpCalc(x,prec);
}
inline l_float exp2(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float t=bigmath_detail::btMul(x,bigmath_detail::btLn2v(prec+15),prec+15);
    return bigmath_detail::btExpCalc(t,prec);
}
inline l_float expm1(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float e=bigmath_detail::btExpCalc(x,prec+10);
    l_float r=e-l_float(1);
    r.roundTo(prec);
    return r;
}
inline l_float log(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btLnCalc(x,prec);
}
inline l_float log2(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float l=bigmath_detail::btLnCalc(x,prec+10);
    return l.div(bigmath_detail::btLn2v(prec+10),prec);
}
inline l_float log10(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float l=bigmath_detail::btLnCalc(x,prec+10);
    return l.div(bigmath_detail::btLn10v(prec+10),prec);
}
inline l_float log1p(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float t=x+l_float(1);
    return bigmath_detail::btLnCalc(t,prec);
}
inline l_float sin(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btSinCalc(x,prec);
}
inline l_float cos(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btCosCalc(x,prec);
}
inline l_float tan(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float s=bigmath_detail::btSinCalc(x,prec+10);
    l_float c=bigmath_detail::btCosCalc(x,prec+10);
    if(c.isZero()) {
        bigtype_detail::setError("bigtype tan: singularity");
        return l_float();
    }
    return s.div(c,prec);
}
inline l_float asin(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btAsinCalc(x,prec);
}
inline l_float acos(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float a=bigmath_detail::btAsinCalc(x,prec+10);
    l_float hp=bigmath_detail::btMul(bigmath_detail::btPiFor(prec+10),l_float("0.5"),prec+10);
    l_float r=hp-a;
    r.roundTo(prec);
    return r;
}
inline l_float atan(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btAtanCalc(x,prec);
}
inline l_float atan2(const l_float& y,const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btAtan2Calc(y,x,prec);
}
inline l_float sinh(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float e=bigmath_detail::btExpCalc(x,prec+10);
    l_float ei=l_float(1).div(e,prec+10);
    return (e-ei).div(l_float(2),prec);
}
inline l_float cosh(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float e=bigmath_detail::btExpCalc(x,prec+10);
    l_float ei=l_float(1).div(e,prec+10);
    return (e+ei).div(l_float(2),prec);
}
inline l_float tanh(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float e=bigmath_detail::btExpCalc(x,prec+10);
    l_float ei=l_float(1).div(e,prec+10);
    return (e-ei).div(e+ei,prec);
}
inline l_float asinh(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    bool neg=x.isNeg();
    l_float a=x.abs();
    l_float t=bigmath_detail::btSqrtCalc(bigmath_detail::btMul(a,a,prec+10)+l_float(1),prec+10)+a;
    l_float r=bigmath_detail::btLnCalc(t,prec);
    return neg? -r : r;
}
inline l_float acosh(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    if(x<l_float(1)) {
        bigtype_detail::setError("bigtype acosh: argument must be >= 1");
        return l_float();
    }
    l_float t=bigmath_detail::btSqrtCalc(bigmath_detail::btMul(x,x,prec+10)-l_float(1),prec+10)+x;
    return bigmath_detail::btLnCalc(t,prec);
}
inline l_float atanh(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    if(!(x.abs()<l_float(1))) {
        bigtype_detail::setError("bigtype atanh: argument must be in (-1,1)");
        return l_float();
    }
    l_float num=l_float(1)+x;
    l_float den=l_float(1)-x;
    l_float l=bigmath_detail::btLnCalc(num.div(den,prec+10),prec+10);
    return bigmath_detail::btMul(l,l_float("0.5"),prec);
}
inline l_float hypot(const l_float& x,const l_float& y,int prec=BIGTYPE_MATH_PREC) {
    l_float x2=bigmath_detail::btMul(x,x,prec+10);
    l_float y2=bigmath_detail::btMul(y,y,prec+10);
    return bigmath_detail::btSqrtCalc(x2+y2,prec);
}
inline l_float fabs(const l_float& x) { return x.abs(); }
inline l_float abs(const l_float& x) { return x.abs(); }
inline l_int floor(const l_float& x) { return x.floor(); }
inline l_int ceil(const l_float& x) { return x.ceil(); }
inline l_int round(const l_float& x) { return x.round(); }
inline l_int trunc(const l_float& x) { return x.toIntTrunc(); }

// fmod：按指数对齐后用整数取余，精确
inline l_float fmod(const l_float& x,const l_float& y,int prec=BIGTYPE_MATH_PREC) {
    if(y.isZero()) {
        bigtype_detail::setError("bigtype fmod: division by zero");
        return l_float();
    }
    long long e=x.exponent()<y.exponent()? x.exponent() : y.exponent();
    l_int X=x.mantissa();
    if(x.exponent()>e) X.mulPow10(x.exponent()-e);
    l_int Y=y.mantissa();
    if(y.exponent()>e) Y.mulPow10(y.exponent()-e);
    l_int q,r;
    X.divmod(Y,q,r);
    l_float res;
    res.setParts(r,e);
    res.roundTo(prec);
    return res;
}
inline l_float remainder(const l_float& x,const l_float& y,int prec=BIGTYPE_MATH_PREC) {
    l_float r=fmod(x,y,prec+10);
    l_float ay=y.abs();
    l_float half=ay.div(l_float(2),prec+10);
    if(r.abs()>half) r = r.isNeg()? (r+ay) : (r-ay);
    r.roundTo(prec);
    return r;
}
inline l_float modf(const l_float& x,l_float& ipart) {
    l_int i=x.toIntTrunc();
    ipart=l_float(i);
    l_float frac=x-ipart;
    frac.roundTo(BIGTYPE_MATH_PREC);
    return frac;
}
inline l_float ldexp(const l_float& x,int n,int prec=BIGTYPE_MATH_PREC) {
    l_float r=x*bigmath_detail::btPow2(n,prec+10);
    r.roundTo(prec);
    return r;
}
inline l_float scalbn(const l_float& x,int n,int prec=BIGTYPE_MATH_PREC) {
    return ldexp(x,n,prec);
}
inline l_float frexp(const l_float& x,int& e,int prec=BIGTYPE_MATH_PREC) {
    if(x.isZero()) { e=0; return l_float(); }
    l_float a=x.abs();
    long long m=a.magnitude();
    int guess=(int)(((double)m-1.0)*3.321928094887362)+1;
    l_float r=a.div(bigmath_detail::btPow2(guess,prec+10),prec+10);
    int guard=0;
    while(!(r<l_float(2))&&guard<400) { r=r.div(l_float(2),prec+10); ++guess; ++guard; }
    while(r<l_float(1)&&guard<800) { r=r*l_float(2); --guess; ++guard; }
    if(!(r<l_float(1))) {              // 收尾到 [0.5,1)
        r=r.div(l_float(2),prec+10);
        ++guess;
    }
    r.roundTo(prec);
    e=guess;
    return x.isNeg()? -r : r;
}
inline l_float copysign(const l_float& mag,const l_float& sgn) {
    l_float r=mag.abs();
    if(sgn.isNeg()) r=-r;
    return r;
}
inline l_float fdim(const l_float& x,const l_float& y) { return x>y? (x-y) : l_float(); }
inline l_float fmax(const l_float& x,const l_float& y) { return y>x? y : x; }
inline l_float fmin(const l_float& x,const l_float& y) { return y<x? y : x; }

// 幂
inline l_float pow(const l_float& base,const l_float& e,int prec=BIGTYPE_MATH_PREC) {
    if(e.isZero()) return l_float(1);
    if(base.isZero()) {
        if(e.isNeg()) {
            bigtype_detail::setError("bigtype pow: zero base with negative exponent");
        }
        return l_float();
    }
    if(!base.hasFraction()&&!e.hasFraction()) {
        l_int ei=e.toIntTrunc();
        long long n=ei.toLongLong();
        if(l_int(n)==ei) {
            l_float r=base.pow(n);
            r.roundTo(prec);
            return r;
        }
    }
    if(base.isNeg()) {
        bigtype_detail::setError("bigtype pow: negative base with fractional exponent");
        return l_float();
    }
    l_float l=bigmath_detail::btLnCalc(base,prec+15);
    l_float t=bigmath_detail::btMul(l,e,prec+15);
    return bigmath_detail::btExpCalc(t,prec);
}
inline l_float pow(const l_float& base,long long e,int prec=BIGTYPE_MATH_PREC) {
    l_float r=base.pow(e);
    r.roundTo(prec);
    return r;
}

// 分类（用 bigtype_ 前缀，避免与 <cmath> 的宏/函数同名）
inline bool bigtype_isfinite(const l_float&) { return true; }
inline bool bigtype_isinf(const l_float&) { return false; }
inline bool bigtype_isnan(const l_float&) { return false; }
inline bool bigtype_signbit(const l_float& x) { return x.isNeg(); }
inline bool bigtype_iszero(const l_float& x) { return x.isZero(); }
inline int bigtype_fpclassify(const l_float& x) {
    if(x.isZero()) return 2;                                  // FP_ZERO
    l_float a=x.abs();
    if(a<l_float("1e-307")||a>l_float("1e308")) return 3;     // FP_SUBNORMAL
    return 4;                                                  // FP_NORMAL
}

// erf / erfc
inline l_float erf(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    int p=prec+15;
    bool neg=x.isNeg();
    l_float a=x.abs();
    if(a.magnitude()>6) {
        l_float r(1);
        return neg? -r : r;
    }
    l_float x2=bigmath_detail::btMul(a,a,p);
    l_float term=a,sum=a;
    long long n=0;
    while(n<400000) {
        term=bigmath_detail::btMul(term,x2,p);
        term=bigmath_detail::btMul(term,l_float(2*n+1),p);
        term=term.div(l_float((n+1)*(2*n+3)),p);
        term=-term;
        sum+=term;
        ++n;
        if(bigmath_detail::btTiny(term,p+5)) break;
    }
    l_float c=l_float(2).div(bigmath_detail::btSqrtCalc(bigmath_detail::btPiFor(p),p),p);
    l_float r=bigmath_detail::btMul(sum,c,p);
    r.roundTo(prec);
    return neg? -r : r;
}
inline l_float erfc(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float e=erf(x,prec+10);
    l_float r=l_float(1)-e;
    r.roundTo(prec);
    return r;
}

// Γ / ln Γ
inline l_float tgamma(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    if(x.isZero()) {
        bigtype_detail::setError("bigtype tgamma: pole at 0");
        return l_float();
    }
    if(!x.hasFraction()) {
        if(x.isNeg()) {
            bigtype_detail::setError("bigtype tgamma: pole at non-positive integer");
            return l_float();
        }
        l_int n=x.toIntTrunc();
        if(n<=l_int(20000)) {
            l_float r(bigmath_detail::btFact(n.toLongLong()-1));   // Γ(n) = (n-1)!
            r.roundTo(prec);
            return r;
        }
    } else {
        l_float xm=x-l_float("0.5");
        if(!xm.hasFraction()) {
            long long k=xm.toIntTrunc().toLongLong();
            if(k>=0&&k<=5000) {                       // Γ(k+1/2) = (2k)!·√π / (4^k·k!)
                l_int num=bigmath_detail::btFact(2*k);
                l_int den=l_int(4).pow(k)*bigmath_detail::btFact(k);
                l_float q=l_float(num).div(l_float(den),prec+10);
                l_float spi=bigmath_detail::btSqrtCalc(bigmath_detail::btPiFor(prec+10),prec+10);
                return bigmath_detail::btMul(q,spi,prec);
            }
        }
    }
    // 其余：Lanczos（double，约 15 位有效数字）
    const double mp=3.14159265358979323846;
    double d=x.toDouble();
    double v;
    if(d<0.5) {
        double s=std::sin(mp*d);
        if(s==0.0) {
            bigtype_detail::setError("bigtype tgamma: pole");
            return l_float();
        }
        v=mp/(s*bigmath_detail::btLanczos(1.0-d));
    } else {
        v=bigmath_detail::btLanczos(d);
    }
    l_float r(v);
    r.roundTo(prec<15? prec : 15);
    return r;
}
inline l_float lgamma(const l_float& x,int prec=BIGTYPE_MATH_PREC) {
    l_float xa=x.isNeg()? -x : x;
    l_float g=tgamma(xa,prec+10);
    if(g.isZero()) return l_float();
    return bigmath_detail::btLnCalc(g.abs(),prec);
}

// ============================================================================
//  l_int 版函数
// ============================================================================
// Windows 的 <windows.h> 会把 min/max 定义成宏（除非 NOMINMAX）。若用户在包含本
// 头文件之前已经带进了 windows.h，这里把宏临时压掉，函数定义完再恢复。
#if defined(BIGTYPE_MINMAX_GUARD)
#elif defined(_WIN32) || defined(_MSC_VER) || defined(__GNUC__)
#  define BIGTYPE_MINMAX_GUARD 1
#  pragma push_macro("min")
#  pragma push_macro("max")
#  undef min
#  undef max
#endif

inline l_int abs(const l_int& x) { return x.abs(); }
inline l_int gcd(const l_int& a,const l_int& b) { return a.gcd(b); }
inline l_int lcm(const l_int& a,const l_int& b) { return a.lcm(b); }
inline l_int pow(const l_int& base,long long e) { return base.pow(e); }
inline l_int min(const l_int& a,const l_int& b) { return b<a? b : a; }
inline l_int max(const l_int& a,const l_int& b) { return a<b? b : a; }
inline l_int clamp(const l_int& v,const l_int& lo,const l_int& hi) {
    return v<lo? lo : (hi<v? hi : v);
}
inline l_float min(const l_float& a,const l_float& b) { return b<a? b : a; }
inline l_float max(const l_float& a,const l_float& b) { return a<b? b : a; }
inline l_float clamp(const l_float& v,const l_float& lo,const l_float& hi) {
    return v<lo? lo : (hi<v? hi : v);
}

#ifdef BIGTYPE_MINMAX_GUARD
#  pragma pop_macro("min")
#  pragma pop_macro("max")
#  undef BIGTYPE_MINMAX_GUARD
#endif

// 整数平方根 / 立方根（向下取整）
inline l_int isqrt(const l_int& x) {
    if(x.isNeg()) {
        bigtype_detail::setError("bigtype isqrt: negative argument");
        return l_int();
    }
    if(x.isZero()) return l_int();
    long long d=x.digitCount();
    l_int y=l_int(10).pow((d+1)/2);
    for(long long i=0;i<200000;++i) {
        l_int ny=(y+x/y)/l_int(2);
        if(ny>=y) break;
        y=ny;
    }
    while(y*y>x) y-=l_int(1);
    while((y+l_int(1))*(y+l_int(1))<=x) y+=l_int(1);
    return y;
}
inline l_int icbrt(const l_int& x) {
    if(x.isNeg()) {
        bigtype_detail::setError("bigtype icbrt: negative argument");
        return l_int();
    }
    if(x.isZero()) return l_int();
    long long d=x.digitCount();
    l_int y=l_int(10).pow(d/3+1);
    for(long long i=0;i<200000;++i) {
        l_int y2=y*y;
        l_int ny=(l_int(2)*y+x/y2)/l_int(3);
        if(ny>=y) break;
        y=ny;
    }
    while(y*y*y>x) y-=l_int(1);
    while((y+l_int(1))*(y+l_int(1))*(y+l_int(1))<=x) y+=l_int(1);
    return y;
}
inline l_float sqrt(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btSqrtCalc(l_float(x),prec);
}
inline l_float cbrt(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return bigmath_detail::btCbrtCalc(l_float(x),prec);
}
inline l_float pow(const l_int& base,const l_float& e,int prec=BIGTYPE_MATH_PREC) {
    return pow(l_float(base),e,prec);
}

// 阶乘 / 组合数
inline l_int factorial(long long n) {
    if(n<0) {
        bigtype_detail::setError("bigtype factorial: negative argument");
        return l_int();
    }
    return bigmath_detail::btFact(n);
}
inline l_int binom(long long n,long long k) {
    if(n<0||k<0) {
        bigtype_detail::setError("bigtype binom: negative argument");
        return l_int();
    }
    if(k>n) return l_int();
    if(k>n-k) k=n-k;
    l_int r(1);
    for(long long i=1;i<=k;++i) {
        r*=l_int(n-k+i);
        r/=l_int(i);
    }
    return r;
}

// l_int 走 l_float 的高精度函数（整数输入同样支持任意精度）
inline l_float exp(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return exp(l_float(x),prec);
}
inline l_float exp2(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return exp2(l_float(x),prec);
}
inline l_float log(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return log(l_float(x),prec);
}
inline l_float log2(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return log2(l_float(x),prec);
}
inline l_float log10(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return log10(l_float(x),prec);
}
inline l_float sin(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return sin(l_float(x),prec);
}
inline l_float cos(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return cos(l_float(x),prec);
}
inline l_float tan(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return tan(l_float(x),prec);
}
inline l_float atan(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return atan(l_float(x),prec);
}
inline l_float sinh(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return sinh(l_float(x),prec);
}
inline l_float cosh(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return cosh(l_float(x),prec);
}
inline l_float tanh(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return tanh(l_float(x),prec);
}
inline l_float erf(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return erf(l_float(x),prec);
}
inline l_float tgamma(const l_int& x,int prec=BIGTYPE_MATH_PREC) {
    return tgamma(l_float(x),prec);
}
inline l_float hypot(const l_int& x,const l_int& y,int prec=BIGTYPE_MATH_PREC) {
    return hypot(l_float(x),l_float(y),prec);
}

// ============================================================================
//  其他常用标准库函数的适配
//  （参数带 int / long long / double 的那批：<cmath> 取整族、<cstdlib> abs 族、
//    <numeric> midpoint、<bit> 位运算族、<string> to_string 等）
// ============================================================================

// ---- 取整到整数（<cmath> 里返回 long / long long 的那批，这里返回 l_int 更合适）----
inline l_int lround(const l_float& x) { return x.round(); }
inline l_int llround(const l_float& x) { return x.round(); }
inline l_int lrint(const l_float& x) { return x.round(); }
inline l_int llrint(const l_float& x) { return x.round(); }
inline l_int nearbyint(const l_float& x) { return x.round(); }
inline l_int rint(const l_float& x) { return x.round(); }

// ---- abs 家族 ----
inline l_int labs(const l_int& x) { return x.abs(); }
inline l_int llabs(const l_int& x) { return x.abs(); }
inline l_float fabsf(const l_float& x) { return x.abs(); }
inline l_float fabsl(const l_float& x) { return x.abs(); }

// ---- fma(a,b,c) = a*b + c（乘法精确，再加）----
inline l_float fma(const l_float& a,const l_float& b,const l_float& c,int prec=BIGTYPE_MATH_PREC) {
    l_float r=a*b+c;
    r.roundTo(prec);
    return r;
}
// ---- scalbln：x * 2^n ----
inline l_float scalbln(const l_float& x,long n,int prec=BIGTYPE_MATH_PREC) {
    return ldexp(x,(int)n,prec);
}
// ---- ilogb：|x| 的二进制指数（2^e <= |x| < 2^(e+1)）----
inline int ilogb(const l_float& x) {
    if(x.isZero()) return 0;
    int e2=0;
    frexp(x,e2,30);
    return e2-1;
}

// ---- div / ldiv / lldiv：商与余数（向零截断，与 C 语义一致）----
struct l_div_t {
    l_int quot;     // 商
    l_int rem;      // 余数
};
inline l_div_t div(const l_int& a,const l_int& b) {
    l_div_t r;
    r.quot=a/b;
    r.rem=a%b;
    return r;
}
inline l_div_t ldiv(const l_int& a,const l_int& b) { return div(a,b); }
inline l_div_t lldiv(const l_int& a,const l_int& b) { return div(a,b); }

// ---- lerp / midpoint ----
inline l_float lerp(const l_float& a,const l_float& b,double t,int prec=BIGTYPE_MATH_PREC) {
    l_float tt(t);
    l_float r=a+(b-a)*tt;
    r.roundTo(prec);
    return r;
}
inline l_int lerp(const l_int& a,const l_int& b,double t) {
    return lerp(l_float(a),l_float(b),t,BIGTYPE_MATH_PREC).round();
}
inline l_int midpoint(const l_int& a,const l_int& b) {
    return a+(b-a)/l_int(2);
}

// ---- <bit> 里参数是整数的常用函数 ----
inline long long popcount(const l_int& x) {
    l_int v=x.abs();
    long long c=0;
    while(!v.isZero()) {
        v&=(v-l_int(1));
        ++c;
    }
    return c;
}
inline long long bit_width(const l_int& x) { return x.abs().bitLength(); }
inline bool has_single_bit(const l_int& x) {
    if(!(x>l_int(0))) return false;
    return (x&(x-l_int(1))).isZero();
}
inline l_int floor2(const l_int& x) {
    if(!(x>l_int(0))) return l_int();
    return l_int(1)<<(x.bitLength()-1);
}
inline l_int ceil2(const l_int& x) {
    if(!(x>l_int(0))) return l_int();
    l_int v=l_int(1)<<(x.bitLength()-1);
    if(v<x) v<<=1;
    return v;
}

// ---- to_string（与 std::to_string 的整型/浮点重载并存）----
inline std::string to_string(const l_int& x) { return x.toString(); }
inline std::string to_string(const l_float& x) { return x.toString(); }

// ---------------------------------------------------------------- get(): 按变量名读回
struct big_value {
    bool        found;
    BigType     type;
    std::string text;

    big_value() : found(false),type(T_LINT) {}

    bool isInt() const { return type==T_LINT; }
    bool isFloat() const { return type==T_LFLOAT; }

    operator l_int() const { l_int v; v.fromString(text); return v; }
    operator l_float() const { l_float v; v.fromString(text); return v; }

    bool to(l_int& out) const { return found&&out.fromString(text); }
    bool to(l_float& out) const { return found&&out.fromString(text); }
};

inline big_value get(const char* file,const char* name,BigType t) {
    big_value v;
    v.type=t;
    int ft=0;
    std::string val;
    if(!bigtype_detail::findRecord(file,name,ft,val)) return v;
    v.found=true;
    v.type=(BigType)ft;
    v.text=val;
    return v;
}

inline l_int get_int(const char* file,const char* name) {
    int t=0;
    std::string v;
    l_int r;
    if(!bigtype_detail::findRecord(file,name,t,v)) {
        bigtype_detail::setError("get_int: key not found");
        return r;
    }
    r.fromString(v);
    return r;
}

inline l_float get_float(const char* file,const char* name) {
    int t=0;
    std::string v;
    l_float r;
    if(!bigtype_detail::findRecord(file,name,t,v)) {
        bigtype_detail::setError("get_float: key not found");
        return r;
    }
    r.fromString(v);
    return r;
}

// 最近一次错误信息（成功时为空串）
inline std::string bigtype_last_error() { return bigtype_detail::lastErrorBuf(); }

// ---------------------------------------------------------------- %bi / %bf
// bigtype_printf / bigtype_fprintf / bigtype_snprintf / bigtype_format 支持：
//     %[flags][width][.prec]bi   -> l_int    （%d 的语义：width 宽度、.prec 补前导 0）
//     %[flags][width][.prec]bf   -> l_float  （%f 的语义：.prec 小数位数，四舍五入）
// flags 支持 - + 空格 0 #。大数参数传对象或指针都可以：
//     bigtype_printf("pi=%bf  n=%bi\n", pi, n);
//     bigtype_printf("pi=%bf  n=%bi\n", &pi, &n);
// 其余 %d %s %lld %c 等标准转换照常工作，可与 bi/bf 任意混排，参数同样可传对象。
namespace bigtype_detail {

// 是否是 l_base<B>（自带进制的整数）
template<typename T> struct btIsRadix { static const bool value = false; };
template<int B> struct btIsRadix<l_base<B> > { static const bool value = true; };

inline void btSplitSign(const std::string& s,std::string& sign,std::string& body) {
    sign.clear();
    if(!s.empty()&&(s[0]=='-'||s[0]=='+')) {
        if(s[0]=='-') sign="-";
        body=s.substr(1);
    } else body=s;
}

// 按 width/flags 填充（sign 与 body 已分离）
inline std::string btPadNumeric(const std::string& sign,const std::string& body,
                                bool leftAlign,bool zeroPad,long long width) {
    if(width<0) width=-width;
    long long total=(long long)(sign.size()+body.size());
    if(total>=width) return sign+body;
    size_t pad=(size_t)(width-total);
    if(leftAlign) return sign+body+std::string(pad,' ');
    if(zeroPad) return sign+std::string(pad,'0')+body;
    return std::string(pad,' ')+sign+body;
}

// 定点四舍五入到 prec 位小数（纯字符串处理，不引入二次浮点误差）
inline std::string btRoundFixed(const std::string& s,int prec) {
    std::string sign,body;
    btSplitSign(s,sign,body);
    std::string ip,fp;
    size_t dot=body.find('.');
    if(dot==std::string::npos) ip=body;
    else { ip=body.substr(0,dot); fp=body.substr(dot+1); }
    if(ip.empty()) ip="0";
    if(prec<0) prec=0;
    if((int)fp.size()>prec) {
        bool up=(fp[(size_t)prec]>='5');
        fp.resize((size_t)prec);
        if(up) {
            int carry=1;
            for(size_t k=fp.size();k-->0&&carry;) {
                if(fp[k]=='9') fp[k]='0';
                else { fp[k]=(char)(fp[k]+1); carry=0; }
            }
            for(size_t k=ip.size();k-->0&&carry;) {
                if(ip[k]=='9') ip[k]='0';
                else { ip[k]=(char)(ip[k]+1); carry=0; }
            }
            if(carry) ip.insert(ip.begin(),'1');
        }
    } else if((int)fp.size()<prec) {
        fp.append((size_t)prec-fp.size(),'0');
    }
    std::string r=ip;
    if(prec>0) { r+='.'; r+=fp; }
    return sign+r;
}

inline std::string btFormatIntText(const std::string& text,bool leftAlign,bool zeroPad,
                                   bool plusSign,bool spaceSign,long long width,
                                   bool hasPrec,long long prec) {
    std::string sign,body;
    btSplitSign(text,sign,body);
    if(hasPrec) {
        if(prec<=0) { if(body=="0") body.clear(); }
        else if((long long)body.size()<prec)
            body.insert(0,(size_t)(prec-(long long)body.size()),'0');
    }
    if(sign.empty()) {
        if(plusSign) sign="+";
        else if(spaceSign) sign=" ";
    }
    bool z=zeroPad&&!hasPrec;                // 有精度时 0 标志被忽略（同 %d）
    if(leftAlign) z=false;
    return btPadNumeric(sign,body,leftAlign,z,width);
}

inline std::string btFormatFloatText(const std::string& text,bool leftAlign,bool zeroPad,
                                     bool plusSign,bool spaceSign,long long width,
                                     bool hasPrec,long long prec) {
    std::string s=text;
    if(hasPrec) s=btRoundFixed(s,(int)prec);
    std::string sign,body;
    btSplitSign(s,sign,body);
    if(sign.empty()) {
        if(plusSign) sign="+";
        else if(spaceSign) sign=" ";
    }
    if(leftAlign) zeroPad=false;
    return btPadNumeric(sign,body,leftAlign,zeroPad,width);
}

// ---------------------------------------------------------------- 参数容器
// 既接受对象，也接受指针，完全类型安全（不用 va_list）：
//     bigtype_printf("%bi %bf", n, pi);        // 传对象
//     bigtype_printf("%bi %bf", &n, &pi);      // 传指针
//     bigtype_printf("%d %s %lld", 5, "abc", 123LL);   // 标准转换照常混排
struct btArg {
    // 1=l_int 2=l_float 3=有符号整型 4=无符号整型 5=浮点 6=字符串 7=指针
    int kind;
    long long sv;
    unsigned long long uv;
    long double dv;
    const char* s;
    const l_int* bi;
    const l_float* bf;

    // l_base<B> 这类"自带进制"的参数：复印一份值，并记住它自己的显示文本
    bool hasVal = false;
    l_int val;
    bool hasTxt = false;
    std::string txt;

    btArg() : kind(0),sv(0),uv(0),dv(0.0L),s(0),bi(0),bf(0) {}

    explicit btArg(const l_int& v)   : kind(1),sv(0),uv(0),dv(0.0L),s(0),bi(&v),bf(0) {}
    explicit btArg(const l_int* p)   : kind(1),sv(0),uv(0),dv(0.0L),s(0),bi(p),bf(0) {}
    explicit btArg(const l_float& v) : kind(2),sv(0),uv(0),dv(0.0L),s(0),bi(0),bf(&v) {}
    explicit btArg(const l_float* p) : kind(2),sv(0),uv(0),dv(0.0L),s(0),bi(0),bf(p) {}
    explicit btArg(const char* p)    : kind(6),sv(0),uv(0),dv(0.0L),s(p),bi(0),bf(0) {}
    explicit btArg(char* p)          : kind(6),sv(0),uv(0),dv(0.0L),s(p),bi(0),bf(0) {}
    explicit btArg(const std::string& v)
        : kind(6),sv(0),uv(0),dv(0.0L),s(v.c_str()),bi(0),bf(0) {}
    explicit btArg(double v)      : kind(5),sv(0),uv(0),dv((long double)v),s(0),bi(0),bf(0) {}
    explicit btArg(float v)       : kind(5),sv(0),uv(0),dv((long double)v),s(0),bi(0),bf(0) {}
    explicit btArg(long double v) : kind(5),sv(0),uv(0),dv(v),s(0),bi(0),bf(0) {}
    explicit btArg(void* p)
        : kind(7),sv(0),uv((unsigned long long)(uintptr_t)p),dv(0.0L),s(0),bi(0),bf(0) {}
    explicit btArg(const void* p)
        : kind(7),sv(0),uv((unsigned long long)(uintptr_t)p),dv(0.0L),s(0),bi(0),bf(0) {}

    // 任意进制整数（bit / hex / oct / l_base<B>）：按它自己的进制显示
    template<int B>
    explicit btArg(const l_base<B>& v)
        : kind(1),sv(0),uv(0),dv(0.0L),s(0),bi(0),bf(0),
          hasVal(true),val(v.toLInt()),hasTxt(true),txt(v.toString()) {}
    template<int B>
    explicit btArg(const l_base<B>* p)
        : kind(1),sv(0),uv(0),dv(0.0L),s(0),bi(0),bf(0) {
        if(p) { hasVal=true; val=p->toLInt(); hasTxt=true; txt=p->toString(); }
    }

    template<size_t N>
    explicit btArg(const char (&p)[N])
        : kind(6),sv(0),uv(0),dv(0.0L),s(p),bi(0),bf(0) {}

    // 所有整型（bool/char/short/int/long/long long 及无符号版本）
    template<typename T>
    explicit btArg(T v,typename std::enable_if<std::is_integral<T>::value>::type* =0)
        : kind(0),sv(0),uv(0),dv(0.0L),s(0),bi(0),bf(0) {
        if(std::is_signed<T>::value) { kind=3; sv=(long long)v; }
        else { kind=4; uv=(unsigned long long)v; }
    }

    // 其它对象指针（%p 用）；l_int* / l_float* / char* / l_base<B>* 由上面对应的重载接管
    template<typename T>
    explicit btArg(T* p,typename std::enable_if<
            !std::is_integral<T>::value&&!std::is_function<T>::value&&
            !btIsRadix<typename std::remove_cv<T>::type>::value&&
            !std::is_same<typename std::remove_cv<T>::type,l_int>::value&&
            !std::is_same<typename std::remove_cv<T>::type,l_float>::value&&
            !std::is_same<typename std::remove_cv<T>::type,char>::value>::type* =0)
        : kind(7),sv(0),uv(0),dv(0.0L),s(0),bi(0),bf(0) {
        uv=(unsigned long long)(uintptr_t)(const void*)p;
    }

    bool isIntValue() const { return kind==3||kind==4; }
    long long asLongLong() const {
        if(kind==3) return sv;
        if(kind==4) return (long long)uv;
        return 0;
    }
    // kind==1 时的实际取值：优先外部指针，其次自持副本
    const l_int* intPtr() const { return bi? bi : (hasVal? &val : 0); }
};

// 单个标准转换：从参数容器里取一个值交给 snprintf
inline std::string btStdFromArg(const std::string& spec,char conv,char l1,char l2,
                                const btArg& a,bool& ok) {
    union V {
        int i; unsigned u;
        long l; unsigned long ul;
        long long ll; unsigned long long ull;
        double d; long double ld;
        const char* s;
        const void* p;
    } v;
    int k=0;
    ok=true;
    switch(conv) {
    case 'd': case 'i':
        if(!a.isIntValue()) { ok=false; return std::string(); }
        if(l1=='l'&&l2=='l') { v.ll=a.asLongLong(); k=5; }
        else if(l1=='l') { v.l=(long)a.asLongLong(); k=3; }
        else if(l1) { v.ll=a.asLongLong(); k=5; }
        else { v.i=(int)a.asLongLong(); k=1; }
        break;
    case 'u': case 'o': case 'x': case 'X': {
        if(!a.isIntValue()) { ok=false; return std::string(); }
        unsigned long long u=(a.kind==4? a.uv : (unsigned long long)a.sv);
        if(l1=='l'&&l2=='l') { v.ull=u; k=6; }
        else if(l1=='l') { v.ul=(unsigned long)u; k=4; }
        else if(l1) { v.ull=u; k=6; }
        else { v.u=(unsigned int)u; k=2; }
        break; }
    case 'c':
        if(!a.isIntValue()) { ok=false; return std::string(); }
        v.i=(int)a.asLongLong(); k=1;
        break;
    case 's':
        if(a.kind!=6) { ok=false; return std::string(); }
        v.s=a.s? a.s : ""; k=9;
        break;
    case 'p':
        if(a.kind!=7&&a.kind!=6) { ok=false; return std::string(); }
        if(a.kind==7) v.p=(const void*)(uintptr_t)a.uv;
        else v.p=(const void*)a.s;
        k=10;
        break;
    case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A': {
        long double dv;
        if(a.kind==5) dv=a.dv;
        else if(a.isIntValue()) dv=(a.kind==3? (long double)a.sv : (long double)a.uv);
        else { ok=false; return std::string(); }
        if(l1=='L') { v.ld=dv; k=8; }
        else { v.d=(double)dv; k=7; }
        break; }
    default:
        ok=false; return std::string();
    }

    const char* f=spec.c_str();
    auto emit=[&](char* dst,size_t cap)->int {
        switch(k) {
        case 1:  return BIGTYPE_SNPRINTF(dst,cap,f,v.i);
        case 2:  return BIGTYPE_SNPRINTF(dst,cap,f,v.u);
        case 3:  return BIGTYPE_SNPRINTF(dst,cap,f,v.l);
        case 4:  return BIGTYPE_SNPRINTF(dst,cap,f,v.ul);
        case 5:  return BIGTYPE_SNPRINTF(dst,cap,f,v.ll);
        case 6:  return BIGTYPE_SNPRINTF(dst,cap,f,v.ull);
        case 7:  return BIGTYPE_SNPRINTF(dst,cap,f,v.d);
        case 8:  return BIGTYPE_SNPRINTF(dst,cap,f,v.ld);
        case 9:  return BIGTYPE_SNPRINTF(dst,cap,f,v.s);
        case 10: return BIGTYPE_SNPRINTF(dst,cap,f,v.p);
        }
        return -1;
    };
    char small[512];
    int n=emit(small,sizeof small);
    if(n<0) { ok=false; return std::string(); }
    if((size_t)n<sizeof small) return std::string(small,(size_t)n);
    std::vector<char> big((size_t)n+1);
    emit(big.data(),big.size());
    return std::string(big.data(),(size_t)n);
}

// 主解析器：按格式串顺序消费参数
inline std::string btFormatArgs(const char* fmt,const btArg* args,size_t n) {
    std::string out;
    if(!fmt) return out;
    size_t idx=0;
    const char* p=fmt;
    while(*p) {
        if(*p!='%') { out+=*p++; continue; }
        if(p[1]=='%') { out+='%'; p+=2; continue; }
        const char* q=p+1;

        bool leftAlign=false,zeroPad=false,plusSign=false,spaceSign=false,hashFlag=false;
        long long width=0,prec=0;
        bool hasPrec=false;
        for(;;) {
            if(*q=='-') { leftAlign=true; ++q; }
            else if(*q=='0') { zeroPad=true; ++q; }
            else if(*q=='+') { plusSign=true; ++q; }
            else if(*q==' ') { spaceSign=true; ++q; }
            else if(*q=='#') { hashFlag=true; ++q; }
            else break;
        }
        if(*q=='*') {
            if(idx<n) {
                long long w=args[idx].asLongLong(); ++idx;
                if(w<0) { leftAlign=true; w=-w; }
                width=w;
            }
            ++q;
        } else while(*q>='0'&&*q<='9') { width=width*10+(long long)(*q-'0'); ++q; }

        if(*q=='.') {
            ++q; hasPrec=true; prec=0;
            if(*q=='*') {
                if(idx<n) {
                    long long pr=args[idx].asLongLong(); ++idx;
                    if(pr<0) hasPrec=false; else prec=pr;
                }
                ++q;
            } else while(*q>='0'&&*q<='9') { prec=prec*10+(long long)(*q-'0'); ++q; }
        }

        char l1=0,l2=0;
        if(*q=='h'&&q[1]=='h') { l1='h'; l2='h'; q+=2; }
        else if(*q=='l'&&q[1]=='l') { l1='l'; l2='l'; q+=2; }
        else if(*q=='l') { l1='l'; ++q; }
        else if(*q=='h') { l1='h'; ++q; }
        else if(*q=='j'||*q=='z'||*q=='t'||*q=='L') { l1=*q; ++q; }

        if(!*q) { out+='%'; break; }

        char bconv=q[1];
        if(q[0]=='b'&&(bconv=='i'||bconv=='f'||bconv=='x'||bconv=='X'||bconv=='o'||bconv=='b'||bconv=='d')) {
            bool isF=(bconv=='f');
            int ob=-1;
            if(bconv=='x'||bconv=='X') ob=16;
            else if(bconv=='o') ob=8;
            else if(bconv=='b') ob=2;
            else if(bconv=='d') ob=10;
            bool obUp=(bconv=='X');
            if(idx>=n) out+="<missing>";
            else {
                const btArg& a=args[idx++];
                if(!isF) {
                    const l_int* pv=a.intPtr();
                    if(a.kind!=1) out+="<bad-arg>";
                    else if(!pv) out+="(null)";
                    else {
                        std::string txt;
                        if(ob<0) txt= a.hasTxt? a.txt : pv->toString();   // %bi：对象自带进制
                        else txt=pv->toRadix(ob,obUp);                    // %bx %bX %bo %bb %bd
                        out+=btFormatIntText(txt,leftAlign,zeroPad,plusSign,spaceSign,width,hasPrec,prec);
                    }
                } else {
                    if(a.kind==2)
                        out+= a.bf? btFormatFloatText(a.bf->toString(),leftAlign,zeroPad,plusSign,spaceSign,width,hasPrec,prec)
                                  : std::string("(null)");
                    else out+="<bad-arg>";
                }
            }
            p=q+2;
            continue;
        }

        if(idx>=n) { out+="<missing>"; p=q+1; continue; }

        // 标准转换：重建单值格式串
        std::string spec="%";
        if(leftAlign) spec+='-';
        if(plusSign) spec+='+';
        if(spaceSign) spec+=' ';
        if(hashFlag) spec+='#';
        if(zeroPad) spec+='0';
        if(width>0) spec+=std::to_string(width);
        if(hasPrec) { spec+='.'; spec+=std::to_string(prec); }
        if(l1=='h'&&l2=='h') spec+="hh";
        else if(l1=='l'&&l2=='l') spec+="ll";
        else if(l1) spec+=l1;
        spec+=q[0];

        bool ok=true;
        std::string piece=btStdFromArg(spec,q[0],l1,l2,args[idx],ok);
        ++idx;
        out+= ok? piece : std::string("<bad-arg>");
        p=q+1;
    }
    return out;
}

inline int btWriteOut(FILE* fp,const std::string& s) {
    if(s.empty()) return 0;
    return (int)fwrite(s.data(),1,s.size(),fp);
}
} // namespace bigtype_detail

// ---------------------------------------------------------------- 入口
// 对象、指针、标准类型都能传，标准转换可与 %bi / %bf 混排：
//     bigtype_printf("%bi %bf\n", n, pi);
//     bigtype_printf("%bi %bf\n", &n, &pi);
//     bigtype_printf("x=%d s=%s v=%bi f=%.2bf y=%lld\n", 5, "abc", n, pi, 123LL);
inline std::string bigtype_format(const char* fmt) {
    return bigtype_detail::btFormatArgs(fmt,NULL,0);
}

template<typename T,typename... Ts>
inline std::string bigtype_format(const char* fmt,const T& a,const Ts&... rest) {
    bigtype_detail::btArg args[]={
        bigtype_detail::btArg(a),
        bigtype_detail::btArg(rest)...
    };
    return bigtype_detail::btFormatArgs(fmt,args,sizeof...(Ts)+1);
}

template<typename... Ts>
inline int bigtype_printf(const char* fmt,const Ts&... xs) {
    return bigtype_detail::btWriteOut(stdout,bigtype_format(fmt,xs...));
}

template<typename... Ts>
inline int bigtype_fprintf(FILE* fp,const char* fmt,const Ts&... xs) {
    return bigtype_detail::btWriteOut(fp?fp:stdout,bigtype_format(fmt,xs...));
}

template<typename... Ts>
inline int bigtype_snprintf(char* buf,size_t n,const char* fmt,const Ts&... xs) {
    std::string s=bigtype_format(fmt,xs...);
    int need=(int)s.size();
    if(!buf||n==0) return need;
    size_t cp=(size_t)need<n-1?(size_t)need:n-1;
    if(cp) std::memcpy(buf,s.data(),cp);
    buf[cp]='\0';
    return need;
}

// 旧名字，等价于 bigtype_format
template<typename... Ts>
inline std::string bigtype_fmt(const char* fmt,const Ts&... xs) {
    return bigtype_format(fmt,xs...);
}

// ---------------------------------------------------------------- 流输入输出
// std::cout << x;  std::cin >> x;  std::ostringstream oss; oss << x;
// 需要彻底不依赖 iostream 时编译前 #define BIGTYPE_NO_IOSTREAM
namespace bigtype_detail {

// fixed 语义：四舍五入到 nd 位小数，并把小数位补足（3.5 -> "3.50"）
inline std::string btFixedText(const l_float& v,int nd) {
    if(nd<0) nd=0;
    if(v.isZero()) {
        std::string z="0";
        if(nd>0) z+="."+std::string((std::size_t)nd,'0');
        return v.isNeg()? "-"+z : z;
    }
    l_int sc=l_int(10).pow((long long)nd);
    l_float scaled=v*l_float(sc);
    l_int iv=scaled.round();
    l_float res=nd==0? l_float(iv) : l_float(iv).div(l_float(sc),(int)iv.digitCount()+nd+2);
    std::string body=res.toString();
    std::size_t dot=body.find('.');
    if(nd==0) {
        if(dot!=std::string::npos) body=body.substr(0,dot);
    } else if(dot==std::string::npos) {
        body+="."+std::string((std::size_t)nd,'0');
    } else {
        std::size_t have=body.size()-dot-1;
        if((int)have<nd) body+=std::string((std::size_t)(nd-(int)have),'0');
    }
    return body;
}

} // namespace bigtype_detail

#ifndef BIGTYPE_NO_IOSTREAM

namespace bigtype_detail {

// 取走 os 上的 width/fill/adjustfield 做一次填充（width 用后即清零，与内建类型一致）
inline std::string btField(const std::string& body,bool numeric,std::ostream& os) {
    std::streamsize w=os.width(0);
    char fill=(char)os.fill();
    if(w<=0||(std::size_t)w<=body.size()) return body;
    std::string pad((std::size_t)((long long)w-(long long)body.size()),fill);
    std::ios_base::fmtflags adj=os.flags()&std::ios_base::adjustfield;
    if(adj==std::ios_base::left) return body+pad;
    if(adj==std::ios_base::internal&&numeric) {
        std::size_t off=(body.size()&&(body[0]=='-'||body[0]=='+'))?1u:0u;
        if(body.size()>=off+2&&body[off]=='0'&&
           (body[off+1]=='x'||body[off+1]=='X'||body[off+1]=='b'||body[off+1]=='B'||body[off+1]=='o'))
            off+=2;
        return body.substr(0,off)+pad+body.substr(off);
    }
    return pad+body;
}

// 按流当前的 hex/oct/showbase/uppercase/showpos 取 l_int 文本
inline std::string btIntText(const l_int& v,std::ostream& os) {
    std::ios_base::fmtflags f=os.flags();
    bool upper=(f&std::ios_base::uppercase)!=0;
    bool base=(f&std::ios_base::showbase)!=0;
    bool plus=(f&std::ios_base::showpos)!=0;
    std::string body;
    std::string prefix;
    if(f&std::ios_base::hex) {
        body=v.digitsRadix(16,upper);
        if(base) prefix=upper?"0X":"0x";
    } else if(f&std::ios_base::oct) {
        body=v.digitsRadix(8,upper);
        if(base) prefix="0";
    } else {
        body=v.digitsRadix(10);
    }
    if(v.isNeg()) return "-"+prefix+body;
    if(plus&&!v.isZero()) return "+"+prefix+body;
    return prefix+body;
}

// 按流当前的 fixed/scientific/precision/showpos 取 l_float 文本
inline std::string btFloatText(const l_float& v,std::ostream& os) {
    std::ios_base::fmtflags f=os.flags();
    int prec=(int)os.precision();
    std::string body;
    if(f&std::ios_base::scientific) {
        l_float t=v;
        if(prec>0) t.roundTo(prec);
        body=t.toSciString();
    } else if(f&std::ios_base::fixed) {
        body=btFixedText(v,prec);
    } else {
        body=v.toString();
    }
    if((f&std::ios_base::showpos)&&!v.isNeg()) body="+"+body;
    return body;
}

} // namespace bigtype_detail

inline std::ostream& operator<<(std::ostream& os,const l_int& v) {
    return os<<bigtype_detail::btField(bigtype_detail::btIntText(v,os),true,os);
}
inline std::ostream& operator<<(std::ostream& os,const l_float& v) {
    return os<<bigtype_detail::btField(bigtype_detail::btFloatText(v,os),true,os);
}
inline std::ostream& operator<<(std::ostream& os,const big_value& v) {
    if(!v.found) return os<<"<not found>";
    return os<<v.text;
}

// 读入：十进制、带符号、以及 0x / 0b / 0o 前缀写法都认
inline std::istream& operator>>(std::istream& is,l_int& v) {
    std::string s;
    if(!(is>>s)) return is;
    l_int t;
    bool ok=t.fromString(s);
    if(!ok&&s.size()>2) {
        std::size_t p=(s[0]=='-'||s[0]=='+')?1u:0u;
        if(p+1<s.size()&&s[p]=='0') {
            char c=s[p+1];
            if(c=='x'||c=='X') ok=t.fromRadix(s,16);
            else if(c=='b'||c=='B') ok=t.fromRadix(s,2);
            else if(c=='o'||c=='O') ok=t.fromRadix(s,8);
        }
    }
    if(!ok) { is.setstate(std::ios::failbit); return is; }
    v=t;
    return is;
}
inline std::istream& operator>>(std::istream& is,l_float& v) {
    std::string s;
    if(is>>s) v.fromString(s);
    return is;
}
template<int B>
inline std::ostream& operator<<(std::ostream& os,const l_base<B>& v) {
    return os<<bigtype_detail::btField(v.toString(),true,os);
}
template<int B>
inline std::istream& operator>>(std::istream& is,l_base<B>& v) {
    std::string s;
    if(is>>s) { if(!v.parse(s)) is.setstate(std::ios::failbit); }
    return is;
}
#endif // BIGTYPE_NO_IOSTREAM


// ============================================================================
//  通用适配层（非数学）：字符串拼接 / 随机数 / 字节序列化
// ============================================================================

// ---- 与 std::string 直接拼接：std::string s = "值=" + x; s += y; 都可用
inline std::string operator+(const std::string& s,const l_int& v) { return s+v.toString(); }
inline std::string operator+(const l_int& v,const std::string& s) { return v.toString()+s; }
inline std::string operator+(const char* s,const l_int& v) { return std::string(s)+v.toString(); }
inline std::string operator+(const l_int& v,const char* s) { return v.toString()+s; }
inline std::string operator+(const std::string& s,const l_float& v) { return s+v.toString(); }
inline std::string operator+(const l_float& v,const std::string& s) { return v.toString()+s; }
inline std::string operator+(const char* s,const l_float& v) { return std::string(s)+v.toString(); }
inline std::string operator+(const l_float& v,const char* s) { return v.toString()+s; }

// ---- 随机数（splitmix64，不依赖 <random>，任意位数都能取）
namespace bigtype_detail {

struct BtRng {
    unsigned long long s_;
    explicit BtRng(unsigned long long seed=0ULL)
        : s_(seed? seed : 0x9E3779B97F4A7C15ULL) {}
    void seed(unsigned long long x) { s_=x? x : 0x9E3779B97F4A7C15ULL; }
    unsigned long long next() {
        unsigned long long z=(s_+=0x9E3779B97F4A7C15ULL);
        z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL;
        z=(z^(z>>27))*0x94D049BB133111EBULL;
        return z^(z>>31);
    }
};

inline BtRng& btRng() {
    static BtRng g((unsigned long long)std::time(0));
    return g;
}

} // namespace bigtype_detail

// 设定随机种子（同一 seed 产生同一序列，可复现）
inline void bigtype_srand(unsigned long long seed) { bigtype_detail::btRng().seed(seed); }

// 随机 bits 位非负整数（[0, 2^bits)）
inline l_int bigtype_rand_bits(int bits) {
    if(bits<=0) return l_int();
    l_int r(0);
    int left=bits;
    while(left>0) {
        int take=left>64?64:left;
        unsigned long long c=bigtype_detail::btRng().next();
        if(take<64) c&=(1ULL<<take)-1ULL;
        if(take==64) r=(r<<64)+l_int(c);
        else r=(r<<(long long)take)+l_int(c);
        left-=take;
    }
    return r;
}

// 随机 64 位非负整数
inline l_int bigtype_rand64() { return l_int(bigtype_detail::btRng().next()); }

// 区间随机 [lo, hi]
inline l_int bigtype_rand(const l_int& lo,const l_int& hi) {
    if(hi<lo) return lo;
    l_int span=hi-lo+l_int(1);
    long long bl=span.abs().bitLength();
    if(bl<=0) return lo;
    l_int off=bigtype_rand_bits((int)bl)%span;
    return lo+off;
}
inline l_int bigtype_rand(long long lo,long long hi) { return bigtype_rand(l_int(lo),l_int(hi)); }

// 随机十进制浮点 [0,1)，prec = 保留的有效数字位数
inline l_float bigtype_rand_float(int prec=10) {
    if(prec<1) prec=1;
    int bits=prec*4+32;
    l_int m=bigtype_rand_bits(bits);
    l_float num(m);
    l_float den(l_int(2).pow((long long)bits));
    return num.div(den,prec);
}

// ---- 字节序列化：首字节为符号（0 正 / 1 负），其后是大端绝对值
inline std::vector<unsigned char> bigtype_to_bytes(const l_int& v) {
    std::vector<unsigned char> out;
    out.push_back(v.isNeg()? (unsigned char)1 : (unsigned char)0);
    l_int a=v.abs();
    std::vector<unsigned char> rev;
    while(!a.isZero()) {
        l_int q,r;
        a.divmod(l_int(256),q,r);
        rev.push_back((unsigned char)r.toInt());
        a=q;
    }
    if(rev.empty()) rev.push_back(0);
    for(std::size_t i=rev.size();i>0;--i) out.push_back(rev[i-1]);
    return out;
}

inline l_int bigtype_from_bytes(const std::vector<unsigned char>& b) {
    if(b.empty()) return l_int();
    l_int r(0);
    for(std::size_t i=1;i<b.size();++i) {
        r<<=8;
        r+=l_int((int)b[i]);
    }
    return b[0]? -r : r;
}

// ============================================================================
//  std 适配：std::numeric_limits / std::hash
//    · numeric_limits<l_int> / <l_float>：让模板代码能取类型信息
//      两者都无上界（is_bounded=false），max()/min()/lowest() 无实际意义，返回 0
//    · hash<l_int> / hash<l_float>：可直接放进 unordered_set / unordered_map
// ============================================================================
namespace std {

template<>
class numeric_limits<l_int> {
public:
    static BIGTYPE_INLINE_VAR constexpr bool is_specialized = true;
    static BIGTYPE_INLINE_VAR constexpr bool is_signed      = true;
    static BIGTYPE_INLINE_VAR constexpr bool is_integer     = true;
    static BIGTYPE_INLINE_VAR constexpr bool is_exact       = true;
    static BIGTYPE_INLINE_VAR constexpr bool is_bounded     = false;   // 无上界
    static BIGTYPE_INLINE_VAR constexpr bool is_modulo      = false;
    static BIGTYPE_INLINE_VAR constexpr bool is_iec559      = false;
    static BIGTYPE_INLINE_VAR constexpr bool has_infinity   = false;
    static BIGTYPE_INLINE_VAR constexpr bool has_quiet_NaN  = false;
    static BIGTYPE_INLINE_VAR constexpr bool has_signaling_NaN = false;
    static BIGTYPE_INLINE_VAR constexpr bool traps          = false;
    static BIGTYPE_INLINE_VAR constexpr int  radix          = 10;
    static BIGTYPE_INLINE_VAR constexpr int  digits         = 0;       // 0 表示位数无上限
    static BIGTYPE_INLINE_VAR constexpr int  digits10       = 0;
    static BIGTYPE_INLINE_VAR constexpr int  max_digits10   = 0;

    static l_int min() { return l_int(); }
    static l_int max() { return l_int(); }
    static l_int lowest() { return l_int(); }
    static l_int epsilon() { return l_int(); }
    static l_int round_error() { return l_int(); }
    static l_int infinity() { return l_int(); }
    static l_int quiet_NaN() { return l_int(); }
    static l_int signaling_NaN() { return l_int(); }
    static l_int denorm_min() { return l_int(); }
};

template<>
class numeric_limits<l_float> {
public:
    static BIGTYPE_INLINE_VAR constexpr bool is_specialized = true;
    static BIGTYPE_INLINE_VAR constexpr bool is_signed      = true;
    static BIGTYPE_INLINE_VAR constexpr bool is_integer     = false;
    static BIGTYPE_INLINE_VAR constexpr bool is_exact       = false;
    static BIGTYPE_INLINE_VAR constexpr bool is_bounded     = false;   // 无上界
    static BIGTYPE_INLINE_VAR constexpr bool is_modulo      = false;
    static BIGTYPE_INLINE_VAR constexpr bool is_iec559      = false;
    static BIGTYPE_INLINE_VAR constexpr bool has_infinity   = false;
    static BIGTYPE_INLINE_VAR constexpr bool has_quiet_NaN  = false;
    static BIGTYPE_INLINE_VAR constexpr bool has_signaling_NaN = false;
    static BIGTYPE_INLINE_VAR constexpr bool traps          = false;
    static BIGTYPE_INLINE_VAR constexpr int  radix          = 10;
    static BIGTYPE_INLINE_VAR constexpr int  digits         = 0;       // 0 表示有效位数无上限
    static BIGTYPE_INLINE_VAR constexpr int  digits10       = 0;
    static BIGTYPE_INLINE_VAR constexpr int  max_digits10   = 0;

    static l_float min() { return l_float(); }
    static l_float max() { return l_float(); }
    static l_float lowest() { return l_float(); }
    static l_float epsilon() { return l_float(); }
    static l_float round_error() { return l_float(); }
    static l_float infinity() { return l_float(); }
    static l_float quiet_NaN() { return l_float(); }
    static l_float signaling_NaN() { return l_float(); }
    static l_float denorm_min() { return l_float(); }
};

inline std::size_t bigtype_hash_of_string(const std::string& s) {
    std::size_t h=(std::size_t)1469598103934665603ULL;
    for(std::size_t i=0;i<s.size();++i) {
        h^=(std::size_t)(unsigned char)s[i];
        h*=(std::size_t)1099511628211ULL;
    }
    return h;
}

template<>
struct hash<l_int> {
    std::size_t operator()(const l_int& x) const {
        return bigtype_hash_of_string(x.toString());
    }
};

template<>
struct hash<l_float> {
    std::size_t operator()(const l_float& x) const {
        return bigtype_hash_of_string(x.toString());
    }
};

// ---- std::swap：特化后走移动语义，O(1)（不复制大数本体）
//      注：abs 不往 std 里放重载，否则 using namespace std; 时 abs(x) 会和
//      全局的 abs 撞成歧义；全局 abs(x) / fabs(x) 已经通过 ADL 直接可用
template<>
inline void swap<l_int>(l_int& a,l_int& b) noexcept {
    l_int t=static_cast<l_int&&>(a);
    a=static_cast<l_int&&>(b);
    b=static_cast<l_int&&>(t);
}
template<>
inline void swap<l_float>(l_float& a,l_float& b) noexcept {
    l_float t=static_cast<l_float&&>(a);
    a=static_cast<l_float&&>(b);
    b=static_cast<l_float&&>(t);
}

// ---- C++20 std::format 支持：std::format("{:>20}", x)、"{:x}"、"{:.10f}"
#ifdef BIGTYPE_HAS_FORMAT

template<>
struct formatter<l_int,char> {
    char fill_=' ';
    char align_=0;
    char type_=0;
    int width_=0;
    bool plus_=false;
    bool alt_=false;
    bool zero_=false;

    constexpr auto parse(format_parse_context& ctx) {
        auto it=ctx.begin();
        auto end=ctx.end();
        if(it!=end&&*it!='}'&&(it+1)!=end&&(*(it+1)=='<'||*(it+1)=='>'||*(it+1)=='^')) {
            fill_=*it; align_=*(it+1); it+=2;
        } else if(it!=end&&(*it=='<'||*it=='>'||*it=='^')) {
            align_=*it; ++it;
        }
        if(it!=end&&*it=='+') { plus_=true; ++it; }
        if(it!=end&&*it=='#') { alt_=true; ++it; }
        if(it!=end&&*it=='0') { zero_=true; fill_='0'; ++it; }
        while(it!=end&&*it>='0'&&*it<='9') { width_=width_*10+(*it-'0'); ++it; }
        if(it!=end&&*it!='}') { type_=*it; ++it; }
        while(it!=end&&*it!='}') ++it;
        return it;
    }

    template<typename FC>
    typename FC::iterator format(const l_int& v,FC& ctx) const {
        bool upper=(type_=='X'||type_=='B');
        std::string digits;
        std::string prefix;
        if(type_=='x'||type_=='X') { digits=v.digitsRadix(16,upper); prefix=alt_?(upper?"0X":"0x"):""; }
        else if(type_=='b'||type_=='B') { digits=v.digitsRadix(2,upper); prefix=alt_?(upper?"0B":"0b"):""; }
        else if(type_=='o') { digits=v.digitsRadix(8); prefix=alt_?"0":""; }
        else digits=v.digitsRadix(10);
        std::string body;
        if(v.isNeg()) body="-"+prefix+digits;
        else body=(plus_?"+":"")+prefix+digits;
        if(width_>0&&(int)body.size()<width_) {
            std::string pad((std::size_t)(width_-(int)body.size()),fill_);
            char al=align_? align_ : (zero_? 'i' : '>');
            if(al=='<') body=body+pad;
            else if(al=='^') {
                std::string a=pad.substr(0,pad.size()/2);
                std::string b=pad.substr(pad.size()/2);
                body=a+body+b;
            } else if(al=='i') {
                std::size_t off=(body.size()&&(body[0]=='-'||body[0]=='+'))?1u:0u;
                if(body.size()>=off+2&&body[off]=='0'&&
                   (body[off+1]=='x'||body[off+1]=='X'||body[off+1]=='b'||body[off+1]=='B'||body[off+1]=='o'))
                    off+=2;
                body=body.substr(0,off)+pad+body.substr(off);
            } else body=pad+body;
        }
        auto o=ctx.out();
        for(std::size_t i=0;i<body.size();++i) { *o=body[i]; ++o; }
        return o;
    }
};

template<>
struct formatter<l_float,char> {
    char fill_=' ';
    char align_=0;
    char type_=0;
    int width_=0;
    int prec_=-1;
    bool plus_=false;
    bool alt_=false;
    bool zero_=false;

    constexpr auto parse(format_parse_context& ctx) {
        auto it=ctx.begin();
        auto end=ctx.end();
        if(it!=end&&*it!='}'&&(it+1)!=end&&(*(it+1)=='<'||*(it+1)=='>'||*(it+1)=='^')) {
            fill_=*it; align_=*(it+1); it+=2;
        } else if(it!=end&&(*it=='<'||*it=='>'||*it=='^')) {
            align_=*it; ++it;
        }
        if(it!=end&&*it=='+') { plus_=true; ++it; }
        if(it!=end&&*it=='#') { alt_=true; ++it; }
        if(it!=end&&*it=='0') { zero_=true; fill_='0'; ++it; }
        while(it!=end&&*it>='0'&&*it<='9') { width_=width_*10+(*it-'0'); ++it; }
        if(it!=end&&*it=='.') {
            ++it; prec_=0;
            while(it!=end&&*it>='0'&&*it<='9') { prec_=prec_*10+(*it-'0'); ++it; }
        }
        if(it!=end&&*it!='}') { type_=*it; ++it; }
        while(it!=end&&*it!='}') ++it;
        return it;
    }

    template<typename FC>
    typename FC::iterator format(const l_float& v,FC& ctx) const {
        std::string body;
        if(type_=='e'||type_=='E') {
            l_float t=v;
            if(prec_>0) t.roundTo(prec_);
            body=t.toSciString();
        } else if(type_=='f'||type_=='F') {
            body=bigtype_detail::btFixedText(v,prec_<0?6:prec_);
        } else {
            body=v.toString();
        }
        if(plus_&&!v.isNeg()) body="+"+body;
        if(width_>0&&(int)body.size()<width_) {
            std::string pad((std::size_t)(width_-(int)body.size()),fill_);
            char al=align_? align_ : (zero_? 'i' : '>');
            if(al=='<') body=body+pad;
            else if(al=='^') {
                std::string a=pad.substr(0,pad.size()/2);
                std::string b=pad.substr(pad.size()/2);
                body=a+body+b;
            } else if(al=='i') {
                std::size_t off=(body.size()&&(body[0]=='-'||body[0]=='+'))?1u:0u;
                if(body.size()>=off+2&&body[off]=='0'&&
                   (body[off+1]=='x'||body[off+1]=='X'||body[off+1]=='b'||body[off+1]=='B'||body[off+1]=='o'))
                    off+=2;
                body=body.substr(0,off)+pad+body.substr(off);
            } else body=pad+body;
        }
        auto o=ctx.out();
        for(std::size_t i=0;i<body.size();++i) { *o=body[i]; ++o; }
        return o;
    }
};

#endif // BIGTYPE_HAS_FORMAT

} // namespace std

// 清理内部宏，避免污染包含本头文件之后的代码
#undef BIGTYPE_INLINE_VAR

#endif // BIGTYPE_H_INCLUDED
