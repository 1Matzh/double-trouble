-- Double Trouble
-- Copyright (c) 2026 1Matzh. All rights reserved.
-- Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
-- See LICENSE in the repository or the release package for the full terms.

local es9,compact,knife=0x362C337E,0x241C85A2,0x4321
local k17,unmeasured=0x5875B5DC,0x5AAE9333
local legacy=0x893068AE
local rifle,shotgun=0x9B877501,0xA4C51AAE
local ped,source,ordinary,secondPistol,clone,apple="ped","source","other","second pistol","clone","apple"
local compactHolster="compact holster"
local rifleObject,shotgunObject="rifle","shotgun"
local selected,slot2,slot3=es9,0,compact
local slot9,slot10=0,0
local selectedInstance,firstInstance,secondInstance
local handInstance
local attached,visible,ready,mirror,closed=false,false,false,false,false
local offhand,task,keys=nil,false,{}
local tick,unload
local events,logs={},{}
local footerLabel
local footerProgress=0
local footerLabels={"Equip Dual Wield","Unequip Dual Wield"}
local builds,deletes,pauses=0,0,0
local attachmentCount,lastGrip=0,nil
local mockMount,mountPending
local quarterMile,alternateEs9=0xF823D5F4,0x026F10C5
local expectedGrips={
    [es9]={.0990,.0235,.0389,-1.1167,-2.4236,-2.4214},
    [compact]={.1174,.0485,.0349,-1.2462,-2.4945,-2.5342},
    [k17]={.1311,.0230,.0495,-1.1167,-2.4232,-2.4211},
    [quarterMile]={.1007,.0225,.0390,-1.1166,-2.4235,-2.4212},
    [alternateEs9]={.0963,.0229,.0357,-1.2738,-2.1580,-2.2517},
    [rifle]={.14,.02,.05,-1.1,-2.4,-2.4},
    [shotgun]={.16,.03,.06,-1.1,-2.4,-2.4},
}
local modsByWeapon={[secondPistol]={[quarterMile]=true}}
local inventorySpecs={}
local modQueries=0
local function require(name)
    assert(name=="shortarm_variants")
    -- VARIANTS --
end
local now=0
local function runEvent(name,value)
    assert(events[name],name)(value)
end

local types={[source]=es9,[ordinary]=compact,[secondPistol]=es9,[clone]=es9,[compactHolster]=compact,
    [rifleObject]=rifle,[shotgunObject]=shotgun}
local defaultInstances={[es9]=string.rep("K",16),[compact]=string.rep("D",16),
    [k17]=string.rep("P",16),[unmeasured]=string.rep("U",16),
    [rifle]=string.rep("L",16),[shotgun]=string.rep("S",16)}
local actualClone=string.rep("R",16)
local function isClone(h) return h==actualClone end
local function hexHandle(handle)
    return (string.gsub(handle,".",function(byte) return string.format("%02x",string.byte(byte)) end))
end

local function drawnWeapon()
    if selected==compact or selected==k17 or selected==unmeasured then return ordinary end
    if selected==es9 then return if secondInstance and selectedInstance==secondInstance then secondPistol else source end
    if selected==rifle then return rifleObject end
    if selected==shotgun then return shotgunObject end
end

local function assertGrip(id)
    for index,value in ipairs(assert(expectedGrips[id])) do
        assert(math.abs(lastGrip[index]-value)<1e-6, "The replica must use the fixed mount for the selected weapon")
    end
end

