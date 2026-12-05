#pragma once
#include "menu.h"
// @ID@ = player index | @SID@ = server id | @STR@ = string | @FLT@ = number
namespace L {

    inline const char* Bootstrap = R"LUA(
_aryaOut = ""
noClipOn=false godmodeOn=false noRagOn=false superJumpOn=false stamOn=false fastOn=false
invisOn=false killAllOn=false tazeAllOn=false voiceProxOn=false autoLootOn=false
crashOn=false ramOn=false rapidOn=false noRecoilOn=false noSpreadOn=false oneShotOn=false
antiCarryOn=false silentAllOn=false pullAdminsOn=false
laserOn=false stickyOn=false bunnyOn=false brakesOn=false autoFixOn=false
clothesOn=false noFallOn=false _aryaAtp=false _aryaPunch=false _aryaVGod=false
_aryaFuel=false _aryaVInv=false _aryaClip=false _aryaSpec=false
noclipSpeed=3.0 _aryaEspDist=500.0 _aryaEspVeh=false _aryaEspDead=false
function sendNotification(m) _aryaOut = tostring(m) end
)LUA";

    /* ================= PLAYER ================= */
    inline const char* NoclipOn = R"LUA(
CreateThread(function()
  while noClipOn do
    Wait(0)
    local ped = PlayerPedId()
    local ent = IsPedInAnyVehicle(ped,false) and GetVehiclePedIsUsing(ped) or ped
    FreezeEntityPosition(ent,true) SetEntityCollision(ent,false,false)
    local c = GetEntityCoords(ent) local r = GetGameplayCamRot(2)
    local h, p = math.rad(r.z), math.rad(r.x)
    local f = vector3(-math.sin(h)*math.cos(p), math.cos(h)*math.cos(p), math.sin(p))
    local rt = vector3(-f.y, f.x, 0) local m = vector3(0,0,0)
    if IsControlPressed(0,32) then m = m + f end
    if IsControlPressed(0,33) then m = m - f end
    if IsControlPressed(0,34) then m = m + rt end
    if IsControlPressed(0,35) then m = m - rt end
    if IsControlPressed(0,22) then m = m + vector3(0,0,1) end
    if IsControlPressed(0,36) then m = m - vector3(0,0,1) end
    local s = IsControlPressed(0,21) and noclipSpeed*5.0 or noclipSpeed
    SetEntityCoordsNoOffset(ent, c.x+m.x*s, c.y+m.y*s, c.z+m.z*s, true,true,true)
  end
end)
)LUA";
    inline const char* NoclipOff = R"LUA(
local ped = PlayerPedId()
local ent = IsPedInAnyVehicle(ped,false) and GetVehiclePedIsUsing(ped) or ped
FreezeEntityPosition(ent,false) SetEntityCollision(ent,true,true)
)LUA";

    inline const char* GodmodeOn = R"LUA(
CreateThread(function()
  while godmodeOn do
    Wait(60) local p = PlayerPedId()
    SetEntityInvincible(p,true) SetEntityProofs(p,true,true,true,true,true,true,true,true)
    SetPedSuffersCriticalHits(p,false) SetPedArmour(p,100) SetEntityHealth(p,200)
  end
end)
)LUA";
    inline const char* GodmodeOff = R"LUA(
local p = PlayerPedId()
SetEntityInvincible(p,false) SetEntityProofs(p,false,false,false,false,false,false,false,false)
SetPedSuffersCriticalHits(p,true)
)LUA";

    inline const char* Revive = R"LUA(
SetEntityHealth(PlayerPedId(),200) SetPedArmour(PlayerPedId(),100) ClearPedBloodDamage(PlayerPedId())
TriggerEvent('hospital:client:Revive', PlayerPedId())
TriggerEvent('esx_ambulancejob:revive')
)LUA";

    inline const char* TpWaypoint = R"LUA(
local b = GetFirstBlipInfoId(8)
if b == 0 or not DoesBlipExist(b) then sendNotification("No waypoint") return end
local c = GetBlipInfoIdCoord(b)
local ok, z = GetGroundZFor_3dCoord(c.x, c.y, 1000.0, false)
local ped = PlayerPedId()
local tgt = IsPedInAnyVehicle(ped,false) and GetVehiclePedIsUsing(ped,false) or ped
SetEntityCoords(tgt, c.x, c.y, ok and z or c.z, false,false,false,true)
sendNotification("Teleported")
)LUA";

    inline const char* ClearTasks = R"LUA(
ClearPedTasksImmediately(PlayerPedId()) ClearPedSecondaryTask(PlayerPedId())
)LUA";

    inline const char* NoRagdollOn = R"LUA(
CreateThread(function() while noRagOn do Wait(0) SetPedCanRagdoll(PlayerPedId(),false) end end)
)LUA";
    inline const char* NoRagdollOff = R"LUA( SetPedCanRagdoll(PlayerPedId(),true) )LUA";

    inline const char* SuperJumpOn = R"LUA(
CreateThread(function() while superJumpOn do SetSuperJumpThisFrame(PlayerId()) Wait(0) end end)
)LUA";

    inline const char* StaminaOn = R"LUA(
CreateThread(function() while stamOn do ResetPlayerStamina(PlayerId()) Wait(0) end end)
)LUA";

    inline const char* FastRunOn = R"LUA(
CreateThread(function()
  while fastOn do
    SetRunSprintMultiplierForPlayer(PlayerId(),10.0) SetSwimMultiplierForPlayer(PlayerId(),10.0)
    SetPedMoveRateOverride(PlayerPedId(),3.0) Wait(0)
  end
  SetRunSprintMultiplierForPlayer(PlayerId(),1.0) SetSwimMultiplierForPlayer(PlayerId(),1.0)
  SetPedMoveRateOverride(PlayerPedId(),1.0)
end)
)LUA";

    inline const char* InvisibleOn = R"LUA(
CreateThread(function() while invisOn do Wait(80) SetEntityVisible(PlayerPedId(),false,false) end end)
)LUA";
    inline const char* InvisibleOff = R"LUA( SetEntityVisible(PlayerPedId(),true,true) )LUA";

    inline const char* AntiCarryOn = R"LUA(
CreateThread(function()
  while antiCarryOn do
    Wait(0)
    if IsEntityPlayingAnim(PlayerPedId(),'nm','firemans_carry',33) then
      ClearPedSecondaryTask(PlayerPedId()) DetachEntity(PlayerPedId(),true,false)
    end
  end
end)
)LUA";

    inline const char* AntiTeleportOn = R"LUA(
_aryaLast = GetEntityCoords(PlayerPedId())
CreateThread(function()
  while _aryaAtp do
    Wait(0)
    local c = GetEntityCoords(PlayerPedId())
    if #(c - _aryaLast) > 50.0 then
      SetEntityCoords(PlayerPedId(), _aryaLast.x, _aryaLast.y, _aryaLast.z, false,false,false,false)
    else
      _aryaLast = c
    end
  end
end)
)LUA";
    inline const char* AntiTeleportOff = R"LUA( _aryaAtp = false )LUA";

    inline const char* SuperPunchOn = R"LUA(
