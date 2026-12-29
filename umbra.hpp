#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace umbra {
struct Vec {
    double x, y, z;
    Vec operator+(Vec b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec operator-(Vec b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec operator*(Vec b) const { return {x*b.x, y*b.y, z*b.z}; }
    Vec operator*(double s) const { return {x*s, y*s, z*s}; }
};
inline double dot(Vec a, Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline double length(Vec a) { return std::sqrt(dot(a,a)); }
inline Vec unit(Vec a) { return a*(1.0/length(a)); }
inline Vec reflect(Vec v, Vec n) { return v-n*(2.0*dot(v,n)); }
inline double sat(double x) { return std::clamp(x,0.0,1.0); }
inline Vec mix(Vec a, Vec b, double t) { return a*(1-t)+b*t; }

struct Ray { Vec o, d; }; // Directions are normalized throughout the renderer.
struct Material { Vec base; double mirror; bool eclipse=false; };
struct Sphere { Vec center; double r; Material mat; };
struct Hit { double t; Vec normal; Material mat; bool floor=false; };
constexpr double eps=1e-5;
constexpr double infinity=std::numeric_limits<double>::infinity();

inline double distance(Ray ray, const Sphere& sphere) {
    Vec oc=ray.o-sphere.center;
    double h=dot(oc,ray.d);
    double disc=h*h-dot(oc,oc)+sphere.r*sphere.r;
    if (disc<0) return infinity;
    double root=std::sqrt(disc);
    if (-h-root>eps) return -h-root;
    return -h+root>eps ? -h+root : infinity;
}

struct Scene {
    std::vector<Sphere> bodies{
        {{0,2.14,0},1.43,{{.007,.009,.032},.08,true}},
        {{-2.13,.68,1.52},.68,{{.13,.07,.16},.84}},
        {{1.92,.93,.8},.93,{{.06,.095,.14},.92}},
        {{-3.24,.34,.83},.34,{{.68,.18,.068},.49}},
        {{-1.05,.25,2.09},.25,{{.32,.046,.079},.66}},
        {{2.95,.32,1.94},.32,{{.76,.29,.08},.62}},
        {{-3.85,1.25,-3.3},1.25,{{.05,.055,.11},.36}},
        {{4.48,1.35,-4.0},1.35,{{.045,.06,.14},.38}},
        {{1.68,3.67,-.8},.17,{{.32,.17,.18},.68}},
        {{-1.95,2.83,0},.115,{{.68,.28,.12},.6}}
    };
    Vec ring{0,2.14,-1.55};
    double radius=1.96;
    Hit cast(Ray ray) const {
        Hit hit{infinity,{},{}};
        if (ray.d.y < -eps && ray.o.y>eps)
            hit={-ray.o.y/ray.d.y,{0,1,0},{{.041,.046,.095},.32},true};
        for (const auto& s:bodies) {
            double t=distance(ray,s);
            if (t<hit.t) hit={t,unit(ray.o+ray.d*t-s.center),s.mat};
        }
        return hit;
    }
};

inline unsigned hash32(unsigned x) {
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;
    return x^(x>>16);
}
inline Vec sky(Vec d) {
    double horizon=std::exp(-std::abs(d.y)*15);
    Vec color=mix({.001,.003,.018},{.19,.06,.09},horizon);
    color=color+Vec{.023,.015,.12}*std::pow(sat(.5+.5*std::cos(d.x*8+d.y*7)),3);
    // Stars are fixed to directions in world space, including in reflections.
    double u=std::atan2(d.x,d.z)*85, v=std::asin(std::clamp(d.y,-1.,1.))*85;
    int i=int(std::floor(u)), j=int(std::floor(v));
    auto h=hash32(unsigned(i)*317u+unsigned(j)*92717u);
    if ((h&15)==0) {
        double x=u-i-.5, y=v-j-.5;
        color=color+Vec{1.5,1.2,1.0}*(std::exp(-180*(x*x+y*y))*(.07+.19*(h>>29)));
    }
    return color;
}

// An emissive annulus and its analytic glow. Clip at the nearest opaque hit
// so the glow reflects in polished surfaces but never shines through a body.
inline Vec halo(const Scene& world, Ray ray, double limit) {
    if (std::abs(ray.d.z)<eps) return {};
    double t=(world.ring.z-ray.o.z)/ray.d.z;
    if (t<=eps || t>=limit) return {};
    Vec p=ray.o+ray.d*t-world.ring;
    double r=length(p), gap=std::abs(r-world.radius);
    Vec tint=mix({1.0,.085,.024},{.58,.19,1.0},sat(.5+.18*p.x-.1*p.y));
    double bloom=2.6*std::exp(-13*gap)+.42*std::exp(-2.2*gap);
    return tint*bloom+Vec{1,.62,.33}*(11*std::exp(-85*gap))
        +tint*(.4*std::exp(-180*std::abs(gap-.15)));
}

inline Vec trace(const Scene& world, Ray ray, int depth) {
    Hit hit=world.cast(ray);
    Vec glow=halo(world,ray,hit.t);
    if (hit.t==infinity) return sky(ray.d)+glow;
    Vec p=ray.o+ray.d*hit.t, n=hit.normal, origin=p+n*eps;
    double edge=1-sat(-dot(ray.d,n));
    Vec light{.08,.08,.19}, shine{};
    struct Lamp { Vec pos, rgb; };
    const Lamp lamps[]={
        {{-4,5,1},{8.0,1.54,.67}},{{3.8,4.8,-.8},{1.46,3.1,9}},
        {{.2,6.1,3.3},{2.1,1.35,1.73}},{{0,1,-1},{6,1.5,.6}}
    };
    for (const auto& l:lamps) {
        Vec delta=l.pos-origin;
        double dist=length(delta);
        Vec dir=delta*(1/dist);
        double cosine=dot(n,dir);
        if (cosine<=0 || world.cast({origin,dir}).t<dist-eps) continue;
        Vec strength=l.rgb*(4/(1+dist*dist));
        light=light+strength*cosine;
        double spec=sat(dot(reflect(ray.d,n),dir));
        shine=shine+strength*(std::pow(spec,hit.floor?90:165)*.85);
    }
    Vec color=hit.mat.base*light+shine;
    double mirror=hit.mat.mirror+(1-hit.mat.mirror)*std::pow(edge,5);
    if (hit.floor) {
        double dx=std::abs(p.x-std::round(p.x)), dz=std::abs(p.z-std::round(p.z));
        double lines=1-sat(std::min(dx,dz)/.012);
        color=color+Vec{.43,.22,.38}*(lines*std::exp(-.135*hit.t));
        mirror*=.69;
    } else if (hit.mat.eclipse) {
        color=hit.mat.base+shine*.05+mix({1,.14,.025},{.41,.19,1},.5+.5*n.x)
            *(.18*std::pow(edge,2)+2.6*std::pow(edge,9));
        mirror*=.034;
    }
    if (depth>0) color=mix(color,trace(world,{origin,reflect(ray.d,n)},depth-1),mirror);
    return glow+color;
}

struct Pixel { uint8_t r,g,b; };
inline uint8_t encode(double x) {
    // Filmic shoulder followed by a display gamma curve.
    double y=x*(2.51*x+.03)/(x*(2.43*x+.59)+.14);
    return uint8_t(255*std::pow(sat(y),1./2.2)+.5);
}
struct Settings {
    int width=960, samples=2, threads=4, depth=4;
    int height() const { return width*9/16; }
    void validate() const {
        if (width<64 || width>4096 || samples<1 || samples>8 ||
            threads<1 || threads>64 || depth<0 || depth>10)
            throw std::invalid_argument("width 64..4096, sample grid 1..8, threads 1..64, bounces 0..10");
    }
};
inline std::vector<Pixel> render(const Scene& world, Settings s) {
    s.validate();
    int w=s.width, h=s.height(), grid=s.samples;
    std::vector<Pixel> pixels(size_t(w)*h);
    std::atomic<int> next{0};
    auto worker=[&]{
        for (int y; (y=next.fetch_add(1))<h; ) {
            for (int x=0;x<w;++x) {
                Vec rgb{};
                for (int a=0;a<grid;++a) for (int b=0;b<grid;++b) {
                    double u=(x+(a+.5)/grid-w*.5)/h;
                    double v=(h*.5-y-(b+.5)/grid)/h;
                    Ray ray{{0,2.45,8.8},unit({u*.56,v*.56-.062,-1})};
                    rgb=rgb+trace(world,ray,s.depth);
                }
                rgb=rgb*(1./(grid*grid));
                pixels[y*w+x]={encode(rgb.x),encode(rgb.y),encode(rgb.z)};
            }
        }
    };
    std::vector<std::thread> pool;
    try {
        for(int i=1;i<s.threads;++i) pool.emplace_back(worker);
    } catch (...) {
        for(auto& t:pool) t.join();
        throw;
    }
    worker();
    for(auto& t:pool) t.join();
    return pixels;
}

// 24-bit BMP. The header is little endian and scanlines are bottom-up BGR.
inline void writeBmp(std::ostream& out, const std::vector<Pixel>& img, Settings s) {
    s.validate();
    int w=s.width, h=s.height(), stride=(w*3+3)&~3;
    if(img.size()!=size_t(w)*h) throw std::invalid_argument("wrong image size");
    auto le=[&](unsigned v,int n=4){while(n--){out.put(char(v&255)); v>>=8;}};
    out.write("BM",2);le(54+stride*h);le(0);le(54);
    le(40);le(w);le(h);le(1,2);le(24,2);le(0);le(stride*h);
    le(2835);le(2835);le(0);le(0);
    for(int y=h-1;y>=0;--y) {
        for(int x=0;x<w;++x) {
            Pixel px=img[y*w+x];
            out.put(char(px.b));out.put(char(px.g));out.put(char(px.r));
        }
        for(int pad=w*3;pad<stride;++pad) out.put(0);
    }
    if(!out) throw std::runtime_error("failed to write bitmap");
}
} // namespace umbra
