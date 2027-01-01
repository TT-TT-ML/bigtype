// 宏开关组合编译/运行测试：BIGTYPE_NO_IOSTREAM / BIGTYPE_NO_SHORT_ALIAS
// 本文件不使用任何 <iostream> / <format>，因此可在关闭流支持时编译。
#include "bigtype.h"

#include <cstdio>
#include <string>

int main() {
    int fails=0;
    l_int a("123456789012345678901234567890");
    if((a*l_int(3)).c_str()!=std::string("370370367037037036703703703670")) { ++fails; std::printf("FAIL mul\n"); }
    if((l_int(1)<<100).c_str()!=std::string("1267650600228229401496703205376")) { ++fails; std::printf("FAIL shl\n"); }
    if(l_int(255).toHex()!=std::string("0xff")) { ++fails; std::printf("FAIL hex\n"); }
    char t[64];
    bigtype_snprintf(t,sizeof t,"%bf",l_float("2.5"));
    if(std::string(t)!="2.5") { ++fails; std::printf("FAIL printf bf\n"); }
    if(std::string(sqrt(l_float(2),30).c_str()).substr(0,4)!=std::string("1.41")) { ++fails; std::printf("FAIL sqrt\n"); }
#ifdef BIGTYPE_NO_IOSTREAM
    std::printf("mode: NO_IOSTREAM");
#else
    std::printf("mode: iostream-on");
#endif
#ifdef BIGTYPE_NO_SHORT_ALIAS
    std::printf(" + NO_SHORT_ALIAS");
#else
    std::printf(" + short-alias-on");
#endif
    std::printf(" fails=%d\n",fails);
    return fails? 1 : 0;
}