CreateThread(function()
  while _aryaPunch do
    Wait(0)
    SetPlayerMeleeWeaponDamageModifier(PlayerId(),150.0)
    SetPlayerVehicleDamageModifier(PlayerId(),150.0)
    SetWeaponDamageModifier(GetHashKey("WEAPON_UNARMED"),150.0)
  end
  SetPlayerMeleeWeaponDamageModifier(PlayerId(),1.0)
  SetPlayerVehicleDamageModifier(PlayerId(),1.0)
  SetWeaponDamageModifier(GetHashKey("WEAPON_UNARMED"),1.0)
end)
)LUA";

    inline const char* TinyPedOn = R"LUA( SetPedConfigFlag(PlayerPedId(),223,true) )LUA";
    inline const char* TinyPedOff = R"LUA( SetPedConfigFlag(PlayerPedId(),223,false) )LUA";

    inline const char* FakeClothesOn = R"LUA(
CreateThread(function()
  local sets = {{0,1,0},{5,3,2},{10,5,7},{15,7,10},{20,9,12}}
  while clothesOn do
    local ped = PlayerPedId()
    local s = sets[math.random(#sets)]
    SetPedComponentVariation(ped,11,s[1],0,2) Wait(1200)
    SetPedComponentVariation(ped,4,s[2],0,2)  Wait(1200)
    SetPedComponentVariation(ped,6,s[3],0,2)  Wait(1200)
    SetPedPropIndex(ped,0,math.random(0,3),0,true) Wait(1000)
    SetPedPropIndex(ped,1,math.random(0,2),0,true) Wait(5000)
  end
end)
)LUA";

    inline const char* SetPed = R"LUA(
local m = GetHashKey("@STR@") RequestModel(m)
local t = 0 while not HasModelLoaded(m) and t < 200 do Wait(10) t = t + 1 end
if HasModelLoaded(m) then SetPlayerModel(PlayerId(),m) SetModelAsNoLongerNeeded(m) end
)LUA";

    inline const char* RandomOutfit = R"LUA(
local ped = PlayerPedId()
for i = 0, 11 do
  local n = GetNumberOfPedDrawableVariations(ped,i)
  if n > 0 then
    local d = math.random(0,n-1)
    SetPedComponentVariation(ped,i,d,math.random(0,GetNumberOfPedTextureVariations(ped,i,d)-1),2)
  end
end
)LUA";

    inline const Feat P_Male[] = {
        {"Michael","mp_m_freemode_01"},{"Franklin","player_zero"},{"Trevor","player_one"},
        {"Cop","s_m_y_cop_01"},{"Swat","s_m_y_swat_01"},{"Army","s_m_y_armymech_01"},
        {"Hiker","a_m_y_hiker_01"},{"Business","a_m_y_business_01"},
    };
    inline const Feat P_Female[] = {
        {"Freemode","mp_f_freemode_01"},{"Amanda","csb_amanda"},{"Cop","s_f_y_cop_01"},
        {"Sheriff","s_f_y_sheriff_01"},{"Bikini","a_f_y_beach_01"},
    };
    inline const Feat P_Animal[] = {
        {"Dog","a_c_chop"},{"Cat","a_c_cat_01"},{"Hawk","a_c_chickenhawk"},
        {"Shark","a_c_sharktiger"},{"Cow","a_c_cow"},{"Pig","a_c_pig"},
    };

    /* ================= ONLINE ================= */
    inline const char* SpectateOn = R"LUA(
NetworkSetInSpectatorMode(true, GetPlayerPed(@ID@))
)LUA";
    inline const char* SpectateOff = R"LUA(
NetworkSetInSpectatorMode(false, PlayerPedId())
)LUA";

    inline const char* TpTo = R"LUA(
local c = GetEntityCoords(GetPlayerPed(@ID@))
SetEntityCoords(PlayerPedId(), c.x, c.y, c.z, false,false,false,true)
)LUA";

    inline const char* CopyOutfit = R"LUA(
local t = GetPlayerPed(@ID@)
SetPlayerModel(PlayerId(), GetEntityModel(t)) Wait(200)
ClonePedToTarget(t, PlayerPedId())
)LUA";

    inline const char* Cage = R"LUA(
local h = GetHashKey("prop_mp_barrier_02b") RequestModel(h)
local t = 0 while not HasModelLoaded(h) and t < 200 do Wait(10) t = t + 1 end
local c = GetEntityCoords(GetPlayerPed(@ID@))
local function sp(x,y,z,hd)
  local o = CreateObject(h,x,y,z,true,true,true)
  NetworkRegisterEntityAsNetworked(o) SetEntityHeading(o,hd)
  SetEntityRotation(o,15.0,0.0,hd,2,true) FreezeEntityPosition(o,true)
end
sp(c.x,c.y+0.5,c.z+0.2,0.0) sp(c.x,c.y-0.5,c.z+0.2,180.0)
sp(c.x+0.5,c.y,c.z+0.2,90.0) sp(c.x-0.5,c.y,c.z+0.2,270.0)
)LUA";

    inline const char* ExplodePlayer = R"LUA(
local c = GetEntityCoords(GetPlayerPed(@ID@))
AddExplosion(c.x,c.y,c.z,2,1.0,true,false,1.0)
)LUA";

    inline const char* StealInv = R"LUA(
TriggerServerEvent("inventory:server:OpenInventory","otherplayer",GetPlayerServerId(@ID@))
)LUA";

    inline const char* RobCash = R"LUA(
TriggerServerEvent("police:server:RobPlayer", GetPlayerServerId(@ID@))
)LUA";

    inline const char* Taze = R"LUA(
local t = GetPlayerPed(@ID@)
local w = GetHashKey("WEAPON_STUNGUN") local d = GetWeaponDamage(w)
local me = PlayerPedId() local oc = GetEntityCoords(me)
local tc = GetEntityCoords(t)
local far = #(oc-tc) > 15.0
if far then SetEntityCoords(me,tc.x,tc.y,tc.z-15.0,false,false,false,false) end
for i = 1, 10 do
  local b = GetWorldPositionOfEntityBone(t, GetPedBoneIndex(t,31086))
  ShootSingleBulletBetweenCoords(b.x,b.y,b.z,b.x,b.y,b.z-0.1,d,true,w,me,true,false,100.0)
  Wait(50)
end
if far then SetEntityCoords(me,oc.x,oc.y,oc.z,false,false,false,false) end
)LUA";

    inline const char* AttachVehs = R"LUA(
local t = GetPlayerPed(@ID@)
for i = 1, 3 do
  Wait(20)
  for _,v in ipairs(GetGamePool("CVehicle")) do
    if DoesEntityExist(v) and GetEntityModel(v) ~= GetHashKey("apc") then
      NetworkRequestControlOfEntity(v) SetEntityAsMissionEntity(v,false,true)
      AttachEntityToEntity(v,t,GetPedBoneIndex(t,31086),0.0,0.0,0.0,
        math.random()*360.0,math.random()*360.0,math.random()*360.0,false,false,true,false,2,true)
    end
  end
end
)LUA";

    inline const char* RamPlayerOn = R"LUA(
CreateThread(function()
  while ramOn do
    local t = GetPlayerPed(@ID@)
    if DoesEntityExist(t) then
      for _,v in ipairs(GetGamePool("CVehicle")) do
        if DoesEntityExist(v) then
          for j = 1, 20 do NetworkRequestControlOfEntity(v) end
          DetachEntity(v,true,false)
          if NetworkHasControlOfEntity(v) then
            local c = GetEntityCoords(t) + GetEntityForwardVector(t) * 1.0
            SetEntityCoordsNoOffset(v,c.x,c.y,c.z,true,true,true)
            SetEntityHeading(v,(GetEntityHeading(t)+180.0)%360.0)
            SetVehicleForwardSpeed(v,500.0)
          end
        end
      end
    end
    Wait(500)
  end
end)
)LUA";

    inline const char* GlitchPlayer = R"LUA(
