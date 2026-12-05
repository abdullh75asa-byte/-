#include <imgui.h>
#include "menu.h"
#include "lua.h"
#include "payloads.h"
#include "config.h"
#include "log.h"
#include <d3d11.h>
#include <wincodec.h>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cstdint>
#include <cmath>
#include <deque>
#include <string>
#include <vector>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

#define N(a) ((int)(sizeof(a) / sizeof(Feat)))
using namespace L;

namespace {
    const ImU32 C_ACC = IM_COL32(145, 145, 145, 255);
    const ImU32 C_CONT = IM_COL32(0, 0, 0, 204);
    const ImU32 C_CHROME = IM_COL32(0, 0, 0, 235);
    const ImU32 C_SEL = IM_COL32(145, 145, 145, 51);
    const ImU32 C_TXT = IM_COL32(255, 255, 255, 255);
    const ImU32 C_DIM = IM_COL32(255, 255, 255, 140);
    const ImU32 C_TRACK = IM_COL32(46, 46, 46, 255);
    const ImU32 C_LINE = IM_COL32(255, 255, 255, 230);
    const ImU32 C_TOG = IM_COL32(85, 85, 85, 255);

    bool g_open, g_unload, g_posInit;
    int  g_page, g_sel;
    int  g_tab[16]{};
    float g_scroll;
    ImVec2 g_pos{};
    ImFont* g_font; ImFont* g_fontB; ImFont* g_icons;
    ID3D11ShaderResourceView* g_banner;
    bool g_bannerTried;

    struct Note { std::string m; int t; float life; };
    std::deque<Note> g_notes;

    struct Plr { int id; int sid; std::string name; int d; };
    std::vector<Plr> g_players;
    int g_selPlayer = -1, g_selSid = -1;
    std::string g_search;

    struct Esp { float hx, hy, fx, fy; int d, hp, ar, veh; std::string name; };
    std::vector<Esp> g_esp;

    bool s_esp, s_showDist, s_showHp, s_showName, s_espVeh, s_espBox, s_espDead;
    float s_espdist = 500.f, s_esc = 3.f;

    bool f_noClip, f_god, f_noRag, f_sJump, f_stam, f_fast, f_invis, f_antiCarry, f_antiTp, f_punch, f_tiny, f_clothes;
    bool f_spec, f_killAll, f_tazeAll, f_voice, f_loot, f_crash, f_silentAll, f_pullAdmins;
    bool f_rapid, f_noRecoil, f_noSpread, f_oneShot, f_infClip;
    bool f_laser, f_sticky, f_ram, f_vGod, f_fuel, f_vInvis, f_noFall, f_brakes, f_bunny, f_autoFix;

    int sel_male, sel_female, sel_animal, sel_animS, sel_animD, sel_animF, sel_animE, sel_animA;
    int sel_melee, sel_pistol, sel_smg, sel_rifle, sel_shotgun, sel_heavy, sel_sniper, sel_throw;
    int sel_super, sel_sport, sel_sedan, sel_muscle, sel_suv, sel_van, sel_bike;
    int sel_heli, sel_plane, sel_boat, sel_mil, sel_ind, sel_trigger, sel_obj, sel_color;

    bool g_inputOpen; char g_input[80]{}; Item* g_pending; std::string g_inputTitle;

    struct Tab { const char* n; std::vector<Item> i; };
    struct Page { const char* n; std::vector<Tab> t; };
    std::vector<Page> g_pages;

    const char* IC_USER = "\xef\x80\x87";
    const char* IC_USERS = "\xef\x83\x80";
    const char* IC_CAR = "\xef\x86\xb9";
    const char* IC_SWORD = "\xef\x83\xa7";
    const char* IC_SKULL = "\xef\x95\x8c";
    const char* IC_HELI = "\xef\x94\xb3";
    const char* IC_CUBE = "\xef\x86\xb2";
    const char* IC_LINK = "\xef\x83\x81";
    const char* IC_PERSON = "\xef\x86\x83";

    Item Btn(const char* l, const char* p, const char* ic = nullptr, const char* h = nullptr)
    {
        return { l,T::Btn,p,nullptr,nullptr,nullptr,nullptr,0,0,nullptr,0,nullptr,ic,h };
    }
    Item Chk(const char* l, const char* flag, bool* st, const char* on = nullptr, const char* off = nullptr, const char* ic = nullptr, const char* h = nullptr)
    {
        return { l,T::Chk,on,off,flag,st,nullptr,0,0,nullptr,0,nullptr,ic,h };
    }
    Item Sld(const char* l, float mn, float mx, float* v)
    {
        return { l,T::Sld,nullptr,nullptr,nullptr,nullptr,v,mn,mx,nullptr,0,nullptr,nullptr,nullptr };
    }
    Item Txt(const char* l, const char* p, const char* ic = nullptr)
    {
        return { l,T::Txt,p,nullptr,nullptr,nullptr,nullptr,0,0,nullptr,0,nullptr,ic,nullptr };
    }
    Item Cmb(const char* l, const char* p, const Feat* o, int n, int* s, const char* ic = nullptr, const char* h = nullptr)
    {
        return { l,T::Cmb,p,nullptr,nullptr,nullptr,nullptr,0,0,o,n,s,ic,h };
    }
    Item Sep(const char* l)
    {
        return { l,T::Sep,nullptr,nullptr,nullptr,nullptr,nullptr,0,0,nullptr,0,nullptr,nullptr,nullptr };
    }

    float U(float v) { return v * (ImGui::GetIO().DisplaySize.y / 100.0f); }
    ImU32 A(int a) { return IM_COL32(145, 145, 145, a); }
    void Tx(ImDrawList* d, ImVec2 p, ImU32 c, const char* s) { d->AddText(p, c, s); }
    void TxC(ImDrawList* d, float cx, float y, ImU32 c, const char* s) { d->AddText({ cx - ImGui::CalcTextSize(s).x * 0.5f,y }, c, s); }
    void TxR(ImDrawList* d, float rx, float y, ImU32 c, const char* s) { d->AddText({ rx - ImGui::CalcTextSize(s).x,y }, c, s); }

    void Activate(Item& it);

    std::string Subst(const char* p, const char* str, float f) {
        std::string s = p ? p : "";
        char b[24];
        auto rep = [&](const char* tok, const std::string& v) {
            size_t i; while ((i = s.find(tok)) != std::string::npos) s.replace(i, strlen(tok), v);
            };
        rep("@ID@", std::to_string(g_selPlayer));
        rep("@SID@", std::to_string(g_selSid));
        rep("@STR@", str ? str : "");
        snprintf(b, sizeof b, "%.1f", f); rep("@FLT@", b);
        return s;
    }

