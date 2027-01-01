#include "render/world.hpp"
#include "sys/assets.hpp"
#include <cassert>
using namespace uw;
int main(){
SDL_Init(SDL_INIT_VIDEO);
auto surface=SDL_CreateSurface(480,270,SDL_PIXELFORMAT_RGBA32);
auto r=SDL_CreateSoftwareRenderer(surface);
Atlas a; Floor f; Hero h; Progress p; Lighting l; std::vector<Sprite> s;
assert(a.load(r)&&load_floor("assets/floors/floor-01.txt",f));
int x=0,y=0;
for(int j=0;j<f.rows;j++)for(int i=0;i<f.cols;i++)if(f.coin_id_at(i,j)==4){x=i;y=j;}
assert(x); f.spawn_x=x-1; f.spawn_y=y;h.spawn(f);
float cx=x*64-245,oy=118-y*54;
for(int i=0;i<72;i++){
float t=i/20.f;
h.anim_time=t;
SDL_SetRenderDrawColor(r,7,10,14,255);SDL_RenderClear(r);
l.build(f,h,cx,-oy,t);
collect_sprites(a,f,h,{},p,l,cx,oy,t,s);
draw_floor_pass(r,a,f,p,l,cx,oy,t);draw_decal_pass(r,a,f,l,cx,oy);
draw_overlay_pass(r,a,f,h,cx,oy,t);
draw_sprites(r,s);draw_lights(r,a,f,h,p,cx,oy,t);
SDL_RenderPresent(r);
char name[80]; snprintf(name,sizeof name,"build/coin/view%03d.png",i);
assert(SDL_SavePNG(surface,name));
}
}
