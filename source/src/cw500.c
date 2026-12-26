/* Media adapter for the user's exact x86 build of IMI 1.7.9.2. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <stdarg.h>

#define API __declspec(dllexport)
#define TH __attribute__((thiscall))
typedef unsigned char *Obj;
#define APP(off) ((Obj)GetModuleHandleW(NULL)+0xc00+(off))
#define IMPORT(va) (*(void **)((Obj)GetModuleHandleW(NULL)+(va)-0x400000))
#define PTR(p,n) (*(Obj*)((p)+(n)))
typedef Obj (TH *Fn1)(Obj);
typedef Obj (TH *Fn2)(Obj, Obj);
typedef Obj (TH *Fn3)(Obj, Obj, Obj);
typedef void (TH *Do)(Obj);
typedef unsigned char (TH *Flag)(Obj);
typedef int (__cdecl *Send)(Obj,int,const char*,int);
typedef int (__cdecl *Rdt)(Obj,const void*,int);
typedef void (TH *Receive)(Obj,Obj,Obj,Obj,Obj);

static void defer(unsigned ms,Obj receiver,Do task){
    /* IMI's own receiver-bound Qt singleShot template. */
    ((void(__cdecl *)(unsigned,Obj,Do))APP(0x603d0))(ms,receiver,task);
}

/* Bounded ASCII rendering of constant formats with 32-bit integer fields. */
static int render(char *dst,int cap,const char *fmt,va_list a){
    int n=0;
    while(*fmt){
        if(n>=cap-1)return -1;
        if(*fmt!='%'){dst[n++]=*fmt++;continue;}
        fmt++;
        bool lng=*fmt=='l';
        if(lng)fmt++;
        unsigned radix=*fmt=='x'?16:10;
        unsigned v=lng?va_arg(a,unsigned long):va_arg(a,unsigned);
        if(*fmt=='d' && (int)v<0){dst[n++]='-';v=0-v;}
        fmt++;
        char digits[12];
        int i=0;
        do{digits[i++]="0123456789abcdef"[v%radix];v/=radix;}while(v);
        if(n+i>=cap)return -1;
        while(i)dst[n++]=digits[--i];
    }
    dst[n]=0;
    return n;
}
static int format(char *dst,int cap,const char *fmt,...){
    va_list a; va_start(a,fmt);
    int n=render(dst,cap,fmt,a);
    va_end(a);
    return n;
}
static unsigned long tick(void){
    union {FILETIME f; unsigned long long t;} now;
    GetSystemTimeAsFileTime(&now.f);
    return (unsigned long)(now.t>>13);
}
typedef struct {
    Obj client, widget, driver;
    int number, fixed;
    LONG everPlayed;
    int monitoring;
    unsigned attempts, reconnects;
    Obj dateBar;
    unsigned liveClicks, stalls;
    volatile LONG sink, opened, refill;

    Obj timeline;
    volatile LONG recorded,liveFrames;
    int phase,posted,rounds,repairs,target,firstSecond,internalChoice;
    LONG liveMark;
    int progress,lastChange;
    unsigned checks,silent,nextTry,stopping,startPosted;
    volatile LONG lastRead,reads,generation,wantIndex,lastAction,inHistory;
    unsigned phaseTime,progressTime;
    int queuedGeneration;
} Lens;
static Lens list[16];
static LONG total;
static int repeatLens;
static Obj gridOwner;
static volatile LONG shuttingDown;
static Lens *lookup(Obj client){
    LONG i=InterlockedCompareExchange(&total,0,0);
    while(i-->0)if(list[i].client==client)return list+i;
    return NULL;
}
static bool matches(Obj model){
    static const wchar_t code[]=L"isa.camera.500dh";
    int len=((int (TH *)(Obj))IMPORT(0x52b918))(model);
    if(len!=(sizeof(code)/sizeof(*code))-1)return false;
    const wchar_t *text=((const wchar_t *(TH *)(Obj))IMPORT(0x52b3b4))(model);
    return !wmemcmp(text,code,len);
}
/* Native device list owns both clients, threads and signal connections. */
API Obj TH makeLens(Obj client,Obj info){
    Obj result=((Fn2)APP(0x9f2b0))(client,info);
    int i=total;
    if(i>=16 || !matches(client+0x28)){
        repeatLens=0;
        return result;
    }
    Lens *l=&list[i];
    l->client=client;
    l->number=i+1;
    l->fixed=repeatLens==1;
    InterlockedIncrement(&total);
    repeatLens=l->fixed?2:1;
    return result;
}
/* Label only the UI copy. Keep cloud name reconciliation and room APIs untouched. */
API Obj TH lensTitle(Obj client,Obj out){
    Lens *l=lookup(client);
    if(!l)return ((Fn2)APP(0x9fc10))(client,out);
    ((Obj(TH *)(Obj,const char *))IMPORT(0x52bdb4))(out,l->fixed?"【固定】":"【雲台】");
    ((Fn2)IMPORT(0x52b684))(out,client+0x38);
    return out;
}
API void TH renamed(Obj client,Obj name){
    if(!lookup(client)){
        ((void(TH *)(Obj,Obj))APP(0xa86b0))(client,name);
        return;
    }
    Obj storage;
    Obj copy=lensTitle(client,(Obj)&storage);
    ((void(TH *)(Obj,Obj))APP(0xa86b0))(client,copy);
    ((Do)IMPORT(0x52bdc4))(copy);
}
API Obj TH nextLens(Obj it){
    if(repeatLens==1)return it;
    repeatLens=0;
    return ((Fn1)APP(0xb5890))(it);
}
API Obj TH makeWidget(Obj w,Obj client,Obj parent){
    Obj result=((Fn3)APP(0x4f30))(w,client,parent);
    Lens *l=lookup(client);
    if(l && l->widget!=w){
        /* Qt discards the old widget's pending callbacks when it is destroyed. */
        l->dateBar=l->timeline=NULL;
        l->monitoring=0;
        l->posted=l->phase=l->internalChoice=l->target=0;
        l->checks=l->silent=l->nextTry=l->stopping=l->startPosted=0;
        InterlockedExchange(&l->wantIndex,0);
        l->widget=w;
    }
    return result;
}
/* Each native tile has its own controls even though the model is shared.
   The timeline is constructed independently of the motor control widget. */
API unsigned char TH hasMotorControl(Obj client){
    Lens *l=lookup(client);
    if(l && l->fixed)return 0;
    return ((Flag)APP(0xa0d80))(client);
}
/* The native mode numbers are not in capacity order: 3 is nine, 4 is six.
   Only expand the initial view. The native menu still controls later changes. */
static int initialMode(int count,int mode){
    if(count>6)return 3;
    if(count>4 && mode!=3)return 4;
    if(count>1 && mode==1)return 2;
    return mode;
}
static void initMediaClock(void);
API void TH gridReady(Obj mainUi,int mode){
    gridOwner=mainUi;
    initMediaClock();
    /* Count the whole widget list, including ordinary single-lens cameras. */
    int count=((int (TH *)(Obj))APP(0x62ba0))(mainUi+0x80);
    int selected=initialMode(count,mode);
    if(selected!=mode && PTR(mainUi,0x50)){
        ((void (TH *)(Obj,int,unsigned char))APP(0x8ff10))(PTR(mainUi,0x50),selected-1,0);
    }
    ((void (TH *)(Obj,int))APP(0x5b790))(mainUi,selected);
}

/* One timer per widget. Network callbacks only publish timestamps and
   the normal MISS receiver performs all index requests under its own lock. */
