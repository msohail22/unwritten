#include "render/world_internal.hpp"
#include "sys/assets.hpp"
#include <cassert>
#include "toggles.hpp"
#include <cmath>
using namespace uw;
int main(int argc,char** argv){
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
int part=std::atoi(argv[1]);
for(int index=part*144;index<(part+1)*144;index++){
float t=index/144.f;
bool boss=t>=4.5f;
bool wet=t>=1&&t<2;
bool fight=t>=2&&!boss;
bool moving=t>=0.42f&&t<3.15f;
bool run=t>=2&&moving;
float loc=wet?5+(t-1)/kWaterMoveDuration:fight?29+std::min(t-2,1.15f)/kRunMoveDuration:26+std::clamp(t-0.42f,0.f,0.27f)/kMoveDuration;
int row=wet||fight?11:16;
if(t>=0.69f&&t<1) moving=false;
f.spawn_x=int(std::round(loc)); f.spawn_y=row; h=Hero{};h.spawn(f);
h.anim_time=t;h.facing=kDirE;
h.moving=moving;h.sprinting=run;h.move_t=loc-int(loc);h.from_x=int(loc);h.from_y=row;
if(moving)h.tile_x=int(loc)+1;
h.run_phase=run?(t-2)*kRunAnimFps:wet?(t-1)*kWaterAnimFps:(t-.42f)*kWalkAnimFps;
float cx=loc*64-165,oy=125-row*54;
if(t<1)cx=26*64-155+(loc-26)*32;
if(t>=0.69f)p.coin_mask|=8u;
std::vector<Thrall> enemies;
if(fight){
Thrall e;e.facing=kDirW;e.x=e.prev_x=40.3f;e.y=e.prev_y=row;
if(t>=3.15f&&t<4.11f){e.state=ThrallState::Attack;e.state_t=t-3.15f;e.attack_did_hit=e.state_t>=kThrallWindup;e.strike=thrall_strike(e.x,e.y,e.facing,loc,row);}
if(t>=3.88f&&t<4.16f){h.attacking=true;h.attack_t=t-3.88f;}
if(t>=3.95f){e.hit_flash_t=std::max(0.f,kThrallHitFlash-(t-3.95f));e.kb_vx=6.5;e.x=e.prev_x+=std::min(1.f,(t-3.95f)/.14f)*.7f;e.state=ThrallState::Dying;e.state_t=t-3.95f;}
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
float n=(t-4.5f)*60;bool awake=n>=56;
int frame=awake?int((n-56)/6):int(n/7);
float impact=std::exp(-std::abs(n-36)*.19f);
float size=.9f+.1f*(t-4.5f)+impact*.085f;
SDL_FRect src{frame*360.f,0,360,256},dst{240-180*size,240-224*size+impact*std::sin(n*2.f)*7,360*size,256*size};
push_shadow(s,a,0,240,236,210,.8f);std::vector<Sprite> shadow{s.back()};draw_sprites(r,shadow);
SDL_RenderTexture(r,awake?idle:wake,&src,&dst);
auto light=awake?fire:glow;
SDL_SetTextureBlendMode(light,SDL_BLENDMODE_ADD);SDL_SetTextureAlphaMod(light,120+130*impact);
SDL_RenderTexture(r,light,&src,&dst);
for(int j=0;j<8;++j)draw_embers(r,65+50*j,245,t+j,0.42f+impact*.55f);
}
if(t>=.69f&&t<.69f+kCoinPickupDuration)draw_coin_bursts(r,a,{{28,16,t-.69f}},cx,oy);
SDL_RenderPresent(r);
assert(fwrite(surface->pixels,1,480*270*4,stdout)==480*270*4);
}
}
