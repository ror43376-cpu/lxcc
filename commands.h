/* lxcc shell commands.
 * To add one: write CMD(xxx), then list C(xxx,"info") in cmds[]. */
static int quit;

/* a = first argument, t = rest, i = node index of a (-1 if none) */
#define CMD(x) static void cmd_##x(char *a, char *t, int i)

CMD(help);
CMD(man);
static char hist[10][64];
static int nhist;

static void num(int v){
    char b[12];int n=0;unsigned u=v<0?-(unsigned)v:(unsigned)v;
    do{b[n++]='0'+u%10;u/=10;}while(u);
    if(v<0)b[n++]='-';
    while(n)out(b[--n],GREY);
}
static void two(int v){out('0'+v/10,GREY);out('0'+v%10,GREY);}
static int isfile(int i){if(i>=0&&!S.n[i].dir)return 1;say("No such file.");return 0;}
static int has_child(int d){for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].parent==d)return 1;return 0;}
static const char *contains(const char*s,const char*w){
    for(;*s;s++){int k=0;while(w[k]&&s[k]==w[k])k++;if(!w[k])return s;}
    return 0;
}
static int boot_sec(void){int v[6];rtc(v);return v[3]*3600+v[4]*60+v[5];}
static int booted;
CMD(clear){clear();logo();}
CMD(logo){logo();}
CMD(whoami){say(S.u[me].name);}
CMD(pwd){path(cwd);say("");}
CMD(echo){print(a,GREY);if(*t){print(" ",GREY);print(t,GREY);}say("");}
CMD(ls){
    if(a[0]=='-'&&contains(a,"l")){
        for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].owner==me&&S.n[k].parent==cwd){
            print(S.n[k].dir?"d ":"- ",GREY);num(S.n[k].dir?0:len(S.n[k].data));print("  ",GREY);say(S.n[k].name);}
        return;
    }
    for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].owner==me&&S.n[k].parent==cwd){
        print(S.n[k].name,S.n[k].dir?0x09:WHITE);print(S.n[k].dir?"/  ":"  ",GREY);}
    say("");
}
CMD(cd){
    if(!*a||eq(a,"~"))cwd=-1;
    else if(eq(a,"..")){if(cwd>=0)cwd=S.n[cwd].parent;}
    else if(i>=0&&S.n[i].dir)cwd=i;
    else say("No such folder.");
}
CMD(mkdir){if(make(a,1)>=0)save();}
CMD(touch){if(make(a,0)>=0)save();}
CMD(write){
    if(i<0)i=make(a,0);
    if(i>=0&&!S.n[i].dir){copy(S.n[i].data,t,DATA);save();}
    else if(i>=0)say("Is a folder.");
}
CMD(cat){if(i>=0&&!S.n[i].dir)say(S.n[i].data);else say("No such file.");}
static void wipe(int d){
    for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].parent==d)wipe(k);
    S.n[d].used=0;
}
CMD(rm){
    if(eq(a,"-r")||eq(a,"-rf")){int k=find(t);if(k<0)say("Not found.");else{wipe(k);save();}return;}
    if(i<0){say("Not found.");return;}
    for(int k=0;k<MAXN;k++)
        if(S.n[i].dir&&S.n[k].used&&S.n[k].parent==i){say("Folder not empty.");return;}
    S.n[i].used=0;save();
}
CMD(rmdir){
    if(i<0||!S.n[i].dir)say("No such folder.");
    else if(has_child(i))say("Folder not empty.");
    else{S.n[i].used=0;save();}
}
CMD(append){
    if(i<0)i=make(a,0);
    if(i<0||!isfile(i))return;
    char*d=S.n[i].data;int n=len(d);
    if(n&&n<DATA-2)d[n++]='\n';
    copy(d+n,t,DATA-n);save();
}
CMD(cp){
    if(!isfile(i))return;
    int k=make(t,0);
    if(k>=0){copy(S.n[k].data,S.n[i].data,DATA);save();}
}
CMD(mv){
    if(i<0){say("Not found.");return;}
    int d=-2;
    if(eq(t,"~"))d=-1;
    else if(eq(t,".."))d=cwd<0?-1:S.n[cwd].parent;
    else{int k=find(t);if(k>=0&&S.n[k].dir&&k!=i)d=k;}
    if(d!=-2){
        int old=cwd;cwd=d;int clash=find(S.n[i].name)>=0;cwd=old;
        if(clash){say("Already exists.");return;}
        S.n[i].parent=d;
    }else{
        if(!valid_name(t)||eq(t,".")||eq(t,"..")){say("Invalid name.");return;}
        if(find(t)>=0){say("Already exists.");return;}
        copy(S.n[i].name,t,NAME);
    }
    save();
}
static void walk(int dir,int depth,const char*w){
    for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].owner==me&&S.n[k].parent==dir){
        if(!w){for(int s=0;s<depth;s++)print("  ",GREY);print(S.n[k].name,S.n[k].dir?0x09:WHITE);say(S.n[k].dir?"/":"");}
        else if(contains(S.n[k].name,w)){path(k);say("");}
        if(S.n[k].dir&&depth<16)walk(k,depth+1,w);
    }
}
CMD(tree){path(cwd);say("");walk(cwd,1,0);}
CMD(find){if(*a)walk(cwd,0,a);else say("Usage: find <name>");}
CMD(grep){
    int k=find(t);
    if(!*a){say("Usage: grep <word> <file>");return;}
    if(!isfile(k))return;
    char line[DATA];const char*p=S.n[k].data;
    while(*p){
        int n=0;while(*p&&*p!='\n'&&n<DATA-1)line[n++]=*p++;
        line[n]=0;if(*p=='\n')p++;
        if(contains(line,a))say(line);
    }
}
CMD(wc){
    if(!isfile(i))return;
    int l=0,w=0,in=0,n=0;
    for(const char*p=S.n[i].data;*p;p++,n++){
        if(*p=='\n')l++;
        if(*p==' '||*p=='\n')in=0;else if(!in){in=1;w++;}
    }
    if(n)l++;
    num(l);print(" lines, ",GREY);num(w);print(" words, ",GREY);num(n);say(" bytes");
}
CMD(stat){
    if(i<0){say("Not found.");return;}
    print(S.n[i].dir?"folder, ":"file, ",GREY);num(S.n[i].dir?0:len(S.n[i].data));say(" bytes");
}
CMD(date){int v[6];rtc(v);num(2000+v[0]);out('-',GREY);two(v[1]);out('-',GREY);two(v[2]);say("");}
CMD(time){int v[6];rtc(v);two(v[3]);out(':',GREY);two(v[4]);out(':',GREY);two(v[5]);say("");}
CMD(calc){
    char*p=a;int x=0,y=0,sx=1,sy=1,nx=0,ny=0;char op;
    if(*p=='-'){sx=-1;p++;}
    while(*p>='0'&&*p<='9'&&nx<9){x=x*10+*p++-'0';nx++;}
    if(!*p)p=t;
    while(*p==' ')p++;
    op=*p?*p++:0;
    if(!*p&&p<t)p=t;
    while(*p==' ')p++;
    if(*p=='-'){sy=-1;p++;}
    while(*p>='0'&&*p<='9'&&ny<9){y=y*10+*p++-'0';ny++;}
    x*=sx;y*=sy;
    long long r;
    if(!nx||!ny||*p){say("Usage: calc 6 * 7");return;}
    if(op=='+')r=(long long)x+y;
    else if(op=='-')r=(long long)x-y;
    else if(op=='*'||op=='x')r=(long long)x*y;
    else if((op=='/'||op=='%')&&y)r=op=='/'?x/y:x%y;
    else{say("Math error.");return;}
    if(r>2147483647LL||r<-2147483647LL)say("Overflow.");else{num((int)r);say("");}
}
CMD(history){for(int k=0;k<nhist;k++)say(hist[k]);}
CMD(uname){say("lxcc 0.6 i386");}
CMD(hostname){say("lxcc");}
CMD(id){print("uid=",GREY);num(me);print(" ",GREY);say(me?"user":"admin");}
CMD(df){
    int n=0;for(int k=0;k<MAXN;k++)n+=S.n[k].used;
    num(n);print("/",GREY);num(MAXN);say(persist?" entries used (disk)":" entries used (RAM)");
}
CMD(deluser){
    int u=find_user(a);
    if(me!=0){say("Admin only.");return;}
    if(u<=0){say("Cannot delete.");return;}
    if(S.autologin==u+1)S.autologin=0;
    for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].owner==u)S.n[k].used=0;
    memset(&S.u[u],0,sizeof S.u[u]);save();say("User deleted.");
}
static int split(char*d,char**l){   /* d is modified */
    int n=0;
    while(*d&&n<64){l[n++]=d;while(*d&&*d!='\n')d++;if(*d)*d++=0;}
    return n;
}
/* mode: 0 head, 1 tail, 2 sort, 3 uniq, 4 nl, 5 rev */
static void filter(int i,int mode){
    static char d[DATA];char*l[64];
    if(!isfile(i))return;
    copy(d,S.n[i].data,DATA);
    int n=split(d,l);
    if(mode==2)for(int x=1;x<n;x++)for(int y=x;y>0;y--){
        const unsigned char*p=(void*)l[y-1],*q=(void*)l[y];while(*p&&*p==*q){p++;q++;}
        if(*p<=*q)break;
        char*s=l[y];l[y]=l[y-1];l[y-1]=s;}
    for(int x=0;x<n;x++){
        if(mode==0&&x>=10)break;
        if(mode==1&&x<n-10)continue;
        if(mode==3&&x&&eq(l[x],l[x-1]))continue;
        if(mode==4){num(x+1);print("  ",GREY);}
        if(mode==5){for(int k=len(l[x]);k--;)out(l[x][k],GREY);say("");}
        else say(l[x]);
    }
}
CMD(head){filter(i,0);}
CMD(tail){filter(i,1);}
CMD(sort){filter(i,2);}
CMD(uniq){filter(i,3);}
CMD(nl){filter(i,4);}
CMD(rev){filter(i,5);}
static int number(const char*s){int v=0,n=0;while(*s>='0'&&*s<='9'&&n++<6)v=v*10+*s++-'0';return *s?-1:v;}
CMD(seq){
    int x=number(a),y=*t?number(t):-2;
    if(y==-2){y=x;x=1;}
    if(x<0||y<0||y-x>200){say("Usage: seq [from] <to> (max 200 lines)");return;}
    for(;x<=y;x++){num(x);say("");}
}
CMD(sleep){int n=number(a);if(n<0||n>60)say("Usage: sleep <0-60>");else sleep_s(n);}
CMD(uptime){int s=(boot_sec()-booted+86400)%86400;print("up ",GREY);num(s/60);print(" min ",GREY);num(s%60);say(" sec");}
CMD(du){
    int n=0;for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].owner==me&&!S.n[k].dir)n+=len(S.n[k].data);
    num(n);say(" bytes in your files");
}
CMD(which);
CMD(neofetch){logo();print("user  ",RED);say(S.u[me].name);print("os    ",RED);say("lxcc 0.6 i386");
    print("shell ",RED);say("lxsh");print("date  ",RED);cmd_date(a,t,i);}
