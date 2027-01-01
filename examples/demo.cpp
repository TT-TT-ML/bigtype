// README 中的示例汇总，确保文档里的每一句都能编译并得到所写的结果。
#include "bigtype.h"

#include <cstdio>
#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <unordered_set>
#include <vector>

#ifdef BIGTYPE_HAS_FORMAT
#  include <format>
#endif

static int fails=0;
static void chk(const char* n,const std::string& got,const std::string& want) {
    if(got!=want) { ++fails; std::printf("FAIL %-22s got=[%s] want=[%s]\n",n,got.c_str(),want.c_str()); }
}

int main() {
    // ---- 快速开始
    l_int a("123456789012345678901234567890");
    l_int b=987654321;
    l_int q=a/b;
    chk("a/b",q.c_str(),"124999998873437499901");

    // ---- 1. 基础运算与混合类型
    l_int c=-7LL;
    chk("a+b",(a+b).c_str(),"123456789012345678902222222211");
    chk("a-b",(a-b).c_str(),"123456789012345678900246913569");
    chk("a*c",(a*c).c_str(),"-864197523086419752308641975230");
    chk("a/b",(a/b).c_str(),"124999998873437499901");
    chk("a%b",(a%b).c_str(),"574845669");
    chk("cmp",std::string(a==b? "1":"0"),"0");
    chk("cmp2",std::string(5000>a? "1":"0"),"0");
    chk("shl",(l_int(1)<<200).c_str(),
        "1606938044258990275541962092341162602522202993782792835301376");
    chk("and",((a&b)|(a^c)).toRadix(10,false).size()>0? "1":"0","1");
    chk("not",(~l_int(0)).c_str(),"-1");
    chk("pow",l_int(2).pow(10).c_str(),"1024");
    chk("gcd",l_int(48).gcd(18).c_str(),"6");
    chk("lcm",l_int(4).lcm(6).c_str(),"12");
    chk("abs",l_int(-5).abs().c_str(),"5");
    chk("digitCount",std::to_string(a.digitCount()),"30");
    chk("bitLength",std::to_string(l_int(255).bitLength()),"8");
    chk("toLongLong",std::to_string(l_int("9223372036854775807").toLongLong()),"9223372036854775807");

    // ---- 2. 任意进制
    hex h=255;
    chk("hex",h.toString(),"0xff");
    bit bi="0b1010";
    chk("bit",bi.toString(),"0b1010");
    oct o="777";
    chk("oct",o.toString(),"0o777");
    hex h2=h+1;
    chk("hex+1",h2.toString(),"0x100");
    chk("upper",h.toString(true),"0XFF");
    chk("in10",h.toStringIn(10),"255");
    chk("digits",h.digits(),"ff");
    chk("toLInt",h.toLInt().c_str(),"255");
    l_base<3> t=10;
    chk("base3",t.toString(),"101");

    // ---- 3. 高精度浮点
    l_float x=1;
    l_float y=x.div(3,100);
    chk("1/3",std::string(y.c_str()).substr(0,12),"0.3333333333");
    l_float z("3.14159");
    chk("roundTo4",z.roundTo(4).toString(),"3.142");
    chk("floor",l_float("-2.5").floor().c_str(),"-3");
    chk("ceil",l_float("-2.5").ceil().c_str(),"-2");
    chk("round",l_float("2.5").round().c_str(),"3");
    chk("trunc",trunc(l_float("-2.7")).c_str(),"-2");
    chk("toDouble",(std::abs(y.toDouble()-1.0/3.0)<1e-15)? "1":"0","1");

    // ---- 4. 输出与格式
    {
        std::ostringstream s;
        s<<std::hex<<std::showbase<<std::uppercase<<l_int(255);
        chk("cout hex",s.str(),"0XFF");
    }
    {
        std::ostringstream s;
        s<<std::dec<<std::showpos<<l_int(7);
        chk("cout +",s.str(),"+7");
    }
    {
        std::ostringstream s;
        s<<std::internal<<std::setw(8)<<std::setfill('0')<<l_int(-42);
        chk("cout pad",s.str(),"-0000042");
    }
    {
        std::ostringstream s;
        s<<std::fixed<<std::setprecision(2)<<l_float("3.14159");
        chk("cout fixed",s.str(),"3.14");
    }
#ifdef BIGTYPE_HAS_FORMAT
    {
        std::string s=std::format("{:#010x}  {:.2f}  {:^9}",l_int(255),l_float("3.14159"),l_int(-255));
        chk("format",s,"0x000000ff  3.14      -255   ");
    }
#endif
    chk("str+",std::string("结果: ")+l_int(42),"结果: 42");

    // ---- 5. 容器 / 随机 / 序列化
    {
        std::unordered_set<l_int> seen;
        seen.insert(l_int("123456789012345678901234567890"));
        seen.insert(l_int(7));
        chk("set size",std::to_string(seen.size()),"2");
        chk("set find",std::string(seen.count(l_int(7))? "1":"0"),"1");
    }
    bigtype_srand(2027);
    l_int dice=bigtype_rand(1,6);
    chk("dice range",std::string(dice>=l_int(1)&&dice<=l_int(6)? "1":"0"),"1");
    l_int big=bigtype_rand_bits(512);
    chk("rand bits",std::string(big.bitLength()<=512? "1":"0"),"1");
    l_float u=bigtype_rand_float(30);
    chk("rand float",std::string(u>=l_float(0)&&u<l_float(1)? "1":"0"),"1");
    {
        std::vector<unsigned char> raw=bigtype_to_bytes(big);
        chk("bytes",std::string(bigtype_from_bytes(raw)==big? "1":"0"),"1");
    }
    {
        l_int p("123456789012345678901234567890"),r2(7);
        std::swap(p,r2);
        chk("swap",p.c_str(),"7");
    }

    // ---- printf 格式
    {
        char buf[128];
        bigtype_snprintf(buf,sizeof buf,"%bi | %bx | %bf",l_int("123456789012345678"),
                         l_int(255),l_float("3.25"));
        chk("printf",buf,"123456789012345678 | 0xff | 3.25");
    }
    {
        char buf[128];
        bigtype_snprintf(buf,sizeof buf,"%bd %bo %bb",l_int(255),l_int(255),l_int(255));
        chk("printf bases",buf,"255 0o377 0b11111111");
    }
    {
        char buf[128];
        bigtype_snprintf(buf,sizeof buf,"%bi",hex(255));
        chk("printf hex obj",buf,"0xff");
    }

    // ---- save / get
    {
        const char* fn="bigtype_readme_tmp.txt";
        std::remove(fn);
        l_int("987654321987654321").save(fn,"a",T_LINT);
        l_float("3.5").save(fn,"b",T_LFLOAT);
        l_int   ga=get(fn,"a",T_LINT);
        l_float gb=get(fn,"b",T_LFLOAT);
        chk("get int",ga.c_str(),"987654321987654321");
        chk("get float",gb.toString(),"3.5");
        big_value missing=get(fn,"nope",T_LINT);
        chk("get missing",missing.found? "1":"0","0");
        std::remove(fn);
    }

    // ---- 数学函数
    chk("sqrt2",std::string(sqrt(l_float(2),100).c_str()).substr(0,21),"1.4142135623730950488");
    chk("exp1",std::string(exp(l_float(1),60).c_str()).substr(0,12),"2.7182818284");
    chk("isqrt",isqrt(l_int("1000000000000000000000000")).c_str(),"1000000000000");
    chk("pi80",std::string(bigtype_pi(80).c_str()).substr(0,10),"3.14159265");
    chk("div struct",div(l_int(17),l_int(5)).quot.c_str(),"3");
    chk("div rem",div(l_int(-17),l_int(5)).rem.c_str(),"-2");

    std::printf("readme examples: fails=%d\n",fails);
    return fails? 1 : 0;
}
