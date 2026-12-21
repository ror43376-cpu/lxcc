/* lxcc kernel - freestanding, no libraries */
typedef unsigned char u8; typedef unsigned short u16;
typedef unsigned int u32; typedef unsigned long long u64;

#define MAXU 4
#define MAXN 64
#define NAME 16
#define DATA 256
#define DATA_LBA 128
#define RED 0x0C
#define WHITE 0x0F
#define GREY 0x07

struct user { char name[NAME]; u32 salt; u64 hash; u8 used; };
struct node { u8 used, dir, owner; signed char parent; char name[NAME]; char data[DATA]; };
struct store { char magic[8]; struct user u[MAXU]; struct node n[MAXN]; u8 autologin; /* user index + 1, 0 = off */ };
static union { struct store s; u8 raw[((sizeof(struct store)+511)/512)*512]; } disk;
#define S disk.s
#define SECTORS (sizeof(disk.raw)/512)

static int me, cwd = -1, persist;

void *memset(void *d,int c,unsigned long n){u8*p=d;while(n--)*p++=c;return d;}
void *memcpy(void *d,const void*s,unsigned long n){u8*p=d;const u8*q=s;while(n--)*p++=*q++;return d;}
static int len(const char*s){int n=0;while(s[n])n++;return n;}
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void copy(char*d,const char*s,int max){int i=0;for(;s[i]&&i<max-1;i++)d[i]=s[i];d[i]=0;}

