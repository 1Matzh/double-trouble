#include <fstream>
#include <vector>
#include "../native/pose.hpp"
#include <cassert>
#include <cstdio>
#include <string>
#include <map>
using namespace dt;
static Scratch s;
int main(){
 constexpr int count=596;
 static unsigned char blob[0x28420]{};
 FILE* f=nullptr;fopen_s(&f,".dev/shoulder-rig.bin","rb");
 if(!f || fread(blob,1,sizeof blob,f)!=sizeof blob)return 10;
 fclose(f);
 std::map<std::string,int> names;
 static Record rec[count]{};
 static float frame[count*12];
 Map m{};
 for(int i=0;i<count;i++){
  auto p=blob+0x110+i*80;
  uint32_t idx;
  memcpy(&idx,p+48,4);
  idx&=0xfffffff;
  if(idx>=sizeof blob || !memchr(blob+idx,0,sizeof blob-idx))return 11;
  std::string name((char*)(blob+idx));
  for(auto& c:name)c=char(tolower(c));
  names[name]=i;
  s.slot[i]=i;
  memcpy(&s.bones[i].rest,p,48);
  short parent;
  memcpy(&parent,p+70,2);
  s.bones[i].parent=parent;
  rec[i]={uint16_t(i*12+4),uint16_t(i*12),uint16_t(i*12+8),{}};
  memcpy(frame+i*12,p,48);
 }
 for(char side:{'r','l'}){
  for(int j=0;j<19;j++){
   const char* labels[]={"clavicle","upperarm","forearm","hand"};
   char name[64];
   if(j<4)sprintf_s(name,"skel_%c_%s",side,labels[j]);
   else sprintf_s(name,"skel_%c_finger%d%d",side,(j-4)/3,(j-4)%3);
   if(!names.count(name))return 12;
   (side=='r'?m.right:m.left)[j]=names.at(name);
  }
  for(int j=0;j<branchCount;j++){
   char name[64];
   sprintf_s(name,shoulder[j].name,side);
   if(!names.count(name))return 13;
   (side=='r'?m.branch[j].right:m.branch[j].left)=names.at(name);
  }
 }
 for(int i=0;i<3;i++)m.rib[i]=names.at(ribs[i]);
 for(int i=0;i<3;i++)m.anchor[i]=names.at(anchors[i]);
 for(const char* clip:{"walk","run","idle","aim"}){
  std::map<unsigned,int> ids;
  for(auto &[key,i]:names){
    unsigned h=0;for(unsigned char c:key){h+=c;h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;ids[h]=i;
  }
  std::map<int,std::map<int,V>> keys;
  std::ifstream in(std::string(".dev/clipstudy/")+clip+".tracks");
  unsigned id;float sec;V v;
  while(in>>id>>sec>>v.x>>v.y>>v.z>>v.w)
   if(ids.count(id)) keys[ids.at(id)][int(std::round(sec*30))]=v;
  int tracks=0;
  for(int i:m.right)if(keys.count(i))tracks++;
  float peak=0;
  if(tracks!=19){printf("%s tracks=%d\n",clip,tracks);return 14;}
  int frames=0;
  std::ofstream out(std::string(".dev/clipstudy/")+clip+".arms");
  out.precision(9);
  for(auto [k,q]:keys.at(m.right[1])){
    for(int i=0;i<count;i++)memcpy(frame+12*i,&s.bones[i].rest,48);
    for(auto &[i,curve]:keys){
     auto it=curve.upper_bound(k);
     if(it!=curve.begin())memcpy(frame+12*i,&std::prev(it)->second,16);
    }
    int err=prepare(s,m,count,frame,rec);
    if(err){printf("invalid %s %d %d\n",clip,k,err);return 17;}
    if(k!=frames++)return 15;
    for(auto &[name,i]:names)for(int j=0;j<19;j++)if(i==m.left[j] || i==m.right[j]){
      const auto& r=s.frame[i*3];
      out<<k<<" "<<name<<" "<<r.x<<" "<<r.y<<" "<<r.z<<" "<<r.w<<"\n";
    }
    if(!out)return 16;
    peak=std::fmax(peak,s.wristError);
    for(int i:m.right)assert(!memcmp(frame+i*12,s.frame+i*3,48));
  }
  printf("%s frames=%d driven=%d wristMm=%.3f\n",clip,frames,tracks,peak);
 }
}