local targetPed = GetPlayerPed(@ID@)
local myPed = PlayerPedId()
if not DoesEntityExist(targetPed) or _aryaGlitch then return end
_aryaGlitch = true
local myCoords = GetEntityCoords(myPed)
if IsEntityAttached(targetPed) then
  local a = GetEntityAttachedTo(targetPed)
  if DoesEntityExist(a) then targetPed = a end
end
if IsPedInAnyVehicle(targetPed,false) then targetPed = GetVehiclePedIsUsing(targetPed,false) end
CreateThread(function()
  ClearPedTasksImmediately(myPed)
  for i = 1, 5 do
    if not DoesEntityExist(targetPed) then break end
    DetachEntity(myPed,true,true)
    AttachEntityToEntityPhysically(myPed,targetPed,0,0,100.0,0,150.0,0,0,0,0,0,0,true,false,1,2)
    local p = GetEntityCoords(myPed)
    Wait(5) SetEntityCoords(myPed,p.x,p.y,p.z+99.0,false,false,false,false)
    Wait(50)
  end
  DetachEntity(myPed,true,true) ClearPedTasksImmediately(myPed)
  SetEntityCoords(myPed,myCoords.x,myCoords.y,myCoords.z,false,false,false,true)
  _aryaGlitch = false
end)
)LUA";

    inline const char* BugPlayer = R"LUA(
local targetPed = GetPlayerPed(@ID@)
local myPed = PlayerPedId()
if not DoesEntityExist(targetPed) then return end
local oc = GetEntityCoords(myPed) local oh = GetEntityHeading(myPed)
local veh = nil
if IsPedInAnyVehicle(targetPed,false) then veh = GetVehiclePedIsUsing(targetPed,false)
else
  for _,v in ipairs(GetGamePool("CVehicle")) do
    if DoesEntityExist(v) and IsVehicleSeatFree(v,-1) and GetEntityModel(v) ~= GetHashKey("apc") then veh = v break end
  end
end
if not veh then return end
SetPedIntoVehicle(myPed,veh,-1) Wait(1000)
NetworkRequestControlOfEntity(veh) Wait(200)
ClearPedTasks(myPed)
CreateThread(function()
  local t0 = GetGameTimer()
  while GetGameTimer() - t0 < 750 do
    AttachEntityToEntityPhysically(veh,targetPed,99999999999999999999999999,999999999999999999999990,
      99999999999999999999990,2226999999994.58,1429999999999236.928,800999999999990.0,
      199999999999999999980.0,8889099998.0,999999999999999999999999999999999999999.0,true,true,true,true,0)
    Wait(0)
  end
  SetEntityCoords(myPed,oc.x,oc.y,oc.z,false,false,false,true) SetEntityHeading(myPed,oh)
end)
)LUA";

    inline const char* FallingCar = R"LUA(
local targetPed = GetPlayerPed(@ID@)
local ped = PlayerPedId() local oc = GetEntityCoords(ped) local oh = GetEntityHeading(ped)
local veh = nil
if IsPedInAnyVehicle(ped,false) then veh = GetVehiclePedIsUsing(ped,false)
else
  for _,v in ipairs(GetGamePool("CVehicle")) do
    if DoesEntityExist(v) and IsVehicleSeatFree(v,-1) and GetEntityModel(v) ~= GetHashKey("apc") then veh = v SetPedIntoVehicle(ped,v,-1) break end
  end
end
if not veh then return end
CreateThread(function()
  while not NetworkHasControlOfEntity(veh) do NetworkRequestControlOfEntity(veh) Wait(0) end
  SetEntityAsMissionEntity(veh,true,true) ClearPedTasksImmediately(PlayerPedId())
  SetEntityCoords(PlayerPedId(),oc.x,oc.y,oc.z,false,false,false,true) SetEntityHeading(PlayerPedId(),oh)
  local c = GetEntityCoords(targetPed)
  SetEntityCoords(veh,c.x,c.y,c.z+5.0,false,false,false,true)
  SetEntityHeading(veh,GetEntityHeading(targetPed))
  SetEntityInvincible(veh,true) SetVehicleBodyHealth(veh,1e7) SetVehicleEngineHealth(veh,1e7)
  SetVehicleEngineOn(veh,true,true,false)
end)
)LUA";

    inline const char* StickyCarOn = R"LUA(
local targetPed = GetPlayerPed(@ID@)
local ped = PlayerPedId()
local veh = nil
if IsPedInAnyVehicle(ped,false) then veh = GetVehiclePedIsUsing(ped,false)
else
  for _,v in ipairs(GetGamePool("CVehicle")) do
    if DoesEntityExist(v) and IsVehicleSeatFree(v,-1) and GetEntityModel(v) ~= GetHashKey("apc") then veh = v SetPedIntoVehicle(ped,v,-1) break end
  end
end
if not veh then return end
CreateThread(function()
  local frames = 0
  while stickyOn and DoesEntityExist(veh) do
    frames = frames + 1
    for j = 1, 20 do NetworkRequestControlOfEntity(veh) end
    SetEntityAsMissionEntity(veh,false,true)
    if NetworkHasControlOfEntity(veh) then
      local vc = GetEntityCoords(veh) local tc = GetEntityCoords(targetPed)
      local j = (math.random()-0.5)*2.0
      tc = vector3(tc.x+j*0.7,tc.y+j*0.7,tc.z+j*0.4)
      local dir = tc - vc local dist = #dir
      if dist > 0.1 then
        local nd = vector3(dir.x/dist,dir.y/dist,dir.z/dist)
        local cv = GetEntityVelocity(veh) local m = math.min(frames*0.05,1.0) local tv = nd*75.0
        SetEntityVelocity(veh,cv.x+(tv.x-cv.x)*(0.15*m),cv.y+(tv.y-cv.y)*(0.15*m),cv.z+(tv.z-cv.z)*(0.15*m))
      end
    end
    Wait(0)
  end
end)
)LUA";

    inline const char* ForceFall = R"LUA(
TriggerServerEvent('tackle:server:TacklePlayer', GetPlayerServerId(@ID@))
)LUA";

    inline const char* CrashPlayer = R"LUA(
local ped = GetPlayerPed(@ID@)
if not IsPedInAnyVehicle(ped,false) then sendNotification("not in vehicle") return end
local veh = GetVehiclePedIsUsing(ped,false)
for i = 1, 2 do
  TaskVehicleTempAction(ped,veh,15,3000)
  TaskVehicleTempAction(ped,veh,15,3000)
  for a = 0, 33 do TaskVehicleTempAction(ped,veh,a,5000) end
end
)LUA";

    inline const char* LaserOn = R"LUA(
