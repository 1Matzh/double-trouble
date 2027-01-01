-- Double Trouble
-- Copyright (c) 2026 1Matzh. All rights reserved.
-- Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
-- See LICENSE in the repository or the release package for the full terms.

-- Version 0.1.1. VISE 1.1.0 or later, story mode 1.0.2.1.
local call=vise.native.call
local emit=vise.events.emit
local uniqueVariants=require("shortarm_variants")
local mirrorEvent="double_trouble:pose"
local replicaEvent="double_trouble:replica"
local barrelEvent="double_trouble:aim:barrel"
local wheel={open=false,items=false,progress=0,slots={},order={}}
local mode={enabled={}}

local function log(message)
    vise.log("[Double Trouble] "..message)
end
local function exists(handle)
    return handle~=nil and vise.native.handle_valid(handle) and call("ENTITY::DOES_ENTITY_EXIST","h->b",handle)
end
local function weaponAt(ped,point)
    return call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",ped,point)
end
local function weaponType(handle)
    return if exists(handle) then call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",handle) else 0
end
local function wrist(ped,index)
    return call("ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE","h,i32->v3",ped,index)
end
local function distanceSquared(x,y,z,a,b,c)
    return (x-a)^2+(y-b)^2+(z-c)^2
end

local leftTag=0xA49BBD43-4294967296
local rightTag=0xB35ABA83-4294967296
local guid,record=buffer.create(16),buffer.create(64)
local emptyGuid=string.rep("\0",16)

local function readGuid()
    local key=buffer.tostring(guid)
    return if key~=emptyGuid then key else nil
end

local function guidAt(ped,point)
    if call("WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT","h,buf,i32,b->b",ped,guid,point,false) then return readGuid() end
end

-- Sidearm specs supported by the Dual Wield draw path.
local supportedSidearms={
    [0x362C337E]=true, -- Girardi ES9
    [0x241C85A2]=true, -- Wortham W-10
    [0x63701876]=true,
    [0x29EB8AE0]=true,
    [0xB46F4EFE]=true,
    [0x5875B5DC]=true,
    [0x58A6DAA2]=true,
    [0x9FCAD864]=true,
    [0xA0F6D6A7]=true,
    [0x7F0243FE]=true,
    [0x63900E61]=true,
    [0xB0942FB7]=true,
    [0x796A1F2A]=true,
    [0xA96D4140]=true,
    [0x40C2BFB8]=true,
    [0x3B209582]=true,
    [0x817F229B]=true,
    [0xF591E1D5]=true,
    [0xCECD88AB]=true,
}

local longarmTypes={}
local function isLongarm(spec)
    if not spec or spec==0 or supportedSidearms[spec] then return false end
    if longarmTypes[spec]==nil then
        longarmTypes[spec]=call("WEAPON::_IS_WEAPON_A_LONGARM","u32->b",spec)==true
            and not call("WEAPON::_IS_WEAPON_A_SHORTARM","u32->b",spec)
            and call("WEAPON::IS_WEAPON_A_GUN","u32->b",spec)==true
    end
    return longarmTypes[spec]
end

local function stockLongarm(ped,object)
    if not isLongarm(weaponType(object)) then return false end
    return object==weaponAt(ped,1) or object==weaponAt(ped,9) or object==weaponAt(ped,10)
end

