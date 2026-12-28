#pragma once
#include <cmath>
#include <cstring>
#include <algorithm>
namespace policy {
constexpr int F=32, MAXMOVES=218;
struct Board {
 int p[64]={}, atk[2][64]={};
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
  if(n!=64)return false;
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
 int danger(int c)const{
  int loss=0;
  for(int i=0;i<64;i++)if(p[i]&&((p[i]-1)/6)==c&&type(i)!=6)loss=std::max(loss,risk(c,i));
  return loss;
 }
};
inline int square(const char* m){return (m[0]<'a'||m[0]>'h'||m[1]<'1'||m[1]>'8')?-1:m[0]-'a'+8*('8'-m[1]);}
inline float center(int s){return 7-std::abs(s%8-3.5f)-std::abs(s/8-3.5f);}
inline bool features(const Board& b,const char* move,const char* fen,float *x){
 Board a;
 int i=square(move),j=square(move+2);
 if(i<0||j<0||!b.p[i]||!a.load(fen))return false;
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
 memcpy(x,f,sizeof(f));return true;
}
}
