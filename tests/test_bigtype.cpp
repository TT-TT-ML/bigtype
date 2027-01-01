// ============================================================================
//  bigtype.h 自测（不依赖任何测试框架，返回 0 表示全部通过）
//  覆盖：核心算术 / 进制 / printf / save-get / iostream / <cmath> 适配 /
//        通用适配（格式化、字符串、随机、字节、swap）/ std::format / 平台边界
// ============================================================================
#include "bigtype.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <sstream>
#include <iomanip>
#include <vector>

#ifdef BIGTYPE_HAS_FORMAT
#  include <format>
#endif

static int g_checks=0;
static int g_fails=0;

static void ckS(const char* name,const std::string& got,const std::string& want) {
    ++g_checks;
    if(got!=want) {
        ++g_fails;
        std::printf("FAIL %-24s got=[%s] want=[%s]\n",name,got.c_str(),want.c_str());
    }
}
static void ckL(const char* name,long long got,long long want) {
    ++g_checks;
    if(got!=want) {
        ++g_fails;
        std::printf("FAIL %-24s got=%lld want=%lld\n",name,got,want);
    }
}
static void ckB(const char* name,bool ok) {
    ++g_checks;
    if(!ok) { ++g_fails; std::printf("FAIL %-24s\n",name); }
}
static void ckD(const char* name,double got,double want) {
    ++g_checks;
    double d=got-want;
    if(d<0) d=-d;
    double b=want<0? -want : want;
    if(b<1.0) b=1.0;
    if(d/b>1e-13) { ++g_fails; std::printf("FAIL %-24s got=%.17g want=%.17g\n",name,got,want); }
}