enum { IDLE, SEEK, RETURN_LIVE, QUEUED, CHECK_LIVE };
typedef void (TH *Choose)(Obj,int);
typedef void (TH *Selection)(Obj,int,int,int);
static Obj timelineFor(Obj w){
    Obj ui=PTR(w,0x24);
    return ui ? PTR(ui,0xd8) : NULL;
}
static Lens *ownerOf(Obj timeline){
    LONG n=InterlockedCompareExchange(&total,0,0);
    if(timeline)while(n-->0)if(list[n].timeline==timeline)return list+n;
    return NULL;
}
static Lens *mate(Lens *l){
    int i=(l->number-1)^1;
    return i>=0 && i<InterlockedCompareExchange(&total,0,0) ? list+i : NULL;
}
static LONG observed(volatile LONG *p){return InterlockedCompareExchange(p,0,0);}
static int recent(volatile LONG *p,unsigned seconds){
    unsigned at=(unsigned)observed(p);
    return at && tick()-at<seconds*1221U;
}
static int unixSecond(void){
    union {FILETIME f; unsigned long long t;} now;
    GetSystemTimeAsFileTime(&now.f);
    /* This x86 build uses a 32-bit epoch. Avoid a runtime division helper. */
    uint64_t ft=now.t-116444736000000000ULL;
    if((ft>>32)>=10000000U)return INT32_MAX;
    uint32_t sec,rem;
    __asm__("divl %4" : "=a"(sec),"=d"(rem) :
            "a"((uint32_t)ft),"d"((uint32_t)(ft>>32)),"r"(10000000U));
    return sec>INT32_MAX?INT32_MAX:(int)sec;
}
static int lastEnd(Obj vec){
    int n=((int(TH *)(Obj))APP(0xc470))(vec);
    if(n<=0)return 0;
    Obj e=((Obj(TH *)(Obj,int))APP(0x837e0))(vec,n-1);
    int at=*(int*)e;
    return at>0 && at<=INT32_MAX-e[4]?at+e[4]:0;
}

/* Per-tile compressed replay queues. No borrowed payload is retained.
   A per-lens worker consumes a bounded copy of the compressed stream.
   Native decoder and audio calls always run outside the queue lock. */

/* Render from a short, bounded pool separate from the compressed stream.
   A slot has one reference for the lens, plus one while uploading a texture.
   A seek invalidates the entire pool without freeing in-flight pixels. */
#define SLOTS 18
#define AHEAD 620
#define PRELOAD 23000
#define MEMORY_LIMIT (448L*1024*1024)
typedef struct Frame {
    volatile LONG refs;
    int size, w, h, mode, pts;
    unsigned char pixels[];
} Frame;
static volatile LONG resident;
static void releaseFrame(Frame *fr){
    if(fr && !InterlockedDecrement(&fr->refs)){
        InterlockedExchangeAdd(&resident,-fr->size);
        ((void(__cdecl*)(void*))IMPORT(0x52cec8))(fr);
    }
}
static Frame *allocateFrame(int bytes){
    if(InterlockedExchangeAdd(&resident,bytes)>MEMORY_LIMIT-bytes){
        InterlockedExchangeAdd(&resident,-bytes);return NULL;
    }
    Frame *fr=((void*(__cdecl*)(unsigned))IMPORT(0x52cecc))(sizeof(Frame)+bytes);
    if(!fr){InterlockedExchangeAdd(&resident,-bytes);return NULL;}
    fr->size=bytes;fr->refs=1;
    return fr;
}

typedef struct Block {
    struct Block *next;
    int pts;
    unsigned h[8];
    unsigned char data[];
} Block;
typedef struct { Block *first,*last; } Queue;
typedef struct {
    volatile LONG lock;
    unsigned generation, enabled, primed, files, waits, drops, passes;
    unsigned count,bytes;
    int play, video, audio, edge, first, start, lastIn, lastOut;
    unsigned maxOut, vcount, acount, draws, sourcePause;
    int maxSkew, skew, soundAt, baseAudio, played, meterTime;
    unsigned meterReads;
    LONG voice;
    int nextAudio, seg, lastStamp, lastVideo, lastAudio, anchor, lastMs, epoch, firstPts;
    unsigned fault, draining, restart, lastAudioPush;
    Obj identity;
    Queue q[2];
    int pace,fraction,stretchRest,pcmTime,pcmSize;
    unsigned mapped;
    int packetTime;
    int wall[64],media[64];
    int inputs[64];
    unsigned enqueued;
    int pendingPTS;
    Obj decoder;
    unsigned sent,unknown,late,held,measures;
    unsigned sentAudio,recvAudio;
    uint64_t deviceOrigin;
    int depth, longest, interval, minAhead;
    int adjust[2],duration,cutAt;
    unsigned discarded,adjustments;
    unsigned posted, painted, expired, noSlot, missGL, firstPaint, lastPaint, maxPaint;
    int onScreen, avErr, worst, samples, over100, minSupply, framesReady, aheadMax;
    unsigned clockReads, over200, inlet, origin;
    int lead, leadMin, stampBias, accel, invalid, stalls;
    Obj renderer, pixels;
    unsigned busyGeneration;
    int submitting, prepared;
    Frame *picture[SLOTS];
} Flow;
static Flow flow[16];
static volatile LONG pumping[16];

typedef int64_t (TH *ElapsedAudio)(Obj);
static ElapsedAudio processed;
typedef int (TH *AudioMetric)(Obj);
static AudioMetric capacity,freeSpace;
typedef DWORD (WINAPI *Clock32)(void);
static Clock32 monotonic;
static void initMediaClock(void){
    FARPROC(WINAPI *resolve)(HMODULE,LPCSTR)=(void*)IMPORT(0x52b2b8);
    HMODULE qt=GetModuleHandleW(L"Qt5Multimedia.dll");
    if(qt)processed=(ElapsedAudio)resolve(qt,"?processedUSecs@QAudioOutput@@QBE_JXZ");
    if(qt){
        capacity=(AudioMetric)resolve(qt,"?bufferSize@QAudioOutput@@QBEHXZ");
        freeSpace=(AudioMetric)resolve(qt,"?bytesFree@QAudioOutput@@QBEHXZ");
    }
    monotonic=(Clock32)resolve(GetModuleHandleW(L"kernel32.dll"),"GetTickCount");
}
static unsigned ms(void){
    if(monotonic)return monotonic();
    unsigned t=tick();
    return (t/10000)*8192+(t%10000)*8192/10000;
}
static Flow *stream(Lens *l){return &flow[l-list];}
static void take(Flow *f){
    while(InterlockedCompareExchange(&f->lock,1,0))((void (WINAPI*)(DWORD))IMPORT(0x52b2d8))(0);
}
static void give(Flow *f){InterlockedExchange(&f->lock,0);}
static void releaseBlock(Block *b){((void(__cdecl*)(void*))IMPORT(0x52cec8))(b);}
static void erase(Flow *f){
    for(int k=0;k<2;k++){
        Block *b=f->q[k].first;
        while(b){Block *n=b->next;releaseBlock(b);b=n;}
    }
    for(int j=0;j<SLOTS;j++)releaseFrame(f->picture[j]);
    ++f->generation;
    ((void*(__cdecl*)(void*,int,int))IMPORT(0x52ce58))(&f->enabled,0,sizeof(*f)-8);
}
static void flushMedia(Lens *l){
    Flow *f=stream(l);
    take(f);erase(f);give(f);
}
static void expectMedia(Lens *l,Obj driver){
    Flow *f=stream(l);
    take(f);erase(f);
    f->enabled=1;f->identity=driver;
    f->start=ms();f->pace=1000;
    f->leadMin=f->minSupply=INT32_MAX;
    give(f);
}
static Block *pop(Flow *f,int audio){
    Queue *q=f->q+audio;
    Block *b=q->first;
    if(b){
        q->first=b->next;
        if(!q->first)q->last=NULL;
        --f->count;f->bytes-=b->h[0];
    }
    return b;
}
static void add(Flow *f,Block *b,int audio){
    Queue *q=f->q+audio;
    b->next=NULL;
    if(q->last)q->last->next=b;else q->first=b;
    q->last=b;
    ++f->count;f->bytes+=b->h[0];
}
static int max2(int a,int b){return a>b?a:b;}
static int min2(int a,int b){return a<b?a:b;}
/* CW500 recordings carry a millisecond presentation stamp in word 4,
   local to each file. File sequence numbers restart at zero. Use the
   last Opus interval to join adjacent files, never wall time of arrival. */
