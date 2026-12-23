/* the sound core for the Python tools */
#include "../dsp/ney.h"
#include "../dsp/maqam.h"
using namespace ww::alive;
extern "C" {
void *mk() { auto *e = new Players; e->prepare(48000); return e; } void del(void *e) { delete (Players *)e; }
void st(void *e, int i, float x) { auto &p = *(Players *)e; auto &s = p.s; switch (i) { case 0: s.inst = (int)x; break; case 1: s.air = x; break; case 2: s.vib = x; break; case 3: s.vibHz = x; break; case 4: s.legato = x; break; case 5: s.slide = x; break; case 6: s.warm = x; break; case 7: s.life = x; break; case 8: s.inhale = x; break; case 9: s.room = x; break; case 10: s.size = x; break; case 11: s.volume = x; break; case 12: s.mono = x > .5f; break; case 13: p.expr = x; break; case 14: p.bendAll = x; break; case 15: p.raw = x > .5f; } }
void on(void *e, int k, float v, float c) { ((Players *)e)->noteOn(k, v, -1, 1, c); } void off(void *e, int k) { ((Players *)e)->noteOff(k); }
void lean(void *e, float x) { auto *p = (Players *)e; p->lean(p->s.inst, x); }
void rn(void *e, float *l, float *r, int n) { ((Players *)e)->render(l, r, n); }
int mq(int key, int mode, int scale, int root, float *c) { auto t = maqam::map(key, mode, scale, root); *c = t.cents; return t.on ? t.key : -1; }
}
