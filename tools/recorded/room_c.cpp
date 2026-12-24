#include "/home/claude/HEILIGS-BLECHLE/dsp/brass.h"
#include "/home/claude/HEILIGS-BLECHLE/dsp/flow.h"
extern "C" void room(float*l,float*r,int n,float mix,float size,float stage){ static hb::flow::Room q; q=hb::flow::Room(); q.prepare(48000); q.set(mix,size,stage); for(int i=0;i<n;++i) q.run(l[i],r[i]); }