static int saveMedia(Lens *l,Obj driver,unsigned *h,Obj data){
    Flow *f=stream(l);
    int a=h[1]>=0x400;
    if(!data || !h[0] || h[0]>2097152 || h[4]>86400000U)return -1;
    unsigned now=ms();
    take(f);
    if(!f->enabled || driver!=f->identity){int pass=f->fault?0:-1;give(f);return pass;}
    if(f->fault){give(f);return 0;}
    if(f->count>=2400 || f->bytes+h[0]>36U*1024*1024 ||
        (f->primed && f->edge-f->play>48000)){
        erase(f);f->fault=1;give(f);return 0;
    }
    int stamp=(int)h[4];
    /* A new selection can be followed by a tail packet from the previous
       file. Bind the initial origin to video from the requested interval.
       Do not let a stale packet permanently disable the prebuffer. */
    if(!f->files){
        int64_t distance=(int64_t)h[6]-l->target;
        if(a || (l->target && h[6] && (distance< -12 || distance>35) &&
                 now-f->start<3000)){
            ++f->discarded;
            give(f);return -1;
        }
        f->files=1;f->seg=-stamp;f->firstPts=stamp;f->first=now;
    }
    int prior=a?f->lastAudio:f->lastVideo;
    int have=a?f->acount:f->vcount;
    int pts=stamp+f->seg+f->adjust[a];
    int duration=a?40:(f->duration?f->duration:50);
    int next=have?prior+duration:f->edge;
    /* Separate a rollover from an isolated timestamp reset. A file
       boundary changes the shared epoch once; a bad leading packet
       changes only the affected lane until timestamps agree again. */
    if(have && pts+700<prior && h[2]<12 && stamp+700<f->lastStamp &&
        f->vcount && f->edge-f->cutAt>650){
        int end=f->acount?f->lastAudio+40:f->lastVideo+duration;
        /* Keep one common origin for both tracks. Small overlaps are
           normal at cuts. A longer video tail means there is real footage
           even though the corresponding audio was not supplied. */
        int videoEnd=f->lastVideo+(f->duration?f->duration:50);
        if(videoEnd-end>220)end=videoEnd;
        f->seg=end-stamp;
        f->adjust[0]=f->adjust[1]=0;
        f->cutAt=f->edge;
        f->lastStamp=0;
        pts=end;
        ++f->files;
    }
    if(f->adjust[a] && stamp+f->seg>=next-25 && stamp+f->seg<=next+25){
        f->adjust[a]=0;pts=stamp+f->seg;
    }
    /* A missing part of either lane must not displace all subsequent
       packets relative to the unmodified timestamp on the other lane.
       Keep isolated bad stamps local, without changing future file time. */
    int shared=stamp+f->seg;
    if((!have || shared>prior) && shared>=f->edge-350 && shared<=f->edge+750){
        f->adjust[a]=0;pts=shared;
    }
    int closeToEdge=pts>=f->edge-350 && pts<=f->edge+750;
    int atBoundary=f->cutAt && stamp<600 && pts>=f->cutAt-200 && pts<=f->cutAt+1600;
    if((pts<next-1250 || pts>next+1250) &&
       !((closeToEdge || atBoundary) && (!have || pts>prior))){
        ++f->adjustments;
        /* Never propagate an isolated outlier into the next file. */
        pts=next;
    }
    /* A new file may start a few video frames before the end of
       the previous audio interval. Keep ordering without adding a
       frame duration to each overlapping stamp. The shared origin
       must win again as soon as native timestamps catch up. */
    if(have && pts<=prior)pts=prior+1;
    if(!a && have && pts-prior>=35 && pts-prior<=75)f->duration=pts-prior;
    if(f->lastIn)f->sourcePause=max2(f->sourcePause,(int)(now-f->lastIn));
    f->lastIn=now;
    f->lastStamp=max2(f->lastStamp,stamp);
    Block *b=((void*(__cdecl*)(unsigned))IMPORT(0x52cecc))(sizeof(Block)+h[0]+64);
    if(!b){erase(f);f->fault=3;give(f);return 0;}
    b->pts=pts;
    memcpy(b->h,h,28);b->h[7]=0;
    memcpy(b->data,data,h[0]);
    ((void*(__cdecl*)(void*,int,int))IMPORT(0x52ce58))(b->data+h[0],0,64);
    if(a){f->lastAudio=pts;f->acount++;}
    else{
        if(f->vcount)f->interval=max2(f->interval,pts-f->lastVideo);
        f->lastVideo=pts;f->vcount++;
    }
    f->edge=max2(pts,f->edge);
    add(f,b,a);
    give(f);
    return 1;
}

#define AUDIO_WINDOW 64

/* 1x always: one millisecond of media for one millisecond of elapsed
   time. Audio samples are passed to Qt unchanged. A validated output
   position, not the input packet count, selects the displayed image. */
static int measuredAudio(Flow *f,unsigned now){
    if(!f->voice || !f->soundAt || !f->meterReads || f->played<=0 ||
       (unsigned)(now-f->meterTime)>220 || !f->mapped)return -1;
    int play=f->played+(int)(now-f->meterTime);
    unsigned n=f->mapped,limit=n>AUDIO_WINDOW?n-AUDIO_WINDOW:0;
    while(n>limit){
        unsigned slot=(--n)&(AUDIO_WINDOW-1);
        int gap=play-f->wall[slot];
        if(gap>180)return -1;
        if(gap>=0)return f->media[slot]+gap;
    }
    return -1;
}
static void step(Flow *f,unsigned now){
    if(!f->primed || (int)(now-f->lastMs)<0)return;
    f->play=f->epoch+(int)(now-f->anchor);
    f->lastMs=now;
    int budget=(f->acount?min2(f->lastVideo,f->lastAudio):f->lastVideo)-f->play;
    if(f->minSupply>budget)f->minSupply=budget;
}

static int screenTime(Flow *f,unsigned now){
    if(!f->primed)return f->play;
    if(f->voice && f->origin && (now-f->origin<1800 || f->audio>=f->play))
        return f->play+f->stampBias;
    return f->play;
}
static int reference(Flow *f,unsigned now){
    if(!f->voice || !f->origin || now-f->origin>=1800)return -1;
    return f->epoch+(int)(now-f->anchor)+f->stampBias;
}