local vise
vise={
    joaat=function(name)
        local hash=0
        for i=1,#name do hash=bit32.bxor(bit32.lrotate(hash,5),string.byte(name,i)) end
        return hash
    end,
    log=function(message) table.insert(logs,message) end,
    on_tick=function(fn) tick=fn end,
    on_unload=function(fn) unload=fn end,
    time={clock=function() return now end},
    input={
        is_down=function(k) return keys[k]==true end,
        just_pressed=function(k)
            assert(k~="F3", "The player script must leave F3 alone")
            return keys[k]=="pressed"
        end,
        pad_just_pressed=function() return false end,
        pad_axis=function() return 0 end,
    },
    events={
        on=function(name,callback) events[name]=callback end,
        emit=function(name,value)
            if name=="double_trouble:aim:barrel" then
                local x,y,z=value[1],value[2],value[3]
                assert(attached and #value==3 and math.abs(x*x+y*y+z*z-1)<1e-5,
                    "Aim must use the fixed mount's normalized barrel axis")
                return
            end
            if name=="double_trouble:wheel:footer" then
                assert(type(value)=="number" and value%1==0, "The VISE host event requires a JSON integer")
                footerLabel=if value==0 then nil else assert(footerLabels[math.floor(value/1000)])
                footerProgress=value%1000
                assert(footerProgress<=100)
                return
            end
            if name=="double_trouble:pose" then
                mirror=value
                return
            end
            assert(name=="double_trouble:replica")
            if value==0 then
                visible,ready,attached=false,false,false
                mountPending=false
                deletes+=1
            elseif value==1 and not ready and not mountPending then
                local instance=hexHandle(selectedInstance or defaultInstances[selected])
                builds+=1
                if mockMount==false then
                    mountPending=true
                else
                    local mountId=selected
                    if drawnWeapon()==secondPistol then
                        mountId=if modsByWeapon[secondPistol][quarterMile] then quarterMile else alternateEs9
                    end
                    ready=true
                    types[clone]=selected
                    runEvent("double_trouble:replica:ready",{instance,hexHandle(actualClone),
                        table.unpack(mockMount or expectedGrips[mountId])})
                end
            elseif value==2 then
                assert(attached and ready)
                visible=true
            elseif value==3 then visible=false pauses+=1 end
        end,
    },
    ui={on_hud=function() error("The player script must use the native wheel prompt") end},
    native={
        available=function() return true end,
        handle_valid=function(h) return h~=nil and h~=false end,
        call=function(name,_,a,b,c,...)
            if name=="PLAYER::PLAYER_PED_ID" then return ped end
            if name=="PED::IS_PED_DEAD_OR_DYING" then return closed end
            if name=="CAMERA::IS_SCREEN_FADED_OUT" then return false end
            if name=="WEAPON::GET_SELECTED_PED_WEAPON" then return selected end
            if name=="WEAPON::_GET_CURRENT_PED_WEAPON_GUID" then
                local instance=selectedInstance or defaultInstances[selected]
                if instance then buffer.writestring(b,0,instance) end
                return instance~=nil
            end
            if name=="ENTITY::DOES_ENTITY_EXIST" then return a==ped or a==apple or types[a]~=nil or (isClone(a) and ready) end
            if name=="WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX" then
                if b==0 then return drawnWeapon() end
                if b==1 then return nil end
                if b==2 then return if slot2==es9 then source elseif slot2==compact then compactHolster elseif slot2==k17 or slot2==unmeasured then ordinary else nil end
                if b==3 then return if slot3==es9 then secondPistol elseif slot3==compact then ordinary else nil end
                if b==9 then return if slot9==rifle then rifleObject else nil end
                if b==10 then return if slot10==shotgun then shotgunObject else nil end
            end
            if name=="WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT" then
                local instance=if c==0 then handInstance or selectedInstance or defaultInstances[selected]
                    elseif c==2 and slot2~=0 then firstInstance or defaultInstances[slot2]
                    elseif c==3 and slot3~=0 then secondInstance or defaultInstances[slot3]
                    elseif c==9 then defaultInstances[slot9]
                    elseif c==10 then defaultInstances[slot10]
                    else nil
                if instance then buffer.writestring(b,0,instance) end
                return instance~=nil
            end
            if name=="WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT" then return types[if isClone(a) then clone else a] or 0 end
            if name=="WEAPON::_IS_WEAPON_A_LONGARM" or name=="WEAPON::IS_WEAPON_A_GUN" then return a==rifle or a==shotgun end
            if name=="WEAPON::_IS_WEAPON_A_SHORTARM" then return a==es9 or a==compact or a==k17 or a==unmeasured end
            if name=="INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED" then return 1 end
            if name=="INVENTORY::INVENTORY_GET_INVENTORY_ITEM" then
                local instance=buffer.tostring(b)
                local spec=inventorySpecs[instance]
                if not spec then return false end
                buffer.writestring(c,0,instance)
                buffer.writeu32(c,16,spec)
                return true
            end
            if name=="WEAPON::_IS_WEAPON_MOD_ON_WEAPON_OBJECT" then
                modQueries+=1
                return modsByWeapon[a]~=nil and modsByWeapon[a][b]==true
            end
            if name=="TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION" then return task end
            if name=="TASK::GET_IS_TASK_ACTIVE" then return false end
            if name=="ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND" then return offhand or (if attached then actualClone else nil) end
            if name=="ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND" then return drawnWeapon() end
            if name=="PED::GET_PED_BONE_INDEX" then return if b==0xA49BBD43-4294967296 then 10 else 20 end
            if name=="ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY" then assert(isClone(a) and b==ped) return attached end
            if name=="ENTITY::SET_ENTITY_VISIBLE" then assert(isClone(a) and b==true and visible) return end
            if name=="ENTITY::ATTACH_ENTITY_TO_ENTITY" then
                assert(isClone(a) and b==ped and c==10)
                lastGrip={...}
                assert(lastGrip[11]==2)
                attached=true
                attachmentCount+=1
                return
            end
            if name=="PAD::DISABLE_CONTROL_ACTION" then return end
            error("Unexpected native or stock inventory mutation: "..name)
        end,
    },
}

