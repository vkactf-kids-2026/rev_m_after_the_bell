#include "common_io.h"

typedef struct { unsigned x,y,f,e; uint32_t a; } State;

static State tick(State s, unsigned cmd, unsigned t, const unsigned char *board) {
    static const int turn[4]={0,3,2,1}, dx[4]={0,1,0,-1}, dy[4]={-1,0,1,0};
    s.f=(s.f+(unsigned)turn[cmd]+(s.e>>7))&3;
    s.x=(s.x+(unsigned)dx[s.f])&7;
    s.y=(s.y+(unsigned)dy[s.f])&7;
    unsigned char bell=rol8((unsigned char)((board[s.y*8+s.x]*13)^(s.x*17+s.y*29)^((t*7)&255)),s.f+1);
    s.a=rol32(s.a^((s.e+0x9d)*UINT32_C(0x01010101)),5)+bell*UINT32_C(0x045d9f3b)+(cmd+1)*UINT32_C(0x9e3779b1);
    s.e=(bell^(s.e>>1)^(cmd*41))&255;
    return s;
}

int main(int argc, char **argv) {
    if (help(argc,argv,"AFTER THE BELL / rehearsal controller","auditorium.rpl")) return 0;
    size_t size=0;
    unsigned char *p=asset(argv[0],argc>2?argv[2]:NULL,"auditorium.rpl",&size);
    if (!p || size<84 || memcmp(p,"ECHO",4) || p[4]!=2 || p[5]<1 || p[5]>8 ||
        p[6]!=8 || p[7]!=0 || size!=(size_t)(84+p[5]*8) || p[16]>7 || p[17]>7 || p[18]>3) {
        puts("Replay missing or damaged."); free(p); return 2;
    }
    unsigned groups=p[5];
    unsigned char board[64]; uint32_t seed=le32(p+8);
    for (unsigned i=0;i<64;i++) {
        seed=xs32(seed); board[i]=p[20+((17*i+9)&63)]^(unsigned char)seed;
        if (board[i]>15) { free(p); puts("Invalid stage map."); return 2; }
    }
    puts("Replay recovered. Enter the conductor's inscription as vka{...}.");
    puts("The keyboard turns text into baton gestures. The auditorium wraps.");
    char line[256]; const char *flag=input_flag(argc,argv,line,sizeof(line));
    size_t n=strlen(flag);
    if (n!=5+groups*2 || memcmp(flag,"vka{",4) || flag[n-1]!='}') {
        free(p); puts("The bell is out of sync."); return 1;
    }
    State state={p[16],p[17],p[18],p[19],le32(p+12)};
    unsigned diff=0;
    for (unsigned g=0;g<groups;g++) {
        uint32_t key=state.a^(state.e<<24)^(state.x<<16)^(state.y<<8)^state.f^UINT32_C(0xa53c19e7)^(g*UINT32_C(0x6d2b79f5));
        unsigned char target[8];
        for (unsigned j=0;j<8;j++) { key=xs32(key); target[j]=p[84+g*8+j]^(unsigned char)key; }
        for (unsigned j=0;j<8;j++) {
            unsigned char c=(unsigned char)flag[4+g*2+j/4];
            unsigned cmd=(c>>(6-2*(j%4)))&3;
            state=tick(state,cmd,g*8+j,board);
        }
        diff|=(state.x^target[0])|(state.y^target[1])|(state.f^target[2])|(state.e^target[3])|(state.a^le32(target+4));
    }
    free(p);
    puts(diff?"The bell is out of sync.":"Perfect rehearsal. Hand this flag to the organizers.");
    return diff?1:0;
}