API void TH publishAudio(Obj device,Obj pcm){
    LONG n=observed(&total);
    Flow *active=NULL;
    unsigned gen=0;
    int quietBytes=0;
    int bytes=((int(TH *)(Obj))IMPORT(0x52b944))(pcm);
    while(n-->0){
        Lens *l=list+n;
        if(observed(&l->sink)!=(LONG)device || !observed(&l->inHistory))continue;
        Flow *f=stream(l);
        take(f);
        if(f->enabled && f->voice==(LONG)device && f->soundAt){
            gen=f->generation;active=f;
            if(!f->pcmSize)f->pcmSize=bytes;
            int stamp=f->packetTime+f->baseAudio;
            if(f->recvAudio<f->sentAudio){
                stamp=f->inputs[f->recvAudio++&63];
            }else ++f->unknown;
            if(bytes==1280 || bytes==640){
                int samples=bytes/2;
                /* An absent part of the audio track is silence on the
                   recording timeline. Never stretch real samples or move
                   the next file's sound earlier to cover that interval. */
                int hole=stamp-f->baseAudio-f->pcmTime/16;
                if(hole>75 && hole<=15000){
                    quietBytes=hole*(bytes/40);
                    f->pcmTime+=hole*16;
                    f->stretchRest+=hole;
                }
                unsigned index=(f->mapped++)&(AUDIO_WINDOW-1);
                f->wall[index]=f->pcmTime/16;
                f->media[index]=stamp;
                f->packetTime+=40;
                f->pcmTime+=samples*(1280/bytes);
            }
        }
        give(f);break;
    }
    if(quietBytes){
        ((Choose)IMPORT(0x52b564))(pcm,bytes+quietBytes);
        Obj samples=((Obj(TH*)(Obj))IMPORT(0x52bc9c))(pcm);
        ((void*(__cdecl*)(void*,const void*,unsigned))IMPORT(0x52ce54))(samples+quietBytes,samples,bytes);
        ((void*(__cdecl*)(void*,int,int))IMPORT(0x52ce58))(samples,0,quietBytes);
    }
    ((void(TH*)(Obj,Obj))APP(0xda0f0))(device,pcm);
    if(active && processed && PTR(device,0x24)){
        Obj output=PTR(device,0x24);
        int64_t played=processed(output);
        int buffered=0;
        if(capacity && freeSpace && (bytes==1280 || bytes==640)){
            int b=capacity(output),space=freeSpace(output);
            if(b>0 && b<bytes*20 && space>=0 && space<=b)
                buffered=(b-space)*40/bytes;
        }
        if(played<0)return;
        take(active);
        if(gen==active->generation && active->voice==(LONG)device){
            if(!active->meterReads || (uint64_t)played<active->deviceOrigin)
                active->deviceOrigin=(uint64_t)played;
            uint64_t delta=(uint64_t)played-active->deviceOrigin;
            /* One running output can span several replay requests. */
            active->played=(int)((unsigned)delta/1000+((unsigned)(delta>>32))*4294967U);
            active->meterTime=ms();
            active->played-=buffered;
            active->inlet=buffered;
            ++active->meterReads;
            /* Windows may report whole periods at a time. Interpolate
               with a 1x clock between valid measurements; never change
               the number of samples or the duration of an interval. */
            int head=measuredAudio(active,active->meterTime);
            if(head>=0 && active->primed && active->meterTime-active->soundAt>500){
                int pos=active->epoch+(int)(active->meterTime-active->anchor);
                int delta=head-pos;
                if(delta>=-850 && delta<=850){
                    int e=delta-active->stampBias;
                    active->stampBias+=max2(-8,min2(8,e/4));
                    active->origin=active->meterTime;
                    active->accel=delta;
                }
            }
        }
        give(active);
    }
}

/* Native queue occupancy only. The accelerated renderer can submit
   pictures directly and enqueue only one timeline sample per five frames. */
static Flow *pictureOwner(Obj q){
    LONG n=observed(&total);
    while(n-->0){
        if(!observed(&list[n].inHistory))continue;
        Flow *f=flow+n;
        if(*(Obj volatile*)&f->decoder!=q-0xcc)continue;
        take(f);
        if(f->enabled && f->decoder && f->decoder+0xcc==q)return f;
        give(f);
    }
    return NULL;
}
API void TH pictureQueued(Obj q,Obj pair){
    ((void(TH*)(Obj,Obj))APP(0xbdda0))(q,pair);
    int count=((int(TH*)(Obj))APP(0xbe270))(q);
    Flow *f=pictureOwner(q);
    if(f){
        f->enqueued++;
        f->depth=count;
        give(f);
    }
}
API unsigned char TH imageEmpty(Obj q){
    if(((Flag)APP(0xbde60))(q))return 1;
    int count=((int(TH*)(Obj))APP(0xbe270))(q);
    Flow *f=pictureOwner(q);
    if(!f)return 0;
    f->depth=count-1;
    give(f);
    return 0;
}


/* Both OpenGL decode paths call this notification while the decoder
   still owns the completed YUV frame. Copy only the active lens. */
API void TH pictureReady(Obj client){
    int copied=0;
    Lens *l=lookup(client);
    if(l && !shuttingDown && observed(&l->inHistory)){
        Flow *f=stream(l);
        Obj d=PTR(client,0x14);
        Obj w=d?PTR(d,0x1d8):NULL;
        Obj src=w?PTR(w,0x1c):NULL;
        Obj renderer=w?PTR(w,0x18):NULL;
        int width=w?*(int*)(w+0x20):0,height=w?*(int*)(w+0x24):0;
        int mode=renderer?*(int*)(renderer+4):-1;
        int sane=renderer && src && w[0x28] && src==PTR(d,0x1dc) &&
             width>=64 && width<=4096 && height>=48 && height<=3072 &&
             !(width&1) && !(height&1) && width<=*(int*)(d+0x1e0) &&
             height<=*(int*)(d+0x1e4);
        int pos=-1, oldest=INT32_MAX, pts=0;
        unsigned gen=0;
        Frame *fr=NULL;
        take(f);
        if(f->enabled && f->submitting && f->generation==f->busyGeneration && d==f->decoder){
            if(sane){
                gen=f->generation;pts=f->pendingPTS;
                f->renderer=renderer;f->pixels=src;
                for(int j=0;j<SLOTS;j++){
                    Frame *r=f->picture[j];
                    if(!r){pos=j;break;}
                    if(r->pts<oldest && r->pts<f->onScreen && observed(&r->refs)==1){oldest=r->pts;pos=j;}
                }
                if(pos>=0){fr=f->picture[pos];f->picture[pos]=NULL;}
            }else ++f->missGL;
        }
        give(f);
        if(pos>=0){
            int bytes=width*height*3/2;
            if(fr && fr->size!=bytes){releaseFrame(fr);fr=NULL;}
            if(!fr)fr=allocateFrame(bytes);
            if(fr){
                fr->pts=pts;fr->w=width;fr->h=height;fr->mode=mode;
                memcpy(fr->pixels,src,bytes);
            }
            take(f);
            if(f->enabled && f->generation==gen && !f->picture[pos]){
                if(fr){
                    f->picture[pos]=fr;fr=NULL;
                    f->posted++;copied=f->prepared;f->prepared=1;
                    f->aheadMax=max2(f->aheadMax,pts-f->play);
                }else ++f->noSlot;
            }
            give(f);
            releaseFrame(fr);
        }
    }
    if(!copied)((Do)APP(0xa9080))(client);
}
typedef void(TH *Paint)(Obj,Obj,int,int);
API void TH showPicture(Obj renderer,Obj pixels,int width,int height){
    LONG n=observed(&total);
    unsigned gen=0;
    Flow *owner=NULL;Frame *best=NULL;
    int mode=*(int*)(renderer+4);
    while(n-->0 && !shuttingDown){
        if(!observed(&list[n].inHistory))continue;
        Flow *f=flow+n;
        if(*(Obj volatile*)&f->renderer!=renderer)continue;
        take(f);
        if(!f->enabled || f->renderer!=renderer || f->pixels!=pixels){
            give(f);continue;
        }
        unsigned now=ms();
        step(f,now);
        int at=screenTime(f,now);
        if(reference(f,now)>=0)++f->clockReads;
        int deadline=at+(f->duration?f->duration/2:24);
        int newest=-1,ready=0;
        for(int j=0;j<SLOTS;j++){
            Frame *q=f->picture[j];
            if(!q || q->w!=width || q->h!=height || q->mode!=mode)continue;
            newest=max2(newest,q->pts);
            if(q->pts>deadline){++ready;continue;}
            if(q->pts>=f->onScreen && (!best || q->pts>best->pts))best=q;
        }
        if(!best){
            for(int j=0;j<SLOTS;j++){
                Frame *q=f->picture[j];
                if(q && q->w==width && q->h==height && q->mode==mode &&
                   q->pts>=f->onScreen && (!best || q->pts<best->pts))best=q;
            }
        }
        if(best){
            InterlockedIncrement(&best->refs);
            owner=f;gen=f->generation;
            f->framesReady=ready;f->lead=newest-at;
            if(f->primed && f->draws>20)f->leadMin=min2(f->leadMin,f->lead);
        }else ++f->invalid;
        give(f);
        break;
    }
    ((Paint)APP(0x714d0))(renderer,best?best->pixels:pixels,width,height);
    if(best){
        unsigned now=ms();
        take(owner);
        if(owner->generation==gen && owner->primed && (!owner->painted || best->pts!=owner->onScreen)){
            if(!owner->painted)owner->firstPaint=now;
            if(owner->lastPaint){
                int gap=(int)(now-owner->lastPaint);
                owner->maxPaint=max2(owner->maxPaint,gap);
                if(gap>200)++owner->expired;
                if(gap>350)++owner->stalls;
            }
            ++owner->painted;
            owner->lastPaint=now;
            owner->onScreen=best->pts;
            int a=reference(owner,now);
            if(a>=0 && now-owner->soundAt>650){
                int e=a-best->pts;
                int raw=measuredAudio(owner,now);
                if(raw>=0){
                    int diff=raw-best->pts;
                    if(diff<0)diff=-diff;
                    owner->maxSkew=max2(owner->maxSkew,diff);
                    ++owner->measures;
                    if(diff>100)++owner->late;
                }
                owner->avErr=e;
                if(e<0)e=-e;
                ++owner->samples;
                if(e>100)++owner->over100;
                if(e>200)++owner->over200;
                owner->worst=max2(owner->worst,e);
            }
        }
        give(owner);
        releaseFrame(best);
    }
}