-- SCRIPT --

local function step(n)
    for _=1,n do now+=.05 tick(.05) keys.Q=nil end
end
local function wheel(open,x,y,nativeState)
    runEvent("double_trouble:wheel",open)
    if x then runEvent("double_trouble:wheel:cursor",{x,y}) end
    if nativeState then runEvent("double_trouble:wheel:state",nativeState) end
    step(1)
end
local function hold(n)
    keys.V=true
    step(n)
    keys.V=nil
    step(1)
end
step(2)
assert(builds==0 and not mirror)
hold(12)
assert(builds==0)
wheel(true,.559,.331)
assert(footerLabel=="Equip Dual Wield")
keys.V=true
step(3)
assert(footerLabel=="Equip Dual Wield", "An incomplete hold must keep the current command")
assert(footerProgress>0 and footerProgress<100, "The native meter must advance during the hold")
keys.V=nil
step(1)
assert(footerProgress==0, "Releasing early must reset the native meter")
wheel(false)
assert(not footerLabel)
step(12)
assert(builds==0)
wheel(true,.559,.331)
keys.V=true
step(12)
assert(footerLabel=="Unequip Dual Wield", "The command must change before releasing V")
assert(footerProgress==100, "The native meter must complete with the command")
step(12)
assert(footerLabel=="Unequip Dual Wield", "Keeping V held must not toggle the command again")
keys.V=nil
step(1)
assert(footerProgress==0, "Releasing after completion must reset the native meter")
hold(12)
assert(footerLabel=="Equip Dual Wield", "A second hold must undo the pending change")
wheel(false)
step(12)
assert(builds==0, "Two toggles before closing must leave the weapon unchanged")
wheel(true,.559,.331)
hold(12)
assert(footerLabel=="Unequip Dual Wield")
assert(builds==0)
wheel(false)
for _=1,6 do
    if builds==1 then break end
    step(1)
end
assert(builds==1 and ready and not visible)
step(1)
assert(builds==1 and visible and mirror, "The first draw must attach as soon as the left replica is ready")
assertGrip(es9)
local stableCount=attachmentCount
step(16)
assert(attachmentCount==stableCount and visible and mirror, "The attachment must own the transform across ticks")