    const char* TickLua = R"LUA(
do
  local esp, plr = "", ""
  local me = PlayerPedId()
  local mc = GetEntityCoords(me)
  local maxd = _aryaEspDist or 500.0
  local wantVeh = _aryaEspVeh
  local wantDead = _aryaEspDead
  local cap = 48
  local n = 0

  local cam = GetFinalRenderedCamCoord()
  local rot = GetFinalRenderedCamRot(2)
  local tH  = math.tan(math.rad(GetGameplayCamFov()) * 0.5)
  local asp = GetAspectRatio(false)
  if asp < 0.1 then asp = 16.0/9.0 end
  local rz, rx = math.rad(rot.z), math.rad(rot.x)
  local cz, sz = math.cos(rz), math.sin(rz)
  local cx, sx = math.cos(rx), math.sin(rx)
  local fwd = vector3(-sz*cx, cz*cx, sx)
  local rgt = vector3(cz, sz, 0.0)
  local up  = vector3(rgt.y*fwd.z - rgt.z*fwd.y, rgt.z*fwd.x - rgt.x*fwd.z, rgt.x*fwd.y - rgt.y*fwd.x)

  local function proj(w)
    local d = w - cam
    local vz = d.x*fwd.x + d.y*fwd.y + d.z*fwd.z
    if vz < 0.25 then return nil end
    local vx = d.x*rgt.x + d.y*rgt.y + d.z*rgt.z
    local vy = d.x*up.x  + d.y*up.y  + d.z*up.z
    local px = 0.5 + (vx / (vz*tH*asp)) * 0.5
    local py = 0.5 - (vy / (vz*tH)) * 0.5
    if px < -0.4 or px > 1.4 or py < -0.4 or py > 1.4 then return nil end
    return px, py
  end

  for _, pid in ipairs(GetActivePlayers()) do
    local p = GetPlayerPed(pid)
    if pid ~= PlayerId() and DoesEntityExist(p) then
      local c = GetEntityCoords(p)
      local d = #(mc - c)
      plr = plr .. pid .. "|" .. GetPlayerServerId(pid) .. "|" .. (GetPlayerName(pid) or "?") .. "|" .. math.floor(d) .. ";"
      if n < cap and d < maxd and (wantDead or not IsPedDeadOrDying(p, true)) then
        local head = GetPedBoneCoords(p, 31086, 0.0, 0.0, 0.18)
        local feet = c - vector3(0.0, 0.0, 0.98)
        local hx, hy = proj(head)
        local fx, fy = proj(feet)
        if hx and fx then
          n = n + 1
          esp = esp .. string.format("%.4f|%.4f|%.4f|%.4f|%d|%d|%d|0|%s;",
            hx, hy, fx, fy, math.floor(d), GetEntityHealth(p), GetPedArmour(p), GetPlayerName(pid) or "?")
        end
      end
    end
  end

  if wantVeh then
    for _, v in ipairs(GetGamePool("CVehicle")) do
      if n >= cap then break end
      if DoesEntityExist(v) then
        local c = GetEntityCoords(v)
        local d = #(mc - c)
        if d < maxd then
          local top = c + vector3(0.0, 0.0, 1.35)
          local bot = c - vector3(0.0, 0.0, 0.85)
          local hx, hy = proj(top)
          local fx, fy = proj(bot)
          if hx and fx then
            n = n + 1
            esp = esp .. string.format("%.4f|%.4f|%.4f|%.4f|%d|%d|%d|1|%s;",
              hx, hy, fx, fy, math.floor(d), GetEntityHealth(v), 0, "vehicle")
          end
        end
      end
    end
  end