local function variantFor(source,spec)
    local family=uniqueVariants[spec]
    if not family then return 0 end
    local mods={}
    local function hasMod(id)
        if mods[id]==nil then
            mods[id]=call("WEAPON::_IS_WEAPON_MOD_ON_WEAPON_OBJECT","h,u32->b",source,id)==true
        end
        return mods[id]
    end
    local best
    for _,variant in ipairs(family.variants) do
        if hasMod(variant.id) then return variant.id end
        local complete=true
        for _,id in ipairs(variant.mods) do
            if not hasMod(id) then complete=false break end
        end
        if complete and (not best or #variant.mods>#best.mods) then best=variant end
    end
    return if best then best.id else 0
end

local function mountBarrel(grip)
    -- Direction of the weapon model's forward X axis in the mounted hand.
    local rx,ry,rz=grip[4],grip[5],grip[6]
    local x,y=math.cos(ry),math.sin(rx)*math.sin(ry)
    return {math.cos(rz)*x-math.sin(rz)*y,math.sin(rz)*x+math.cos(rz)*y,-math.cos(rx)*math.sin(ry)}
end

local function pauseReplica()
    if not mode.showing then return end
    emit(mirrorEvent,false)
    emit(replicaEvent,3)
    mode.showing=false
end

local function releaseReplica()
    pauseReplica()
    if mode.source then emit(replicaEvent,0) end
    mode.source,mode.instance,mode.replica,mode.attachBone,mode.retry=nil,nil,nil,nil,nil
    mode.nativeGrip,mode.variant,mode.variantDirty,mode.mountUnavailable=nil,nil,false,false
end

local function decodeHandle(hex)
    if type(hex)=="string" and #hex==32 and string.match(hex,"^%x+$") then
        return (string.gsub(hex,"..",function(byte) return string.char(tonumber(byte,16)) end))
    end
end

vise.events.on("double_trouble:replica:ready",function(payload)
    if not mode.source or not mode.instance or type(payload)~="table" or decodeHandle(payload[1])~=mode.instance then return end
    if #payload==1 then
        mode.mountUnavailable=true
        return
    end
    local replica=decodeHandle(payload[2])
    if not replica or #payload~=8 then return end
    local grip={}
    for i=1,6 do
        local value=payload[i+2]
        if type(value)~="number" or not (math.abs(value)<=(if i<=3 then .3 else math.pi+1e-6)) then return end
        grip[i]=value
    end
    if mode.replica~=replica then mode.attachBone=nil end
    mode.replica,mode.nativeGrip,mode.mountUnavailable=replica,grip,false
end)

local function availableHands(ped,source,longarm)
    if call("TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION","h,b->b",ped,false)
       or call("TASK::GET_IS_TASK_ACTIVE","h,i32->b",ped,0x00D) then return end
    local left=call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND","h->h",ped)
    local right=call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND","h->h",ped)
    if right~=source and exists(right) then return end
    if left~=mode.replica and exists(left)
        and not (longarm and left==source and right==source)
        and not stockLongarm(ped,left) then return end
    local li=call("PED::GET_PED_BONE_INDEX","h,i32->i32",ped,leftTag)
    local ri=call("PED::GET_PED_BONE_INDEX","h,i32->i32",ped,rightTag)
    if li<0 or ri<0 or li==ri then return end
    if right~=source then
        local x,y,z=call("ENTITY::GET_ENTITY_COORDS","h,b->v3",source,true)
        local dl=distanceSquared(x,y,z,wrist(ped,li))
        local dr=distanceSquared(x,y,z,wrist(ped,ri))
        if dr>=.35^2 or math.sqrt(dl)-math.sqrt(dr)<.045 then return end
    end
    return li
end

local function updateReplica(ped,selected,instance,dt)
    if not instance or mode.enabled[instance]~=selected then
        releaseReplica()
        return
    end
    if wheel.open then pauseReplica() return end
    local source=weaponAt(ped,0)
    if weaponType(source)~=selected then releaseReplica() return end
    if mode.source~=source or mode.instance~=instance then
        releaseReplica()
        mode.source,mode.instance=source,instance
    end
    if not mode.showing and guidAt(ped,0)~=instance then pauseReplica() return end
    local leftBone=availableHands(ped,source,isLongarm(selected))
    if not leftBone then pauseReplica() return end
    if mode.variant==nil or mode.variantDirty then
        local variant=variantFor(source,selected)
        if mode.variant~=nil and mode.variant~=variant then
            releaseReplica()
            mode.source,mode.instance=source,instance
        end
        mode.variant,mode.variantDirty=variant,false
    end
    if mode.mountUnavailable then return end
    if not exists(mode.replica) then
        if mode.showing then pauseReplica() end
        mode.retry=(mode.retry or 0)-dt
        if mode.retry<=0 then
            mode.retry=.25
            emit(replicaEvent,1)
        end
        return
    end
    if mode.attachBone~=leftBone or not call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",mode.replica,ped) then
        -- The native attachment owns the world transform from this point on.
        local grip=mode.nativeGrip
        call("ENTITY::ATTACH_ENTITY_TO_ENTITY","h,h,i32,v3,v3,b,b,b,b,i32->",mode.replica,ped,leftBone,
            grip[1],grip[2],grip[3],grip[4],grip[5],grip[6],false,false,false,true,2)
        if not call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",mode.replica,ped) then pauseReplica() return end
        mode.attachBone=leftBone
        emit(barrelEvent,mountBarrel(grip))
        vise.log(string.format("[DTgrip] weapon=%08X fixed left-hand mount xyz=%.4f,%.4f,%.4f radians=%.4f,%.4f,%.4f variant=%08X source=native-socket",
            selected,grip[1],grip[2],grip[3],grip[4],grip[5],grip[6],mode.variant))
    end
    if not mode.showing then
        emit(replicaEvent,2)
        call("ENTITY::SET_ENTITY_VISIBLE","h,b->",mode.replica,true)
        mode.showing=true
    end
    emit(mirrorEvent,true)
end

local function currentInstance(ped)
    if call("WEAPON::_GET_CURRENT_PED_WEAPON_GUID","h,buf->b",ped,guid) then return readGuid() end
end

local function isWeapon(weapon,id,instance)
    return weapon and weapon.id==id and weapon.instance==instance
end

local function sameWeapon(first,second)
    return if first then second~=nil and isWeapon(second,first.id,first.instance) else second==nil
end

local function holsterWeapon(ped,point)
    local instance=guidAt(ped,point)
    if not instance then return nil,false end
    local id=weaponType(weaponAt(ped,point))
    local inventory=call("INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED","h->i32",ped)
    if call("INVENTORY::INVENTORY_GET_INVENTORY_ITEM","i32,buf,buf,b->b",inventory,guid,record,false) then
        if buffer.readstring(record,0,16)~=instance then return nil,true end
        local spec=buffer.readu32(record,16)
        if id~=0 and id~=spec then return nil,true end
        id=spec
    end
    return {id=id,instance=instance},true
end

local sidearms={first=1,second=2,firstPoint=2,secondPoint=3,supports=function(spec) return supportedSidearms[spec] end}
local longarms={first=3,second=4,firstPoint=9,secondPoint=10,supports=isLongarm}
local groups={sidearms,sidearms,longarms,longarms}
local nativeSlots={[0]=2,[1]=1,[4]=3,[6]=4}

local function wheelWeapons(group,ped,selected,instance)
    local first,firstOccupied=holsterWeapon(ped,group.firstPoint)
    local second,secondOccupied=holsterWeapon(ped,group.secondPoint)
    -- The drawn gun leaves its physical holster even though its card stays
    -- in the wheel. Only the matching inventory selection and hand can fill it.
    if (not firstOccupied or not secondOccupied)
        and (not firstOccupied or first) and (not secondOccupied or second)
        and instance and group.supports(selected)
        and (not first or first.instance~=instance) and (not second or second.instance~=instance)
        and guidAt(ped,0)==instance and weaponType(weaponAt(ped,0))==selected then
        local drawn={id=selected,instance=instance}
        if secondOccupied then first=drawn else second=drawn end
    end
    first=if first and group.supports(first.id) then first else nil
    second=if second and group.supports(second.id) then second else nil
    -- QuickSelect places a lone longarm on the left card, including when its
    -- physical holster is empty because the weapon is already drawn.
    if group==longarms and ((first and not second and not secondOccupied)
        or (second and not first and not firstOccupied)) then
        return nil,first or second
    end
    local order=wheel.order[group]
    if order and sameWeapon(first,order[2]) and sameWeapon(second,order[1]) then
        return second,first
    end
    return first,second
end

-- Positions are relative to the rendered viewport and match the two shortarm
-- cards. The wheel owns navigation and commits the real weapon selection.
local cards={{x=.559,y=.331},{x=.413,y=.225}}
local function cursorSlot(x,y)
    if math.abs(x-.5)<.006 and math.abs(y-.5)<.006 then return nil end
    for index,card in ipairs(cards) do
        if math.abs(x-card.x)<=.063 and math.abs(y-card.y)<=.059 then return index end
    end
    if x>=.17 and x<=.66 and y>=.15 and y<=.81
       and (math.abs(x-.413)>.055 or math.abs(y-.475)>.10) then return 0 end
end

vise.events.on("double_trouble:wheel",function(open)
    wheel.open=open==true
    wheel.changed=true
    if wheel.open then
        mode.variantDirty=true
    else
        wheel.closingFocus=wheel.nativeFocus or wheel.focus
        wheel.nativeFocus,wheel.customizing=nil,false
    end
end)
vise.events.on("double_trouble:wheel:cursor",function(position)
    if type(position)=="table" and type(position[1])=="number" and type(position[2])=="number" then
        local slot=cursorSlot(position[1],position[2])
        if wheel.cursor~=slot then wheel.scan=0 end
        wheel.cursor=slot
    end
end)
vise.events.on("double_trouble:wheel:state",function(state)
    if type(state)~="number" or state%1~=0 then return end
    local focus=state%16
    wheel.scan=0
    if state<0 or state>26 or focus>10 then
        wheel.nativeFocus,wheel.customizing=nil,false
        return
    end
    wheel.nativeFocus=nativeSlots[focus] or 0
    wheel.customizing=state>=16
end)

local cameraAction=vise.joaat("INPUT_NEXT_CAMERA")
local holdSeconds=.5
local footerEvent="double_trouble:wheel:footer"
local footerState=0

local function previewEnabled(candidate)
    local choice=wheel.choice
    if isWeapon(choice,candidate.id,candidate.instance) then
        return choice.enabled
    end
    return mode.enabled[candidate.instance]==candidate.id
end

local function showWheelCommand(candidate)
    local command=if not candidate then 0 elseif previewEnabled(candidate) then 2 else 1
    local percent=if candidate and wheel.holding==candidate.instance
        then math.round(wheel.progress/holdSeconds*100) else 0
    -- Keep the command and the meter in the same native UI update.
    local state=command*1000+percent
    if state~=footerState then
        footerState=state
        emit(footerEvent,state)
    end
end

local function hideWheelCommand()
    showWheelCommand(nil)
end

local function updateWheel(ped,selected,instance,dt)
    local held=vise.input.is_down("V")
    if wheel.changed then
        wheel.changed=false
        wheel.progress,wheel.holding,wheel.latched=0,nil,held
        if wheel.open then
            wheel.choice,wheel.items,wheel.focus,wheel.scan=nil,false,nil,0
            wheel.openingInstance,wheel.openingFocus=instance,wheel.nativeFocus
            wheel.commit=nil
        else
            local slot=wheel.closingFocus
            local choice=wheel.choice
            local group=groups[slot]
            if not wheel.items and group and wheel.slots[slot] then
                wheel.commit={slot=slot,group=group,first=wheel.slots[group.first],second=wheel.slots[group.second],
                    openingInstance=wheel.openingInstance,openingFocus=wheel.openingFocus,
                    choice=if choice and choice.slot==slot then choice else nil}
            else
                wheel.commit=nil
            end
            wheel.commitTime=if group==longarms then 1.6 else .8
            wheel.confirmTime,wheel.confirmInstance=0,nil
            wheel.choice,wheel.cursor,wheel.closingFocus=nil,nil,nil
        end
    end
    if not wheel.open then
        hideWheelCommand()
        if wheel.commit then
            wheel.commitTime-=dt
            local commit=wheel.commit
            local fromFirst=isWeapon(commit.first,selected,instance)
            local fromSecond=isWeapon(commit.second,selected,instance)
            local choice=commit.choice
            local exact=isWeapon(choice,selected,instance)
            local group=commit.group
            local confirmedSlot=if fromFirst then group.first else group.second
            -- Drawing a gun can change its physical holster relative to its
            -- wheel card. An unchanged draw can verify only its opening card.
            local selectedCard=confirmedSlot==commit.slot or instance~=commit.openingInstance
                or commit.slot==commit.openingFocus
            local matches=selectedCard and (fromFirst or fromSecond)
            if matches and instance==wheel.confirmInstance then
                wheel.confirmTime+=dt
            else
                wheel.confirmInstance=if matches then instance else nil
                wheel.confirmTime=if matches then dt else 0
            end
            if wheel.confirmTime>=.15 and ((exact and not choice.enabled) or
                (guidAt(ped,0)==instance and weaponType(weaponAt(ped,0))==selected)) then
                wheel.order[group]=if confirmedSlot==commit.slot then {commit.first,commit.second}
                    else {commit.second,commit.first}
                if choice then
                    local enabled=if exact then choice.enabled else mode.enabled[instance]~=selected
                    mode.enabled[instance]=if enabled then selected else nil
                    if not enabled then releaseReplica() end
                    if not exact then
                        vise.log(string.format("[DTwheel] Card %d resolved to %08X from the stock draw.",commit.slot,selected))
                    end
                    log(string.format("Dual Wield %s for %08X",enabled and "enabled" or "disabled",selected))
                end
                wheel.commit=nil
            elseif wheel.commitTime<=0 then
                if choice then
                    vise.log(string.format("[DTwheel] Choice expired for %08X. Drawn selection: %08X.",choice.id,selected))
                end
                wheel.commit=nil
            end
        end
        return
    end
    if wheel.customizing then
        hideWheelCommand()
        wheel.progress,wheel.holding,wheel.choice,wheel.latched=0,nil,nil,held
        return
    end

    if vise.input.just_pressed("Q") or vise.input.pad_just_pressed("R1") then
        wheel.items=not wheel.items
        wheel.progress,wheel.holding,wheel.choice,wheel.latched=0,nil,nil,held
    end
    wheel.scan-=dt
    if wheel.scan<=0 then
        wheel.slots[1],wheel.slots[2]=wheelWeapons(sidearms,ped,selected,instance)
        wheel.slots[3],wheel.slots[4]=wheelWeapons(longarms,ped,selected,instance)
        wheel.scan=.10
    end
    local x,y=vise.input.pad_axis("RX"),vise.input.pad_axis("RY")
    if wheel.nativeFocus~=nil then
        wheel.focus=wheel.nativeFocus
    elseif x*x+y*y>.22 then
        wheel.focus=if y>.45 and x>-.40 then (if x>.33 then 1 else 2) else 0
    elseif wheel.cursor~=nil then
        wheel.focus=wheel.cursor
    elseif wheel.focus==nil then
        wheel.focus=0
        for slot=1,4 do
            if isWeapon(wheel.slots[slot],selected,instance) then wheel.focus=slot break end
        end
    end
    local candidate=if wheel.items then nil else wheel.slots[wheel.focus]
    if held and candidate then call("PAD::DISABLE_CONTROL_ACTION","i32,u32,b->",0,cameraAction,true) end
    if not held then
        wheel.latched,wheel.holding,wheel.progress=false,nil,0
    elseif not wheel.latched and candidate then
        if wheel.holding~=candidate.instance then wheel.holding,wheel.progress=candidate.instance,0 end
        wheel.progress=math.min(holdSeconds,wheel.progress+dt)
        if wheel.progress>=holdSeconds then
            local group=groups[wheel.focus]
            local first,second=wheelWeapons(group,ped,selected,instance)
            local live=if wheel.focus==group.first then first else second
            if live and live.instance==candidate.instance and live.id==candidate.id then
                local enabled=not previewEnabled(live)
                wheel.choice=if enabled~=(mode.enabled[live.instance]==live.id)
                    then {id=live.id,instance=live.instance,enabled=enabled,slot=wheel.focus} else nil
            else
                wheel.slots[wheel.focus],candidate,wheel.progress=nil,nil,0
                wheel.scan=0
            end
            wheel.latched=true
        end
    elseif not candidate then
        wheel.holding,wheel.progress=nil,0
    end
    showWheelCommand(candidate)
end

local lastPed
vise.on_tick(function(dt)
    if not vise.native.available() then return end
    -- VISE may deliver game-scaled delta while the wheel runs in slow motion.
    local now=vise.time.clock()
    local seconds=if dt>0 and dt<.2 then dt else 1/60
    if wheel.time then seconds=math.clamp(now-wheel.time,0,.1) end
    wheel.time=now
    local ped=call("PLAYER::PLAYER_PED_ID","->h")
    if not exists(ped) or call("PED::IS_PED_DEAD_OR_DYING","h,b->b",ped,true)
       or call("CAMERA::IS_SCREEN_FADED_OUT","->b") then
        hideWheelCommand()
        releaseReplica()
        table.clear(mode.enabled)
        lastPed,wheel.commit,wheel.choice,wheel.scan=nil,nil,nil,0
        table.clear(wheel.order)
        return
    end
    if lastPed and lastPed~=ped then
        hideWheelCommand()
        releaseReplica()
        table.clear(mode.enabled)
        wheel.commit,wheel.choice,wheel.scan=nil,nil,0
        table.clear(wheel.order)
    end
    lastPed=ped
    local selected=call("WEAPON::GET_SELECTED_PED_WEAPON","h->u32",ped)
    local needsInstance=wheel.open or wheel.changed or wheel.commit~=nil or next(mode.enabled)~=nil
    local instance=if needsInstance then currentInstance(ped) else nil
    updateWheel(ped,selected,instance,seconds)
    updateReplica(ped,selected,instance,seconds)
end)
vise.on_unload(function()
    hideWheelCommand()
    releaseReplica()
end)
log("0.1.1 | Hold V in the weapon wheel | Per-weapon settings")
