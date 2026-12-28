#pragma once
#include <cmath>
#include <cstring>
#include <algorithm>
namespace policy {
constexpr int F=96, MAXMOVES=218;
inline int square(const char* m){return (m[0]<'a'||m[0]>'h'||m[1]<'1'||m[1]>'8')?-1:m[0]-'a'+8*('8'-m[1]);}
struct Board {
 int p[64]={}, atk[2][64]={};
 unsigned char count[2][64]={};
 bool load(const char *fen){
  const char* pieces="PNBRQKpnbrqk";
  int n=0;
  for(;*fen && *fen!=' ';fen++){
   if(*fen=='/') {if(n%8)return false;continue;}
   if(*fen>='1'&&*fen<='8'){n+=*fen-'0';continue;}
   const char* ptr=strchr(pieces,*fen);
   if(!ptr||n>=64)return false;
   p[n++]=int(ptr-pieces)+1;
  }
  return n==64&&attacks();
 }
 bool apply(const Board& b,const char *m){
  int i=square(m),j=square(m+2);
  if(i<0||j<0||!b.p[i])return false;
  memcpy(p,b.p,sizeof(p));
  int t=type(i);
  if(t==1 && i%8!=j%8 && !p[j])p[i/8*8+j%8]=0;
  if(t==6 && abs(i-j)==2){
   int r=i/8*8+(j>i?7:0);
   p[(i+j)/2]=p[r];p[r]=0;
  }
  p[j]=p[i];p[i]=0;
  if(m[4]){
   const char* roles="nbrq";
   const char* s=strchr(roles,m[4]);
   if(!s||t!=1)return false;
   p[j]+=int(s-roles)+1;
  }
  return attacks();
 }
 bool attacks(){
  for(int i=0;i<64;i++)if(p[i]){
   int c=(p[i]-1)/6,t=type(i),v=val(i);
   for(int dx=-2;dx<=2;dx++)for(int dy=-2;dy<=2;dy++){
    int d=abs(dx)+abs(dy);
    if(!d)continue;
    if(t==2){if(d!=3)continue;}
    else if(abs(dx)>1||abs(dy)>1||(t==1&&(dy!=(c?1:-1)||!dx))||
       (t==3&&d!=2)||(t==4&&d!=1))continue;
    for(int x=i%8+dx,y=i/8+dy;x>=0&&x<8&&y>=0&&y<8;x+=dx,y+=dy){
     int j=x+y*8;
     count[c][j]++;
     int& a=atk[c][j];
     if(!a||v<a)a=v;
     if(p[j]||t<=2||t==6)break;
    }
   }
  }
  return true;
 }
 int type(int i)const{return p[i]?(p[i]-1)%6+1:0;}
 int val(int i)const{const int v[]={0,1,3,3,5,9,12};return v[type(i)];}
 int risk(int c,int i)const{
  if(!atk[1-c][i])return 0;
  return std::max(0,val(i)-(atk[c][i]?atk[1-c][i]:0));
 }
 // Avaliação estática de trocas na mesma casa. Remove o atacante
 // mais barato e revela raios de bispos, torres e damas.
 int exchange(int sq,int side)const{
  if(!atk[side][sq]||type(sq)==6)return 0;
  int board[64],g[33]={val(sq)},depth=0;
  memcpy(board,p,sizeof(p));
  const int cost[]={0,1,3,3,5,9,100};
  while(depth<31){
   int least=101,best=-1;
   for(int k=0;k<64;k++){
    if(!board[k]||k==sq||(board[k]-1)/6!=side)continue;
    int t=(board[k]-1)%6+1;
    if(cost[t]>=least)continue;
    int dx=sq%8-k%8,dy=sq/8-k/8,ax=abs(dx),ay=abs(dy);
    if(t==1){if(ax!=1||dy!=(side?1:-1))continue;}
    else if(t==2){if(ax*ay!=2)continue;}
    else if(t==6){if(ax>1||ay>1)continue;}
    else{
     if(!((t!=4&&ax==ay)||(t!=3&&(!ax||!ay))))continue;
     int step=(dx>0)-(dx<0)+8*((dy>0)-(dy<0)),s=k+step;
     while(s!=sq&&!board[s])s+=step;
     if(s!=sq)continue;
    }
    best=k;least=cost[t];
    if(least==1)break;
   }
   if(best<0)break;
   board[best]=0;
   g[depth+1]=least-g[depth];depth++;side^=1;
   if(least==100&&depth>1&&g[depth-1]>50)break;
  }
  while(depth>1){depth--;g[depth-1]=std::min(g[depth-1],-g[depth]);}
  return std::max(0,g[0]);
 }
 int danger(int c)const{
  int loss=0;
  for(int i=0;i<64;i++)if(p[i]&&((p[i]-1)/6)==c&&type(i)!=6)loss=std::max(loss,risk(c,i));
  return loss;
 }
};

inline float center(int s){return 7-std::abs(s%8-3.5f)-std::abs(s/8-3.5f);}
inline bool features(const Board& b,const char* move,const char* fen,float *x){
 Board a;
 int i=square(move),j=square(move+2);
 if(i<0||j<0||!b.p[i]||!(fen?a.load(fen):a.apply(b,move)))return false;
 int c=(b.p[i]-1)/6,t=b.type(i),enemy=1-c;
 int gain=b.val(j)+(t==1&&i%8!=j%8&&!b.p[j])+a.val(j)-b.val(i);
 int loss=a.danger(c), check=0, mobility=0, king=0, pressure=0;
 for(int s=0;s<64;s++){
  mobility+=!!a.atk[c][s]-!!b.atk[c][s];
  if(a.type(s)==6 && (a.p[s]-1)/6==enemy){
   check=!!a.atk[c][s];king=s;
  }
  if(a.p[s]&&(a.p[s]-1)/6==enemy&&a.atk[c][s])pressure++;
 }
 int y=c?i/8:7-i/8, z=c?j/8:7-j/8;
 float f[F]={1,gain/4.f,loss/4.f,(gain-loss)/4.f,float(check),a.risk(c,j)/4.f,
  b.risk(c,i)/4.f,a.danger(enemy)/4.f,float(!!a.atk[c][j]),float(!!a.atk[enemy][j]),
  center(j)/6,(center(j)-center(i))/6,y/7.f,z/7.f,float(t==6&&abs(i-j)==2),
  float((t==2||t==3)&&y==0),mobility/6.f,pressure/5.f,float(t==1&&z>=5),
  float(t==1),float(t==2),float(t==3),float(t==4),float(t==5),float(t==6),
  float(gain>0),float(loss>gain),float(gain>loss),float(b.atk[enemy][i]>0),
  (abs(king%8-j%8)+abs(king/8-j/8))/14.f,float(t==1&&z-y==2),float(t==1&&z==7)};
 int ownKing=0,material=0,phase=0,threat=0,fork=0,exposed=0,devel=0;
 int doubled=0,passed=1,isolated=1,defenders=0,control=0,enemyMob=0;
 for(int s=0;s<64;s++){
  enemyMob+=!!a.atk[enemy][s]-!!b.atk[enemy][s];
  control+=(a.count[c][s]-b.count[c][s])*(center(s)>=4);
  if(!a.p[s])continue;
  int side=(a.p[s]-1)/6;
  int kind=a.type(s), val=a.val(s);
  material+=(side==c?val:-val);
  if(kind!=6&&kind!=1)phase+=val;
  if(side==c){
   if(kind==6)ownKing=s;
   if(kind==1 && s!=j){
    if(s%8==j%8)doubled++;
    if(abs(s%8-j%8)==1)isolated=0;
   }
   if((kind==2||kind==3)&&s/8==(c?0:7))devel++;
   if(a.atk[enemy][s]&&!a.atk[c][s])exposed++;
   if(a.atk[c][s])defenders++;
  }else{
   if(kind==1&&abs(s%8-j%8)<=1&&(c?s/8>j/8:s/8<j/8))passed=0;
   if(kind!=6){
    int r=a.risk(enemy,s);
    if(r>threat){fork=threat;threat=r;}
    else fork=std::max(fork,r);
   }
  }
 }
 auto zone=[](const Board& pos,int sq,int who){
  int total=0;
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   int x=sq%8+dx,y=sq/8+dy;
   if(x>=0&&x<8&&y>=0&&y<8)total+=pos.count[who][8*y+x];
  }
  return total;
 };
 int force=a.count[c][j]-a.count[enemy][j];
 float extras[]={
  material/12.f,phase/64.f,threat/5.f,fork/4.f,exposed/3.f,devel/4.f,
  float(t==1&&doubled),float(t==1&&passed),float(t==1&&isolated),defenders/12.f,
  control/5.f,enemyMob/5.f,a.count[c][j]/3.f,a.count[enemy][j]/3.f,force/3.f,
  float(a.atk[c][j]==1),float(a.atk[enemy][j]==1),a.atk[enemy][j]/9.f,
  float(a.atk[enemy][j]&&a.atk[enemy][j]<a.val(j)),float(a.atk[enemy][j]&&!a.atk[c][j]),
  float(t==4&&z==6),float(t==1&&z>=4&&passed),float(t==1&&(i%8==3||i%8==4)),
  float(b.atk[enemy][j]==0),float(a.type(j)==6&&phase<15),
  zone(a,king,c)/10.f,(zone(a,king,c)-zone(b,king,c))/5.f,
  zone(a,ownKing,enemy)/10.f,zone(a,ownKing,c)/10.f,
  (abs(ownKing%8-king%8)+abs(ownKing/8-king/8))/14.f,
  float(gain>0&&a.val(j)<=gain),float(check&&loss<=gain)
 };
 static_assert(sizeof(extras)==32*sizeof(float),"features");
 memcpy(f+32,extras,sizeof(extras));
 int attack=0,second=0,hanging=0,unsafe=0,freeSquares=0,flight=0;
 int moved=a.exchange(j,enemy), balance=0,minor=0,connected=0;
 for(int s=0;s<64;s++){
  if(abs(s%8-king%8)<=1&&abs(s/8-king/8)<=1&&!a.atk[c][s]&&(!a.p[s]||(a.p[s]-1)/6==c))flight++;
  if(!a.p[s]){freeSquares+=!!a.atk[c][s]&&!a.atk[enemy][s];continue;}
  if((a.p[s]-1)/6==c){
   int r=a.exchange(s,enemy);
   hanging=std::max(r,hanging); unsafe+=r>0;
   if(a.type(s)==1&&abs(s%8-j%8)==1&&abs(s/8-j/8)<=1)connected++;
   if(a.type(s)==2||a.type(s)==3)minor++;
  }else{
   int r=a.exchange(s,c);
   if(r>attack){second=attack;attack=r;}
   else second=std::max(second,r);
  }
  balance+=a.count[c][s]-a.count[enemy][s];
 }
 int delta=gain-hanging;
 auto dist=[](int u,int v){return std::max(abs(u%8-v%8),abs(u/8-v/8));};
 float more[]={
  moved/5.f,hanging/5.f,attack/5.f,second/4.f,delta/5.f,(gain-moved)/5.f,
  float(delta<0),float(delta>0),float(gain>0&&delta==0),float(moved>0),
  float(attack>0),float(attack>0&&second>0),unsafe/3.f,freeSquares/16.f,flight/6.f,
  float(!flight),float(check&&!flight),float(check&&delta>=0),
  float(t==1&&connected),minor/4.f,balance/16.f,dist(ownKing,king)/7.f,
  float(a.type(j)==4||a.type(j)==5),float(t==1&&j%8>=2&&j%8<=5),
  float(t==6&&phase<=10),float(t==6&&phase<=10)*(dist(i,king)-dist(j,king)),
  center(king)/6,center(ownKing)/6,float(phase<7&&material>0),float(c?j/8:7-j/8)/7,
  float(j%8==0||j%8==7),float(phase<15&&t==1&&passed)
 };
 static_assert(sizeof(more)==32*sizeof(float),"extended features");
 memcpy(f+64,more,sizeof(more));
 memcpy(x,f,sizeof(f));return true;
}
}
