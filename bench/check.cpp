#include "../firmware/src/features.h"
extern "C" int check(const char* fen,const char* m,const char* after){
 policy::Board b,a,expect;
 return b.load(fen)&&a.apply(b,m)&&expect.load(after)&&!memcmp(a.p,expect.p,sizeof(a.p));
}
