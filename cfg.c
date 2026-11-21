#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "def.h"

block BB[MAXENT];
int nblock = 0;
static int blockof[MAXENT];

int is_jump(quadentry* q){
    return !strncmp(q->op, "jmp", 3);
}

int is_cond_jump(quadentry* q){
    return is_jump(q) && q->op[3] != '\0';
}

// quad idx of jmp target
int jump_target(quadentry* q){
    if(q->result[0] == '\0') return -1;
    int t = atoi(q->result) - 1000;
    if(t < 0 || t > nquad) return -1;
    return t;
}

static void add_edge(int from, int to){
    block* b = &BB[from];
    for(int i = 0; i < b->nsucc; ++i) if(b->succ[i] == to) return;
    b->succ[b->nsucc++] = to;
}

void buildcfg(){
    static char leader[MAXENT];
    memset(leader, 0, sizeof(leader));
    nblock = 0;
    if(nquad == 0) return;

    // leaders
    leader[0] = 1;
    for(int i = 0; i < nquad; ++i){
        if(!is_jump(&QT[i])) continue;
        int t = jump_target(&QT[i]);
        if(t >= 0 && t < nquad) leader[t] = 1;
        if(i + 1 < nquad) leader[i + 1] = 1;
    }

    // cut blocks
    for(int i = 0; i < nquad; ++i){
        if(leader[i]){
            if(nblock > 0) BB[nblock - 1].end = i - 1;
            BB[nblock].id = nblock;
            BB[nblock].start = i;
            BB[nblock].nsucc = 0;
            BB[nblock].npred = 0;
            BB[nblock].pred = NULL;
            ++nblock;
        }
        blockof[i] = nblock - 1;
    }
    BB[nblock - 1].end = nquad - 1;

    // edges
    for(int b = 0; b < nblock; ++b){
        quadentry* last = &QT[BB[b].end];
        int fall = (b + 1 < nblock) ? b + 1 : CFG_EXIT;
        if(is_jump(last)){
            int t = jump_target(last);
            if(t >= 0) add_edge(b, t >= nquad ? CFG_EXIT : blockof[t]);
            if(is_cond_jump(last)) add_edge(b, fall);
        }else{
            add_edge(b, fall);
        }
    }

    // predecessors
    for(int b = 0; b < nblock; ++b)
        for(int i = 0; i < BB[b].nsucc; ++i)
            if(BB[b].succ[i] != CFG_EXIT) ++BB[BB[b].succ[i]].npred;
    for(int b = 0; b < nblock; ++b){
        BB[b].pred = malloc(sizeof(int) * (BB[b].npred + 1));
        BB[b].npred = 0;
    }
    for(int b = 0; b < nblock; ++b)
        for(int i = 0; i < BB[b].nsucc; ++i){
            int s = BB[b].succ[i];
            if(s != CFG_EXIT) BB[s].pred[BB[s].npred++] = b;
        }
}

// returns number of errors; unreachable blocks are reported as warnings
int checkcfg(){
    int errors = 0;
    static char seen[MAXENT];
    static int stack[MAXENT];
    int sp = 0;
    memset(seen, 0, sizeof(seen));
    if(nblock == 0) return 0;

    for(int i = 0; i < nquad; ++i){
        if(is_jump(&QT[i]) && jump_target(&QT[i]) < 0){
            fprintf(stderr, "cfg: quad %d has an unpatched or invalid jump target\n", 1000 + i);
            ++errors;
        }
    }
    seen[0] = 1; stack[sp++] = 0;
    while(sp){
        int b = stack[--sp];
        for(int i = 0; i < BB[b].nsucc; ++i){
            int s = BB[b].succ[i];
            if(s != CFG_EXIT && !seen[s]){ seen[s] = 1; stack[sp++] = s; }
        }
    }
    for(int b = 0; b < nblock; ++b)
        if(!seen[b])
            fprintf(stderr, "cfg: warning: B%d (quads %d-%d) is unreachable\n",
                    b, 1000 + BB[b].start, 1000 + BB[b].end);
    return errors;
}

static void dot_escape(FILE* f, const char* s){
    for(; *s; ++s){
        if(*s == '"' || *s == '\\' || *s == '<' || *s == '>' || *s == '{' || *s == '}' || *s == '|')
            fputc('\\', f);
        fputc(*s, f);
    }
}

void cfgprint(FILE* f){
    fprintf(f, "digraph cfg {\n  node [shape=box, fontname=\"Courier\", fontsize=10];\n");
    fprintf(f, "  ENTRY [shape=oval];\n  EXIT [shape=oval];\n  ENTRY -> B0;\n");
    for(int b = 0; b < nblock; ++b){
        fprintf(f, "  B%d [label=\"B%d\\l", b, b);
        for(int i = BB[b].start; i <= BB[b].end; ++i){
            char line[256];
            snprintf(line, sizeof(line), "%d: %s %s %s %s", 1000 + i,
                     QT[i].op, QT[i].arg1, QT[i].arg2, QT[i].result);
            dot_escape(f, line);
            fprintf(f, "\\l");
        }
        fprintf(f, "\"];\n");
    }
    for(int b = 0; b < nblock; ++b)
        for(int i = 0; i < BB[b].nsucc; ++i){
            int s = BB[b].succ[i];
            if(s == CFG_EXIT) fprintf(f, "  B%d -> EXIT;\n", b);
            else fprintf(f, "  B%d -> B%d;\n", b, s);
        }
    fprintf(f, "}\n");
}