CreateThread(function()
  while laserOn do
    Wait(0)
    if IsDisabledControlPressed(0,38) then
      local ped = PlayerPedId()
      local cc = GetGameplayCamCoord() local cr = GetGameplayCamRot(2)
      local f = vector3(-math.sin(math.rad(cr.z))*math.cos(math.rad(cr.x)),
                         math.cos(math.rad(cr.z))*math.cos(math.rad(cr.x)), math.sin(math.rad(cr.x)))
      local ep = cc + f*500.0
      local w = GetHashKey("VEHICLE_WEAPON_GRANGER2_MG")
      local le = GetPedBoneCoords(ped,25260,0.0,0.0,0.0)
      local re = GetPedBoneCoords(ped,17188,0.0,0.0,0.0)
      ShootSingleBulletBetweenCoords(le.x,le.y,le.z,ep.x,ep.y,ep.z,100,true,w,ped,true,true,5000.0)
      ShootSingleBulletBetweenCoords(re.x,re.y,re.z,ep.x,ep.y,ep.z,100,true,w,ped,true,true,5000.0)
    end
  end
end)
)LUA";

    inline const char* Hijack = R"LUA(
local t = GetPlayerPed(@ID@)
local v = GetVehiclePedIsUsing(t,false)
if v == 0 then sendNotification("Not in vehicle") return end
local me = PlayerPedId() local oc = GetEntityCoords(me)
if IsVehicleSeatFree(v,-1) then
  SetPedIntoVehicle(me,v,-1) Wait(150)
  SetEntityCoords(me,oc.x,oc.y,oc.z,false,false,false,true)
else
  SetPedCanRagdoll(me,false)
  AttachEntityToEntity(me,v,0,0.0,0.0,-10.0,0.0,0.0,0.0,false,false,false,false,2,true)
  TaskEnterVehicle(me,v,10,-1,2.0,8,0)
  local i = 0 while not IsPedInAnyVehicle(me,false) and i < 100 do Wait(100) i = i + 1 end
  DetachEntity(me,true,false) ClearPedTasksImmediately(me)
  SetEntityCoords(me,oc.x,oc.y,oc.z) SetPedCanRagdoll(me,true)
end
Wait(1500)
if DoesEntityExist(v) and IsVehicleSeatFree(v,-1) then
  local m = GetEntityModel(me) RequestModel(m)
  local c = GetEntityCoords(v)
  local npc = CreatePed(26,m,c.x,c.y,c.z,GetEntityHeading(v),false,false)
  SetEntityVisible(npc,false,false) SetPedIntoVehicle(npc,v,-1)
  SetBlockingOfNonTemporaryEvents(npc,true) SetPedFleeAttributes(npc,0,false)
  TaskVehicleDriveWander(npc,v,60.0,1074529903) SetModelAsNoLongerNeeded(m)
end
)LUA";

    inline const char* ExplodeVeh = R"LUA(
local v = GetVehiclePedIsUsing(GetPlayerPed(@ID@),false)
if v == 0 then sendNotification("Not in vehicle") return end
NetworkRequestControlOfEntity(v) SetEntityAsMissionEntity(v,true,true)
NetworkExplodeVehicle(v,true,true,true)
)LUA";

    inline const char* DeleteVeh = R"LUA(
local v = GetVehiclePedIsUsing(GetPlayerPed(@ID@),false)
if v == 0 then sendNotification("Not in vehicle") return end
NetworkRequestControlOfEntity(v) SetEntityAsMissionEntity(v,true,true) DeleteEntity(v)
)LUA";

    inline const char* LaunchVeh = R"LUA(
local v = GetVehiclePedIsUsing(GetPlayerPed(@ID@),false)
if v == 0 then sendNotification("Not in vehicle") return end
NetworkRequestControlOfEntity(v) SetEntityAsMissionEntity(v,true,true)
ApplyForceToEntity(v,1,1000.0,0.0,500.0,0.0,0.0,0.0,0,true,true,true,false,true)
)LUA";

    inline const char* KickFromVeh = R"LUA(
local t = GetPlayerPed(@ID@)
local v = GetVehiclePedIsUsing(t,false)
if v == 0 then sendNotification("Not in vehicle") return end
local me = PlayerPedId() local oc = GetEntityCoords(me)
SetPedCanRagdoll(me,false)
AttachEntityToEntity(me,v,0,0.0,0.0,-10.0,0.0,0.0,0.0,false,false,false,false,2,true)
TaskEnterVehicle(me,v,10,-1,2.0,8,0)
local i = 0 while not IsPedInAnyVehicle(me,false) and i < 100 do Wait(100) i = i + 1 end
DetachEntity(me,true,false) ClearPedTasksImmediately(me)
SetEntityCoords(me,oc.x,oc.y,oc.z) SetPedCanRagdoll(me,true)
)LUA";

    inline const char* PassengerSeat = R"LUA(
local v = GetVehiclePedIsUsing(GetPlayerPed(@ID@),false)
if v == 0 then sendNotification("Not in vehicle") return end
for s = -1, GetVehicleMaxNumberOfPassengers(v) - 1 do
  if IsVehicleSeatFree(v,s) then SetPedIntoVehicle(PlayerPedId(),v,s) break end
end
)LUA";

    inline const char* AnimPlay = R"LUA(
local d, a = string.match("@STR@", "(.+)|(.+)")
if not d then return end
local ped = PlayerPedId()
RequestAnimDict(d)
local t = 0 while not HasAnimDictLoaded(d) and t < 100 do Wait(10) t = t + 1 end
if HasAnimDictLoaded(d) then
  ClearPedTasksImmediately(ped)
  TaskPlayAnim(ped, d, a, 8.0, -8.0, -1, 49, 0, false, false, false)
end
)LUA";
    inline const char* AnimStop = R"LUA(
ClearPedTasksImmediately(PlayerPedId()) ClearPedSecondaryTask(PlayerPedId())
)LUA";

    inline const char* AnimAttach = R"LUA(
local d,a,b,x,y,z,rx,ry,rz = string.match("@STR@","([^|]+)|([^|]+)|([^|]+)|([^|]+)|([^|]+)|([^|]+)|([^|]+)|([^|]+)|([^|]+)")
if not d then return end
local v = GetPlayerPed(@ID@)
if not DoesEntityExist(v) then return end
if _aryaAnim then
  ClearPedSecondaryTask(PlayerPedId()) DetachEntity(PlayerPedId(),true,false)
  ClearPedTasksImmediately(PlayerPedId()) _aryaAnim = false return
end
RequestAnimDict(d)
local t = 0 while not HasAnimDictLoaded(d) and t < 100 do Wait(0) t = t + 1 end
if not HasAnimDictLoaded(d) then return end
_aryaAnim = true
AttachEntityToEntity(PlayerPedId(), v, tonumber(b), tonumber(x), tonumber(y), tonumber(z),
  tonumber(rx), tonumber(ry), tonumber(rz), false,false,false,false,2,false)