-- The vehicle's weapon replacement can vacate a slot before the hand switches.
slot2=0
wheel(true,.559,.331)
assert(footerLabel=="Unequip Dual Wield", "The selected gun stays in the wheel while its holster is empty")
handInstance=defaultInstances[compact]
step(3)
assert(not footerLabel, "A holster must not inherit Unequip while the hand and selection disagree")
hold(12)
handInstance=nil
slot2=es9
inventorySpecs[defaultInstances[es9]]=compact
step(3)
assert(not footerLabel, "A stale weapon object must not override the new slot inventory record")
slot2,slot3=compact,0
firstInstance=string.rep("C",16)
step(3)
assert(footerLabel=="Equip Dual Wield", "A replacement in the same card starts with its own setting")
wheel(false)
slot2,slot3=es9,compact
firstInstance=nil
inventorySpecs[defaultInstances[es9]]=nil
step(2)
assert(mirror and visible and builds==1, "The original instance retains its own setting")

offhand,task=apple,true
step(2)
assert(not mirror and not visible and deletes==0)
offhand,task=nil,false
step(2)
assert(mirror and visible and builds==1)
assert(attachmentCount==stableCount, "Resuming an attached replica must keep its fixed mount")
attached=false
step(2)
assert(attachmentCount==stableCount+1, "A lost attachment must reuse the mount")
assertGrip(es9)
wheel(true,.559,.331)
assert(not mirror and not visible)
assert(footerLabel=="Unequip Dual Wield")
hold(12)
assert(footerLabel=="Equip Dual Wield", "Unequip must update the command while the wheel is open")
handInstance=defaultInstances[compact]
wheel(false)
step(10)
assert(not mirror and not visible and deletes==1, "Unequip must work while the game is changing the draw")
handInstance=nil

wheel(true,.413,.225)
hold(12)
wheel(false)
step(20)
assert(builds==1, "A different closed-wheel selection must discard the hold")
wheel(true,.413,.225)
hold(12)
selected,slot2,slot3=compact,es9,0
handInstance=defaultInstances[es9]
wheel(false)
step(12)
assert(builds==1 and not mirror and not visible, "The inventory selection can lead the native hand slot")
handInstance=nil
step(2)
assert(builds==2 and mirror and visible, "The compact weapon must attach immediately after the hand slot becomes ready")
assertGrip(compact)
selected=knife
step(2)
assert(not mirror and not visible and deletes==2)

wheel(true,.559,.331)
keys.Q="pressed"
step(1)
assert(not footerLabel, "The native command must stay off the Items tab")
assert(footerProgress==0)
hold(12)
selected=es9
wheel(false)
step(12)
assert(builds==2, "The Items tab must never create a replica")
wheel(true,.559,.331)
hold(12)
selected=legacy
wheel(false)
step(20)
assert(builds==2, "A legacy selection must never create a replica")
selected=compact
step(12)
assert(builds==3 and mirror)
assertGrip(compact)
closed=true
step(2)
closed=false
step(12)
assert(builds==3 and not mirror and not visible)

-- Two instances with the same weapon type have separate session settings.
slot2,slot3,selected=es9,es9,es9
firstInstance,secondInstance=string.rep("A",16),string.rep("B",16)
selectedInstance=firstInstance
wheel(true,.559,.331)
runEvent("double_trouble:wheel:state",16)
step(1)
assert(not footerLabel, "The native command must stay out of Customize")
hold(12)
wheel(false)
step(12)
assert(builds==3 and not mirror, "The shortcut must leave the native Customize actions alone")
wheel(true,.413,.225)
hold(12)
wheel(false)
step(20)
assert(builds==3 and not mirror, "Closing on a different instance must discard the hold")
wheel(true,.559,.331)
hold(12)
wheel(false)
step(12)
assert(builds==4 and mirror)

selectedInstance=secondInstance
slot3=0
step(12)
assert(builds==4 and not mirror, "Equipping an identical model must leave its setting untouched")
wheel(true,.559,.331)
assert(footerLabel=="Unequip Dual Wield")
runEvent("double_trouble:wheel:state",0)
step(1)
assert(footerLabel=="Equip Dual Wield")
hold(12)
wheel(false)
for _=1,6 do
    if builds==5 then break end
    step(1)