typedef struct {
    Obj d,session,decoder;
    LONG voice;
    unsigned gen;
} Batch;
static void sendBlock(Lens *l,Batch *batch,Block *b){
    Flow *f=stream(l);
    Obj d=batch->d;
    int audio=b->h[1]>=0x400;
    take(f);
    int valid=f->enabled && f->generation==batch->gen && f->identity==d;
    if(valid && !audio){
        f->pendingPTS=b->pts;f->busyGeneration=batch->gen;
        f->submitting=1;f->decoder=batch->decoder;
    }
    if(valid && audio){
        valid=observed(&l->sink)==batch->voice;
        if(valid)f->inputs[f->sentAudio++&63]=b->pts;
    }
    give(f);
    if(valid && !shuttingDown && observed(&l->inHistory) &&
       PTR(l->client,0x44)==d && PTR(d,0x68)==l->client &&
       PTR(d,0x6c)==batch->decoder && batch->decoder==PTR(l->client,0x14) &&
       PTR(d,0x44)==batch->session && batch->session){
        unsigned stamp=ms();
        if(!audio)InterlockedExchange(&l->recorded,b->h[6]);
        ((Receive)APP(0xc7a40))(d,batch->session,(Obj)b->h,b->data,d);
        if(!audio){
            unsigned now=ms();
            take(f);
            if(f->generation==batch->gen){
                f->longest=max2(f->longest,(int)(now-stamp));
                f->video=b->pts;
                if(f->lastOut)f->maxOut=max2(f->maxOut,(int)(now-f->lastOut));
                f->lastOut=now;f->draws++;
            }
            give(f);
        }
    }
    if(!audio && valid){
        take(f);
        if(f->generation==batch->gen)f->submitting=0;
        give(f);
    }
    releaseBlock(b);
}
static int deliver(Lens *l){
    Flow *f=stream(l);
    Obj d=PTR(l->client,0x44);
    unsigned now=ms();
    Block *audio[36],*frame=NULL;
    int n=0;
    if(!d)return 0;
    take(f);
    if(!f->enabled || f->identity!=d || !f->files){
        give(f);return 0;
    }
    Queue *vq=f->q,*aq=f->q+1;
    if(!f->primed){
        int ready=(f->acount?min2(f->lastAudio,f->lastVideo):f->lastVideo)-f->play;
        unsigned waited=now-f->first;
        if(!vq->first || waited<20000 || (ready<PRELOAD && (waited<24500 || ready<3500))){
            if(waited<18500 || (waited<21500 && ready<PRELOAD-1450)){give(f);return 0;}
        }else{
            if(f->waits)f->fraction+=(int)waited;
            f->primed=1;
            f->anchor=now;f->epoch=f->play-(observed(&l->sink)?220:0);
            f->lastMs=now;f->restart=now;f->lastOut=0;f->lastPaint=0;
        }
    }
    LONG voice=observed(&l->sink);
    if(f->voice!=voice){
        f->voice=voice;f->meterReads=0;f->meterTime=0;f->played=0;
        f->soundAt=0;f->skew=0;f->origin=0;f->stampBias=0;
        f->sentAudio=0;f->recvAudio=0;f->mapped=0;f->pcmTime=0;f->packetTime=0;
    }
    step(f,now);
    int pos=f->play;
    /* Stop at the end of audio already submitted, while there is
       still enough input for all the associated video. Prefer a Qt
       read boundary (64 x 1280 bytes is five complete 16 KiB reads).
       Keep both compressed queues and all decoded pictures for resume. */
    int reserve=(f->acount?min2(f->lastAudio,f->lastVideo):f->lastVideo)-pos;
    if(f->primed && !f->draining){
        int aligned=voice && f->soundAt && f->pcmSize==1280 &&
            f->sentAudio && f->sentAudio==f->recvAudio && !(f->pcmTime&8191);
        if(reserve<2050 || (aligned && reserve<4760)){
            int end=voice && f->soundAt?f->audio+40:pos;
            f->draining=max2(1,end);
        }
    }
    if(f->draining && screenTime(f,now)>=(int)f->draining){
        f->primed=0;f->first=now;f->play=(int)f->draining;
        f->draining=0;f->voice=0;f->soundAt=0;f->origin=0;
        ++f->waits;
        give(f);return 0;
    }
    /* Don't wait on a full decoder from either thread. IMI's queue
       limits are 50 pictures and 200 compressed audio packets. */
    if(f->depth>12){
        ++f->held;
        give(f);return 0;
    }
    Batch batch={d,PTR(d,0x44),PTR(d,0x6c),voice,f->generation};
    int due=screenTime(f,now);
    int early=f->prepared || (!f->missGL && batch.decoder && PTR(batch.decoder,0x1d8));
    if(vq->first && vq->first->pts<=due+(early?AHEAD:32)){
        frame=pop(f,0);
        f->pendingPTS=frame->pts;
        f->decoder=PTR(d,0x6c);
        ++f->sent;
    }
    while(f->primed && !f->draining && (!voice || f->sentAudio-f->recvAudio<28) && aq->first && n<36){
        /* The silence preceding the next real packet must be queued
           at the deadline for the start of the hole, not its end. */
        int next=aq->first->pts;
        if(next>pos+(voice?1600:0)){
            int from=f->audio+40;
            if(!voice || !f->soundAt || from>pos+1600 || next-from<=75 || next-from>15000)break;
        }
        Block *b=pop(f,1);
        if(!voice || (!f->soundAt && b->pts<pos+205)){
            releaseBlock(b);
            continue;
        }
        if(!f->soundAt){
            f->baseAudio=min2(b->pts,pos+220);
            f->soundAt=now;
        }
        f->audio=b->pts;f->lastAudioPush=now;
        audio[n++]=b;
    }
    give(f);
    for(int j=0;j<n;j++)sendBlock(l,&batch,audio[j]);
    if(frame)sendBlock(l,&batch,frame);
    return frame!=NULL;
}
static void nap(int delay){
    ((void(WINAPI*)(DWORD))IMPORT(0x52b2d8))(delay);
}
/* One consumer per active lens. Do not stall the receive callback or
   the GUI on a blocking hardware decode. Ownership ends at a seek. */
