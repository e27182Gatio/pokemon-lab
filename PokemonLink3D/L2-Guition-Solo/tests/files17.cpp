// Exercise the exact firmware parser, box writes and SD browser on a virtual card.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <fcntl.h>
#include "receipt15.h"
using namespace plbox;
using std::min;
static std::map<std::string,std::vector<uint8_t>> card;
struct FsFile{
 std::string path;
 int offset=0;
 explicit operator bool()const{return isDirectory()||card.count(path);}
 bool isDirectory()const{return path=="/IMPORT"||path=="/PL15"||path=="/PL17"||path=="/USB";}
 size_t getName(char*dest,size_t n){return snprintf(dest,n,"%s",path.substr(path.rfind('/')+1).c_str());}
 bool openNext(FsFile*dir,int){
  int k=0;
  for(auto& row:card)if(row.first.find(dir->path+"/")==0&&k++==dir->offset){
   path=row.first;dir->offset++;return true;
  }
  return false;
 }
 size_t write(uint8_t*b,size_t n){auto&v=card[path];v.insert(v.end(),b,b+n);return n;}
 bool seekSet(unsigned n){offset=n;return n<=size();}
 void close(){}
 size_t size()const{return card.at(path).size();}
 int read(void*d,int n){if(offset+n>size())return -1;memcpy(d,card.at(path).data()+offset,n);offset+=n;return n;}
};
struct {
 FsFile open(const char*p,int flags){if(flags&O_CREAT)card[p]={};return {p};}
 bool mkdir(const char*,bool=true){return true;}
 bool remove(const char*p){return card.erase(p);}
 bool rename(const char*p,const char*q){if(!card.count(p)||card.count(q))return false;card[q]=card[p];return remove(p);}
 bool exists(const char*p){return bool(FsFile{p});}
}disk;
struct Memory:Backend{bool commit(const State&s)override{return valid(s);}} memory;
static Box box(memory);
static Receipt15 incoming15;
bool store15(){
 if(!incoming15.complete())return false;
 char path[40];snprintf(path,sizeof path,"/PL15/%08X.PA9",incoming15.hash);
 std::vector<uint8_t> b(incoming15.bytes,incoming15.bytes+incoming15.length);
 return card.emplace(path,b).first->second==b;
}
static int bank=1,selected=0,view=0,moving=-1,last=0;
static char notice[48];
static bool mounted=true,ready=true,active=true,linked15=false;
static int MINT,BG,FG,PANEL,MUTED,GOLD;
struct{template<class...T>void drawRect(T...){}template<class...T>void fillTriangle(T...){}template<class...T>void fillRoundRect(T...){}template<class...T>void drawRoundRect(T...){}template<class...T>void fillRect(T...){}}canvas;
void drawBox(){}
void txt(int,int,int,int,const char*){}
void sendBand(int y,int h){assert(h<=48&&y+h<=240);}
void bottom14(const char*,const char*,const char*){}
void icon(int,int,Pokemon&,int,int){}
const char* nameOf(uint16_t){return "TEST";}
int dex(uint16_t i){return i;}
void yield(){}
static unsigned now21=1;int millis(){return now21;}
struct {void println(const char*s){puts(s);}template<class...Args>void printf(const char*f,Args...a){std::printf(f,a...);}}Serial;
#include "files17.h"
#include "usb18.h"
static int target=0,icons=0;
static bool confirming=false,moveMode=false;
void scan14(){}
void relocate(int){}
void drawDex(int,int,int d,bool,int=1){assert(d==158);icons++;}
#include "library19.h"
static int stage15=0;
struct{unsigned getUInt(const char*,unsigned v){return v;}void putUInt(const char*,unsigned){}}prefs;
static const char*nature_names[25]={};
#include "crystal20.h"
#include "bridge21.h"
static void test20(){
 using namespace crystal;
 for(auto&str:nature_names)str="TEST";
 for(auto file:{"DEX20.BIN","CRYS20.BIN"}){
  std::string path=std::string("/USB/")+file;
  std::ifstream f("../../../dist200"+path,std::ios::binary);
  if(f)card[path]=std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
 }
 init();view=15;draw();gesture(80,100,0,0,30);assert(view==12);draw();
 gesture(210,50,0,0,0);assert(view==16);draw();
 gesture(100,55,-112,0,0);assert(gamePage==1);draw();
 gesture(100,170,0,0,0);assert(view==13);
 gesture(15,46,0,0,0);gesture(256,53,0,0,0);assert(view==14);
 if(loaded){assert(mon.d==158);assert(loadArt(158,true,false));}
 for(int i=0;i<4;i++){assert(screen==i);draw();gesture(107,120,-110,1,45);}
 gesture(60,35,0,0,600);assert(rear);draw();
 gesture(152,218,0,0,20);assert(view==17);draw();
 view=0;selected=0;begin(false);assert(mon.d==158&&view==1);draw();
 if(loaded)assert(!strcmp(mon.name,"TOTODILE"));
 puts("PASS Crystal menu, swipe, rear, detail and local handoff");
}
static void test19(){
 view=12;lib19::menu();
 lib19::tap(40,45);assert(view==0);
 lib19::grid(false);assert(lib19::pages()==1);
 lib19::tap(12,50);assert(view==0);
 lib19::tap(270,50);assert(view==1);
 view=0;lib19::tap(270,98);assert(moving==0);
 lib19::tap(260,215);lib19::tap(260,215);assert(selected==24);
 lib19::tap(210,162);assert(selected==24);
 lib19::tap(150,222);assert(view==12&&moving==-1);
 for(int i=0;i<25;i++){
  std::vector<uint8_t> raw(328);
  raw[6]=raw[8]=158;
  card["/PL15/test"+std::to_string(i)+".pa9"]=raw;
 }
 auto original=card;
 lib19::tap(220,50);assert(view==13&&lib19::total==25);
 lib19::grid(true);assert(icons==12);
 lib19::tap(300,217);lib19::tap(300,217);lib19::grid(true);
 assert(lib19::page==2&&icons==13);
 lib19::tap(8,50);lib19::tap(246,50);
 assert(view==14&&files17::validFile);
 files17::draw();lib19::tap(10,222);assert(view==13&&lib19::page==2);
 assert(card==original);puts("PASS 1.9 PK3 and PA9 grid, touch, paging, preservation");
}
int main(int argc,char**argv){
 using namespace files17;
 if(argc==2){
  std::ifstream f(argv[1],std::ios::binary);
  card["/IMPORT/test.pk3"]=std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
  open(false);assert(count==1);tap(4,48);draw();
  if(!validFile){puts(message);return 1;}
  tap(248,218);assert(occupied(box.state)==1);open(false);tap(4,48);tap(248,218);assert(occupied(box.state)==1);
  printf("PASS SD species=%u len=%u\n",item.p.species,item.size);
  test19();test20();
  return 0;
 }
 std::string cmd;
 while(std::getline(std::cin,cmd)){
  if(cmd=="HELLO"){active=true;puts("OK HELLO");}
  else if(cmd=="ACCEPT"||cmd=="DECLINE"){
    assert(view==18);now21+=900;bridge21::draw();bridge21::tap(cmd=="ACCEPT"?260:12,217,0,0,100);bridge21::draw();puts("OK");
  }else if(cmd=="WAIT"){now21+=91000;bridge21::tick(now21);puts("OK");}
  else if(cmd=="COUNT"){printf("COUNT %d\n",int(card.size()));}
  else if(bridge21::command(cmd.c_str())){}
  else if(cmd=="PICK20"){
   active=false;lib19::za(0);lib19::pick=0;crystal::begin(true);assert(view==14);
   crystal::gesture(159,225,0,0,35);assert(view==17);puts("OK PICK");
  }else if(cmd=="CLOSE20"){view=12;puts("OK CLOSE");}
  else if(crystal::export9(cmd.c_str())){}
  else if(cmd=="SEED"){card[usb18::atlas]={1,2};puts("OK");}
  else if(cmd=="CHECK"){assert(card.at(usb18::atlas).size()==2);puts("OK");}
  else if(cmd=="RESTORE"){assert(disk.rename(usb18::atlas,usb18::backup));usb18::recover();puts("OK");}
  else if(cmd.find("FS18 ")==0)usb18::command18(cmd.c_str()+5);
  else if(cmd.find("I17 ")==0)usb(cmd.c_str()+4);
  else if(cmd.find("GET ")==0){
   int i=atoi(cmd.c_str()+4);auto&r=box.state.slots[i-1];char buf[201];tohex(r.pk,r.len,buf);
   printf("PK3 %d %08X %s\n",i,crc32(r.pk,r.len),buf);
  }else if(cmd=="PA9"){
   open(true);draw();assert(count==2);tap(4,56);draw();assert(validFile);
   card["/IMPORT/a.pa9"]=card.begin()->second;
   open(false);tap(0,50);assert(validFile);card["/IMPORT/a.pa9"][8]^=1;
   tap(230,204);assert(!validFile);puts("OK PA9");
  }else abort();
  fflush(stdout);
 }
}