static void testCore() {
    // 基本算术
    ckS("add",(l_int("123456789012345678901234567890")+l_int("987654321098765432109876543210")).c_str(),
        "1111111110111111111011111111100");
    ckS("sub",(l_int(1000)-l_int(1234)).c_str(),"-234");
    ckS("mul",(l_int("1234567890123")*l_int(-987654)).c_str(),"-1219325914951541442");
    ckS("div",(l_int("123456789012345678901234567890")/l_int("98765432109876543210")).c_str(),"1249999988");
    ckS("mod",(l_int("123456789012345678901234567890")%l_int("98765432109876543210")).c_str(),
        "60185185207253086410");
    ckS("2^100",l_int(2).pow(100).c_str(),"1267650600228229401496703205376");
    ckL("lcm",(l_int(123456789).lcm(l_int(987654321))).toLongLong(),13548070123626141LL);
    ckL("bit and v",(l_int(0xF0)&l_int(0x3C)).toLongLong(),0x30);
    ckL("bit or v",(l_int(0xF0)|l_int(0x0F)).toLongLong(),0xFF);
    ckL("bit xor v",(l_int(0xFF)^l_int(0x3C)).toLongLong(),0xC3);
    ckS("shl",(l_int(1)<<100).c_str(),"1267650600228229401496703205376");
    ckS("shr",(l_int("1267650600228229401496703205376")>>100).c_str(),"1");

    // 混合类型
    ckB("int mix eq",l_int(42)==42);
    ckB("ll mix lt",l_int(42)<100LL);
    ckS("int + l_int",(7+l_int(35)).c_str(),"42");
    ckS("int - l_int",(7-l_int(9)).c_str(),"-2");
    ckS("int * l_int",(6*l_int(7)).c_str(),"42");

    // 进制
    ckS("hex",l_hex(l_int(255)).c_str(),"0xff");
    ckS("bin",l_bit(l_int(10)).c_str(),"0b1010");
    ckS("oct",l_oct(l_int(8)).c_str(),"0o10");
    ckS("toHex",l_int(255).toHex(),"0xff");
    ckS("digitsRadix",l_int(255).digitsRadix(16),"ff");

    // l_float
    ckS("1/3",l_float(1).div(l_float(3),12).c_str(),"0.333333333333");
    ckS("float mul",(l_float("1.5")*l_float("2.5")).toString(),"3.75");
    ckS("float add",(l_float("0.1")+l_float("0.2")).toString(),"0.3");
    ckS("roundTo",l_float("3.14159").roundTo(3).toString(),"3.14");

    // printf / %bi %bf
    char buf[256];
    bigtype_snprintf(buf,sizeof buf,"%bi|%bf|%bd|%bx",l_int("123456789012345678"),
                     l_float("3.25"),l_int(255),l_int(255));
    ckS("printf",buf,"123456789012345678|3.25|255|0xff");

    // save / get
    const char* fn="bigtype_selftest_tmp.txt";
    std::remove(fn);
    l_int("987654321987654321").save(fn,"a",T_LINT);
    l_float("3.5").save(fn,"b",T_LFLOAT);
    l_int ba=get(fn,"a",T_LINT);
    l_float bb=get(fn,"b",T_LFLOAT);
    ckS("save/get int",ba.c_str(),"987654321987654321");
    ckS("save/get float",bb.toString(),"3.5");
    std::remove(fn);

    // iostream
    {
        std::ostringstream os;
        os<<l_int("123456789012345678901234567890")<<" "<<l_float("1.5");
        ckS("ostream",os.str(),"123456789012345678901234567890 1.5");
    }
    {
        std::istringstream in("0xff -0b1010 0o17 42");
        l_int a,b,c2,d;
        in>>a>>b>>c2>>d;
        ckS("in hex",a.c_str(),"255");
        ckS("in bin",b.c_str(),"-10");
        ckS("in oct",c2.c_str(),"15");
        ckS("in dec",d.c_str(),"42");
    }

    // 平台边界：long long 极限（不依赖 long double 精度）
    ckL("LLONG_MAX",l_int("9223372036854775807").toLongLong(),9223372036854775807LL);
    ckL("LLONG_MIN",l_int("-9223372036854775808").toLongLong(),(-9223372036854775807LL-1));
    ckL("over max",l_int("9223372036854775808").toLongLong(),9223372036854775807LL);
    ckL("over min",l_int("-9223372036854775809").toLongLong(),(-9223372036854775807LL-1));
    ckL("big clamp",l_int("123456789012345678901234567890").toLongLong(),9223372036854775807LL);
    ckL("digitCount",l_int("123456789012345678901234567890").digitCount(),30);
    ckL("bitLength 255",l_int(255).bitLength(),8);
}