CMD(exit){save();poweroff();say("Safe to power off.");}
CMD(apt){say("No packages inside lxcc. Type exit to return.");}
CMD(users){for(int k=0;k<MAXU;k++)if(S.u[k].used)say(S.u[k].name);}
CMD(adduser){if(me==0)add_user();else say("Admin only.");}
CMD(passwd){
    char p[32];print("Old password: ",WHITE);input(p,32,1);
    if(hashpw(p,S.u[me].salt)!=S.u[me].hash)say("Wrong.");
    else if(new_password(me)){save();say("Password changed.");}
}
CMD(logout){quit=1;}
CMD(autologin){
    if(eq(a,"off")){S.autologin=0;save();say("Autologin off.");return;}
    if(!eq(a,"on")){say("Usage: autologin on|off");return;}
    if(!persist){say("No disk.");return;}
    char p[32];print("Password: ",WHITE);input(p,32,1);
    if(hashpw(p,S.u[me].salt)!=S.u[me].hash)say("Wrong.");
    else{S.autologin=me+1;save();say("Autologin on.");}
    memset(p,0,32);
}
CMD(reboot){reboot();}
CMD(shutdown){save();poweroff();say("Safe to power off.");}

static const struct { const char *name; void (*run)(char*,char*,int); const char *info; } cmds[] = {
#define C(x,d) {#x, cmd_##x, d}
    C(help,"list commands"),
    C(man,"man <cmd>"),
    C(clear,"clear screen"),
    C(logo,"show logo"),
    C(ls,"list folder"),
    C(cd,"cd <folder|..|~>"),
    C(pwd,"current folder"),
    C(tree,"folder tree"),
    C(mkdir,"mkdir <name>"),
    C(rmdir,"remove empty folder"),
    C(touch,"new empty file"),
    C(write,"write <file> <text>"),
    C(append,"append <file> <text>"),
    C(cat,"show file"),
    C(cp,"cp <file> <newname>"),
    C(mv,"mv <src> <name|folder>"),
    C(rm,"remove file or empty folder"),
    C(find,"find <name>"),
    C(grep,"grep <word> <file>"),
    C(wc,"count lines, words, bytes"),
    C(stat,"file info"),
    C(echo,"print text"),
    C(calc,"calc 6 * 7"),
    C(date,"show date"),
    C(time,"show time"),
    C(history,"recent commands"),
    C(uname,"system version"),
    C(hostname,"machine name"),
    C(df,"storage usage"),
    C(whoami,"current user"),
    C(id,"user id"),
    C(users,"list users"),
    C(adduser,"new user (admin)"),
    C(deluser,"delete user (admin)"),
    C(passwd,"change password"),
    C(logout,"sign out"),
    C(autologin,"autologin on|off, skip login at boot"),
    C(reboot,"restart"),
    C(shutdown,"power off"),
    C(head,"first 10 lines"),
    C(tail,"last 10 lines"),
    C(sort,"sort lines"),
    C(uniq,"drop repeated lines"),
    C(nl,"number lines"),
    C(rev,"reverse lines"),
    C(seq,"seq [from] <to>"),
    C(sleep,"sleep <seconds>"),
    C(uptime,"time since boot"),
    C(du,"size of your files"),
    C(which,"which <cmd>"),
    C(neofetch,"system info"),
    C(exit,"quit lxcc"),
    C(apt,"no packages here"),
    {"pkg",cmd_apt,"no packages here"},
    {"poweroff",cmd_shutdown,"power off"},
    {"cls",cmd_clear,"clear screen"},
#undef C
};
#define NCMD (sizeof cmds / sizeof *cmds)

