local es9,w10,newWeapon,refused=0x362C337E,0x241C85A2,0xAB123456,0x5875B5DC
local hiddenWeapon=0xAB123457
local grips={
    [es9]={.1025,.0340,.0331,-1.1079,-2.3614,-2.3914},
    [w10]={.1083,.0494,.0292,-1.2665,-2.5267,-2.6092},
    [newWeapon]={.0913,.0308,.0225,-1.0027,-2.2386,-2.5089},
}
local now,update=0,nil
local owned,drawn=es9,es9
local bagInLeftHand,closeHands,badReference=true,false,false
local log,requests={},{}
local callbacks={}
local active=false

local function require(name)
    assert(name=="weapon_helpers")
    return {list=function() return {hiddenWeapon,newWeapon} end}
end

local function modelPoint(x,y,z)
    local t=assert(grips[drawn])
    local rx,ry,rz=t[4],t[5],t[6]
    y=-y
    x,z=x*math.cos(ry)+z*math.sin(ry),z*math.cos(ry)-x*math.sin(ry)
    y,z=y*math.cos(rx)-z*math.sin(rx),y*math.sin(rx)+z*math.cos(rx)
    x,y=x*math.cos(rz)-y*math.sin(rz),x*math.sin(rz)+y*math.cos(rz)
    return t[1]+x+(if badReference then .04 else 0),t[2]+y,-t[3]-z
end

local vise={
    log=function(message) table.insert(log,message) end,
    time={clock=function() return now end},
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
            if name=="PLAYER::PLAYER_PED_ID" then return "player" end
            if name=="PED::IS_PED_DEAD_OR_DYING" or name=="CAMERA::IS_SCREEN_FADED_OUT"
               or name=="PED::IS_PED_IN_ANY_VEHICLE" then return false end
            if name=="WEAPON::IS_WEAPON_VALID" then return grips[a]~=nil or a==refused or a==hiddenWeapon end
            if name=="WEAPON::_IS_WEAPON_A_SHORTARM" then return true end
            if name=="ENTITY::DOES_ENTITY_EXIST" then return a=="bag" or a=="weapon" end
            if name=="ENTITY::IS_ENTITY_VISIBLE" then return a=="weapon" and drawn~=hiddenWeapon end
            if name=="ENTITY::GET_ENTITY_SPEED" then return 0 end
            if name=="PED::_IS_PED_AIMING" or name=="PED::IS_PED_RELOADING" then return false end
            if name=="ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND" then
                assert(a=="player")
                return if bagInLeftHand then "bag" else nil
            end
            if name=="ENTITY::GET_CARRIABLE_ENTITY_STATE" then assert(a=="bag") return 5 end
            if name=="VISE::_GIVE_ITEM_TO_PED" then
                assert(a=="player" and bagInLeftHand and c==1 and d==2)
                table.insert(requests,b)
                if b==refused then return 0 end
                owned=b
                return 1
            end
            if name=="WEAPON::HAS_PED_GOT_WEAPON" then return a=="player" and b==owned end
            if name=="WEAPON::SET_CURRENT_PED_WEAPON" then
                assert(a=="player" and b==owned)
                drawn=b
                return
            end
            if name=="WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX" then
                assert(a=="player" and b==0)
                return if drawn then "weapon" else nil
            end
            if name=="WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT" then return drawn end
            if name=="PED::GET_PED_BONE_COORDS" then
                assert(a=="player")
                if b==0xA49BBD43-4294967296 then return if closeHands then -.10 else -.35,0,0 end
                return c,d,e
            end
            if name=="ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS" then
                assert(a=="weapon")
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
    for _=1,220 do now+=.1 update(.1) end
    assert(not active)
    return table.concat(log,"\n")
end

local result=runSession()
assert(#requests==4 and requests[1]==w10, "An already owned reference weapon must not be granted again")
assert(string.find(result,"[0xAB123456]={0.0913,0.0308,0.0225,-1.0027,-2.2386,-2.5089}",1,true))
assert(string.find(result,"Skipped 5875B5DC",1,true))
assert(string.find(result,"Skipped AB123457. The weapon entity stayed invisible.",1,true))
assert(string.find(result,"Finished with 3/5 player one-hand captures.",1,true))
table.clear(log)
table.clear(requests)
badReference=true
result=runSession()
assert(#requests==5 and requests[1]==es9)
assert(string.find(result,"One-hand grip differs from the existing reference.",1,true))
assert(string.find(result,"Measured player one-hand [0xAB123456]",1,true))
assert(string.find(result,"Finished with 3/5 player one-hand captures.",1,true))
table.clear(log)
table.clear(requests)
badReference,closeHands=false,true
result=runSession()
assert(string.find(result,"wrists 10.0 cm apart (close)",1,true))
assert(string.find(result,"Finished with 0/5 player one-hand captures.",1,true))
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
print("Grip calibrator mock OK: player one-hand state, owned weapons, capture and cancellation")