static void testMath() {
    ckD("sqrt2",sqrt(l_float(2),40).toDouble(),1.414213562373095048801688724209698078569671875377);
    ckD("cbrt27",cbrt(l_float(27),40).toDouble(),3.0);
    ckD("exp1",exp(l_float(1),40).toDouble(),2.7182818284590452353602874713526624977572470937000);
    ckD("log2.5",log(l_float("2.5"),40).toDouble(),0.9162907318741550651835272117680110714501012199);
    ckD("log10",log10(l_float(1000),40).toDouble(),3.0);
    ckD("sin1",sin(l_float(1),40).toDouble(),0.8414709848078965066525023216302989996225630608);
    ckD("cos1",cos(l_float(1),40).toDouble(),0.5403023058681397174009366074429766037323104206);
    ckD("tan1",tan(l_float(1),40).toDouble(),1.5574077246549022305069748074583601730872507724);
    ckD("asin",asin(l_float("0.5"),40).toDouble(),0.5235987755982988730771072305465838140328615666);
    ckD("atan2",atan2(l_float(-1),l_float(-1),40).toDouble(),-2.356194490192344928846982537459627163147877049);
    ckD("sinh",sinh(l_float(1),40).toDouble(),1.1752011936438014568823818505956008151557179813);
    ckD("tanh-5",tanh(l_float("-5"),40).toDouble(),-0.9999092042626148629587362442642347011022783);
    ckD("pow",pow(l_float("1.5"),l_float("3.3"),40).toDouble(),1.5*1.5*1.5*std::pow(1.5,0.3));
    ckD("hypot",hypot(l_float(3),l_float(4),40).toDouble(),5.0);
    ckD("tgamma3.5",tgamma(l_float("3.5"),40).toDouble(),3.3233509704478425511840640312646472177454);
    ckD("erf1",erf(l_float(1),40).toDouble(),0.842700792949714869341220635082609259296066);
    ckS("pi50",bigtype_pi(50).c_str(),
        "3.1415926535897932384626433832795028841971693993751");
    ckS("isqrt",isqrt(l_int("1000000000000000000000000")).c_str(),"1000000000000");
    ckS("icbrt",icbrt(l_int(1000000000)).c_str(),"1000");
    ckS("factorial20",factorial(20).c_str(),"2432902008176640000");
    ckS("binom",binom(10,5).c_str(),"252");
    ckS("gcd",gcd(l_int(48),l_int(18)).c_str(),"6");
    ckS("floor",l_float("-2.5").floor().c_str(),"-3");
    ckS("ceil",l_float("-2.5").ceil().c_str(),"-2");
    ckS("round-half",l_float("2.5").round().c_str(),"3");
    ckL("lround",lround(l_float("2.5")).toLongLong(),3);
    ckS("fma",fma(l_float(2),l_float(3),l_float(4)).toString(),"10");
    ckS("ceil2",ceil2(l_int(1000)).c_str(),"1024");
    ckL("popcount255",popcount(l_int(255)),8);
    ckL("bit_width255",bit_width(l_int(255)),8);
    ckB("has_single_bit",has_single_bit(l_int(1024)) && !has_single_bit(l_int(1000)));
    ckS("midpoint",midpoint(l_int(3),l_int(10)).c_str(),"6");
}

static void testUtility() {
    l_int A("123456789012345678901234567890");

    // iostream 格式标志
    {
        std::ostringstream o;
        o<<A;
        ckS("plain int",o.str(),"123456789012345678901234567890");
    }
    {
        std::ostringstream o;
        o<<std::setw(10)<<l_int(42);
        ckS("setw right",o.str(),"        42");
    }
    {
        std::ostringstream o;
        o<<std::internal<<std::setw(8)<<std::setfill('0')<<l_int(-42);
        ckS("internal",o.str(),"-0000042");
    }
    {
        std::ostringstream o;
        o<<std::left<<std::setw(8)<<l_int(42);
        ckS("left",o.str(),"42      ");
    }
    {
        std::ostringstream o;
        o<<std::hex<<std::showbase<<std::uppercase<<l_int(255);
        ckS("hex upper",o.str(),"0XFF");
    }
    {
        std::ostringstream o;
        o<<std::dec<<std::showpos<<l_int(7);
        ckS("showpos",o.str(),"+7");
    }
    {
        std::ostringstream o;
        o<<std::fixed<<std::setprecision(2)<<l_float("3.14159");
        ckS("fixed 2",o.str(),"3.14");
    }
    {
        std::ostringstream o;
        o<<std::fixed<<std::setprecision(2)<<l_float("3");
        ckS("fixed pad",o.str(),"3.00");
    }

    // 字符串拼接
    ckS("str+int",std::string("v=")+l_int(42),"v=42");
    ckS("int+str",l_int(42)+std::string("!"),"42!");
    ckS("char*+int","n:"+l_int(-7),"n:-7");
    ckS("float+char*",l_float("0.5")+"s","0.5s");
    ckS("to_string",to_string(l_int("123456789012345678901234567890")).substr(0,6),"123456");

    // swap（移动语义）
    {
        l_int a("123456789012345678901234567890"),b(7);
        std::swap(a,b);
        ckS("swap a",a.c_str(),"7");
        ckS("swap b",b.c_str(),"123456789012345678901234567890");
    }
    {
        l_float a("1.25"),b("9");
        std::swap(a,b);
        ckS("swap float",a.toString(),"9");
    }

    // abs（ADL）
    ckS("abs int",abs(l_int(-99)).c_str(),"99");
    ckS("abs float",abs(l_float("-2.5")).toString(),"2.5");

    // 随机（同种子可复现、范围正确）
    bigtype_srand(12345);
    l_int r1=bigtype_rand(1,6),r2=bigtype_rand(1,6);
    bigtype_srand(12345);
    l_int s1=bigtype_rand(1,6),s2=bigtype_rand(1,6);
    ckB("rng reproduce",r1==s1&&r2==s2);
    ckB("rng range",r1>=l_int(1)&&r1<=l_int(6)&&r2>=l_int(1)&&r2<=l_int(6));
    l_int big=bigtype_rand_bits(500);
    ckB("rng bits",!big.isNeg()&&big.bitLength()<=500);
    l_float u=bigtype_rand_float(12);
    ckB("rng float",!u.isNeg()&&u<l_float(1));
    l_int lo("-100000000000000000000"),hi("100000000000000000000");
    l_int w=bigtype_rand(lo,hi);
    ckB("rng wide",w>=lo&&w<=hi);

    // 字节序列化
    {
        const char* vals[]={"0","1","255","256","-255","123456789012345678901234567890",
                            "-98765432109876543210","-9223372036854775808"};
        for(int i=0;i<8;i++) {
            l_int v(vals[i]);
            l_int back=bigtype_from_bytes(bigtype_to_bytes(v));
            ckB(vals[i],back==v);
        }
    }

    // numeric_limits / hash（模板元信息与容器可用性）
    ckB("nl integer",std::numeric_limits<l_int>::is_integer);
    ckB("nl unbounded",!std::numeric_limits<l_int>::is_bounded);
    ckB("nl float",!std::numeric_limits<l_float>::is_integer);
    {
        std::size_t h1=std::hash<l_int>()(l_int(42));
        std::size_t h2=std::hash<l_int>()(l_int(42));
        ckB("hash stable",h1==h2);
    }
}