end
assert(builds==5 and ready and not visible)
step(1)
assert(builds==5 and mirror and visible, "Native highlight takes precedence over mouse coordinates")
assertGrip(quarterMile)
slot3=es9
selectedInstance=firstInstance
step(2)
assert(builds==6 and mirror and visible, "The base instance keeps its own grip and Dual Wield setting")
assertGrip(es9)
wheel(true,.559,.331)
hold(12)
wheel(false)
step(12)
assert(builds==6 and not mirror)
selectedInstance=secondInstance
step(12)
assert(builds==7 and mirror, "Disabling one instance must leave the other enabled")
assertGrip(quarterMile)
wheel(true,.413,.225)
wheel(false)
step(4)
assert(builds==7 and mirror, "Reopening the wheel with the same grip must keep the replica")
local replacementMods={}
for _,variant in ipairs(require("shortarm_variants")[es9].variants) do
    if variant.id==alternateEs9 then
        for _,mod in ipairs(variant.mods) do replacementMods[mod]=true end
        break
    end
end
assert(next(replacementMods) and not replacementMods[alternateEs9], "The recipe fixture needs no marker")
wheel(true,.413,.225)
modsByWeapon[secondPistol]=replacementMods
wheel(false)
step(4)
assert(builds==8 and mirror and visible, "A changed configuration must rebuild once and capture its own mount")
assertGrip(alternateEs9)
local queriesAfterMount=modQueries
stableCount=attachmentCount
step(16)
assert(builds==8 and attachmentCount==stableCount and modQueries==queriesAfterMount,
    "The mounted replica must reuse the selected grip without rescanning components")
selected,slot2,slot3=unmeasured,unmeasured,0
firstInstance,secondInstance,selectedInstance=nil,nil,nil
types[ordinary]=unmeasured
local buildsBefore=builds
wheel(true,.559,.331)
assert(not footerLabel, "An unsupported sidearm must not offer Dual Wield")
hold(12)
assert(not footerLabel and footerProgress==0)
wheel(false)
step(6)
assert(builds==buildsBefore and not visible and not mirror, "An unsupported sidearm must not draw a replica")
selected,slot2=k17,k17
types[ordinary]=k17
wheel(true,.559,.331)
assert(footerLabel=="Equip Dual Wield", "The K17 must still be eligible with the native-only mount")
hold(12)
wheel(false)
step(6)
assert(builds==buildsBefore+1 and visible and mirror)
assertGrip(k17)
slot2,slot3=0,0
wheel(true,.559,.331,1)
assert(footerLabel=="Unequip Dual Wield", "A drawn shortarm retains its confirmed card with both holsters empty")
runEvent("double_trouble:wheel:state",0)
step(1)
assert(not footerLabel, "The other empty card must not inherit the drawn weapon")
wheel(false)

-- The W-10 has moved to physical point 2, while the drawn K17 is on the right card.
slot2=compact
wheel(true,.559,.331,1)
hold(12)
wheel(false)
step(6)
assert(not mirror and not visible, "The stock draw must resolve Unequip to the equipped right card")
wheel(true,.559,.331,1)
assert(footerLabel=="Equip Dual Wield")
hold(12)
wheel(false)
step(6)
assert(mirror and visible, "The rechecked card must equip its actual weapon on the next hold")
assertGrip(k17)
wheel(true,.413,.225,0)
assert(footerLabel=="Equip Dual Wield", "The other card keeps its own setting after the physical reorder")
wheel(false)

closed=true
step(1)
closed=false
selected,slot2,slot3=es9,es9,0
selectedInstance,firstInstance,secondInstance,handInstance=nil,nil,nil,nil
local nativeGrip={.1219,.0606,.0064,-1.1169,-2.8785,-2.916}
mockMount=false
local beforeWaiting=builds
local mountsBeforeWaiting=attachmentCount
wheel(true,.559,.331)
hold(12)
wheel(false)
step(40)
assert(builds==beforeWaiting+1 and attachmentCount==mountsBeforeWaiting and not mirror and not visible,
    "A pending mount must leave the stock weapon alone and avoid recreating the replica")