#ifdef HOSTTEST
#include "hostio.h"
#else
static inline void outb(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline u8 inb(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void outw(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static inline u16 inw(u16 p){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static inline u32 ticks(void){u32 a,d;__asm__ volatile("rdtsc":"=a"(a),"=d"(d));return a;}

/* ---------- serial console (COM1) ---------- */
static int com;
static void serial_init(void){
    outb(0x3FF,0x5A); com=inb(0x3FF)==0x5A;
    outb(0x3F9,0);outb(0x3FB,0x80);outb(0x3F8,3);outb(0x3F9,0);
    outb(0x3FB,3);outb(0x3FA,0xC7);outb(0x3FC,0x0B);
}
static void tx(const char*p){
    if(!com)return;
    for(;*p;p++){for(int i=0;i<100000&&!(inb(0x3FD)&0x20);i++);outb(0x3F8,*p);}
}
static void serial_put(char c,u8 col){
    static u8 last=0xFF;
    char one[2]={c,0};
    if(c=='\n'){tx("\r\n");return;}
    if(c=='\b'){tx("\b \b");return;}
    if(col!=last){last=col;tx(col==0x0C?"\033[0;1;31m":col==0x09?"\033[0;1;34m":col==0x0F?"\033[0;1;37m":"\033[0m");}
    if((u8)c==0xDA)tx("\xE2\x94\x8C");
    else if((u8)c==0xC4)tx("\xE2\x94\x80");
    else if((u8)c==0xC0)tx("\xE2\x94\x94");
    else tx(one);
}

/* ---------- VGA screen ---------- */
static volatile u16 *const vga=(u16*)0xB8000;
static int cur;
static void cursor(void){outb(0x3D4,14);outb(0x3D5,cur>>8);outb(0x3D4,15);outb(0x3D5,cur&255);}
static void clear(void){tx("\033[2J\033[3J\033[H");for(int i=0;i<2000;i++)vga[i]=0x0720;cur=0;cursor();}
static void putc_(char c,u8 col){
    serial_put(c,col);
    if(c=='\n') cur+=80-cur%80;
    else if(c=='\b'){ if(cur) vga[--cur]=0x0720; }
    else vga[cur++]=(u8)c|(col<<8);
    if(cur>=2000){
        for(int i=0;i<1920;i++)vga[i]=vga[i+80];
        for(int i=1920;i<2000;i++)vga[i]=0x0720;
        cur-=80;
    }
    cursor();
}

/* ---------- keyboard PS/2 ---------- */
static char getkey(void){
    static const char lo[58]="\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
    static const char hi[58]="\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
    static int shift,caps,ext;
    for(;;){
        if(com&&(inb(0x3FD)&1)){
            static int esc;
            u8 r=inb(0x3F8);
            if(r==27){esc=1;continue;}
            if(esc){if(esc==1&&r=='['){esc=2;continue;}if(esc==2&&(r<'@'||r>'~'))continue;esc=0;continue;}
            if(r=='\r')return '\n';
            if(r==127||r==8)return '\b';
            if(r>=32&&r<127)return r;
            continue;
        }
        if(!(inb(0x64)&1))continue;
        u8 k=inb(0x60);
        if(k==0xE0){ext=1;continue;}
        if(ext){ext=0;continue;}
        if(k==0x2A||k==0x36){shift=1;continue;}
        if(k==0xAA||k==0xB6){shift=0;continue;}
        if(k==0x3A){caps=!caps;continue;}
        if(k>=58)continue;
        char c=shift?hi[k]:lo[k];
        if(caps&&c>='a'&&c<='z')c-=32;
        else if(caps&&c>='A'&&c<='Z')c+=32;
        if(c)return c;
    }
}

/* ---------- disk ATA PIO ---------- */
static int ata_wait(int drq){
    for(u32 i=0;i<10000000;i++){
        u8 s=inb(0x1F7);
        if(s==0xFF)return 0;
        if(s&0x80)continue;
        if(s&0x21)return 0;
        if(!drq||(s&8))return 1;
    }
    return 0;
}
static int ata(u32 lba,u8*buf,int write){
    if(!ata_wait(0))return 0;
    outb(0x1F6,0xE0|((lba>>24)&15));
    outb(0x1F2,1);outb(0x1F3,lba);outb(0x1F4,lba>>8);outb(0x1F5,lba>>16);
    outb(0x1F7,write?0x30:0x20);
    for(int i=0;i<4;i++)inb(0x3F6);
    if(!ata_wait(1))return 0;
    for(int i=0;i<256;i++){
        if(write)outw(0x1F0,((u16*)buf)[i]);
        else ((u16*)buf)[i]=inw(0x1F0);
    }
    if(write){outb(0x1F7,0xE7);return ata_wait(0);}
    return 1;
}
static void sleep_s(int n){
    u8 last=0xFF;
    while(n>=0){
        outb(0x70,0);u8 s=inb(0x71);
        if(s!=last){last=s;n--;}
    }
    while(inb(0x64)&1)inb(0x60);
    while(com&&(inb(0x3FD)&1))inb(0x3F8);   /* drop keys typed while locked */
}
static u8 cmos(u8 r){outb(0x70,r);return inb(0x71);}
static void rtc(int*v){   /* year month day hour min sec */
    static const u8 reg[6]={9,8,7,4,2,0};
    while(cmos(10)&0x80);
    for(int i=0;i<6;i++){u8 x=cmos(reg[i]);v[i]=(x>>4)*10+(x&15);}
}
static void reboot(void){while(inb(0x64)&2);outb(0x64,0xFE);for(;;)__asm__("hlt");}
static void poweroff(void){outw(0x604,0x2000);outw(0xB004,0x2000);}
#endif

static char cap[DATA]; static int capn, capturing;
static void out(char c,u8 col){
    if(!capturing)putc_(c,col); else if(capn<DATA-1)cap[capn++]=c;
}
static void print(const char*s,u8 c){while(*s)out(*s++,c);}
static void say(const char*s){print(s,GREY);out('\n',GREY);}

static void input(char*b,int max,int hidden){
    int n=0;
    for(;;){
        char c=getkey();
        if(c=='\n'){putc_('\n',GREY);b[n]=0;return;}
        if(c=='\b'){if(n){n--;putc_('\b',GREY);}}
        else if(c>=32&&c<127&&n<max-1){b[n++]=c;putc_(hidden?'*':c,WHITE);}
    }
}

static void logo(void){
    print(
    "                       dP\n"
    "                       88\n"
    "                       88\n"
    "                       88 dP.    .dP .d88888b.  .d88888b.\n"
    "                       88 `8b.  .d8' 88'   `\"\"  88'   `\"\"\n"
    "                       88   `8bd8'   88         88\n"
    "                       88   .d88b.   88         88\n"
    "                       88 .d8'  `8b. 88.   ...  88.   ...\n"
    "                       dP dP'    `dP `88888P'   `88888P'\n"
    "\n",RED);
}

/* ---------- storage ---------- */
static void disk_load(void){
    u8 boot[512];
    /* only use a disk that is an lxcc disk, so others stay safe */
    if(ata(0,boot,0)){
        const char*m="LXCCBOOT";int i=0;
        while(i<8&&boot[3+i]==(u8)m[i])i++;
        persist=(i==8);
    }
    for(u32 i=0;persist&&i<SECTORS;i++)
        if(!ata(DATA_LBA+i,disk.raw+i*512,0))persist=0;
    if(!eq(S.magic,"LXCCFS1")){memset(&disk,0,sizeof disk);copy(S.magic,"LXCCFS1",8);}
}
static void save(void){
    if(!persist)return;
    for(u32 i=0;i<SECTORS;i++)
        if(!ata(DATA_LBA+i,disk.raw+i*512,1)){say("Disk write failed");return;}
}

/* ---------- login ---------- */
static u64 hashpw(const char*p,u32 salt){
    u64 h=1469598103934665603ULL^salt;
    for(int r=0;r<20000;r++)
        for(int i=0;p[i];i++){h^=(u8)p[i];h*=1099511628211ULL;h^=h>>29;}
    return h;
}
static int find_user(const char*n){for(int i=0;i<MAXU;i++)if(S.u[i].used&&eq(S.u[i].name,n))return i;return -1;}
static int valid_name(const char*s){
    if(!*s||len(s)>=NAME)return 0;
    for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='_'||*s=='-'||*s=='.'))return 0;
    return 1;
}
static int new_password(int i){
    char a[32],b[32];
    print("New password (8+, a-z and 0-9): ",WHITE);input(a,32,1);
    int alpha=0,num=0;
    for(int k=0;a[k];k++){if(a[k]>='0'&&a[k]<='9')num=1;else if((a[k]|32)>='a'&&(a[k]|32)<='z')alpha=1;}
    if(len(a)<8||!alpha||!num){say("Weak password.");return 0;}
    print("Repeat: ",WHITE);input(b,32,1);
    if(!eq(a,b)){say("No match.");return 0;}
    S.u[i].salt=ticks();S.u[i].hash=hashpw(a,S.u[i].salt);
    memset(a,0,32);memset(b,0,32);
    return 1;
}
static void add_user(void){
    int i=0;while(i<MAXU&&S.u[i].used)i++;
    if(i==MAXU){say("User limit reached.");return;}
    char n[NAME];
    print("Username: ",WHITE);input(n,NAME,0);
    if(!valid_name(n)||find_user(n)>=0){say("Invalid or taken.");return;}
    if(!new_password(i))return;
    copy(S.u[i].name,n,NAME);S.u[i].used=1;save();say("User created.");
}
static void login(void){
    int fails=0;
    for(;;){
        char n[NAME],p[32];
        print("lxcc login: ",WHITE);input(n,NAME,0);
        print("password: ",WHITE);input(p,32,1);
        int i=find_user(n);
        int ok=i>=0&&hashpw(p,S.u[i].salt)==S.u[i].hash;
        memset(p,0,32);
        if(ok){me=i;cwd=-1;return;}
        say("Login failed.");
        if(++fails>=3){say("Locked for 30s.");sleep_s(30);fails=0;}
    }
}

/* ---------- file system ---------- */
static int find(const char*name){
    for(int i=0;i<MAXN;i++)
        if(S.n[i].used&&S.n[i].owner==me&&S.n[i].parent==cwd&&eq(S.n[i].name,name))return i;
    return -1;
}
static int make(const char*name,int dir){
    if(!valid_name(name)||eq(name,".")||eq(name,"..")){say("Invalid name.");return -1;}
    if(find(name)>=0){say("Already exists.");return -1;}
    for(int i=0;i<MAXN;i++)if(!S.n[i].used){
        memset(&S.n[i],0,sizeof S.n[i]);
        S.n[i].used=1;S.n[i].dir=dir;S.n[i].owner=me;S.n[i].parent=cwd;
        copy(S.n[i].name,name,NAME);return i;
    }
    say("Storage full.");return -1;
}
static void path(int d){if(d<0){print("~",RED);return;}path(S.n[d].parent);print("/",RED);print(S.n[d].name,RED);}
static void prompt(void){
    print("\xDA\xC4\xC4(",RED);print(S.u[me].name,RED);print("@lxcc)-[",RED);path(cwd);print("]\n",RED);
    print("\xC0\xC4> ",RED);
}

#include "commands.h"

__attribute__((section(".text.entry"))) void kmain(void){
#ifndef HOSTTEST
    extern char __bss_start[],__bss_end[];
    memset(__bss_start,0,__bss_end-__bss_start);
#endif
#ifndef HOSTTEST
    serial_init();
#endif
    clear();logo();
    disk_load();
    if(!persist)say("RAM mode: data not saved.");
    while(!S.u[0].used){say("Create admin account");add_user();}
    int u=S.autologin-1;
    int skip=u>=0&&u<MAXU&&S.u[u].used;
    if(skip){me=u;cwd=-1;}
    for(;;){if(!skip)login();skip=0;clear();logo();shell();clear();logo();}
}
