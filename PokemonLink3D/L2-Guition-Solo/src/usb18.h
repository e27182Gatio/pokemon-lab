#pragma once
namespace usb18 {
static const char *atlas="/PL17/ATLAS.BIN", *backup="/PL17/OLD18.BAK";
static FsFile stream;
static char target[100],temp[112];
static uint32_t length,offset,expected,stamp;
static bool busy=false;
static void stop(){
 if(busy){stream.close();disk.remove(temp);}
 busy=false;
}
static void recover(){
 if(!disk.exists(atlas)&&disk.exists(backup))disk.rename(backup,atlas);
}
static bool safe(const char*p){
 if(strlen(p)>96||strncmp(p,"/USB/",5)&&strncmp(p,"/IMPORT/",8))return false;
 for(const char*s=p+1;*s;){
  size_t n=strcspn(s,"/");
  if(!n||n>48||*s=='.'||s[n-1]=='.'||n!=strspn(s,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-."))
   return false;
  s+=n;if(*s=='/'&&!*++s)return false;
 }
 return true;
}
static bool folder(const char*p){
 if(!strcmp(p,"/USB")||!strcmp(p,"/IMPORT")||safe(p))return disk.exists(p)||disk.mkdir(p,true);
 return false;
}
static bool verify(const char*p,uint32_t n,uint32_t want){
 FsFile f=disk.open(p,O_RDONLY);
 if(!f||f.isDirectory()||f.size()!=n)return false;
 uint8_t buf[548];uint32_t c=~0u;
 while(n){
  int k=n>sizeof buf?sizeof buf:n;
  if(f.read(buf,k)!=k)return false;
  for(int i=0;i<k;i++){
   c^=buf[i];
   for(int b=0;b<8;b++)c=(c>>1)^((0u-(c&1))&0xedb88320u);
  }
  n-=k;yield();
 }
 return ~c==want;
}
static bool install(){
 stream.close();
 if(!verify(temp,length,expected))return false;
 bool replacing=disk.exists(target);
 if(replacing){
  if(strcmp(target,atlas))return false;
  if(disk.exists(backup)&&!disk.remove(backup))return false;
  if(!disk.rename(atlas,backup))return false;
 }
 if(!disk.rename(temp,target)){recover();return false;}
 busy=false;
 return true;
}
static void command18(const char*s){
 stamp=millis();
 if(!strcmp(s,"CANCEL")){stop();Serial.println("OK CANCEL");return;}
 if(busy){
  if(!strcmp(s,"SAVE")){
   if(offset==length&&install()){
    Serial.printf("OK SAVED %08X\n",unsigned(expected));
    if(!strcmp(target,atlas)){view=0;drawBox();}
   }else{stop();Serial.println("ERR SAVE");}
   return;
  }
  unsigned pos;char data[241],extra;
  if(sscanf(s,"DATA %u %240s %c",&pos,data,&extra)==2&&pos==offset){
   size_t n=strlen(data);uint8_t buf[120];
   if(n%2==0&&offset+n/2<=length&&strspn(data,"0123456789abcdefABCDEF")==n){
    for(size_t i=0;i<n;i+=2)buf[i/2]=plsim::hex(data[i])*16+plsim::hex(data[i+1]);
    if(stream.write(buf,n/2)==n/2){offset+=n/2;Serial.printf("OK DATA %u\n",unsigned(offset));return;}
   }
  }
  stop();Serial.println("ERR BLOCK");return;
 }
 char path[100],extra;unsigned n,h;
 if(sscanf(s,"MKDIR %96s %c",path,&extra)==1&&folder(path)){
  FsFile d=disk.open(path,O_RDONLY);
  Serial.println(d&&d.isDirectory()?"OK MKDIR":"ERR DIR");return;
 }
 if(sscanf(s,"LIST %96s %c",path,&extra)==1&&(safe(path)||!strcmp(path,"/USB")||!strcmp(path,"/IMPORT")||!strcmp(path,"/PL17")||!strcmp(path,"/PL15"))){
  FsFile dir=disk.open(path,O_RDONLY),entry;
  if(!dir||!dir.isDirectory()){Serial.println("ERR DIR");return;}
  while(entry.openNext(&dir,O_RDONLY)){
   char name[256]={};entry.getName(name,sizeof name);
   for(char*p=name;*p;p++)if(*p<32||*p>126)*p='?';
   Serial.printf("ITEM %s %u %s\n",entry.isDirectory()?"DIR":"FILE",unsigned(entry.size()),name);entry.close();yield();
  }
  Serial.println("OK LIST");return;
 }
 if(sscanf(s,"PUT %u %8x %96s %c",&n,&h,path,&extra)==3&&n<=8388608){
  bool art=!strcmp(path,atlas);
  if(art){
   if(n!=423056||h!=0x5931e198||(!disk.exists("/PL17")&&!disk.mkdir("/PL17"))){Serial.println("ERR ATLAS");return;}
   recover();
  }else if(!safe(path)){Serial.println("ERR PATH");return;}
  if(disk.exists(path)){
   if(verify(path,n,h)){Serial.println("OK SAME");return;}
   if(!art){Serial.println("ERR EXISTS");return;}
   FsFile old=disk.open(path,O_RDONLY);
   if(!old||old.isDirectory()){Serial.println("ERR ATLAS");return;}
  }
  strcpy(target,path);strcpy(temp,path);strcpy(strrchr(temp,'/')+1,".PL18.TMP");
  if(disk.exists(temp)&&!disk.remove(temp)){Serial.println("ERR TEMP");return;}
  stream=disk.open(temp,O_WRONLY|O_CREAT|O_EXCL);
  if(!stream){Serial.println("ERR OPEN");return;}
  length=n;expected=h;offset=0;busy=true;Serial.println("OK READY");return;
 }
 Serial.println("ERR USB18");
}
}