  _aryaEsp = esp _aryaPlayers = plr
end
)LUA";

    bool LoadTex(ID3D11Device* dev, const wchar_t* path, ID3D11ShaderResourceView** out) {
        IWICImagingFactory* f = nullptr;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
        IWICBitmapDecoder* d = nullptr; IWICBitmapFrameDecode* fr = nullptr; IWICFormatConverter* cv = nullptr; bool ok = false;
        if (SUCCEEDED(f->CreateDecoderFromFilename(path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && d &&
            SUCCEEDED(d->GetFrame(0, &fr)) && fr && SUCCEEDED(f->CreateFormatConverter(&cv)) && cv &&
            SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
            UINT w = 0, h = 0; cv->GetSize(&w, &h);
            if (w && h) {
                std::vector<uint8_t> px((size_t)w * h * 4);
                if (SUCCEEDED(cv->CopyPixels(nullptr, w * 4, (UINT)px.size(), px.data()))) {
                    D3D11_TEXTURE2D_DESC td{}; td.Width = w; td.Height = h; td.MipLevels = 1; td.ArraySize = 1;
                    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM; td.SampleDesc.Count = 1;
                    td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                    D3D11_SUBRESOURCE_DATA sd{}; sd.pSysMem = px.data(); sd.SysMemPitch = w * 4;
                    ID3D11Texture2D* tex = nullptr;
                    if (SUCCEEDED(dev->CreateTexture2D(&td, &sd, &tex)) && tex) {
                        D3D11_SHADER_RESOURCE_VIEW_DESC sv{}; sv.Format = td.Format;
                        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; sv.Texture2D.MipLevels = 1;
                        ok = SUCCEEDED(dev->CreateShaderResourceView(tex, &sv, out)); tex->Release();
                    }
                }
            }
        }
        if (cv)cv->Release(); if (fr)fr->Release(); if (d)d->Release(); f->Release();
        return ok;
    }
}

static ID3D11Device* g_texDev = nullptr;

void Menu::Notify(const std::string& m, int t) { g_notes.push_back({ m,t,4.f }); }
void Menu::Toggle() { g_open = !g_open; }
void Menu::RequestUnload() { g_unload = true; }
bool Menu::UnloadRequested() { return g_unload; }
bool Menu::Open() { return g_open; }
int Menu::SelPlayer() { return g_selPlayer; }
int Menu::SelServerId() { return g_selSid; }

void MenuToggleFlag(const char* flag, bool v) { Lua::Set(flag, v); }

void Menu::SetDevice(ID3D11Device* d) { g_texDev = d; }

void Menu::LoadFont() {
    ImGuiIO& io = ImGui::GetIO();
    std::string d = AryaDir();
    float px = U(1.12f); if (px < 10.f) px = 14.f;
    ImFontConfig fc; fc.OversampleH = 2; fc.PixelSnapH = true;
    const char* fames[] = {
        "\\assets\\Montserrat-SemiBold.ttf",
        "\\assets\\Montserrat-Bold.ttf",
        "\\assets\\Montserrat-Medium.ttf"
    };
    for (const char* n : fames) {
        std::string p = d + n;
        if (GetFileAttributesA(p.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        g_fontB = io.Fonts->AddFontFromFileTTF(p.c_str(), px, &fc);
        if (g_fontB) break;
    }
    g_font = g_fontB ? g_fontB : io.Fonts->AddFontDefault();
    if (!g_fontB) g_fontB = g_font;

    std::string ip = d + "\\assets\\icons.ttf";
    if (GetFileAttributesA(ip.c_str()) != INVALID_FILE_ATTRIBUTES) {
        ImFontConfig ic; ic.MergeMode = true; ic.PixelSnapH = true;
        static const ImWchar rng[] = { 0xE000, 0xF8FF, 0 };
        g_icons = io.Fonts->AddFontFromFileTTF(ip.c_str(), px * 1.3f, &ic, rng);
    }
}

void Menu::Init() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (g_texDev && !g_bannerTried) {
        g_bannerTried = true;
        std::string a = std::string(AryaDir()) + "\\assets\\banner.png";
        std::wstring w(a.begin(), a.end());
        LoadTex(g_texDev, w.c_str(), &g_banner);
    }

    g_pages = {
    {"Player",{
        {"Player",{
            Chk("NoClip","noClipOn",&f_noClip,NoclipOn,NoclipOff,IC_HELI),
            Sld("Speed",1.f,10.f,&s_esc),
            Btn("Health","SetEntityHealth(PlayerPedId(),200)"),
            Btn("Armor","SetPedArmour(PlayerPedId(),100)"),
            Btn("Revive",Revive),
            Chk("Godmode","godmodeOn",&f_god,GodmodeOn,GodmodeOff),
            Sep("Teleport"),
            Btn("Waypoint",TpWaypoint),
        }},
        {"Misc",{
            Btn("Clear Tasks",ClearTasks),
            Chk("No Ragdoll","noRagOn",&f_noRag,NoRagdollOn,NoRagdollOff),
            Chk("Super Jump","superJumpOn",&f_sJump,SuperJumpOn),
            Chk("Infinite Stamina","stamOn",&f_stam,StaminaOn),
            Chk("Fast Run","fastOn",&f_fast,FastRunOn),
            Chk("Invisibility","invisOn",&f_invis,InvisibleOn,InvisibleOff),
            Chk("Tiny Ped","tiny",&f_tiny,TinyPedOn,TinyPedOff),
            Chk("Fake Clothes","clothesOn",&f_clothes,FakeClothesOn),
            Sep("Protection"),
            Chk("Anti-Carry","antiCarryOn",&f_antiCarry,AntiCarryOn),
            Chk("Anti-Teleport","_aryaAtp",&f_antiTp,AntiTeleportOn,AntiTeleportOff),
            Sep("Other"),
            Chk("Super Punch","_aryaPunch",&f_punch,SuperPunchOn),
        }},
        {"Wardrobe",{
            Txt("Custom Ped",SetPed),
            Sep("Male"),   Cmb("Set Male",SetPed,P_Male,N(P_Male),&sel_male),
            Sep("Female"), Cmb("Set Female",SetPed,P_Female,N(P_Female),&sel_female),
            Sep("Animals"),Cmb("Set Animal",SetPed,P_Animal,N(P_Animal),&sel_animal),
            Sep("Clothes"),Btn("Random Outfit",RandomOutfit),
        }},
    }},
    {"Online",{
        {"Players",{}},
        {"Safe",{
            Chk("Spectate","_aryaSpec",&f_spec,SpectateOn,SpectateOff,IC_USER),
            Btn("Teleport To",TpTo,IC_USER),
            Btn("Copy Outfit",CopyOutfit,IC_USER),
            Sep("Animations"),
            Cmb("Standing",AnimPlay,A_Standing,N(A_Standing),&sel_animS),
            Cmb("Sitting",AnimPlay,A_Sitting,N(A_Sitting),&sel_animD),
            Cmb("Dancing",AnimPlay,A_Dancing,N(A_Dancing),&sel_animF),
            Cmb("Funny",AnimPlay,A_Funny,N(A_Funny),&sel_animE),
            Cmb("Emotes",AnimPlay,A_Emotes,N(A_Emotes),&sel_animA),
            Btn("Stop Animation",AnimStop),
        }},
        {"Risky",{
            Btn("Attach Vehicles",AttachVehs,IC_LINK),
            Chk("Ram Player","ramOn",&f_ram,RamPlayerOn,IC_CAR),
            Btn("Glitch Player",GlitchPlayer,IC_HELI),
            Btn("Bug Player",BugPlayer,IC_SKULL),
            Btn("Falling Car",FallingCar,IC_CAR),
            Chk("Sticky Car","stickyOn",&f_sticky,StickyCarOn,IC_CAR),
            Btn("Force Fall",ForceFall,nullptr,"CFW only"),
            Btn("Crash Player",CrashPlayer,nullptr,"target must be in a vehicle"),
            Chk("Laser Eyes","laserOn",&f_laser,LaserOn,nullptr,"hold E"),
            Btn("Explode Player",ExplodePlayer,IC_SKULL),
            Btn("Taze Player",Taze,IC_SKULL),
            Btn("Cage Player",Cage),
            Sep("Objects"),
            Cmb("Attach Object",AttachObject,ATTACH_OBJ,N(ATTACH_OBJ),&sel_obj,IC_CUBE),
            Sep("Inventory"),
            Btn("Steal Inventory",StealInv),
            Btn("Rob Cash",RobCash),
        }},
        {"Vehicle",{
            Btn("NPC Hijack",Hijack,IC_CAR),
            Btn("Explode Vehicle",ExplodeVeh,IC_CAR),
            Btn("Delete Vehicle",DeleteVeh,IC_CAR),
            Btn("Launch Vehicle",LaunchVeh,IC_HELI),
            Btn("Kick From Vehicle",KickFromVeh),
            Btn("To Passenger",PassengerSeat),
        }},
    }},
    {"Server",{
        {"General",{
            Chk("Auto Loot","autoLootOn",&f_loot,AutoLootOn,IC_USERS),
            Chk("Kill All","killAllOn",&f_killAll,KillAllOn,IC_SKULL,"hold a weapon"),
            Chk("Taze All","tazeAllOn",&f_tazeAll,TazeAllOn,IC_SKULL),
            Chk("Silent Kill All","silentAllOn",&f_silentAll,SilentAllOn,IC_PERSON),
            Chk("Pull Admins","pullAdminsOn",&f_pullAdmins,PullAdminsOn,IC_PERSON),
            Chk("Voice Proximity","voiceProxOn",&f_voice,VoiceProxOn),
            Chk("Crasher","crashOn",&f_crash,CrasherOn,nullptr,"players in vehicles"),
            Btn("Explode Nearby",ExplodeNearby,IC_SKULL),
        }},
        {"Triggers",{
            Cmb("Event",TriggerRaw,T_Events,N(T_Events),&sel_trigger),
            Txt("Custom Event",TriggerRaw),
        }},
    }},
    {"Weapons",{
        {"Spawner",{
            Txt("Custom Weapon",GiveWeapon),
            Btn("Loadout",Loadout,IC_SWORD),
            Btn("Remove All",RemoveWeapons),
            Sep("Melee"),   Cmb("Melee",GiveWeapon,W_Melee,N(W_Melee),&sel_melee),
            Sep("Handguns"),Cmb("Handgun",GiveWeapon,W_Handguns,N(W_Handguns),&sel_pistol),
            Sep("SMG"),     Cmb("SMG",GiveWeapon,W_SMG,N(W_SMG),&sel_smg),
            Sep("Rifles"),  Cmb("Rifle",GiveWeapon,W_Rifles,N(W_Rifles),&sel_rifle),
            Sep("Shotguns"),Cmb("Shotgun",GiveWeapon,W_Shotguns,N(W_Shotguns),&sel_shotgun),
            Sep("Heavy"),   Cmb("Heavy",GiveWeapon,W_Heavy,N(W_Heavy),&sel_heavy),
            Sep("Snipers"), Cmb("Sniper",GiveWeapon,W_Snipers,N(W_Snipers),&sel_sniper),
            Sep("Throw"),   Cmb("Throwable",GiveWeapon,W_Throwable,N(W_Throwable),&sel_throw),
        }},
        {"Weapon",{
            Chk("Infinite Clip","_aryaClip",&f_infClip,InfiniteClipOn,InfiniteClipOff),
            Btn("Max Out Weapon",MaxWeapon),
            Sep("Mods"),
            Chk("Rapid Fire","rapidOn",&f_rapid,RapidOn),
            Chk("No Recoil","noRecoilOn",&f_noRecoil,NoRecoilOn),
            Chk("No Spread","noSpreadOn",&f_noSpread,NoSpreadOn),
            Chk("One Shot Kill","oneShotOn",&f_oneShot,OneShotOn),
        }},
    }},
    {"Vehicle",{
        {"Spawner",{
            Txt("Custom Vehicle",SpawnVehicle),
            Sep("Super"),      Cmb("Super",SpawnVehicle,V_Super,N(V_Super),&sel_super),
            Sep("Sport"),      Cmb("Sport",SpawnVehicle,V_Sport,N(V_Sport),&sel_sport),
            Sep("Sedan"),      Cmb("Sedan",SpawnVehicle,V_Sedan,N(V_Sedan),&sel_sedan),
            Sep("Muscle"),     Cmb("Muscle",SpawnVehicle,V_Muscle,N(V_Muscle),&sel_muscle),
            Sep("SUV"),        Cmb("SUV",SpawnVehicle,V_SUV,N(V_SUV),&sel_suv),
            Sep("Van"),        Cmb("Van",SpawnVehicle,V_Van,N(V_Van),&sel_van),
            Sep("Bike"),       Cmb("Motorcycle",SpawnVehicle,V_Motorcycle,N(V_Motorcycle),&sel_bike),
            Sep("Heli"),       Cmb("Helicopter",SpawnVehicle,V_Helicopter,N(V_Helicopter),&sel_heli),
            Sep("Plane"),      Cmb("Plane",SpawnVehicle,V_Plane,N(V_Plane),&sel_plane),
            Sep("Boat"),       Cmb("Boat",SpawnVehicle,V_Boat,N(V_Boat),&sel_boat),
            Sep("Military"),   Cmb("Military",SpawnVehicle,V_Military,N(V_Military),&sel_mil),
            Sep("Industrial"), Cmb("Industrial",SpawnVehicle,V_Industrial,N(V_Industrial),&sel_ind),
        }},
        {"Custom",{
            Btn("Repair",Repair,IC_CAR),
            Btn("Clean",Clean),
            Chk("Godmode","_aryaVGod",&f_vGod,VehGodOn),
            Chk("Unlimited Fuel","_aryaFuel",&f_fuel,VehFuelOn),
            Chk("Invisibility","_aryaVInv",&f_vInvis,VehInvisOn,VehInvisOff),
            Txt("License Plate",VehPlate),
            Cmb("Color",VehColor,V_COLORS,N(V_COLORS),&sel_color),
            Btn("Flip",VehFlip),
            Chk("No Fall","noFallOn",&f_noFall,NoFallOn),
            Chk("Instant Brakes","brakesOn",&f_brakes,InstantBrakesOn),
            Chk("Bunnyhop","bunnyOn",&f_bunny,BunnyhopOn),
            Chk("Auto Fix","autoFixOn",&f_autoFix,AutoFixOn),
        }},
    }},
    {"Visuals",{
        {"ESP",{
            Chk("Player ESP",nullptr,&s_esp),
            Chk("Vehicle ESP",nullptr,&s_espVeh),
            Chk("Box",nullptr,&s_espBox),
            Chk("Names",nullptr,&s_showName),
            Chk("Distance",nullptr,&s_showDist),
            Chk("Health / Armor",nullptr,&s_showHp),
            Chk("Include Dead",nullptr,&s_espDead),
            Sld("Max Distance",50.f,1500.f,&s_espdist),
        }},
    }},
    {"Settings",{
        {"Config",{
            Btn("Save Config","__save"),
            Btn("Load Config","__load"),
            Btn("Rescan Lua","__rescan"),
            Btn("Self Test",SelfTest),
        }},
    }},
    };
}

namespace {
    bool NeedsPlayer(const Item& it) {
        if (!it.payload) return false;
        return std::strstr(it.payload, "@ID@") != nullptr;
    }

    void Activate(Item& it) {
        switch (it.type) {
        case T::Btn: {
            if (!it.payload) break;
            if (NeedsPlayer(it) && g_selPlayer < 0) { Menu::Notify("Select a player first", 2); break; }
            std::string lua = Subst(it.payload, nullptr, s_esc);
            if (lua == "__save") { Config::Save(); Menu::Notify("Saved", 1); }
            else if (lua == "__load") { Config::Load(); Menu::Notify("Loaded", 1); }
            else if (lua == "__rescan") { Lua::Refresh(); Menu::Notify("Rescanned", 1); }
            else if (!Lua::Exec(lua)) Menu::Notify("lua not ready", 2);
            else Menu::Notify(std::string(it.label) + " sent", 1);
        }break;
        case T::Chk: {
            if (NeedsPlayer(it) && g_selPlayer < 0) { Menu::Notify("Select a player first", 2); break; }
            bool v = it.state ? !*it.state : false;
            if (it.state) *it.state = v;
            if (it.flag) Lua::Set(it.flag, v);
            if (v && it.payload) Lua::Exec(Subst(it.payload, nullptr, s_esc));
            if (!v && it.off) Lua::Exec(Subst(it.off, nullptr, s_esc));
            Menu::Notify(std::string(it.label) + (v ? " ON" : " OFF"), v ? 1 : 3);
        }break;
        case T::Sld: if (it.val) Lua::Exec("noclipSpeed = " + std::to_string(*it.val)); break;
        case T::Cmb:
            if (it.payload && it.opts && it.sel && it.nopts > 0) {
                if (*it.sel < 0 || *it.sel >= it.nopts) *it.sel = 0;
                if (NeedsPlayer(it) && g_selPlayer < 0) { Menu::Notify("Select a player first", 2); break; }
                Lua::Exec(Subst(it.payload, it.opts[*it.sel].value, s_esc));
                Menu::Notify(std::string(it.label) + " sent", 1);
            }break;
        case T::Txt:
            g_pending = &it; g_inputTitle = it.label; g_input[0] = 0; g_inputOpen = true; break;
        default: break;
        }
    }
}

void Menu::ForEachToggle(void (*fn)(const char*, const char*, bool*, void*), void* ud) {
    for (auto& pg : g_pages)
        for (auto& tb : pg.t)
            for (auto& it : tb.i)
                if (it.type == T::Chk && it.state) fn(it.label, it.flag, it.state, ud);
}

void Menu::Shutdown() {
    for (auto& pg : g_pages)
        for (auto& tb : pg.t)
            for (auto& it : tb.i)
                if (it.type == T::Chk && it.state && *it.state) {
                    *it.state = false;
                    if (it.flag) Lua::Set(it.flag, false);
                    if (it.off) Lua::Exec(Subst(it.off, nullptr, s_esc));
                }
}

void Menu::Tick() {
    static float acc = 0.f; static int miss = 0;
    acc += ImGui::GetIO().DeltaTime;
    if (acc < 0.25f) return; acc = 0.f;
    if (!Lua::Ready()) { if (++miss >= 10) { miss = 0; Lua::Refresh(); } return; }
    miss = 0;

    if (g_open || s_esp || s_espVeh)
        Lua::Exec(std::string("_aryaEspDist = ") + std::to_string((int)s_espdist)
            + "\n_aryaEspVeh = " + (s_espVeh ? "true" : "false")
            + "\n_aryaEspDead = " + (s_espDead ? "true" : "false")
            + "\n" + TickLua);

    std::string e, p, o; Lua::Snapshot(e, p, o);

    g_esp.clear();
    size_t s = 0;
    while (s < e.size()) {
        size_t end = e.find(';', s); if (end == std::string::npos) break;
        std::string rec = e.substr(s, end - s); s = end + 1;
        float hx, hy, fx, fy; int d, hp, ar, veh; char name[64]{};
        if (sscanf_s(rec.c_str(), "%f|%f|%f|%f|%d|%d|%d|%d|%63[^;]",
            &hx, &hy, &fx, &fy, &d, &hp, &ar, &veh, name, (unsigned)sizeof name) == 9)
            g_esp.push_back({ hx,hy,fx,fy,d,hp,ar,veh,name });
    }

    g_players.clear();
    s = 0;
    while (s < p.size()) {
        size_t end = p.find(';', s); if (end == std::string::npos) break;
        std::string rec = p.substr(s, end - s); s = end + 1;
        int id, sid, d; char name[64]{};
        if (sscanf_s(rec.c_str(), "%d|%d|%63[^|]|%d", &id, &sid, name, (unsigned)sizeof name, &d) == 4)
            g_players.push_back({ id,sid,name,d });
    }

    if (!o.empty()) Menu::Notify(o, 1);
}

void Menu::Render() {
    ImGuiIO& io = ImGui::GetIO();
    const float W = U(31);
    if (!g_posInit) { g_pos = { U(20.5f),U(35.f) }; g_posInit = true; }
    if (g_page < 0) g_page = 0;
    if (g_page >= (int)g_pages.size()) g_page = (int)g_pages.size() - 1;

    Tab& tab = g_pages[g_page].t[g_tab[g_page]];
    int nItems = (int)tab.i.size();
    if (nItems == 0) g_sel = 0;
    else { if (g_sel >= nItems) g_sel = nItems - 1; if (g_sel < 0) g_sel = 0; }

    const float hHdr = U(9.63f), hTab = U(2.15f), hTitle = U(2.72f), hFoot = U(2.35f);
    const float hRow = U(2.72f), maxCont = U(32.5f), padX = U(0.85f), padL = U(0.55f), iconSlot = U(1.85f);

    bool playerList = (g_page == 1 && g_tab[1] == 0);

    std::vector<Plr> shown;
    if (playerList) {
        for (auto& pl : g_players) {
            if (!g_search.empty()) {
                std::string low = pl.name;
                for (auto& ch : low) ch = (char)tolower((unsigned char)ch);
                if (low.find(g_search) == std::string::npos) continue;
            }
            shown.push_back(pl);
        }
    }

    float need = 0.f;
    for (auto& it : tab.i) need += (it.type == T::Sep ? U(1.6f) : hRow);
    if (playerList) need += hRow * (float)(shown.size() + 2);
    const float cont = need > maxCont ? maxCont : need;

    ImGui::SetNextWindowPos(g_pos, ImGuiCond_Always);
    ImGui::SetNextWindowSize({ W,hHdr + hTab + hTitle + cont + hFoot }, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 0,0 });
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, U(0.85f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, C_CONT);
    ImGui::Begin("##arya", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 o = ImGui::GetWindowPos();
    ImGui::PushFont(g_font);

    ImVec2 hMin = o, hMax{ o.x + W,o.y + hHdr };
    if (g_banner) dl->AddImage((ImTextureID)(intptr_t)g_banner, hMin, hMax);
    else dl->AddRectFilledMultiColor(hMin, hMax, IM_COL32(20, 20, 20, 255), IM_COL32(32, 32, 32, 255),
        IM_COL32(10, 10, 10, 255), IM_COL32(14, 14, 14, 255));
    dl->AddRectFilled({ o.x,hMax.y }, { o.x + W,hMax.y + U(0.14f) }, C_ACC);

    ImGui::PushFont(g_fontB);
    float hb = ImGui::GetFontSize();
    TxC(dl, o.x + W * 0.5f, o.y + hHdr * 0.5f - hb * 0.75f, C_TXT, "ARYA");
    ImGui::PopFont();
    TxC(dl, o.x + W * 0.5f, o.y + hHdr * 0.5f + U(0.35f), C_DIM, Lua::Status());

    ImGui::SetCursorScreenPos(hMin);
    ImGui::InvisibleButton("##hdr", { W,hHdr });
    if (ImGui::IsItemActive()) { g_pos.x += io.MouseDelta.x; g_pos.y += io.MouseDelta.y; }

    float y = hMax.y + U(0.14f);
    if (!Lua::Ready()) {
        dl->AddRectFilled({ o.x,y }, { o.x + W,y + U(1.5f) }, IM_COL32(150, 40, 40, 200));
        TxC(dl, o.x + W * 0.5f, y + U(0.2f), C_TXT, "LUA OFF");
        y += U(1.5f);
    }

    int nTabs = (int)g_pages[g_page].t.size();
    float tw = W / (float)nTabs;
    dl->AddRectFilled({ o.x,y }, { o.x + W,y + hTab }, IM_COL32(0, 0, 0, 255));
    for (int t = 0;t < nTabs;++t) {
        ImVec2 r0{ o.x + tw * t,y }, r1{ o.x + tw * (t + 1),y + hTab };
        bool act = (t == g_tab[g_page]);
        ImGui::PushID(1000 + t);
        ImGui::SetCursorScreenPos(r0);
        ImGui::InvisibleButton("##t", { tw,hTab });
        if (ImGui::IsItemClicked()) { g_tab[g_page] = t; g_sel = 0; g_scroll = 0; }
        ImGui::PopID();
        if (act) {
            float c = tw * 0.5f;
            dl->AddRectFilledMultiColor({ r0.x,y }, { r0.x + c,y + hTab },
                IM_COL32(12, 12, 12, 255), IM_COL32(46, 46, 46, 255),
                IM_COL32(46, 46, 46, 255), IM_COL32(12, 12, 12, 255));
            dl->AddRectFilledMultiColor({ r0.x + c,y }, { r1.x,y + hTab },
                IM_COL32(46, 46, 46, 255), IM_COL32(12, 12, 12, 255),
                IM_COL32(12, 12, 12, 255), IM_COL32(46, 46, 46, 255));
        }
        ImGui::PushFont(act ? g_fontB : g_font);
        TxC(dl, (r0.x + r1.x) * 0.5f, y + hTab * 0.5f - ImGui::GetFontSize() * 0.5f, C_TXT, g_pages[g_page].t[t].n);
        ImGui::PopFont();
    }
    y += hTab;
    dl->AddRectFilled({ o.x,y }, { o.x + W,y + U(0.18f) }, C_ACC);
    y += U(0.18f);

    dl->AddRectFilled({ o.x,y }, { o.x + W,y + hTitle }, IM_COL32(0, 0, 0, 255));
    TxC(dl, o.x + W * 0.5f, y + hTitle * 0.5f - ImGui::GetFontSize() * 0.5f, C_TXT, tab.n);
    y += hTitle;

    float cTop = y;
    dl->PushClipRect({ o.x,cTop }, { o.x + W,cTop + cont }, true);
    dl->AddRectFilled({ o.x,cTop }, { o.x + W,cTop + cont }, C_CONT);

    float cy = cTop - g_scroll, hlY = 0.f, hlH = 0.f;

    if (playerList) {
        ImGui::PushID(9400);
        ImGui::SetCursorScreenPos({ o.x,cy });
        ImGui::InvisibleButton("##srch", { W,hRow });
        if (ImGui::IsItemClicked()) {
            g_pending = nullptr; g_inputTitle = "Search player";
            snprintf(g_input, sizeof g_input, "%s", g_search.c_str()); g_inputOpen = true;
        }
        ImGui::PopID();
        Tx(dl, { o.x + padL,cy + hRow * 0.5f - ImGui::GetFontSize() * 0.5f }, C_DIM,
            g_search.empty() ? "Search player..." : g_search.c_str());
        cy += hRow;

        ImGui::PushID(9500);
        ImGui::SetCursorScreenPos({ o.x,cy });
        ImGui::InvisibleButton("##none", { W,hRow });
        if (ImGui::IsItemClicked()) { g_selPlayer = -1; g_selSid = -1; }
        ImGui::PopID();
        Tx(dl, { o.x + padL,cy + hRow * 0.5f - ImGui::GetFontSize() * 0.5f }, C_DIM, "None");
        if (g_selPlayer < 0) dl->AddRectFilled({ o.x,cy }, { o.x + W,cy + hRow }, C_SEL);
        cy += hRow;

        for (size_t i = 0;i < shown.size();++i) {
            auto& p = shown[i];
            ImGui::PushID(9600 + (int)i);
            ImGui::SetCursorScreenPos({ o.x,cy });
            ImGui::InvisibleButton("##p", { W,hRow });
            if (ImGui::IsItemClicked()) { g_selPlayer = p.id; g_selSid = p.sid; }
            ImGui::PopID();
            if (p.id == g_selPlayer) dl->AddRectFilled({ o.x,cy }, { o.x + W,cy + hRow }, C_SEL);
            Tx(dl, { o.x + padL,cy + hRow * 0.5f - ImGui::GetFontSize() * 0.5f }, C_TXT, p.name.c_str());
            char b[16]; snprintf(b, sizeof b, "%dm", p.d);
            TxR(dl, o.x + W - padX, cy + hRow * 0.5f - ImGui::GetFontSize() * 0.5f, C_DIM, b);
            cy += hRow;
        }
    }

    for (int i = 0;i < nItems;++i) {
        Item& it = tab.i[i];
        if (it.type == T::Sep) {
            float h = U(1.6f);
            float mid = cy + h * 0.5f;
            ImGui::PushFont(g_fontB);
            ImVec2 ts = ImGui::CalcTextSize(it.label);
            TxC(dl, o.x + W * 0.5f, mid - ts.y * 0.5f, C_TXT, it.label);
            dl->AddLine({ o.x + padX,mid }, { o.x + W * 0.5f - ts.x * 0.5f - U(1.1f),mid }, C_LINE, 1.f);
            dl->AddLine({ o.x + W * 0.5f + ts.x * 0.5f + U(1.1f),mid }, { o.x + W - padX,mid }, C_LINE, 1.f);
            ImGui::PopFont();
            cy += h; continue;
        }
        if (it.type == T::Cmb && it.sel && it.nopts > 0 && (*it.sel < 0 || *it.sel >= it.nopts)) *it.sel = 0;

        ImVec2 r0{ o.x,cy };
        ImGui::PushID(i);
        ImGui::SetCursorScreenPos(r0);
        ImGui::InvisibleButton("##r", { W,hRow });
        bool act = (i == g_sel);
        if (ImGui::IsItemHovered() && g_sel != i) g_sel = i;
        if (ImGui::IsItemClicked()) Activate(it);
        ImGui::PopID();
        if (act) { hlY = cy; hlH = hRow; }

        float ty = cy + hRow * 0.5f - ImGui::GetFontSize() * 0.5f;
        if (g_icons && it.icon) {
            ImGui::PushFont(g_icons);
            Tx(dl, { o.x + padL,ty }, C_ACC, it.icon);
            ImGui::PopFont();
        }
        ImGui::PushFont(act ? g_fontB : g_font);
        Tx(dl, { o.x + padL + (g_icons && it.icon ? iconSlot : 0.f),ty }, C_TXT, it.label);
        ImGui::PopFont();

        float rx = o.x + W - padX;
        if (it.type == T::Chk) {
            bool v = it.state ? *it.state : false;
            float tw2 = U(3.45f), th2 = U(1.65f);
            ImVec2 t0{ rx - tw2,cy + hRow * 0.5f - th2 * 0.5f }, t1{ rx,cy + hRow * 0.5f + th2 * 0.5f };
            dl->AddRectFilled(t0, t1, C_TOG, th2 * 0.5f);
            float k = U(1.28f);
            float kx = v ? t1.x - k - U(0.17f) : t0.x + U(0.17f);
            dl->AddCircleFilled({ kx + k * 0.5f,(t0.y + t1.y) * 0.5f }, k * 0.5f, v ? C_ACC : IM_COL32(255, 255, 255, 255));
        }
        else if (it.type == T::Sld && it.val) {
            float bw = U(6.5f), bh = U(0.24f), th = U(0.65f);
            float t0x = rx - bw - U(2.9f), cyc = cy + hRow * 0.5f;
            char vb[32]; snprintf(vb, sizeof vb, "%.1f", *it.val);
            TxR(dl, t0x - U(0.65f), ty, C_TXT, vb);
            ImGui::PushID(2000 + i);
            ImGui::SetCursorScreenPos({ t0x,cyc - th });
            ImGui::InvisibleButton("##sl", { bw,th * 2.f });
            if (ImGui::IsItemActive()) {
                *it.val = it.min + (it.max - it.min) * ((io.MousePos.x - t0x) / bw);
                if (*it.val < it.min)*it.val = it.min;
                if (*it.val > it.max)*it.val = it.max;
                if (it.val == &s_esc) Lua::Exec("noclipSpeed = " + std::to_string(*it.val));
            }
            ImGui::PopID();
            float pct = (*it.val - it.min) / (it.max - it.min);
            dl->AddRectFilled({ t0x,cyc - bh * 0.5f }, { t0x + bw,cyc + bh * 0.5f }, C_TRACK, bh);
            dl->AddRectFilled({ t0x,cyc - bh * 0.5f }, { t0x + bw * pct,cyc + bh * 0.5f }, C_TXT, bh);
            dl->AddCircleFilled({ t0x + bw * pct,cyc }, th * 0.5f, C_TXT);
        }
        else if (it.type == T::Cmb && it.opts && it.sel && it.nopts > 0) {
            ImGui::PushID(3000 + i);
            float aw = U(1.1f);
            ImGui::SetCursorScreenPos({ rx - aw * 2.f,cy + hRow * 0.5f - U(0.7f) });
            ImGui::InvisibleButton("##l", { aw,U(1.4f) });
            if (ImGui::IsItemClicked()) *it.sel = (*it.sel + it.nopts - 1) % it.nopts;
            ImGui::SetCursorScreenPos({ rx - aw,cy + hRow * 0.5f - U(0.7f) });
            ImGui::InvisibleButton("##r", { aw,U(1.4f) });
            if (ImGui::IsItemClicked()) *it.sel = (*it.sel + 1) % it.nopts;
            ImGui::PopID();
            const char* cur = it.opts[*it.sel].label;
            ImVec2 cs = ImGui::CalcTextSize(cur);
            TxR(dl, rx - aw * 1.25f, ty, C_TXT, cur);
            Tx(dl, { rx - aw * 2.25f - cs.x + U(1.25f),ty }, C_DIM, "<");
            Tx(dl, { rx - aw * 0.75f,ty }, C_DIM, ">");
        }
        else if (it.type == T::Txt) {
            TxR(dl, rx, ty, C_DIM, "set >");
        }
        cy += hRow;
    }

    dl->AddRectFilled({ o.x,hlY }, { o.x + W,hlY + hlH }, C_SEL);
    dl->AddRectFilled({ o.x,hlY }, { o.x + W,hlY + U(0.12f) }, C_ACC);
    dl->AddRectFilled({ o.x,hlY + hlH - U(0.12f) }, { o.x + W,hlY + hlH }, C_ACC);
    dl->PopClipRect();

    if (need > maxCont) {
        float sx = o.x - U(1.13f), sTop = cTop, sH = cont;
        dl->AddRectFilled({ sx,sTop }, { sx + U(0.22f),sTop + sH }, IM_COL32(0, 0, 0, 255));
        float thH = sH * (cont / need);
        if (thH < U(1.2f)) thH = U(1.2f);
        float thY = sTop + (sH - thH) * (g_scroll / (need - maxCont));
        dl->AddRectFilled({ sx,thY }, { sx + U(0.22f),thY + thH }, C_ACC);
    }

    if (ImGui::IsWindowHovered() && need > maxCont) {
        g_scroll -= io.MouseWheel * U(2.f);
        float mxs = need - maxCont;
        if (g_scroll < 0)g_scroll = 0;
        if (g_scroll > mxs)g_scroll = mxs;
    }
    else if (need <= maxCont) g_scroll = 0;

    if (g_open && nItems) {
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow) || ImGui::IsKeyPressed(ImGuiKey_S))
            do { g_sel = (g_sel + 1) % nItems; } while (tab.i[g_sel].type == T::Sep && nItems > 1);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_W))
            do { g_sel = (g_sel + nItems - 1) % nItems; } while (tab.i[g_sel].type == T::Sep && nItems > 1);
        if (ImGui::IsKeyPressed(ImGuiKey_Enter) && g_sel < nItems) Activate(tab.i[g_sel]);
    }

    float fy = cTop + cont;
    dl->AddRectFilled({ o.x,fy }, { o.x + W,fy + hFoot }, C_CHROME);
    float tyf = fy + hFoot * 0.5f - ImGui::GetFontSize() * 0.5f;
    Tx(dl, { o.x + padX,tyf }, C_TXT, "ARYA");
    char pg[32]; snprintf(pg, sizeof pg, "%d/%d", g_page + 1, (int)g_pages.size());
    TxR(dl, o.x + W - padX - U(3.0f), tyf, C_TXT, pg);

    const float bw2 = U(1.2f);
    ImGui::PushID(7000);
    ImGui::SetCursorScreenPos({ o.x + W - padX - U(2.6f),fy });
    ImGui::InvisibleButton("##pp", { bw2,hFoot });
    if (ImGui::IsItemClicked()) { g_page = (g_page + (int)g_pages.size() - 1) % (int)g_pages.size(); g_tab[g_page] = 0; g_sel = 0; g_scroll = 0; }
    ImGui::SetCursorScreenPos({ o.x + W - padX - U(1.3f),fy });
    ImGui::InvisibleButton("##pn", { bw2,hFoot });
    if (ImGui::IsItemClicked()) { g_page = (g_page + 1) % (int)g_pages.size(); g_tab[g_page] = 0; g_sel = 0; g_scroll = 0; }
    ImGui::PopID();
    TxC(dl, o.x + W - padX - U(2.0f), tyf, C_DIM, "<");
    TxC(dl, o.x + W - padX - U(0.7f), tyf, C_DIM, ">");

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);

    if (g_inputOpen) {
        ImGui::SetNextWindowPos({ U(35),U(42) }, ImGuiCond_Always);
        ImGui::SetNextWindowSize({ U(30),0 }, ImGuiCond_Always);
        ImGui::Begin("##inp", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("%s", g_inputTitle.c_str());
        ImGui::SetKeyboardFocusHere();
        if (ImGui::InputText("##v", g_input, sizeof g_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
            if (g_pending) {
                if (NeedsPlayer(*g_pending) && g_selPlayer < 0) Menu::Notify("Select a player first", 2);
                else { Lua::Exec(Subst(g_pending->payload, g_input, s_esc)); Menu::Notify(std::string(g_pending->label) + " sent", 1); }
            }
            else g_search = g_input;
            g_inputOpen = false; g_pending = nullptr;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) { g_inputOpen = false; g_pending = nullptr; }
        ImGui::End();
    }
}

void Menu::RenderOverlay() {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 sz = ImGui::GetIO().DisplaySize;

    if (s_esp || s_espVeh) {
        for (auto& e : g_esp) {
            if (e.veh && !s_espVeh) continue;
            if (!e.veh && !s_esp) continue;

            ImVec2 h{ e.hx * sz.x, e.hy * sz.y };
            ImVec2 f{ e.fx * sz.x, e.fy * sz.y };
            float boxH = f.y - h.y;
            if (boxH < 4.f) boxH = 4.f;
            float w = boxH * 0.42f;
            if (w < 10.f) w = 10.f;

            ImU32 col = e.veh ? IM_COL32(255, 190, 90, 235) : IM_COL32(190, 120, 255, 235);

            if (s_espBox) {
                float arm = boxH * 0.22f;
                if (arm > 9.f) arm = 9.f;
                ImVec2 tl{ h.x - w * 0.5f, h.y };
                ImVec2 br{ h.x + w * 0.5f, f.y };
                dl->AddLine(tl, { tl.x + arm, tl.y }, col, 1.6f);
                dl->AddLine(tl, { tl.x, tl.y + arm }, col, 1.6f);
                dl->AddLine({ br.x, tl.y }, { br.x - arm, tl.y }, col, 1.6f);
                dl->AddLine({ br.x, tl.y }, { br.x, tl.y + arm }, col, 1.6f);
                dl->AddLine({ tl.x, br.y }, { tl.x + arm, br.y }, col, 1.6f);
                dl->AddLine({ tl.x, br.y }, { tl.x, br.y - arm }, col, 1.6f);
                dl->AddLine(br, { br.x - arm, br.y }, col, 1.6f);
                dl->AddLine(br, { br.x, br.y - arm }, col, 1.6f);
            }
            else {
                dl->AddRect({ h.x - w * 0.5f, h.y }, { h.x + w * 0.5f, f.y }, col, 0, 0, 1.4f);
            }

            if (s_showHp && !e.veh) {
                float hp = e.hp / 200.f; if (hp > 1.f) hp = 1.f; if (hp < 0.f) hp = 0.f;
                float bh = boxH * hp;
                dl->AddRectFilled({ h.x - w * 0.5f - U(0.42f), h.y }, { h.x - w * 0.5f - U(0.14f), f.y }, IM_COL32(0, 0, 0, 170));
                dl->AddRectFilled({ h.x - w * 0.5f - U(0.42f), f.y - bh }, { h.x - w * 0.5f - U(0.14f), f.y }, IM_COL32(90, 220, 90, 255));
                float ap = e.ar / 100.f; if (ap > 1.f) ap = 1.f;
                float ah = boxH * ap;
                dl->AddRectFilled({ h.x + w * 0.5f + U(0.14f), h.y }, { h.x + w * 0.5f + U(0.42f), f.y }, IM_COL32(0, 0, 0, 170));
                dl->AddRectFilled({ h.x + w * 0.5f + U(0.14f), f.y - ah }, { h.x + w * 0.5f + U(0.42f), f.y }, IM_COL32(90, 160, 255, 255));
            }

            float ty2 = f.y + U(0.22f);
            if (s_showName && !e.veh) {
                ImVec2 ts = ImGui::CalcTextSize(e.name.c_str());
                dl->AddText({ h.x - ts.x * 0.5f, ty2 }, C_TXT, e.name.c_str());
                ty2 += ts.y;
            }
            if (s_showDist) {
                char b[16]; snprintf(b, sizeof b, "%dm", e.d);
                ImVec2 ts = ImGui::CalcTextSize(b);
                dl->AddText({ h.x - ts.x * 0.5f, ty2 }, C_DIM, b);
            }
        }
    }

    float y = U(2.05f);
    for (auto it = g_notes.begin(); it != g_notes.end();) {
        ImVec2 ts = ImGui::CalcTextSize(it->m.c_str());
        float w = ts.x + U(2.1f), h = U(2.3f);
        float x = sz.x * 0.5f - w * 0.5f;
        ImU32 accent = it->t == 2 ? IM_COL32(200, 70, 70, 255) : C_ACC;
        dl->AddRectFilled({ x,y }, { x + w,y + h }, IM_COL32(15, 15, 16, 240), U(0.32f));
        dl->AddRectFilled({ x,y + h - U(0.1f) }, { x + w,y + h }, accent);
        dl->AddText({ x + U(1.05f),y + h * 0.5f - ts.y * 0.5f }, C_TXT, it->m.c_str());
        y += h + U(0.55f);
        it->life -= ImGui::GetIO().DeltaTime;
        if (it->life <= 0) it = g_notes.erase(it); else ++it;
    }
}