static DWORD WINAPI drain(LPVOID arg){
    Lens *l=arg;
    Flow *f=stream(l);
    while(!shuttingDown && observed(&l->inHistory)){
        take(f);
        int keep=f->enabled && f->identity && f->identity==PTR(l->client,0x44);
        give(f);
        if(!keep)break;
        nap(deliver(l)?0:6);
    }
    InterlockedExchange(pumping+(l-list),0);
    return 0;
}
static void ensureWorker(Lens *l){
    volatile LONG *busy=pumping+(l-list);
    if(shuttingDown || InterlockedCompareExchange(busy,1,0))return;
    HANDLE h=((HANDLE(WINAPI*)(LPSECURITY_ATTRIBUTES,SIZE_T,LPTHREAD_START_ROUTINE,
        LPVOID,DWORD,LPDWORD))IMPORT(0x52b278))(NULL,0,drain,l,0,NULL);
    if(h)((BOOL(WINAPI*)(HANDLE))IMPORT(0x52b2e4))(h);
    else InterlockedExchange(busy,0);
}
static void finishWorker(Lens *l){
    flushMedia(l);
    unsigned start=ms();
    while(observed(pumping+(l-list)) && ms()-start<900)nap(4);
}
typedef Obj(TH *ReadImage)(Obj,Obj,Obj,int,Obj);
API Obj TH displayTick(Obj c,Obj out,Obj meta,int rate,Obj info){
    Obj result=((ReadImage)APP(0xa1140))(c,out,meta,rate,info);
    Lens *l=lookup(c);
    if(l && l->widget && !shuttingDown && observed(&l->inHistory)){
        Flow *f=stream(l);
        take(f);
        int hold=f->enabled && !f->primed;
        int draw=0;
        if(f->enabled && f->prepared && f->primed){
            unsigned now=ms();
            step(f,now);
            int due=screenTime(f,now)+22;
            for(int j=0;j<SLOTS;j++){
                Frame *fr=f->picture[j];
                if(fr && fr->pts>f->onScreen && fr->pts<=due){draw=1;break;}
            }
        }
        give(f);
        if(hold)((int(TH*)(Obj))IMPORT(0x52bcd4))(l->widget+0x34);
        if(draw)((Do)APP(0x8470))(l->widget);
    }
    return result;
}
/* Record actual installs of native headers, not merely sends. */
API Obj TH indexApplied(Obj dst,Obj src){
    Obj result=((Fn2)APP(0x83480))(dst,src);
    Lens *l=ownerOf(dst-0x40);
    if(l && lastEnd(dst)>0)InterlockedIncrement(&l->generation);
    return result;
}
/* This is only the receiver's periodic refresh decision. The original
   90-second guard, assembly reset, RDT request and Qt delivery stay intact.
   CW500s with a successfully loaded card can have client[0x40] unset. */
API unsigned char TH refreshAllowed(Obj c){
    Lens *l=lookup(c);
    if(!l)return ((Flag)APP(0x9fd20))(c);
    if(shuttingDown || !observed(&l->lastRead))return 0;
    int wanted=observed(&l->wantIndex);
    if(!wanted && (!observed(&l->generation) || observed(&l->inHistory)))return 0;
    unsigned interval=wanted?91U:observed(&l->reads)<2?(l->fixed?155U:120U):180U;
    if(recent(&l->lastRead,interval) || recent(&l->lastAction,30))return 0;
    Lens *m=mate(l);
    if(m && (recent(&m->lastRead,25) || recent(&m->lastAction,30)))return 0;
    return 1;
}
static void TH watchPlayback(Obj w);
static void arm(Lens *l){
    if((l->phase || l->monitoring) && !l->posted){
        l->posted=1;
        defer(l->phase?500:2000,l->widget,watchPlayback);
    }
}
static void beginPhase(Lens *l,int phase){
    l->monitoring=0;
    l->phase=phase;
    l->rounds=l->firstSecond=l->progress=l->lastChange=0;
    l->phaseTime=l->progressTime=tick();
}
static void cancel(Lens *l){
    InterlockedExchange(&l->wantIndex,0);
    l->target=l->repairs=0;
    beginPhase(l,IDLE);
}
static void choose(Lens *l,int when){
    l->internalChoice=1;
    ((Choose)APP(0x82840))(l->timeline,when);
    l->internalChoice=0;
}
/* All native selections (including return-to-live) and internal retries
   pass here. Cancel older work immediately on an explicit live selection. */
API void TH selected(Obj timeline,int start,int offset,int end){
    Lens *l=ownerOf(timeline);
    if(l){
        InterlockedExchange(&l->lastAction,(LONG)tick());
        finishWorker(l);
        if(!l->internalChoice)cancel(l);
        InterlockedExchange(&l->wantIndex,0);
        if(start>0 && offset>=0 && offset<=INT32_MAX-start){
            l->target=start+offset;
            l->liveMark=observed(&l->liveFrames);
            InterlockedExchange(&l->recorded,0);
            InterlockedExchange(&l->inHistory,1);
            beginPhase(l,SEEK);
        }else{
            InterlockedExchange(&l->inHistory,0);
            if(!l->internalChoice || l->phase!=RETURN_LIVE)beginPhase(l,IDLE);
        }
        arm(l);
    }
    ((Selection)APP(0x9bf00))(timeline,start,offset,end);
}
/* Only the Real Time date cell emits here. The native control supplies
   the last cached card timestamp. A newer index can turn that into a seek.
   Keep its Qt signal, substituting the native live sentinel for CW500 only. */
API void TH liveDate(Obj bar,int cached){
    LONG n=observed(&total);
    while(n-->0){
        Lens *l=list+n;
        if(l->dateBar==bar && bar && !shuttingDown){
            cancel(l);
            ++l->liveClicks;
            cached=INT32_MAX;
            break;
        }
    }
    ((Choose)APP(0x9c340))(bar,cached);
}
static int canDispatch(Lens *l){
    Lens *m=mate(l);
    if(recent(&l->lastAction,30) || recent(&l->lastRead,10))return 0;
    if(m && (m->phase==SEEK || m->phase==RETURN_LIVE || m->phase==CHECK_LIVE ||
             recent(&m->lastAction,30) || recent(&m->lastRead,10)))return 0;
    return 1;
}
static int available(Lens *l,int when){return lastEnd(l->timeline+0x40)>when;}
/* The original selector converts a time past the last indexed segment to
   live. Retain an older requested time until it is covered by a fresh list. */
