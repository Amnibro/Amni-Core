#include "amni_core/amniscript.h"
enum{T_EOF,T_NUM,T_STR,T_ID,T_PLUS,T_MINUS,T_STAR,T_SLASH,T_PCT,T_LT,T_GT,T_LE,T_GE,T_EQ,T_NE,T_ASSIGN,T_AND,T_OR,T_NOT,T_LP,T_RP,T_LB,T_RB,T_SEMI,T_COMMA,T_LET,T_IF,T_ELSE,T_WHILE,T_FOR,T_PRINT};
typedef struct{int type;long num;char str[48];}Tok;
static Tok T[4096];static int NT;
static struct{char name[24];long val;}V[256];static int NV;
static char*OUT;static int OUTSZ,OUTPOS;
static int IP,RUN,ERR,STEPS;
static int seq(const char*a,const char*b){int i=0;while(a[i]&&b[i]){if(a[i]!=b[i])return 0;i++;}return a[i]==b[i];}
static void emit(const char*s){while(*s&&OUTPOS<OUTSZ-1)OUT[OUTPOS++]=*s++;OUT[OUTPOS]=0;}
static void emitn(long n){char b[24];int i=0;int neg=n<0;unsigned long u=neg?(unsigned long)(-n):(unsigned long)n;if(!u)b[i++]='0';while(u){b[i++]=(char)('0'+u%10);u/=10;}if(neg)b[i++]='-';char r[24];int j=0;while(i)r[j++]=b[--i];r[j]=0;emit(r);}
static void err(const char*m){if(!ERR){ERR=1;OUTPOS=0;OUT[0]=0;emit("error: ");emit(m);emit("\n");}}
static int isd(char c){return c>='0'&&c<='9';}
static int isa(char c){return(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static void tokenize(const char*s,int n){
NT=0;int i=0;
while(i<n&&NT<4090){
char c=s[i];
if(c==' '||c=='\t'||c=='\r'||c=='\n'){i++;continue;}
if(c=='/'&&i+1<n&&s[i+1]=='/'){while(i<n&&s[i]!='\n')i++;continue;}
Tok*t=&T[NT];
if(isd(c)){long v=0;while(i<n&&isd(s[i])){v=v*10+(s[i]-'0');i++;}t->type=T_NUM;t->num=v;NT++;continue;}
if(isa(c)){int k=0;while(i<n&&(isa(s[i])||isd(s[i]))&&k<23)t->str[k++]=s[i++];t->str[k]=0;
if(seq(t->str,"let"))t->type=T_LET;else if(seq(t->str,"if"))t->type=T_IF;else if(seq(t->str,"else"))t->type=T_ELSE;
else if(seq(t->str,"while"))t->type=T_WHILE;else if(seq(t->str,"for"))t->type=T_FOR;else if(seq(t->str,"print"))t->type=T_PRINT;
else t->type=T_ID;NT++;continue;}
if(c=='"'){i++;int k=0;while(i<n&&s[i]!='"'&&k<46)t->str[k++]=s[i++];t->str[k]=0;if(i<n)i++;t->type=T_STR;NT++;continue;}
i++;
switch(c){
case '+':t->type=T_PLUS;break;case '-':t->type=T_MINUS;break;case '*':t->type=T_STAR;break;
case '/':t->type=T_SLASH;break;case '%':t->type=T_PCT;break;
case '(':t->type=T_LP;break;case ')':t->type=T_RP;break;case '{':t->type=T_LB;break;case '}':t->type=T_RB;break;
case ';':t->type=T_SEMI;break;case ',':t->type=T_COMMA;break;
case '<':if(i<n&&s[i]=='='){i++;t->type=T_LE;}else t->type=T_LT;break;
case '>':if(i<n&&s[i]=='='){i++;t->type=T_GE;}else t->type=T_GT;break;
case '=':if(i<n&&s[i]=='='){i++;t->type=T_EQ;}else t->type=T_ASSIGN;break;
case '!':if(i<n&&s[i]=='='){i++;t->type=T_NE;}else t->type=T_NOT;break;
case '&':if(i<n&&s[i]=='&')i++;t->type=T_AND;break;
case '|':if(i<n&&s[i]=='|')i++;t->type=T_OR;break;
default:continue;}
NT++;}
T[NT].type=T_EOF;
}
static long vget(const char*nm){for(int i=0;i<NV;i++)if(seq(V[i].name,nm))return V[i].val;return 0;}
static void vset(const char*nm,long v){for(int i=0;i<NV;i++)if(seq(V[i].name,nm)){V[i].val=v;return;}if(NV<256){int k=0;while(nm[k]&&k<23){V[NV].name[k]=nm[k];k++;}V[NV].name[k]=0;V[NV].val=v;NV++;}}
static long p_expr(void);
static long p_primary(void){
Tok*t=&T[IP];
if(t->type==T_NUM){IP++;return t->num;}
if(t->type==T_MINUS){IP++;return -p_primary();}
if(t->type==T_NOT){IP++;return!p_primary();}
if(t->type==T_LP){IP++;long v=p_expr();if(T[IP].type==T_RP)IP++;else err("expected )");return v;}
if(t->type==T_ID){char nm[24];int k=0;while(t->str[k]){nm[k]=t->str[k];k++;}nm[k]=0;IP++;return vget(nm);}
err("unexpected token in expression");IP++;return 0;}
static long p_mul(void){long v=p_primary();while(!ERR){int ty=T[IP].type;if(ty==T_STAR){IP++;v=v*p_primary();}else if(ty==T_SLASH){IP++;long d=p_primary();v=d?v/d:0;}else if(ty==T_PCT){IP++;long d=p_primary();v=d?v%d:0;}else break;}return v;}
static long p_add(void){long v=p_mul();while(!ERR){int ty=T[IP].type;if(ty==T_PLUS){IP++;v=v+p_mul();}else if(ty==T_MINUS){IP++;v=v-p_mul();}else break;}return v;}
static long p_cmp(void){long v=p_add();while(!ERR){int ty=T[IP].type;if(ty==T_LT){IP++;v=v<p_add();}else if(ty==T_GT){IP++;v=v>p_add();}else if(ty==T_LE){IP++;v=v<=p_add();}else if(ty==T_GE){IP++;v=v>=p_add();}else if(ty==T_EQ){IP++;v=v==p_add();}else if(ty==T_NE){IP++;v=v!=p_add();}else break;}return v;}
static long p_expr(void){long v=p_cmp();while(!ERR){int ty=T[IP].type;if(ty==T_AND){IP++;long r=p_cmp();v=v&&r;}else if(ty==T_OR){IP++;long r=p_cmp();v=v||r;}else break;}return v;}
static void exec_stmt(void);
static void exec_block(void){
if(T[IP].type==T_LB){IP++;while(T[IP].type!=T_RB&&T[IP].type!=T_EOF&&!ERR)exec_stmt();if(T[IP].type==T_RB)IP++;}
else exec_stmt();}
static void exec_stmt(void){
if(ERR||STEPS++>2000000){if(STEPS>2000000)err("step limit exceeded");return;}
int ty=T[IP].type;
if(ty==T_SEMI){IP++;return;}
if(ty==T_PRINT){IP++;int first=1;while(1){if(T[IP].type==T_STR){if(RUN)emit(T[IP].str);IP++;}else{long v=p_expr();if(RUN)emitn(v);}if(T[IP].type==T_COMMA){IP++;first=0;(void)first;continue;}break;}if(RUN)emit("\n");return;}
if(ty==T_LET){IP++;if(T[IP].type!=T_ID){err("expected name after let");return;}char nm[24];int k=0;while(T[IP].str[k]){nm[k]=T[IP].str[k];k++;}nm[k]=0;IP++;long v=0;if(T[IP].type==T_ASSIGN){IP++;v=p_expr();}if(RUN)vset(nm,v);return;}
if(ty==T_ID&&T[IP+1].type==T_ASSIGN){char nm[24];int k=0;while(T[IP].str[k]){nm[k]=T[IP].str[k];k++;}nm[k]=0;IP+=2;long v=p_expr();if(RUN)vset(nm,v);return;}
if(ty==T_IF){IP++;if(T[IP].type==T_LP)IP++;long c=p_expr();if(T[IP].type==T_RP)IP++;int o=RUN;RUN=(o&&c)?1:0;exec_block();RUN=o;if(T[IP].type==T_ELSE){IP++;RUN=(o&&!c)?1:0;exec_stmt();RUN=o;}return;}
if(ty==T_WHILE){IP++;int condTok=IP;if(!RUN){if(T[IP].type==T_LP)IP++;p_expr();if(T[IP].type==T_RP)IP++;exec_block();return;}while(!ERR){IP=condTok;if(T[IP].type==T_LP)IP++;long c=p_expr();if(T[IP].type==T_RP)IP++;if(!c){RUN=0;exec_block();RUN=1;break;}exec_block();if(STEPS++>2000000){err("step limit exceeded");break;}}return;}
if(ty==T_FOR){IP++;if(T[IP].type==T_LP)IP++;exec_stmt();if(T[IP].type==T_SEMI)IP++;int condTok=IP;p_expr();if(T[IP].type==T_SEMI)IP++;int postTok=IP;int o=RUN;RUN=0;exec_stmt();RUN=o;if(T[IP].type==T_RP)IP++;int bodyTok=IP;if(!RUN){exec_block();return;}while(!ERR){IP=condTok;long c=p_expr();if(!c){IP=bodyTok;RUN=0;exec_block();RUN=1;break;}IP=bodyTok;exec_block();IP=postTok;exec_stmt();if(STEPS++>2000000){err("step limit exceeded");break;}}return;}
if(ty==T_LB){exec_block();return;}
p_expr();}
int amni_script_run(const char*src,int srclen,char*out,int outsz){
OUT=out;OUTSZ=outsz;OUTPOS=0;OUT[0]=0;NV=0;IP=0;RUN=1;ERR=0;STEPS=0;
tokenize(src,srclen);
while(T[IP].type!=T_EOF&&!ERR)exec_stmt();
return ERR;
}