#ifdef BIGTYPE_HAS_FORMAT
static void testFormat() {
    ckS("fmt plain",std::format("{}",l_int(1234)),"1234");
    ckS("fmt big",std::format("{}",l_int("123456789012345678901234567890")),
        "123456789012345678901234567890");
    ckS("fmt x",std::format("{:x}",l_int(255)),"ff");
    ckS("fmt #x",std::format("{:#x}",l_int(255)),"0xff");
    ckS("fmt #X",std::format("{:#X}",l_int(255)),"0XFF");
    ckS("fmt b",std::format("{:b}",l_int(10)),"1010");
    ckS("fmt >10",std::format("{:>10}",l_int(42)),"        42");
    ckS("fmt <8",std::format("{:<8}",l_int(42)),"42      ");
    ckS("fmt ^9",std::format("{:^9}",l_int(-255)),"  -255   ");
    ckS("fmt +",std::format("{:+}",l_int(7)),"+7");
    ckS("fmt 08",std::format("{:08}",l_int(-42)),"-0000042");
    ckS("fmt #010x",std::format("{:#010x}",l_int(255)),"0x000000ff");
    ckS("fmt float",std::format("{}",l_float("3.14159265")),"3.14159265");
    ckS("fmt .2f",std::format("{:.2f}",l_float("3.14159")),"3.14");
    ckS("fmt .2f pad",std::format("{:.2f}",l_float("3")),"3.00");
    ckS("fmt float w",std::format("[{:>12}]",l_float("3.14159265")),"[  3.14159265]");
}
#endif

int main() {
    std::printf("bigtype.h %s  (C++ standard %ld)\n",BIGTYPE_VERSION,(long)BIGTYPE_CPLUSPLUS);
    testCore();
    testMath();
    testUtility();
#ifdef BIGTYPE_HAS_FORMAT
    testFormat();
#endif

    std::printf("checks=%d fails=%d\n",g_checks,g_fails);
    return g_fails? 1 : 0;
}
