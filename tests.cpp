#include "umbra.hpp"
#include <iostream>
#include <sstream>

using namespace umbra;
static int checks=0;
static void check(bool ok, const char* label) {
    if(!ok) throw std::runtime_error(label);
    ++checks;
}
static bool near(double a, double b) { return std::abs(a-b)<1e-8; }
static std::string frame(Settings s) {
    std::ostringstream out;
    writeBmp(out,render(Scene{},s),s);
    return out.str();
}
int main() {
    Sphere ball{{0,0,0},1,{}};
    check(near(distance({{0,0,3},{0,0,-1}},ball),2),"near intersection");
    check(near(distance({{0,0,0},{1,0,0}},ball),1),"exit from inside a sphere");
    check(near(distance({{1,0,2},{0,0,-1}},ball),2),"grazing intersection");
    check(distance({{0,0,2},{0,0,1}},ball)==infinity,"behind ray");
    check(distance({{3,0,2},{0,0,-1}},ball)==infinity,"miss");
    Vec v=unit({1,-2,1}), n{0,1,0};
    auto r=reflect(v,n);
    check(near(length(r),1) && near(dot(n,v),-dot(n,r)),"reflection");
    Scene scene;
    scene.bodies.clear();
    check(near(scene.cast({{1,1,1},{0,-1,0}}).t,1),"floor hit");
    check(scene.cast({{1,1,1},{1,0,0}}).t==infinity,"parallel to floor");
    Ray ring{{scene.radius,scene.ring.y,4},{0,0,-1}};
    check(length(halo(scene,ring,1))==0 && length(halo(scene,ring,infinity))>1,"ring occlusion");
    Settings config{97,2,1,3};
    std::string one=frame(config);
    config.threads=6;
    check(one==frame(config),"identical output for one and six workers");
    config.depth=0;
    check(one!=frame(config),"reflection budget affects scene");
    check(one.substr(0,2)=="BM" && one.size()==54u+292u*config.height(),"BMP signature and row padding");
    std::vector<Pixel> screen(config.width*config.height());
    screen[(config.height()-1)*config.width]={11,22,33};
    std::ostringstream bmp;
    writeBmp(bmp,screen,config);
    check(bmp.str().substr(54,3)==std::string({33,22,11}),"bottom-up BGR pixels");
    for(Settings bad: {Settings{63},Settings{128,9},Settings{256,1,0},Settings{128,2,3,-1}}){
        bool rejected=false;
        try { render(scene,bad); } catch(const std::invalid_argument&){rejected=true;}
        check(rejected,"invalid render request");
    }
    std::cout<<checks<<" checks passed\n";
}
