// 可移植性专项：先包含 <windows.h>（会带入 min/max 宏），再包含 bigtype.h，
// 并在 using namespace std; 下使用 abs / min / max，验证宏与 ADL 冲突已被隔离。
#include <windows.h>
#include "bigtype.h"

#include <cstdio>
#include <cstring>

using namespace std;

// 头文件内部的 min/max 已用 push_macro/undef 隔离；这里模拟用户自己 #undef 后调用库内模板
#undef min
#undef max

static int fails=0;
static void ck(const char* n,bool ok) { if(!ok) { ++fails; std::printf("FAIL %s\n",n); } }

int main() {
    l_int a("123456789012345678901234567890"),b(7);
    ck("win.h arithmetic",(a*b).c_str()==std::string("864197523086419752308641975230"));
    ck("win.h abs int",abs(l_int(-99))==l_int(99));
    ck("win.h abs float",abs(l_float("-2.5")).toString()=="2.5");
    ck("win.h std::abs int",std::abs(-3)==3);
    ck("win.h min template",min(a,b)==b);
    ck("win.h max template",max(a,b)==a);
    ck("win.h clamp",clamp(l_int(50),l_int(1),l_int(10))==l_int(10));
    ck("win.h printf",std::string([](){ char t[64]; bigtype_snprintf(t,sizeof t,"%bi",l_int(255)); return std::string(t); }())=="255");
    std::printf("windows.h overlap: fails=%d\n",fails);
    return fails? 1 : 0;
}