TaskPlayAnim(PlayerPedId(), d, a, 8.0, -8.0, -1, 1, 0, false,false,false)
)LUA";

    inline const Feat A_Standing[] = {
        {"Lean Wall","amb@world_human_stand_impatient@male@generic_base|base"},
        {"Smoke","amb@world_human_smoking@male@male_a@idle_a|idle_a"},
        {"Coffee","amb@world_human_aa_coffee@idle_a|idle_a"},
        {"Phone","cellphone@|cellphone_call_listen_base"},
        {"Texting","cellphone@|cellphone_text_read_base"},
        {"Clipboard","amb@world_human_clipboard@male@idle_a|idle_a"},
    };
    inline const Feat A_Sitting[] = {
        {"Chair","amb@prop_human_seat_chair@male@generic@base|base"},
        {"Bench","amb@prop_human_seat_bench@male@base|base"},
        {"Arm Chair","amb@prop_human_seat_armchair@male@idle_a|idle_a"},
        {"Passenger","amb@world_human_passenger@male@idle_a|idle_a"},
        {"Sunbathe","amb@world_human_sunbathe@male@back@base|base"},
    };
    inline const Feat A_Dancing[] = {
        {"Strip Watch","amb@world_human_strip_watch_stand@male_a@base|base"},
        {"Crowd 1","anim@amb@nightclub@dancers@crowddance_facedj_09_v2_male^1|hi_dance_facedj_09_v2_male^1"},
        {"Crowd 2","anim@amb@nightclub@dancers@crowddance_facedj_15_v2_male^1|hi_dance_facedj_15_v2_male^1"},
        {"Group","anim@amb@nightclub@dancers@crowddance_groups@groupd_1|dance_groupd_1"},
        {"Jazz","amb@world_human_jazzercise@base|base"},
    };
    inline const Feat A_Funny[] = {
        {"Salute","anim@mp_player_intincar_salute_low@rds@|idle_a"},
        {"Thumbs Up","anim@mp_player_intincar_thumbs_up_low@rds@|idle_a"},
        {"Finger Gun","anim@mp_player_intincar_fingergun_low@rds@|idle_a"},
        {"Rage","amb@world_human_rage@base|base"},
        {"Wave","amb@world_human_waving_pose@male@base|base"},
    };
    inline const Feat A_Emotes[] = {
        {"Point","gestures@male@generic|point"},{"Damnit","gestures@male@generic|damnit"},
        {"Head Shake","gestures@male@generic|head_shake"},{"Shrug","gestures@male@generic|shrug"},
        {"Nod","gestures@male@generic|head_nod"},
    };
    inline const Feat ANIMS[] = {
        {"Slap","melee@unarmed@streamed_variations|plyr_takedown_front_slap|11816|0.0|0.8|0.2|0.5|0.5|180.0"},
        {"Jerk Off","mp_player_int_upperwank|mp_player_int_wank_01|11816|0.0|0.8|0.4|0.5|0.5|180.0"},
        {"Fuck Him","rcmpaparazzo_2|shag_loop_a|11816|0.0|-0.5|0.0|0.5|0.5|0.0"},
        {"Rape Him","rcmpaparazzo_2|shag_loop_a|11816|0.0|0.3|0.2|0.0|0.0|180.0"},
        {"Suck My Dick","misscarsteal2pimpsex|shagloop_pimp|11816|0.0|0.3|0.8|0.0|0.0|180.0"},
        {"Suck 2","misscarsteal2peeing|peeing_outro|0|0.0|0.35|0.80|0.0|0.0|180.0"},
        {"Piss On Him","missbigscore1switch_trevor_piss|piss_loop|11816|0.0|0.3|0.8|0.0|0.0|180.0"},
        {"Shit On Him","missfbi3ig_0|shit_loop_trev|11816|0.0|0.0|1.5|0.5|0.5|180.0"},
        {"Kick Head","melee@unarmed@streamed_core|kick_close_a|11816|0.0|0.8|1.0|0.5|0.5|180.0"},
        {"Blame Carry","nm|firemans_carry|0|0.27|0.15|0.63|0.5|0.5|180.0"},
        {"Blame Cuff & Drag","mp_arresting|idle|4103|0.0|0.54|0.0|0.0|0.0|0.0"},
        {"Drag","mp_arresting|idle|4103|0.0|0.54|0.0|0.0|0.0|0.0"},
    };

    inline const Feat ATTACH_OBJ[] = {
        {"Trash Bin","prop_bin_08a"},{"Toilet","prop_hand_toilet"},{"Dildo","v_res_d_dildo_f"},
        {"Barrier","prop_mp_barrier_02b"},{"Bench","prop_bench_01"},{"Chair","prop_chair_01a"},
        {"Container","prop_container_ld_d"},{"Crate","prop_crate_01a"},{"Dumpster","prop_dumpster_01a"},
        {"Hydrant","prop_fire_hydrant_1"},{"Traffic Cone","prop_roadcone02a"},{"Wheelchair","prop_wheelchair_01"},
    };

    inline const char* AttachObject = R"LUA(
local ped = GetPlayerPed(@ID@)
local h = GetHashKey("@STR@") RequestModel(h)
local t = 0 while not HasModelLoaded(h) and t < 100 do Wait(10) t = t + 1 end
if not HasModelLoaded(h) then return end
local c = GetEntityCoords(ped)
local o = CreateObject(h,c.x,c.y,c.z,true,false,false)
if DoesEntityExist(o) then
  SetEntityAsMissionEntity(o,true,true)
  AttachEntityToEntity(o,ped,GetPedBoneIndex(ped,31086),0.0,0.0,0.0,0.0,0.0,0.0,true,true,false,true,1,true)
end
SetModelAsNoLongerNeeded(h)
)LUA";

    /* ================= SERVER ================= */
    inline const char* AutoLootOn = R"LUA(
CreateThread(function()
  while autoLootOn do
    Wait(400)
    local pc = GetEntityCoords(PlayerPedId())
    for _,pid in ipairs(GetActivePlayers()) do
      if pid ~= PlayerId() then
        local t = GetPlayerPed(pid)
        if DoesEntityExist(t) and IsPedDeadOrDying(t,true) and #(pc - GetEntityCoords(t)) < 800.0 then
          local st = GetGameTimer()
          while GetGameTimer() - st < 1500 do
            SetEntityCoordsNoOffset(t, pc.x, pc.y, pc.z + 1.5) Wait(0)
          end
          for i = 1, 6 do ExecuteCommand("lootplayer") ExecuteCommand("loot") Wait(20) end
          Wait(1500)
        end
      end
    end
  end
end)
)LUA";

    inline const char* KillAllOn = R"LUA(
CreateThread(function()
  while killAllOn do
    Wait(120)
    local ped = PlayerPedId() local w = GetSelectedPedWeapon(ped)
    if w ~= 0 then
      local d = GetWeaponDamage(w)
      for _,pid in ipairs(GetActivePlayers()) do
        if pid ~= PlayerId() then
          local t = GetPlayerPed(pid)
          if DoesEntityExist(t) and not IsEntityDead(t) then
            local b = GetWorldPositionOfEntityBone(t, GetPedBoneIndex(t,31086))
            ShootSingleBulletBetweenCoords(b.x,b.y,b.z,b.x,b.y,b.z-0.1,d,true,w,ped,true,false,100.0)
          end
        end
      end
    end
  end
end)
)LUA";

    inline const char* TazeAllOn = R"LUA(
CreateThread(function()
  while tazeAllOn do
    SetCurrentPedWeapon(PlayerPedId(), GetHashKey("WEAPON_STUNGUN"), true)
    Wait(120)
    local w = GetHashKey("WEAPON_STUNGUN") local d = GetWeaponDamage(w)
    for _,pid in ipairs(GetActivePlayers()) do
      if pid ~= PlayerId() then
        local t = GetPlayerPed(pid)
        if DoesEntityExist(t) and not IsEntityDead(t) then
          local b = GetWorldPositionOfEntityBone(t, GetPedBoneIndex(t,31086))
          ShootSingleBulletBetweenCoords(b.x,b.y,b.z,b.x,b.y,b.z-0.1,d,true,w,PlayerPedId(),true,false,100.0)
        end
      end
    end
  end
end)
)LUA";

    inline const char* VoiceProxOn = R"LUA(