static unsigned lookup(const char*n){
    unsigned k=0;while(k<NCMD&&!eq(n,cmds[k].name))k++;return k;
}
CMD(which){if(lookup(a)<NCMD){print("/bin/",GREY);say(a);}else say("Not found.");}
CMD(help){
    for(unsigned k=0;k<NCMD;k++){
        print(cmds[k].name,WHITE);
        for(int s=len(cmds[k].name);s<9;s++)print(" ",GREY);
        if(k%4==3||k==NCMD-1)say("");
    }
}
CMD(man){
    for(unsigned k=0;k<NCMD;k++)if(eq(a,cmds[k].name)){say(cmds[k].info);return;}
    say("Usage: man <command>");
}

static void shell(void){
    char line[300];
    booted=boot_sec();
    for(quit=0,nhist=0;!quit;){
        prompt();input(line,sizeof line,0);
        if(*line){
            if(nhist==10){for(int k=1;k<10;k++)copy(hist[k-1],hist[k],64);nhist--;}
            copy(hist[nhist++],line,64);
        }
        char*rd=0;int add=0;
        for(char*p=line;*p;p++)if(*p=='>'){
            *p++=0;if(*p=='>'){add=1;p++;}
            while(*p==' ')p++;
            rd=p;while(*p&&*p!=' ')p++;*p=0;break;
        }
        char*c=line;while(*c==' ')c++;
        char*a=c;while(*a&&*a!=' ')a++;
        if(*a)*a++=0;
        while(*a==' ')a++;
        char*t=a;while(*t&&*t!=' ')t++;
        if(*t)*t++=0;
        if(!*c)continue;
        unsigned k=0;while(k<NCMD&&!eq(c,cmds[k].name))k++;
        if(k==NCMD){say("Unknown command.");continue;}
        if(rd&&(eq(c,"passwd")||eq(c,"adduser")||eq(c,"autologin")||eq(c,"logout"))){say("Cannot redirect.");continue;}
        for(int e=len(t);e&&t[e-1]==' ';)t[--e]=0;
        capn=0;capturing=rd!=0;
        cmds[k].run(a,t,*a?find(a):-1);
        capturing=0;
        if(!rd)continue;
        if(capn&&cap[capn-1]=='\n')capn--;
        cap[capn]=0;
        int f=find(rd);if(f<0)f=make(rd,0);
        if(f<0)continue;
        if(S.n[f].dir){say("Is a folder.");continue;}
        char*d=S.n[f].data;int n=add?len(d):0;
        if(n&&n<DATA-2)d[n++]='\n';
        copy(d+n,cap,DATA-n);save();
    }
}
