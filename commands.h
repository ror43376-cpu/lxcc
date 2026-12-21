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
    while(n)putc_(b[--n],GREY);
}
static void two(int v){putc_('0'+v/10,GREY);putc_('0'+v%10,GREY);}
static int isfile(int i){if(i>=0&&!S.n[i].dir)return 1;say("No such file.");return 0;}
static int has_child(int d){for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].parent==d)return 1;return 0;}
static const char *contains(const char*s,const char*w){
    for(;*s;s++){int k=0;while(w[k]&&s[k]==w[k])k++;if(!w[k])return s;}
    return 0;
}
CMD(clear){clear();logo();}
CMD(logo){logo();}
CMD(whoami){say(S.u[me].name);}
CMD(pwd){path(cwd);say("");}
CMD(echo){print(a,GREY);if(*t){print(" ",GREY);print(t,GREY);}say("");}
CMD(ls){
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
CMD(rm){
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
CMD(date){int v[6];rtc(v);num(2000+v[0]);putc_('-',GREY);two(v[1]);putc_('-',GREY);two(v[2]);say("");}
CMD(time){int v[6];rtc(v);two(v[3]);putc_(':',GREY);two(v[4]);putc_(':',GREY);two(v[5]);say("");}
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
CMD(uname){say("lxcc 0.4 i386");}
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
    for(int k=0;k<MAXN;k++)if(S.n[k].used&&S.n[k].owner==u)S.n[k].used=0;
    memset(&S.u[u],0,sizeof S.u[u]);save();say("User deleted.");
}
CMD(users){for(int k=0;k<MAXU;k++)if(S.u[k].used)say(S.u[k].name);}
CMD(adduser){if(me==0)add_user();else say("Admin only.");}
CMD(passwd){
    char p[32];print("Old password: ",WHITE);input(p,32,1);
    if(hashpw(p,S.u[me].salt)!=S.u[me].hash)say("Wrong.");
    else if(new_password(me)){save();say("Password changed.");}
}
CMD(logout){quit=1;}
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
    C(reboot,"restart"),
    C(shutdown,"power off"),
#undef C
};
#define NCMD (sizeof cmds / sizeof *cmds)

CMD(help){
    for(unsigned k=0;k<NCMD;k++){
        print(cmds[k].name,WHITE);
        for(int s=len(cmds[k].name);s<10;s++)print(" ",GREY);
        if(k%6==5||k==NCMD-1)say("");
    }
}
CMD(man){
    for(unsigned k=0;k<NCMD;k++)if(eq(a,cmds[k].name)){say(cmds[k].info);return;}
    say("Usage: man <command>");
}

static void shell(void){
    char line[300];
    for(quit=0,nhist=0;!quit;){
        prompt();input(line,sizeof line,0);
        if(*line){
            if(nhist==10){for(int k=1;k<10;k++)copy(hist[k-1],hist[k],64);nhist--;}
            copy(hist[nhist++],line,64);
        }
        char*c=line;while(*c==' ')c++;
        char*a=c;while(*a&&*a!=' ')a++;
        if(*a)*a++=0;
        while(*a==' ')a++;
        char*t=a;while(*t&&*t!=' ')t++;
        if(*t)*t++=0;
        if(!*c)continue;
        unsigned k=0;while(k<NCMD&&!eq(c,cmds[k].name))k++;
        if(k<NCMD)cmds[k].run(a,t,*a?find(a):-1);
        else say("Unknown command.");
    }
}