CreateThread(function()
  while voiceProxOn do
    MumbleSetTalkerProximity(900000.0) NetworkSetTalkerProximity(900000.0)
    NetworkSetVoiceActive(true) Wait(1500)
  end
  MumbleSetTalkerProximity(3.0) NetworkSetTalkerProximity(3.0)
end)
)LUA";

    inline const char* CrasherOn = R"LUA(
CreateThread(function()
  while crashOn do
    Wait(1200)
    for _,v in ipairs(GetGamePool("CVehicle")) do
      local drv = GetPedInVehicleSeat(v,-1)
      if drv ~= 0 and drv ~= PlayerPedId() then
        SetNetworkIdCanMigrate(NetworkGetNetworkIdFromEntity(v),true)
        for a = 10, 29 do TaskVehicleTempAction(drv,v,a,5000) end
      end
    end
  end
end)
)LUA";

    inline const char* ExplodeNearby = R"LUA(
for _,pid in ipairs(GetActivePlayers()) do
  if pid ~= PlayerId() then
    local p = GetPlayerPed(pid)
    if DoesEntityExist(p) and not IsPedDeadOrDying(p,true) then
      local c = GetEntityCoords(p)
      AddExplosion(c.x,c.y,c.z,2,1.0,true,false,1.0)
    end
  end
end
)LUA";

    inline const char* SilentAllOn = R"LUA(
CreateThread(function()
  local w = GetHashKey("WEAPON_REMOTESNIPER") local dmg = GetWeaponDamage(w)
  local pp = PlayerPedId() local pc = GetEntityCoords(pp) local m = GetEntityModel(pp)
  RequestModel(m) while not HasModelLoaded(m) do Wait(0) end
  local shooter = CreatePed(4,m,pc.x,pc.y,pc.z,0.0,true,true)
  SetEntityVisible(shooter,false,false) SetEntityInvincible(shooter,true) FreezeEntityPosition(shooter,true)
  while silentAllOn do
    local me = GetEntityCoords(PlayerPedId())
    for _,pid in ipairs(GetActivePlayers()) do
      if pid ~= PlayerId() and silentAllOn then
        local t = GetPlayerPed(pid)
        if DoesEntityExist(t) and not IsPedDeadOrDying(t,true) and #(me - GetEntityCoords(t)) <= 300.0 then
          local hc = GetPedBoneCoords(t,31086,0.0,0.0,0.0)
          for i = 1, 10 do
            if not silentAllOn then break end
            for _,dir in ipairs({vector3(1,0,0),vector3(-1,0,0),vector3(0,1,0),vector3(0,-1,0)}) do
              local mc = hc + dir*1.0
              ShootSingleBulletBetweenCoordsIgnoreEntity(mc.x,mc.y,mc.z,hc.x,hc.y,hc.z,dmg,true,w,
                shooter,true,false,1000.0,t,true,false,true)
            end
            Wait(50)
          end
        end
      end
    end
    Wait(100)
  end
  if DoesEntityExist(shooter) then DeletePed(shooter) end
  SetModelAsNoLongerNeeded(m)
end)
)LUA";

    inline const char* PullAdminsOn = R"LUA(
local ped = PlayerPedId() local oc = GetEntityCoords(ped)
SetEntityCoords(ped,934.52,-1173.04,48.97,false,false,false,true)
local ev = GetResourceState("Melix_Admin") == "started" and "vRP:Melix_Admin:tunnel_res" or "vRP:Danger_Admins:tunnel_res"
CreateThread(function()
  while pullAdminsOn do
    for i = 0, 14 do TriggerServerEvent(ev,i,{930.80,-1043.09,66.20}) Wait(1) end
    Wait(500)
  end
  SetEntityCoordsNoOffset(ped,oc.x,oc.y,oc.z,false,false,false,true)
end)
)LUA";

    inline const char* TriggerRaw = R"LUA(
TriggerServerEvent("@STR@")
sendNotification("triggered")
)LUA";

    inline const Feat T_Events[] = {
        {"Revive","hospital:client:Revive"},
        {"Open Inventory","inventory:server:OpenInventory"},
        {"Rob Player","police:server:RobPlayer"},
        {"Handcuff","police:server:Handcuff"},
        {"Drag Player","police:server:DragPlayer"},
        {"Car Lock","vehicle:server:ToggleLock"},
        {"Fuel Refill","fuel:server:Refill"},
        {"Garage Store","garage:server:StoreVehicle"},
        {"Job Clock In","jobs:server:ClockIn"},
        {"Wipe Stash","inventory:server:WipeStash"},
        {"Sell All","shops:server:SellAll"},
        {"Give Keys","vehiclekeys:server:GiveKeys"},
        {"Set Bucket","server:setBucket"},
    };

    /* ================= WEAPONS ================= */
    inline const char* GiveWeapon = R"LUA(
GiveWeaponToPed(PlayerPedId(), GetHashKey("@STR@"), 250, false, true)
)LUA";
    inline const char* Loadout = R"LUA(
for _,w in ipairs({'WEAPON_APPISTOL','WEAPON_PISTOL','WEAPON_PUMPSHOTGUN','WEAPON_MICROSMG','WEAPON_SMG','WEAPON_ASSAULTRIFLE'}) do
  GiveWeaponToPed(PlayerPedId(), GetHashKey(w), 250, false, true)
end
)LUA";
    inline const char* RemoveWeapons = R"LUA( RemoveAllPedWeapons(PlayerPedId(), true) )LUA";

    inline const char* InfiniteClipOn = R"LUA( SetPedInfiniteAmmoClip(PlayerPedId(), true) )LUA";
    inline const char* InfiniteClipOff = R"LUA( SetPedInfiniteAmmoClip(PlayerPedId(), false) )LUA";

    inline const char* MaxWeapon = R"LUA(
local w = GetSelectedPedWeapon(PlayerPedId())
local c = {0x65EA7EBB,0x837445AA,0xA73D4664,0xC304849A,0xE608B35E,0xED265A1C,0xD67B4F2D,
0x249A17D5,0x7B0033B3,0x359B7AAE,0x7BC4CDDC,0x9D2FBF29,0xA0D89C42}
for _,x in ipairs(c) do GiveWeaponComponentToPed(PlayerPedId(), w, x) end
)LUA";

    inline const char* RapidOn = R"LUA(
CreateThread(function()
  while rapidOn do
    Wait(0)
    local ped = PlayerPedId() local w = GetSelectedPedWeapon(ped)
    if w ~= GetHashKey("WEAPON_UNARMED") then
      DisablePlayerFiring(ped, true)
      if IsDisabledControlPressed(0,24) then
        local cf = GetGameplayCamCoord() local r = GetGameplayCamRot(2)
        local d = vector3(-math.sin(math.rad(r.z))*math.cos(math.rad(r.x)),
                          math.cos(math.rad(r.z))*math.cos(math.rad(r.x)), math.sin(math.rad(r.x)))
        local tp = cf + d * 400.0
        ShootSingleBulletBetweenCoords(cf.x,cf.y,cf.z,tp.x,tp.y,tp.z,GetWeaponDamage(w),true,w,ped,true,false,-1.0)
      end
    end
  end
end)
)LUA";

    inline const char* NoRecoilOn = R"LUA(