API void TH seekAt(Obj tl,int when){
    Lens *l=ownerOf(tl);
    if(!l || shuttingDown || !l->widget || timelineFor(l->widget)!=tl){
        ((Choose)APP(0x82840))(tl,when);
        return;
    }
    cancel(l);
    Obj ui=PTR(l->widget,0x24);
    if(when==INT32_MAX && !ui[0x20] && *(int*)(ui+0x2c)==10){
        LONG mark=observed(&l->liveFrames);
        choose(l,INT32_MAX);
        l->liveMark=mark;
        beginPhase(l,CHECK_LIVE);
        arm(l);
        return;
    }
    if(when<=0 || when>=unixSecond()-25 || ui[0x20] || *(int*)(ui+0x2c)!=10){
        choose(l,when);
        return;
    }
    int covered=available(l,when);
    if(covered && canDispatch(l)){choose(l,when);return;}
    l->target=when;
    l->queuedGeneration=observed(&l->generation);
    if(!covered)InterlockedExchange(&l->wantIndex,1);
    beginPhase(l,QUEUED);
    arm(l);
}
static void resetLive(Lens *l){
    beginPhase(l,RETURN_LIVE);
    l->liveMark=observed(&l->liveFrames);
    choose(l,INT32_MAX);
}
static void TH watchPlayback(Obj w){
    Obj c=PTR(w,0x28);
    Lens *l=lookup(c);
    if(!l || l->widget!=w)return;
    l->posted=0;
    if(shuttingDown || (!l->phase && !l->monitoring))return;
    Obj ui=PTR(w,0x24),tl=timelineFor(w);
    if(!tl || tl!=l->timeline || ui[0x20] || !w[0x20] || !((Flag)IMPORT(0x52cad8))(w)
       || !((Flag)APP(0x9fd60))(c) || !((Flag)APP(0xa0030))(c)
       || ((Flag)APP(0x9fdf0))(c) || *(int*)(ui+0x2c)!=10){
        cancel(l);return;
    }
    ++l->rounds;
    unsigned now=tick(),age=now-l->phaseTime;
    int shown=*(int*)(tl+0x44);
    int accepted=*(int*)(tl+0x48)<0;
    if(l->phase==CHECK_LIVE){
        /* Never let a late index refresh replay a cancelled request. */
        if(!ui[0x161] && observed(&l->liveFrames)!=l->liveMark && accepted &&
           (int64_t)shown>=unixSecond()-6){
            cancel(l);
        }else if(age>=32U*1221){
            cancel(l);
            if(ui[0x161] || observed(&l->liveFrames)==l->liveMark)
                choose(l,INT32_MAX);
        }
    }else if(l->monitoring){
        /* A successful start does not guarantee that the next card file
           will arrive. Ignore quiet audio, look for stalled video only. */
        LONG frame=observed(&l->recorded);
        if(!ui[0x161] || !observed(&l->inHistory) || !accepted){
            cancel(l);
        }else{
            int reached=shown<frame?shown:frame;
            if(reached>l->progress){
                l->progress=reached;
                l->progressTime=now;
            }else if(now-l->progressTime>=44U*1221 && canDispatch(l) &&
                     *(volatile LONG*)APP(0x86e9ec)<=0){
                ++l->stalls;
                l->target=l->progress;
                ++l->repairs;
                resetLive(l);
            }
        }
    }else if(l->phase==QUEUED){
        if(available(l,l->target) && canDispatch(l)){
            InterlockedExchange(&l->wantIndex,0);
            beginPhase(l,IDLE);
            choose(l,l->target);
        }else if(age>240U*1221 || (observed(&l->generation)-l->queuedGeneration>=2 &&
                  !available(l,l->target))){
            cancel(l);
        }
    }else if(l->phase==SEEK){
        LONG frame=observed(&l->recorded);
        int64_t delta=(int64_t)frame-l->target,lag=(int64_t)frame-shown;
        if(frame && delta>=-12 && delta<=35+age/1221 && ui[0x161] && accepted &&
           lag>=-8 && lag<=12){
            int reached=shown<frame?shown:frame;
            if(!l->firstSecond)l->firstSecond=reached;
            if(reached>l->progress){
                l->progress=reached;
                l->progressTime=now;
                l->lastChange=l->rounds;
            }
            if(age>=8U*1221 && l->progress-l->firstSecond>=8){
                l->phase=IDLE;
                l->monitoring=l->fixed;
            }
        }
        if(l->firstSecond && !ui[0x161] && accepted && observed(&l->liveFrames)!=l->liveMark){
            InterlockedExchange(&l->inHistory,0);
            cancel(l);
        }
        Flow *pending=stream(l);
        take(pending);
        int filling=pending->enabled && !pending->primed && pending->files && ms()-pending->lastIn<4000;
        give(pending);
        if(l->phase && ((!filling && now-l->progressTime>=40U*1221) || age>=110U*1221)){
            if(l->progress>l->target)l->target=l->progress;
            ++l->repairs;
            resetLive(l);
        }
    }else if(l->phase==RETURN_LIVE){
        if(observed(&l->liveFrames)!=l->liveMark && !ui[0x161] && accepted){
            if(!l->firstSecond)l->firstSecond=shown;
            if(shown>=l->firstSecond+6){
                if(l->repairs>=2)cancel(l);
                else if(age>=35U*1221 && available(l,l->target)){
                    /* The other tile may still be recovering or loading its
                       index. Rejoin the same queue as normal card requests. */
                    l->queuedGeneration=observed(&l->generation);
                    beginPhase(l,QUEUED);
                }
            }
        }
        /* No automatic disconnect here. A second failed attempt finishes in
           live mode, never with a stranded pending playback timestamp. */
        if(l->phase==RETURN_LIVE && age>=65U*1221){
            cancel(l);
            choose(l,INT32_MAX);
        }
    }
    arm(l);
}

/* IMI's title-bar exit already releases each client through the manager.
   Use that same cleanup for an external Windows close, which otherwise only
   closes the Qt top-level widget. Only handle an active CW500 window. */
typedef unsigned char (TH *NativeEvent)(Obj,Obj,MSG*,long*);
static int closeQueued;
/* The manager may finish closing streams without dismissing its window
   when a tile was already stopped. A receiver-bound timer cannot outlive
   that window. Never request a second manager shutdown or cancel recording. */
static int releaseWindow;
static void TH finalWindowClose(Obj window){
    if(!shuttingDown || closeQueued || !gridOwner || PTR(window,0x1c)!=gridOwner ||
       window[0x28] || *(volatile LONG*)APP(0x86e9ec)>0 ||
       !((Flag)IMPORT(0x52cad8))(window))return;
    releaseWindow=1;
    ((Flag)IMPORT(0x52c81c))(window);
}
/* The original confirmation starts a nested event loop. Serialize clicks
   and external close requests through the same UI-thread guard. */
API void TH titleClose(Obj ui){
    if(closeQueued || shuttingDown)return;
    closeQueued=1;
    ((Do)APP(0x5b430))(ui);
    closeQueued=0;
}
API void TH closingPage(Obj ui,int page){
    if(ui==gridOwner && page==9){
        InterlockedExchange(&shuttingDown,1);
        for(int j=0;j<observed(&total);++j)finishWorker(list+j);
    }
    ((void(TH *)(Obj,int))APP(0x59510))(ui,page);
}
static void TH finishWindow(Obj window){
    Obj ui=PTR(window,0x1c);
    if(!shuttingDown && !window[0x28] && ui && ui==gridOwner){
        if(*(volatile LONG*)APP(0x86e9ec)>0){
            /* Use the application's recording confirmation, including Cancel. */
            ((Do)APP(0x5b430))(ui);
        }else{
            ui[0x9d]=1;
            defer(16000,window,finalWindowClose);
            closingPage(ui,9);
            ((Do)APP(0x99ac0))(ui);
        }
    }
    closeQueued=0;
}
API unsigned char TH mainNative(Obj window,Obj kind,MSG *msg,long *result){
    if(msg && msg->message==WM_CLOSE && total && gridOwner && PTR(window,0x1c)==gridOwner){
        if(releaseWindow && shuttingDown && !closeQueued && !window[0x28] &&
           *(volatile LONG*)APP(0x86e9ec)<=0)
            return ((NativeEvent)IMPORT(0x52cb84))(window,kind,msg,result);
        if(!shuttingDown && !closeQueued && !window[0x28]){
            closeQueued=1;
            defer(1,window,finishWindow);
        }
        if(result)*result=0;
        return 1;
    }
    return ((NativeEvent)IMPORT(0x52cb84))(window,kind,msg,result);
}

/* Bound to the tile, never the network callback. No further startup actions
   are allowed after a video frame, user playback, protection or shutdown. */
