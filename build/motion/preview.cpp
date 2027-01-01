#include "render/world_internal.hpp"
#include "sys/assets.hpp"
#include <cassert>
#include "toggles.hpp"
#include <cmath>
using namespace uw;
int main(){
SDL_Init(SDL_INIT_VIDEO);
auto surface=SDL_CreateSurface(480,270,SDL_PIXELFORMAT_RGBA32);
auto r=SDL_CreateSoftwareRenderer(surface);
Atlas a; Floor f; Hero h; Progress p; Lighting l; std::vector<Sprite> s;
assert(a.load(r)&&load_floor("assets/floors/floor-01.txt",f));
auto load=[&](const char* path){auto im=SDL_LoadPNG(path);assert(im);auto tex=SDL_CreateTextureFromSurface(r,im);SDL_DestroySurface(im);return tex;};
auto wake=load("assets/art/common/enemies/boss_carno_wake.png");
auto glow=load("assets/art/common/enemies/boss_carno_wake_emissive.png");
auto idle=load("assets/art/common/enemies/boss_carno_idle.png");
auto fire=load("assets/art/common/enemies/boss_carno_idle_emissive.png");
for(int i=0;i<=210;i++){
g_greyscale=(i==210);
if(g_greyscale)i=192;
if(i>=84 && i<172)continue;
float t=i/30.f;
bool boss=i>=210;
bool wet=i>=84&&i<114;
bool fight=i>=114&&!boss;
bool moving=i>=84&&i<159;
bool run=i>=135&&moving;
float loc=wet?6+(i-84)/5.7f:fight?27.f+std::min(i-114,21)/4.05f+std::clamp(i-135,0,24)/3.45f:25;
int row=wet||fight?11:14;
f.spawn_x=int(loc); f.spawn_y=row; h=Hero{};h.spawn(f);
h.anim_time=t;h.facing=i<84?kDirS:kDirE;
h.moving=moving;h.sprinting=run;h.move_t=loc-int(loc);h.from_x=int(loc);h.from_y=row;
if(moving)h.tile_x++;
h.run_phase=run?(i-135)*.35f:wet?(i-84)*6.5f/30:(i-114)*8.5f/30;
float cx=loc*64-165,oy=125-row*54;
std::vector<Thrall> enemies;
if(fight){
Thrall e;e.facing=kDirW;e.x=e.prev_x=40.35f;e.y=e.prev_y=row;
if(i>=158&&i<187){e.state=ThrallState::Attack;e.state_t=(i-158)/30.f;e.attack_did_hit=e.state_t>=kThrallWindup;e.strike=thrall_strike(e.x,e.y,e.facing,loc,row);}
if(i>=188&&i<=196){h.attacking=true;h.attack_t=(i-188)/30.f;}
if(i>=191){e.hit_flash_t=std::max(0.f,kThrallHitFlash-(i-191)/30.f);e.kb_vx=6.5;e.x=e.prev_x+=std::min(1.f,(i-191)/6.f)*.7f;}
enemies.push_back(e);
}
if(boss){h.tile_x=1;h.tile_y=1;cx=32*64-240;oy=100-11*54;}
SDL_SetRenderDrawColor(r,7,10,14,255);SDL_RenderClear(r);
l.build(f,h,cx,-oy,t);
collect_sprites(a,f,h,enemies,p,l,cx,oy,t,s);
draw_floor_pass(r,a,f,p,l,cx,oy,t);draw_decal_pass(r,a,f,l,cx,oy);
if(!boss)draw_overlay_pass(r,a,f,h,cx,oy,t);
draw_thrall_warnings(r,enemies,cx,oy);
draw_sprites(r,s);draw_combat_fx(r,h,enemies,cx,oy);draw_lights(r,a,f,h,p,cx,oy,t);
if(boss){
int n=i-210;bool awake=n>=56;
int frame=awake?(n-56)/6:n/7;
float impact=std::exp(-std::abs(n-36)*.19f);
float size=1.f+impact*.07f;
SDL_FRect src{frame*360.f,0,360,256},dst{240-180*size,240-224*size+impact*std::sin(n*2.f)*7,360*size,256*size};
push_shadow(s,a,0,240,236,210,.8f);std::vector<Sprite> shadow{s.back()};draw_sprites(r,shadow);
SDL_RenderTexture(r,awake?idle:wake,&src,&dst);
auto light=awake?fire:glow;
SDL_SetTextureBlendMode(light,SDL_BLENDMODE_ADD);SDL_SetTextureAlphaMod(light,120+130*impact);
SDL_RenderTexture(r,light,&src,&dst);
for(int j=0;j<8;++j)draw_embers(r,65+50*j,245,t+j,0.42f+impact*.55f);
}
SDL_RenderPresent(r);
char name[80]; snprintf(name,sizeof name,"build/motion/view%03d.png",i);
if(g_greyscale){SDL_SavePNG(surface,"build/motion/grey.png");break;}
assert(SDL_SavePNG(surface,name));
}
}