CreateThread(function()
  while noRecoilOn do
    Wait(0) local w = GetSelectedPedWeapon(PlayerPedId())
    if w ~= GetHashKey("WEAPON_UNARMED") then SetWeaponRecoilShakeAmplitude(w,0.0) end
  end
  local w = GetSelectedPedWeapon(PlayerPedId())
  if w ~= 0 then SetWeaponRecoilShakeAmplitude(w,1.0) end
end)
)LUA";

    inline const char* NoSpreadOn = R"LUA(
CreateThread(function()
  while noSpreadOn do
    Wait(0) local w = GetSelectedPedWeapon(PlayerPedId())
    if w ~= GetHashKey("WEAPON_UNARMED") then SetWeaponAccuracySpread(w,0.0) end
  end
  local w = GetSelectedPedWeapon(PlayerPedId())
  if w ~= 0 then SetWeaponAccuracySpread(w,1.0) end
end)
)LUA";

    inline const char* OneShotOn = R"LUA(
CreateThread(function()
  while oneShotOn do
    Wait(0)
    if GetSelectedPedWeapon(PlayerPedId()) ~= GetHashKey("WEAPON_UNARMED") then
      SetPlayerWeaponDamageModifier(PlayerId(), 999.0)
    end
  end
  SetPlayerWeaponDamageModifier(PlayerId(), 1.0)
end)
)LUA";

    inline const Feat W_Melee[] = {
        {"Crowbar","WEAPON_CROWBAR"},{"Bat","WEAPON_BAT"},{"Knife","WEAPON_KNIFE"},{"Machete","WEAPON_MACHETE"},
        {"Nightstick","WEAPON_NIGHTSTICK"},{"Hatchet","WEAPON_HATCHET"},{"Golf Club","WEAPON_GOLFCLUB"},
        {"Hammer","WEAPON_HAMMER"},{"Wrench","WEAPON_WRENCH"},{"Bottle","WEAPON_BOTTLE"},
    };
    inline const Feat W_Handguns[] = {
        {"Pistol","WEAPON_PISTOL"},{"Combat Pistol","WEAPON_COMBATPISTOL"},{"AP Pistol","WEAPON_APPISTOL"},
        {"Pistol .50","WEAPON_PISTOL50"},{"Heavy Pistol","WEAPON_HEAVYPISTOL"},{"SNS Pistol","WEAPON_SNSPISTOL"},
        {"Vintage Pistol","WEAPON_VINTAGEPISTOL"},{"Revolver","WEAPON_REVOLVER"},
        {"Ceramic Pistol","WEAPON_CERAMICPISTOL"},{"Navy Revolver","WEAPON_NAVYREVOLVER"},
    };
    inline const Feat W_SMG[] = {
        {"Micro SMG","WEAPON_MICROSMG"},{"SMG","WEAPON_SMG"},{"Assault SMG","WEAPON_ASSAULTSMG"},
        {"Combat PDW","WEAPON_COMBATPDW"},{"Machine Pistol","WEAPON_MACHINEPISTOL"},{"Mini SMG","WEAPON_MINISMG"},
    };
    inline const Feat W_Rifles[] = {
        {"Assault Rifle","WEAPON_ASSAULTRIFLE"},{"Carbine Rifle","WEAPON_CARBINERIFLE"},
        {"Advanced Rifle","WEAPON_ADVANCEDRIFLE"},{"Special Carbine","WEAPON_SPECIALCARBINE"},
        {"Bullpup Rifle","WEAPON_BULLPUPRIFLE"},{"Compact Rifle","WEAPON_COMPACTRIFLE"},
        {"Military Rifle","WEAPON_MILITARYRIFLE"},{"Heavy Rifle","WEAPON_HEAVYRIFLE"},
    };
    inline const Feat W_Shotguns[] = {
        {"Pump Shotgun","WEAPON_PUMPSHOTGUN"},{"Sawed-Off","WEAPON_SAWNOFFSHOTGUN"},
        {"Assault Shotgun","WEAPON_ASSAULTSHOTGUN"},{"Bullpup Shotgun","WEAPON_BULLPUPSHOTGUN"},
        {"Heavy Shotgun","WEAPON_HEAVYSHOTGUN"},{"Combat Shotgun","WEAPON_COMBATSHOTGUN"},
    };
    inline const Feat W_Heavy[] = {
        {"MG","WEAPON_MG"},{"Combat MG","WEAPON_COMBATMG"},{"Minigun","WEAPON_MINIGUN"},
        {"Grenade Launcher","WEAPON_GRENADELAUNCHER"},{"RPG","WEAPON_RPG"},
        {"Firework","WEAPON_FIREWORK"},{"Railgun","WEAPON_RAILGUN"},
    };
    inline const Feat W_Snipers[] = {
        {"Sniper Rifle","WEAPON_SNIPERRIFLE"},{"Heavy Sniper","WEAPON_HEAVYSNIPER"},
        {"Marksman Rifle","WEAPON_MARKSMANRIFLE"},{"Precision Rifle","WEAPON_PRECISIONRIFLE"},
    };
    inline const Feat W_Throwable[] = {
        {"Grenade","WEAPON_GRENADE"},{"Sticky Bomb","WEAPON_STICKYBOMB"},{"Molotov","WEAPON_MOLOTOV"},
        {"Smoke","WEAPON_SMOKEGRENADE"},{"BZ Gas","WEAPON_BZGAS"},{"Flare","WEAPON_FLARE"},
    };

    /* ================= VEHICLE ================= */
    inline const char* SpawnVehicle = R"LUA(
local h = GetHashKey("@STR@") RequestModel(h)
local t = 0 while not HasModelLoaded(h) and t < 200 do Wait(10) t = t + 1 end
if HasModelLoaded(h) then
  local p = GetEntityCoords(PlayerPedId())
  local v = CreateVehicle(h, p.x, p.y, p.z, GetEntityHeading(PlayerPedId()), true, true)
  SetEntityAsMissionEntity(v,true,true) TaskWarpPedIntoVehicle(PlayerPedId(),v,-1)
  SetVehicleEngineOn(v,true,true,false) SetModelAsNoLongerNeeded(h)
  sendNotification("Spawned")
end
)LUA";

    inline const char* Repair = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  local v = GetVehiclePedIsUsing(PlayerPedId(),false)
  SetVehicleFixed(v) SetVehicleDeformationFixed(v) SetVehicleUndriveable(v,false)
  SetVehicleEngineOn(v,true,true,false)
end
)LUA";
    inline const char* Clean = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  local v = GetVehiclePedIsUsing(PlayerPedId(),false)
  SetVehicleDirtLevel(v,0.0) WashDecalsFromVehicle(v,1.0)
end
)LUA";
    inline const char* VehGodOn = R"LUA(
CreateThread(function()
  while _aryaVGod do
    Wait(100)
    if IsPedInAnyVehicle(PlayerPedId(),false) then
      local v = GetVehiclePedIsUsing(PlayerPedId(),false)
      SetEntityInvincible(v,true) SetVehicleCanBeVisiblyDamaged(v,false)
    end
  end
end)
)LUA";
    inline const char* VehFuelOn = R"LUA(
CreateThread(function()
  while _aryaFuel do
    Wait(200)
    if IsPedInAnyVehicle(PlayerPedId(),false) then
      SetVehicleFuelLevel(GetVehiclePedIsUsing(PlayerPedId(),false), 100.0)
    end
  end
end)
)LUA";
    inline const char* VehPlate = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  SetVehicleNumberPlateText(GetVehiclePedIsUsing(PlayerPedId(),false), "@STR@")
