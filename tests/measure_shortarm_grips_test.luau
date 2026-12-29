-- Double Trouble
-- Copyright (c) 2026 1Matzh. All rights reserved.
-- Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
-- See LICENSE in the repository or the release package for the full terms.

local es9,w10,newWeapon,refused=0x362C337E,0x241C85A2,0xAB123456,0x5875B5DC
local hiddenWeapon=0xAB123457
local variantFirst,variantSecond=0xAB123458,0xAB123459
local commonMod,firstMod,secondMod=0x100,0x200,0x300
local installedMods={}
local blockedAdds=0
local grips={
    [es9]={.1025,.0340,.0331,-1.1079,-2.3614,-2.3914},
    [w10]={.1083,.0494,.0292,-1.2665,-2.5267,-2.6092},
    [newWeapon]={.0913,.0308,.0225,-1.0027,-2.2386,-2.5089},
}
local now,update=0,nil
local owned,drawn=es9,es9
local ownedSerial,drawnSerial=1,1
local serial=1
local retireAt=nil
local bagInLeftHand,closeHands,badReference=true,false,false
local log,requests,retirements={},{},{}
local callbacks={}
local active=false
local f3Pressed=false

local function require(name)
    if name=="weapon_helpers" then return {list=function() return {hiddenWeapon,newWeapon,newWeapon} end} end
    assert(name=="shortarm_variants")
    return {[newWeapon]={
        slots={{firstMod,secondMod},{variantFirst,variantSecond}},
        variants={
            {id=variantFirst,mods={commonMod,firstMod}},
            {id=variantSecond,mods={commonMod,secondMod}},
        },
    }}
end

local function modelPoint(x,y,z)
    local t=assert(grips[drawn])
    local rx,ry,rz=t[4],t[5],t[6]
    y=-y
    x,z=x*math.cos(ry)+z*math.sin(ry),z*math.cos(ry)-x*math.sin(ry)
    y,z=y*math.cos(rx)-z*math.sin(rx),y*math.sin(rx)+z*math.cos(rx)
    x,y=x*math.cos(rz)-y*math.sin(rz),x*math.sin(rz)+y*math.cos(rz)
    local shift=(if installedMods[firstMod] then .01 else 0)+(if installedMods[secondMod] then .02 else 0)
    return t[1]+x+shift+(if badReference then .04 else 0),t[2]+y,-t[3]-z
end

local function entity()
    return if drawn then "weapon:"..drawnSerial else nil
end

local function holsteredEntity()
    return if owned and (not drawn or ownedSerial~=drawnSerial) then "weapon:"..ownedSerial else nil
end

local function guid(instance)
    return string.format("%016x",instance)
end

local function drawOwned()
    drawn,drawnSerial=owned,ownedSerial
    table.clear(installedMods)
end

local vise={
    log=function(message) table.insert(log,message) end,
    time={clock=function() return now end},
    input={just_pressed=function(key) return key=="F3" and f3Pressed end},
    events={
        on=function(name,callback) callbacks[name]=callback end,
        emit=function(name,value)
            assert(name=="double_trouble:calibration:status")
            active=value
        end,
    },
    on_tick=function(fn) update=fn end,
    native={
        available=function() return true end,
        handle_valid=function(h) return h~=nil end,
        call=function(name,_,a,b,c,d,e)
            if retireAt and now>=retireAt then
                retireAt=nil
                if drawnSerial==ownedSerial then drawn=nil end
                owned=nil
            end
            if name=="PLAYER::PLAYER_PED_ID" then return "player" end
            if name=="PED::IS_PED_DEAD_OR_DYING" or name=="CAMERA::IS_SCREEN_FADED_OUT"
               or name=="PED::IS_PED_IN_ANY_VEHICLE" then return false end
            if name=="WEAPON::IS_WEAPON_VALID" then return grips[a]~=nil or a==refused or a==hiddenWeapon end
            if name=="WEAPON::_IS_WEAPON_A_SHORTARM" then return true end
            if name=="ENTITY::DOES_ENTITY_EXIST" then return a=="bag" or a==entity() or a==holsteredEntity() end
            if name=="ENTITY::IS_ENTITY_VISIBLE" then return a==entity() and drawn~=hiddenWeapon end
            if name=="ENTITY::GET_ENTITY_SPEED" then return 0 end
            if name=="PED::_IS_PED_AIMING" or name=="PED::IS_PED_RELOADING" then return false end
            if name=="ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND" then
                assert(a=="player")
                return if bagInLeftHand then "bag" else nil
            end
            if name=="ENTITY::GET_CARRIABLE_ENTITY_STATE" then assert(a=="bag") return 5 end
            if name=="VISE::_GIVE_ITEM_TO_PED" then
                assert(a=="player" and bagInLeftHand and c==1 and d==2)
                assert(not retireAt,"A replacement must wait for retirement to complete")
                table.insert(requests,b)
                if b==refused then return 0 end
                serial+=1
                owned,ownedSerial=b,serial
                return 1
            end
            if name=="WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT" then
                local instance=if c==0 and drawn then drawnSerial elseif c==2 and owned then ownedSerial else nil
                if not instance then return false end
                buffer.writestring(b,0,guid(instance))
                return true
            end
            if name=="WEAPON::_REMOVE_WEAPON_FROM_PED_BY_GUID" then
                assert(owned==newWeapon and a=="player" and buffer.tostring(b)==guid(ownedSerial))
                table.insert(retirements,ownedSerial)
                retireAt=now+.35
                return 0
            end
            if name=="WEAPON::HAS_PED_GOT_WEAPON" then return a=="player" and b==owned end
            if name=="WEAPON::SET_CURRENT_PED_WEAPON" then
                assert(a=="player" and b==owned)
                drawOwned()
                return
            end
            if name=="WEAPON::SET_CURRENT_PED_WEAPON_BY_GUID" then
                assert(a=="player" and owned and buffer.tostring(b)==guid(ownedSerial))
                drawOwned()
                return
            end
            if name=="WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX" then
                assert(a=="player")
                if b==0 then return entity() end
                if b==2 then return holsteredEntity() end
                assert(b==3)
                return
            end
            if name=="WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT" then
                if a==entity() then return drawn end
                assert(a==holsteredEntity())
                return owned
            end
            if name=="ENTITY::GET_ENTITY_MODEL" then return 123456 end
            if name=="WEAPON::_IS_WEAPON_MOD_ON_WEAPON_OBJECT" then
                assert(a==entity())
                return installedMods[b]==true
            end
            if name=="WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS" or name=="WEAPON::_REMOVE_WEAPON_OBJECT_COMPONENTS" then
                assert(a==entity() and drawn==newWeapon and drawnSerial==ownedSerial and buffer.readu32(b,16)==4)
                local adding=name=="WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS"
                for i=1,buffer.readu32(b,8) do
                    local mod=buffer.readu32(b,40+4*(i-1))
                    if adding and mod==variantFirst then
                        installedMods[commonMod],installedMods[firstMod]=true,true
                    elseif adding and mod==variantSecond then
                        -- This recipe only resolves when applied as separate components.
                        continue
                    elseif adding and mod==secondMod and installedMods[firstMod] then
                        blockedAdds+=1
                        continue
                    end
                    installedMods[mod]=adding
                end
                return true
            end
            if name=="PED::GET_PED_BONE_COORDS" then
                assert(a=="player")
                if b==0xA49BBD43-4294967296 then return if closeHands then -.10 else -.35,0,0 end
                return c,d,e
            end
            if name=="ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS" then
                assert(a==entity())
                return modelPoint(b,c,d)
            end
            error("Unexpected native: "..name)
        end,
    },
}

