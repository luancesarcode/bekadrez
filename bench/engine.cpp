#include "v3/policy.h"
#include "legacy.h"
#define policy oldpolicy
#include "v2/policy.h"
#undef policy
static oldpolicy::Policy old;
static policy::Policy net;
static float scores[218];
extern "C" void start(const char* fen){net.begin(fen);old.begin(fen);}
extern "C" void add(const char* move,char r,const char* fen,int side){
 float score;
 evaluate(fen,score);
 scores[net.n]=r=='M'?1000:r=='D'?0:score*side;
 net.add(move,r,nullptr);old.add(move,r,fen);
}
extern "C" int pick(unsigned seed,float jitter){
 if(jitter==-3)return old.choose(seed,0);
 if(jitter==-2)return old.choose(seed,.35f);
 if(jitter<0)return std::max_element(scores,scores+net.n)-scores;
 return net.choose(seed,jitter);
}