end
)LUA";
    inline const char* VehInvisOn = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  SetEntityVisible(GetVehiclePedIsUsing(PlayerPedId(),false), false, false)
end
)LUA";
    inline const char* VehInvisOff = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  SetEntityVisible(GetVehiclePedIsUsing(PlayerPedId(),false), true, true)
end
)LUA";
    inline const char* VehFlip = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  local v = GetVehiclePedIsUsing(PlayerPedId(),false)
  local h = GetEntityHeading(v) local p = GetEntityCoords(v)
  SetEntityCoords(v,p.x,p.y,p.z+1.0,false,false,false,true)
  SetEntityRotation(v,0.0,0.0,h,2,true) SetVehicleOnGroundProperly(v)
end
)LUA";
    inline const char* NoFallOn = R"LUA(
CreateThread(function()
  while noFallOn do
    Wait(0)
    SetPedCanBeKnockedOffVehicle(PlayerPedId(),false)
    SetPedStayInVehicleWhenJacked(PlayerPedId(),true)
  end
  SetPedCanBeKnockedOffVehicle(PlayerPedId(),true)
  SetPedStayInVehicleWhenJacked(PlayerPedId(),false)
end)
)LUA";
    inline const char* InstantBrakesOn = R"LUA(
CreateThread(function()
  while brakesOn do
    Wait(0)
    if IsPedInAnyVehicle(PlayerPedId(),false) and (IsControlJustPressed(0,8) or IsControlJustPressed(0,22)) then
      local v = GetVehiclePedIsUsing(PlayerPedId(),false)
      if v ~= 0 then local c = GetEntityCoords(v) SetEntityCoordsNoOffset(v,c.x,c.y,c.z,true,true,true) end
    end
  end
end)
)LUA";
    inline const char* BunnyhopOn = R"LUA(
CreateThread(function()
  while bunnyOn do
    Wait(0)
    if IsPedInAnyVehicle(PlayerPedId(),false) and IsControlJustPressed(0,22) then
      local v = GetVehiclePedIsUsing(PlayerPedId(),false)
      if v ~= 0 then
        local vel = GetEntityVelocity(v)
        SetEntityVelocity(v,vel.x,vel.y,vel.z+2.5)
      end
    end
  end
end)
)LUA";
    inline const char* AutoFixOn = R"LUA(
CreateThread(function()
  while autoFixOn do
    Wait(1000)
    if IsPedInAnyVehicle(PlayerPedId(),false) then
      local v = GetVehiclePedIsUsing(PlayerPedId(),false)
      if v ~= 0 then
        SetVehicleFixed(v) SetVehicleDeformationFixed(v) SetVehicleUndriveable(v,false)
        SetVehicleEngineOn(v,true,true,false)
      end
    end
  end
end)
)LUA";
    inline const Feat V_COLORS[] = {
        {"Black","0"},{"Carbon Black","147"},{"Graphite","1"},{"Silver","4"},{"Rolled Steel","6"},
        {"Red","27"},{"Formula Red","29"},{"Lava Red","150"},{"Hot Pink","135"},{"Orange","38"},
        {"Gold","99"},{"Yellow","88"},{"Race Yellow","89"},{"Dark Green","49"},{"Bright Green","53"},
        {"Midnight Blue","141"},{"Dark Blue","62"},{"Blue","64"},{"Ultra Blue","71"},{"Light Blue","72"},
        {"Chocolate Brown","101"},{"Sandy Brown","107"},{"Midnight Purple","142"},{"Ice White","111"},
    };
    inline const char* VehColor = R"LUA(
if IsPedInAnyVehicle(PlayerPedId(),false) then
  local c = tonumber("@STR@") or 0
  SetVehicleColours(GetVehiclePedIsUsing(PlayerPedId(),false), c, c)
end
)LUA";

    inline const Feat V_Super[] = {
        {"Adder","adder"},{"Zentorno","zentorno"},{"T20","t20"},{"Osiris","osiris"},{"Entity XF","entityxf"},
        {"Turismo R","turismor"},{"Krieger","krieger"},{"Deveste","deveste"},{"Thrax","thrax"},{"Sultan RS","sultanrs"},
    };
    inline const Feat V_Sport[] = {
        {"Elegy RH8","elegy2"},{"Comet","comet2"},{"Banshee","banshee"},{"Kuruma","kuruma"},{"Sultan","sultan"},
        {"Jester","jester"},{"Massacro","massacro"},{"Feltzer","feltzer2"},{"Buffalo S","buffalo3"},{"Neon","neon"},
    };
    inline const Feat V_Sedan[] = {
        {"Asea","asea"},{"Primo","primo"},{"Fugitive","fugitive"},{"Stanier","stanier"},
        {"Washington","washington"},{"Schafter","schafter2"},{"Tailgater","tailgater"},
    };
    inline const Feat V_Muscle[] = {
        {"Dominator","dominator"},{"Gauntlet","gauntlet"},{"Sabre Turbo","sabregt"},
        {"Phoenix","phoenix"},{"Ruiner","ruiner"},{"Voodoo","voodoo"},{"Blade","blade"},
    };
    inline const Feat V_SUV[] = {
        {"Baller","baller"},{"Granger","granger"},{"Huntley S","huntley"},
        {"Landstalker","landstalker"},{"Cavalcade","cavalcade"},{"Rocoto","rocoto"},
    };
    inline const Feat V_Van[] = { {"Burrito","burrito"},{"Speedo","speedo"},{"Rumpo","rumpo"},{"Youga","youga"} };
    inline const Feat V_Motorcycle[] = {
        {"Bati 801","bati"},{"Akuma","akuma"},{"Hakuchou","hakuchou"},
        {"Bagger","bagger"},{"Daemon","daemon"},{"Sanchez","sanchez"},{"Double T","double"},
    };
    inline const Feat V_Helicopter[] = {
        {"Buzzard","buzzard2"},{"Maverick","maverick"},{"Frogger","frogger"},
        {"Savage","savage"},{"Hunter","hunter"},{"SuperVolito","supervolito"},
    };
    inline const Feat V_Plane[] = {
        {"Luxor","luxor"},{"Shamal","shamal"},{"Mallard","stunt"},{"Duster","duster"},{"Velum","velum"},{"Lazer","lazer"},
    };
    inline const Feat V_Boat[] = { {"Dinghy","dinghy"},{"Jetmax","jetmax"},{"Marquis","marquis"},{"Squalo","squalo"},{"Toro","toro"} };
    inline const Feat V_Military[] = {
        {"Rhino","rhino"},{"Insurgent","insurgent"},{"Insurgent Pick-Up","insurgent2"},
        {"Technical","technical"},{"Barrage","barrage"},{"APC","apc"},
    };
    inline const Feat V_Industrial[] = {
        {"Dump","dump"},{"Cutter","cutter"},{"Bulldozer","bulldozer"},{"Dozer","dozer"},{"Flatbed","flatbed"},{"Mixer","mixer"},
    };

    inline const char* SelfTest = R"LUA(
_aryaOut = 'test: '..tostring(type(PlayerPedId))..'/'..tostring(type(CreateThread))..'/'..tostring(type(SetEntityCoords))
)LUA";
}