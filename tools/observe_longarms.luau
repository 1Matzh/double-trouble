-- Double Trouble
-- Copyright (c) 2026 1Matzh. All rights reserved.
-- Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
-- See LICENSE in the repository or the release package for the full terms.

local call=vise.native.call
local guid,item=buffer.create(16),buffer.create(64)
local emptyGuid=string.rep("\0",16)
local slots={0,2,3,9,10}
local focus,wheelOpen=-1,false
local nextSample,nextPose,lastSlots,lastPose,lastCarry=0,0,nil,nil,nil
local shots=0
local lastWeapon,lastAction,actionEndedAt,lastPhase=0,nil,nil,nil

local function exists(entity)
    return entity~=nil and vise.native.handle_valid(entity)
        and call("ENTITY::DOES_ENTITY_EXIST","h->b",entity)
end

local function weaponAt(ped,point)
    return call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",ped,point)
end

local function weaponType(object)
    return if exists(object) then call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",object) else 0
end

local function describeSlot(ped,inventory,point)
    if not call("WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT","h,buf,i32,b->b",ped,guid,point,false) then
        return "-"
    end
    local instance=buffer.readstring(guid,0,16)
    if instance==emptyGuid then return "-" end
    local id=weaponType(weaponAt(ped,point))
    if call("INVENTORY::INVENTORY_GET_INVENTORY_ITEM","i32,buf,buf,b->b",inventory,guid,item,false)
        and buffer.readstring(item,0,16)==instance then
        return string.format("%08X/%08X",buffer.readu32(item,16),id)
    end
    return string.format("?/%08X",id)
end

local function boneTag(name)
    local tag=vise.joaat(name)
    return if tag>=0x80000000 then tag-0x100000000 else tag
end

local rightWrist=boneTag("skel_r_hand")
local leftWrist=boneTag("skel_l_hand")
local rightElbow=boneTag("skel_r_forearm")
local rightSocket=boneTag("wh_r_hand")

local function localBone(ped,bone)
    local x,y,z=call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",ped,bone,0,0,0)
    return string.format("%.3f,%.3f,%.3f",
        call("ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS","h,v3->v3",ped,x,y,z))
end

vise.events.on("double_trouble:wheel",function(open)
    wheelOpen=open==true
    focus=-1
    nextSample=0
end)

vise.events.on("double_trouble:wheel:state",function(state)
    focus=state
    nextSample=0
end)

vise.on_tick(function()
    if not vise.native.available() then return end
    local now=vise.time.clock()
    if now<nextSample then return end
    nextSample=now+.08
    local ped=call("PLAYER::PLAYER_PED_ID","->h")
    if not exists(ped) or call("PED::IS_PED_DEAD_OR_DYING","h,b->b",ped,true)
        or call("CAMERA::IS_SCREEN_FADED_OUT","->b") then return end
    local selected=call("WEAPON::GET_SELECTED_PED_WEAPON","h->u32",ped)
    if wheelOpen then
        local inventory=call("INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED","h->i32",ped)
        local entries={}
        for _,point in ipairs(slots) do
            table.insert(entries,string.format("p%d=%s",point,describeSlot(ped,inventory,point)))
        end
        local line=string.format("focus=%d selected=%08X %s",focus,selected,table.concat(entries," "))
        if line~=lastSlots then
            vise.log("[DTlongarm] wheel "..line)
            lastSlots=line
        end
        return
    end
    lastSlots=nil
    if selected==0 then
        lastPose,lastCarry,shots=nil,nil,0
        lastWeapon,lastAction,actionEndedAt=0,nil,nil
        return
    end
    local left=call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND","h->h",ped)
    local leftType=weaponType(left)
    local carry=call("ENTITY::_GET_NUMBER_OF_FILLED_CARRY_SLOTS","h->u32",ped)
    local leftModel=if exists(left) then tostring(call("ENTITY::GET_ENTITY_MODEL","h->u64",left)) else "-"
    local p1,p9,p10=weaponAt(ped,1),weaponAt(ped,9),weaponAt(ped,10)
    local leftPoint=if leftType==0 then "-" elseif left==p1 then "1" elseif left==p9 then "9" elseif left==p10 then "10" else "other"
    local carryKey=string.format("selected=%08X left=%08X/%s point=%s carry=%d stock=%08X,%08X,%08X",
        selected,leftType,leftModel,leftPoint,carry,weaponType(p1),weaponType(p9),weaponType(p10))
    if lastCarry~=carryKey then
        lastCarry=carryKey
        vise.log("[DTlongarm] carry "..carryKey)
    end
    if call("WEAPON::_IS_WEAPON_A_SHORTARM","u32->b",selected)
        or not call("WEAPON::_IS_WEAPON_A_LONGARM","u32->b",selected)
        or not call("WEAPON::IS_WEAPON_A_GUN","u32->b",selected) then
        lastPose,shots=nil,0
        lastWeapon,lastAction,actionEndedAt=0,nil,nil
        return
    end
    local object=weaponAt(ped,0)
    if weaponType(object)~=selected then return end
    local right=call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND","h->h",ped)
    local aim=call("PED::_IS_PED_AIMING","h->b",ped)
    local reload=call("PED::IS_PED_RELOADING","h->b",ped)
    local firing=call("PED::IS_PED_SHOOTING","h->b",ped)
    local interaction=call("TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION","h,b->b",ped,false)
    local speed=call("ENTITY::GET_ENTITY_SPEED","h->f32",ped)
    if selected~=lastWeapon then
        lastWeapon,lastAction,actionEndedAt=selected,nil,nil
    end
    local action=if reload then "reload" elseif aim or firing then "aim" else nil
    if action then
        lastAction,actionEndedAt=action,nil
    elseif lastAction and not actionEndedAt then
        actionEndedAt=now
    end
    local recentAction=if actionEndedAt then now-actionEndedAt else 0
    local transition=if actionEndedAt and recentAction<1.8
        then string.format("%s+%d",lastAction,math.floor(recentAction*4)*250) else ""
    local phase=string.format("%s %s%s",
        if action then action elseif transition~="" then transition else "lowered",
        if speed>.15 then "walk" else "still",if exists(left) and leftType==0 then " item" else "")
    vise.events.emit("double_trouble:onehand:probe",phase)
    if firing then shots+=1 end
    local key=string.format("weapon=%08X right=%d carry=%d aim=%d reload=%d firing=%d interaction=%d moving=%d",
        selected,object==right and 1 or 0,carry,aim and 1 or 0,reload and 1 or 0,firing and 1 or 0,
        interaction and 1 or 0,speed>.15 and 1 or 0)
    if key~=lastPose or now>=nextPose or (transition~="" and phase~=lastPhase) then
        local character=call("PLAYER::_GET_PLAYER_CHARACTER_HASH","i32->u32",0)
        vise.log(string.format("[DTlongarm] pose %s phase=%q character=%08X speed=%.2f firingSamples=%d wristR=%s wristL=%s elbowR=%s socketR=%s",
            key,phase,character,speed,shots,localBone(ped,rightWrist),localBone(ped,leftWrist),
            localBone(ped,rightElbow),localBone(ped,rightSocket)))
        nextPose,lastPose=now+2,key
    end
    lastPhase=phase
end)

vise.log("[DTlongarm] read-only wheel and carry-pose probe ready.")