static void TH start(Obj w);
static void scheduleStart(Lens *l,unsigned delay){
    if(!l->startPosted && !shuttingDown){
        l->startPosted=1;
        defer(delay,l->widget,start);
    }
}
static int gotVideo(Lens *l){
    return InterlockedCompareExchange(&l->everPlayed,0,0)!=0;
}
static void TH start(Obj w){
    Obj c=PTR(w,0x28);
    Lens *l=lookup(c);
    if(!l || l->widget!=w)return;
    l->startPosted=0;
    Obj ui=PTR(w,0x24);
    if(shuttingDown || l->phase || (!l->stopping && gotVideo(l)) || !w[0x20] || !ui || ui[0x20]
       || !((Flag)IMPORT(0x52cad8))(w) || !((Flag)APP(0x9fd60))(c) || !((Flag)APP(0xa0030))(c)
       || ((Flag)APP(0x9fdf0))(c))return;
    int state=*(int*)(ui+0x2c);
    unsigned now=++l->checks;
    if(now>300 || state==5)return;
    /* A stopped tile belongs to the user unless our own recovery requested
       the stop. Skip late frames until the previous session has ended. */
    if(!l->stopping && (state==8 || (l->attempts && state==2)))return;
    if(l->stopping){
        /* Do not start on an unacknowledged stop or a locked camera. */
        if(state==2 && now>=l->nextTry){
            InterlockedExchange(&l->everPlayed,0);
            l->stopping=0;
        }else if((state==8 || state==2 || state==10) && now<l->nextTry+26){
            scheduleStart(l,500);
            return;
        }else return;
    }
    if(state==10){
        unsigned wait=++l->silent;
        if(wait==11 && !gotVideo(l)){
            /* An open session sometimes has an index but no video. Reuse
               the live selector once before rebuilding this one connection. */
            Obj tl=timelineFor(w);
            if(tl && !((Flag)APP(0x84060))(tl+0x40) && !ui[0x161] && !l->phase)
                ((Choose)APP(0x82840))(tl,INT32_MAX);
        }
        if(wait>=(l->reconnects?45U:25U) && l->reconnects<2 && !gotVideo(l)){
            ++l->reconnects;
            l->stopping=1;
            l->silent=0;
            l->nextTry=now+6;
            ((Do)APP(0x7460))(w);
        }
    }else if(state==2 || (state==4 && l->attempts)){
        l->silent=0;
        /* Give the primary lens a small head start on a shared camera.
           Never require it to succeed before the fixed lens can start. */
        if(!l->attempts && l->fixed && l->number>1 && now<5 && !gotVideo(l-1)){
            scheduleStart(l,500);
            return;
        }
        if(now>=l->nextTry){
            if(l->attempts>=8 || gotVideo(l))return;
            ++l->attempts;
            l->nextTry=now+(l->attempts==1 ? 7 : l->attempts==2 ? 13 : 25);
            ((Do)APP(0x6650))(w);
        }
    }
    /* Connected tiles cease polling on the first frame. */
    if((l->stopping || !gotVideo(l)) && !l->phase)scheduleStart(l,500);
}
API void TH firstShow(Obj w){
    ((Do)APP(0x51f0))(w);
    Lens *l=lookup(PTR(w,0x28));
    if(l){
        l->timeline=timelineFor(w);
        l->dateBar=l->timeline?PTR(l->timeline,0x24):NULL;
    }
    if(l && !gotVideo(l))scheduleStart(l,(l->fixed?1350:130)+l->number*145);
}
API void TH receiveFrame(Obj d,Obj session,Obj h,Obj payload,Obj ctx){
    Lens *l=lookup(PTR(d,0x68));
    uint32_t *header=(uint32_t*)h;
    if(l && h && !shuttingDown && (header[3]&0x800)){
        if(l->fixed && header[1]<0x400 && ((header[3]>>21)&31)!=10)return;
        if(!observed(&l->inHistory))return;
        int result=saveMedia(l,d,header,payload);
        if(result>0)ensureWorker(l);
        if(result)return;
    }
    if(l && h && header[1]<0x400){
        if(!(header[3]&0x800))InterlockedIncrement(&l->liveFrames);
        if(header[3]&0x800){
            if(l->fixed && ((header[3]>>21)&31)!=10)return;
            InterlockedExchange(&l->recorded,(LONG)header[6]);
        }
        if(!l->everPlayed)InterlockedExchange(&l->everPlayed,1);
    }
    ((Receive)APP(0xc7a40))(d,session,h,payload,ctx);
}
static long field(const char *s,const char *key,long fallback){
    const char *p=strstr(s,key);
    if(!p || !(p=strstr(p,":")))return fallback;
    p++;
    while(*p==' ' || *p=='[' || *p=='"')p++;
    char *end;
    long v=strtol(p,&end,10);
    return end==p ? fallback:v;
}
API int __cdecl lensCommand(Obj d,int cmd,const char *data,int size){
    Lens *l=lookup(PTR(d,0x68));
    Send send=(Send)APP(0x105904);
    Obj session=PTR(d,0x44);
    if(!l)return send(session,cmd,data,size);
    l->driver=d;
    if(cmd==0x102 || cmd==0x103){
        InterlockedExchange(&l->inHistory,0);
        flushMedia(l);
    }
    if(cmd==0x105 || cmd==0x103)InterlockedExchange(&l->sink,0);
    char body[512],bounded[512];
    if(l->fixed){
        if(data && (cmd==0x109 || cmd==0x10d)){
            if(size<0 || (unsigned)size>=sizeof(bounded))return 22;
            memcpy(bounded,data,size);
            bounded[size]=0;
            data=bounded;
        }
        if(cmd==0x102 || cmd==0x109){
            long q=cmd==0x109&&data?field(data,"\"videoquality\"",3):3;
            size=format(body,sizeof(body),"{\"videoquality\":-1,\"videoquality2\":%ld,\"enableaudio\":0}",q);
            data=body;
        }else if(cmd==0x10d && data){
            long id=field(data,"\"sessionid\"",1),from=field(data,"\"starttime\"",0),
                 to=field(data,"\"endtime\"",0),off=field(data,"\"offset\"",0),
                 speed=field(data,"\"speed\"",1);
            if(from<=0)return 22;
            size=format(body,sizeof(body),
                "{\"sessionid\":%ld,\"channel\":[10],\"starttime\":[%ld],\"endtime\":[%ld],"
                "\"autoswitchtolive\":%d,\"offset\":[%ld],\"speed\":[%ld],\"avchannelmerge\":1}",
                id,from,to,to==0,off,speed);
            data=body;
        }
    }
    if(size<0)return 22;
    if(cmd==0x10d && observed(&l->inHistory))expectMedia(l,d);
    int result=send(session,cmd,data,size);
    if(cmd==0x104 && !result){
        /* This speaker belongs to the local player. No change to the
           microphone, the choice of tile, or muted sessions. */
        Obj thread=PTR(d,0x7c);
        InterlockedExchange(&l->opened,(LONG)tick());
        InterlockedExchange(&l->sink,thread?(LONG)PTR(thread,0x1c):0);
    }
    return result;
}
API int __cdecl readIndex(Obj d,const void *data,int size){
    Lens *l=lookup(PTR(d,0x68));
    uint32_t request[8]={6,24,0,0,10,0,0,0};
    if(l && size==4 && *(const uint32_t *)data==6){
        InterlockedExchange(&l->lastRead,(LONG)tick());
        InterlockedIncrement(&l->reads);
        if(l->fixed){
            data=request;
            size=sizeof(request);
        }
    }
    int result=((Rdt)APP(0x1058fe))(PTR(d,0x44),data,size);
    return result;
}

/* The native producer holds its audio mutex from enqueue through byte
   accounting. A waiting reader requests 16 KiB here and rechecks the
   actual size under that same lock. Keep normal pre-roll, then notify it
   as soon as a full read is available instead of waiting past 32 KiB.
   Do not touch PCM data, start another device, or wake a different tile. */
API void TH queueAudio(Obj queue,Obj pcm){
    ((void(TH *)(Obj,Obj))APP(0xdb480))(queue,pcm);
    Obj device=queue-0x20;
    unsigned before=*(unsigned*)(device+8);
    if(before>=16384U)return;
    LONG count=observed(&total);
    while(count-->0){
        Lens *l=list+count;
        if(observed(&l->sink)!=(LONG)device)continue;
        int bytes=((int(TH *)(Obj))IMPORT(0x52b944))(pcm);
        if(bytes>0 && before+(unsigned)bytes>=16384U && !recent(&l->opened,2)){
            InterlockedIncrement(&l->refill);
            ((Do)IMPORT(0x52b5f4))(device+0x1c);
        }
        break;
    }
}
