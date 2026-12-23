/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (instrument core, from NACHTEULE) */
// the air around the instrument (16 drifting lines) and the guard at the output
#pragma once
#include "Math.h"
namespace core {
struct Line{ std::vector<float> b; int w=0,m=0; void size(int n){ int s=1; while(s<n)s*=2; b.assign(s,0); m=s-1; w=0; } void put(float x){ b[w]=x; w=(w+1)&m; }
  float get(float d)const{ int i=(int)d; float f=d-i; auto at=[&](int k){ return b[(w-1-k)&m]; }; float a=at(i-1),c=at(i),e=at(i+1),g=at(i+2); return c+f*(.5f*(e-a)+f*(a-2.5f*c+2*e-.5f*g+f*(1.5f*(c-e)+.5f*(g-a)))); } };
// a sound that does not come from one point: three short all-pass steps, no colour, only the edge of the attack is spread over some milliseconds
struct Spread { Line d[3]; int len[3]{ 1, 1, 1 }; void prepare(double fs, double a, double b, double c) { const double ms[3] = { a, b, c }; for (int i = 0; i < 3; i++) { len[i] = std::max(1, (int)(ms[i] * .001 * fs)); d[i].size(len[i] + 4); } }
    float run(float x) { for (int i = 0; i < 3; i++) { const float z = d[i].b[(size_t)((d[i].w - len[i]) & d[i].m)], u = x - .5f * z; d[i].put(u); x = z + .5f * u; } return x; } };
// a warm plate: predelay, four diffusers a side, 16 slowly drifting lines in a lossless ring, highs and lows fade faster than the middle
class Reverb{ static constexpr int N=16; double fs=48000; Line pre[2],df[2][4],ln[N]; float dl[2][4],len[N],g[N],lp[N]{},lo[N]{},ph[N],inc[N],T=2.4f,tone=.45f,ka=.3f,kb=.02f,in=1,hp[2]{},tl[2]{}; int calm=1<<30;
public: void prepare(double r){ fs=r; static const float D[2][4]={{4.77f,3.60f,12.73f,9.31f},{5.03f,3.39f,12.11f,9.83f}}; static const float M[N]={31.1f,34.3f,37.9f,40.7f,44.9f,48.1f,52.7f,56.3f,60.1f,65.9f,70.3f,75.7f,80.9f,87.1f,93.7f,101.3f};
    for(int c=0;c<2;c++){ pre[c].size((int)(.05*r)); for(int i=0;i<4;i++){ dl[c][i]=(float)(D[c][i]*.001*r); df[c][i].size((int)(.02*r)); } } for(int i=0;i<N;i++){ len[i]=(float)(M[i]*.001*r); ln[i].size((int)(.11*r)); ph[i]=i*.391f-std::floor(i*.391f); inc[i]=(float)((.11+.03*i)/r); } reset(); shape(); }
  void reset(){ for(auto&c:pre)std::fill(c.b.begin(),c.b.end(),0.f); for(auto&c:df)for(auto&l:c)std::fill(l.b.begin(),l.b.end(),0.f); for(auto&l:ln)std::fill(l.b.begin(),l.b.end(),0.f); memset(lp,0,sizeof lp);memset(lo,0,sizeof lo);memset(hp,0,sizeof hp);memset(tl,0,sizeof tl); calm=1<<30; }
  void shape(){ for(int i=0;i<N;i++)g[i]=(float)std::pow(10.,-3*len[i]/fs/T); ka=(float)(1-std::exp(-2*PI*std::min(1700*std::pow(6.5,(double)tone),fs*.4)/fs)); kb=(float)(1-std::exp(-2*PI*170/fs)); in=.42f*std::pow(2.4f/T,.4f); }
  void set(float t,float to){ if(std::fabs(t-T)<.002f&&std::fabs(to-tone)<.002f)return; T+=(t-T)*.08f; tone+=(to-tone)*.08f; shape(); }
  void run(const float*x,float*y){ if(std::fabs(x[0])+std::fabs(x[1])>1e-6f)calm=0; if(calm>(int)fs){ y[0]=y[1]=0; return; }
    float q[2]; for(int c=0;c<2;c++){ pre[c].put(x[c]); float v=pre[c].get((float)(.017*fs)); hp[c]+=(v-hp[c])*(float)(2*PI*110/fs); v-=hp[c]; for(int i=0;i<4;i++){ float z=df[c][i].b[(df[c][i].w-(int)dl[c][i])&df[c][i].m],k=i<2?.7f:.6f,u=v-k*z; df[c][i].put(u); v=z+k*u; } q[c]=v*in; }
    float v[N]; for(int i=0;i<N;i++){ ph[i]+=inc[i]; if(ph[i]>=1)ph[i]-=1; float w=ph[i]<.5f?ph[i]*4-1:3-ph[i]*4; w=w*(1.5f-.5f*w*w); float z=ln[i].get(len[i]-3-(float)(.0012*fs)*(1+w)); lp[i]+=(z-lp[i])*ka; lo[i]+=(lp[i]-lo[i])*kb; v[i]=(lp[i]-.22f*lo[i])*g[i]; }
    float a=0,b=0; for(int i=0;i<N;i++){ float s=(i>>1)&1?-1.f:1.f; if(i&1)b+=s*v[i]; else a+=s*v[i]; }
    for(int h=1;h<N;h*=2)for(int i=0;i<N;i+=2*h)for(int j=i;j<i+h;j++){ float m=v[j],n=v[j+h]; v[j]=m+n; v[j+h]=m-n; }
    for(int i=0;i<N;i++)ln[i].put(v[i]*.25f+(i&1?q[1]:q[0])*((i>>2)&1?-1.f:1.f));
    y[0]=.5f*a+.25f*q[0]; y[1]=.5f*b+.25f*q[1]; if(std::fabs(a)+std::fabs(b)>2e-6f)calm=0; else calm++; }
};
// output guard at -3 dBFS that sees 1.5 ms ahead: the level glides down before a peak arrives, it never bites into a wave
struct Guard{ int n=72,w=0,hold=0; std::vector<float> d[2],h; float low=1,rel=0; double sum=0;
  void prepare(double r){ n=std::max(16,(int)(.0015*r)); rel=(float)(1-std::exp(-1/(.25*r))); reset(); }
  void reset(){ for(auto&v:d)v.assign(n,0.f); h.assign(n,1.f); sum=n; low=1; hold=0; w=0; }
  void run(float*x,float a){ const float want=a>.69f?.69f/a:1.f; if(want<=low){ low=want; hold=n; } else if(hold>0)hold--; else low+=(1-low)*rel;
    sum+=low-h[w]; h[w]=low; const float g=(float)(sum/n); for(int i=0;i<2;i++){ float y=d[i][w]; d[i][w]=x[i]; x[i]=std::clamp(y*g,-.7f,.7f); } if(++w>=n){ w=0; sum=0; for(float v:h)sum+=v; } } };
// A stage: the first echoes of floor, walls and ceiling, worked out from the size of the room, the place of the instrument and two ears.
// They tell the ear how big and how near something is, long before the reverb does.
class Stage { struct Tap { int d; float a, b; int soft; }; std::vector<Tap> tap[2]; Line in[2], dull[2]; float lp[2][2]{}, k1 = .3f, k2 = .2f; public:
    void prepare(double fs, double w = 15, double l = 22, double h = 9) { const double src[2][3] = { { w * .5 - .55, 5.2, 1.1 }, { w * .5 + .55, 5.6, 1.1 } }, ear[2][3] = { { w * .5 - .35, 8.6, 1.9 }, { w * .5 + .35, 8.6, 1.9 } }; for (int c = 0; c < 2; c++) { tap[c].clear(); in[c].size((int)(.16 * fs)); dull[c].size((int)(.16 * fs)); lp[c][0] = lp[c][1] = 0; }
        k1 = (float)(1 - std::exp(-2 * PI * 6500 / fs)); k2 = (float)(1 - std::exp(-2 * PI * 2600 / fs));
        for (int e = 0; e < 2; e++) for (int s = 0; s < 2; s++) { double near = 0; for (int q = 0; q < 3; q++) near += std::pow(src[s][q] - ear[e][q], 2); near = std::sqrt(near); for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) for (int m = 0; m < 8; m++) {
            const int o = std::abs(2 * x - (m & 1)) + std::abs(2 * y - ((m >> 1) & 1)) + std::abs(2 * z - ((m >> 2) & 1)); if (o < 1 || o > 3) continue; const double dx = ((m & 1) ? -src[s][0] : src[s][0]) + 2 * x * w - ear[e][0], dy = ((m & 2) ? -src[s][1] : src[s][1]) + 2 * y * l - ear[e][1], dz = ((m & 4) ? -src[s][2] : src[s][2]) + 2 * z * h - ear[e][2], d = std::sqrt(dx * dx + dy * dy + dz * dz), t = (d - near) / 343; if (t < .0025 || t > .15) continue;
            const double side = std::clamp(.5 + (e ? .5 : -.5) * dx / d * 1.2, .12, 1.), g = near / d * std::pow(.74, o) * side; if (g > .045) tap[e].push_back({ (int)(t * fs), s ? 0.f : (float)g, s ? (float)g : 0.f, o > 1 }); } } }
    void run(const float *x, float *y) { for (int c = 0; c < 2; c++) { lp[c][0] += (x[c] - lp[c][0]) * k1; lp[c][1] += (lp[c][0] - lp[c][1]) * k2; in[c].put(lp[c][0]); dull[c].put(lp[c][1]); }
        for (int e = 0; e < 2; e++) { float s = 0; for (const auto &t : tap[e]) { const Line &q = t.soft ? dull[t.b > 0] : in[t.b > 0]; s += (t.a + t.b) * q.b[(size_t)((q.w - 1 - t.d) & q.m)]; } y[e] = s; } }
    int echoes() const { return (int)(tap[0].size() + tap[1].size()); }
};
}