runEvent("double_trouble:replica:ready",{hexHandle(defaultInstances[compact]),hexHandle(actualClone),table.unpack(nativeGrip)})
step(10)
assert(builds==beforeWaiting+1 and not mirror and not visible,
    "A result for a different weapon instance must be ignored")
ready,mountPending=true,false
runEvent("double_trouble:replica:ready",{hexHandle(defaultInstances[es9]),hexHandle(actualClone),table.unpack(nativeGrip)})
step(2)
assert(builds==beforeWaiting+1 and mirror and visible,"A delayed mount must attach on the same draw")
for i,component in ipairs(nativeGrip) do
    assert(lastGrip[i]==component,"The replica must use the delayed native mount")
end
stableCount=attachmentCount
step(16)
assert(attachmentCount==stableCount,"A native stock mount must stay fixed after attaching")

closed=true
step(1)
closed=false
mockMount=nil
selected,slot2,slot3=es9,0,0
slot9,slot10=rifle,shotgun
offhand=shotgunObject
wheel(true,nil,nil,4)
assert(footerLabel=="Equip Dual Wield", "A longarm gets the native action on the bottom card")
hold(12)
selected,slot9=rifle,0
wheel(false)
step(6)
assert(visible and mirror, "The stock longarm in the other hand must not prevent a replica")
assertGrip(rifle)
local rifleMount=attachmentCount
offhand=apple
step(2)
assert(not visible and not mirror, "A carried item still takes over the left hand")
offhand=shotgunObject
step(2)
assert(visible and mirror and attachmentCount==rifleMount, "Dropping the item restores the same native mount")
wheel(true,nil,nil,5)
assert(not footerLabel, "The knife card must not use a longarm setting")
runEvent("double_trouble:wheel:state",6)
step(2)
assert(footerLabel=="Equip Dual Wield", "The second longarm has its own setting")
hold(12)
selected,slot9,slot10=shotgun,rifle,0
offhand=shotgunObject
wheel(false)
step(6)
assert(visible and mirror, "A stock support hand on the drawn longarm must allow its replica")
assertGrip(shotgun)
selected,slot10=es9,shotgun
offhand=rifleObject
step(4)
assert(not visible and not mirror)
wheel(true,nil,nil,0)
assert(footerLabel=="Equip Dual Wield", "Switching families keeps the wheel settings separate")
hold(12)
wheel(false)
step(6)
assert(visible and mirror, "A sidearm must work with stock longarms in the inventory and on the left hand")
assertGrip(es9)
offhand=apple
step(2)
assert(not visible and not mirror)
offhand=nil

closed=true
step(1)
closed=false
selected,slot2,slot3=es9,0,0
slot9,slot10=rifle,0
wheel(true,nil,nil,4)
assert(not footerLabel,"A lone longarm must not enable the empty bottom card")
runEvent("double_trouble:wheel:state",6)
step(2)
assert(footerLabel=="Equip Dual Wield","A lone holstered longarm appears on the left card")
hold(12)
selected,slot9=rifle,0
wheel(false)
step(6)
assert(visible and mirror,"The lone longarm can equip Dual Wield from the left card")
assertGrip(rifle)
wheel(true,nil,nil,6)
assert(footerLabel=="Unequip Dual Wield","A lone drawn longarm keeps its left card with empty holsters")
hold(12)
wheel(false)
step(6)
assert(not visible and not mirror,"The left card can unequip a lone drawn longarm")

wheel(true,nil,nil,6)
assert(footerLabel=="Equip Dual Wield")
unload()
assert(not footerLabel)
wheel(false)
print("VISE mock OK: native sidearm and longarm footer, fixed mounts, per-instance settings and interaction pause")