-- SCRIPT --

local function runSession()
    callbacks["double_trouble:calibration:toggle"]()
    update(.1)
    assert(active)
    for _=1,320 do now+=.1 update(.1) end
    assert(not active)
    return table.concat(log,"\n")
end

local result=runSession()
assert(#requests==6 and requests[1]==w10, "An already owned reference weapon must not be granted again")
assert(requests[5]==newWeapon and requests[6]==newWeapon,"Each variant must request its own base weapon")
assert(#retirements==1 and retirements[1]~=drawnSerial,"Retire only the earlier temporary copy")
assert(string.find(result,"Queued 7 configurations (5 shortarms, 2 unique variants)",1,true))
assert(string.find(result,"Found a new weapon in slot 2 for AB123456 variant AB123458.",1,true))
assert(string.find(result,"Confirmed a new weapon instance for AB123456 variant AB123459.",1,true))
assert(string.find(result,"[0xAB123456]={0.0913,0.0308,0.0225,-1.0027,-2.2386,-2.5089}",1,true))
assert(string.find(result,"[0xAB123456][0xAB123458]={0.1013,0.0308,0.0225",1,true))
assert(string.find(result,"[0xAB123456][0xAB123459]={0.1113,0.0308,0.0225",1,true))
assert(installedMods[secondMod] and not installedMods[firstMod], "A fresh variant must have its own components")
assert(blockedAdds==0, "Clear occupied slots before trying to apply the next variant")
assert(string.find(result,"Skipped 5875B5DC",1,true))
assert(string.find(result,"Skipped AB123457. The weapon entity stayed invisible.",1,true))
assert(string.find(result,"Finished with 5/7 player one-hand captures.",1,true))
table.clear(log)
table.clear(requests)
badReference=true
result=runSession()
assert(#requests==7 and requests[1]==es9)
assert(string.find(result,"One-hand grip differs from the existing reference.",1,true))
assert(string.find(result,"Measured player one-hand [0xAB123456]",1,true))
assert(string.find(result,"Finished with 5/7 player one-hand captures.",1,true))
table.clear(log)
table.clear(requests)
badReference,closeHands=false,true
result=runSession()
assert(string.find(result,"wrists 10.0 cm apart (close)",1,true))
assert(string.find(result,"Finished with 0/7 player one-hand captures.",1,true))
table.clear(requests)
bagInLeftHand=false
callbacks["double_trouble:calibration:toggle"]()
update(.1)
assert(not active and #requests==0, "Starting without the bag must leave inventory alone")
bagInLeftHand=true
callbacks["double_trouble:calibration:toggle"]()
update(.1)
assert(active)
local before=#requests
bagInLeftHand=false
now+=.2
update(.2)
assert(not active and #requests==before, "Losing the bag must stop further weapon requests")
bagInLeftHand=true
f3Pressed=true
update(.1)
assert(active, "F3 must start the standalone developer test")
f3Pressed=false
update(.1)
f3Pressed=true
update(.1)
assert(not active, "F3 must cancel the standalone developer test")
print("Grip calibrator mock OK: shortarm and unique variant captures, exact components and cancellation")
