local es9,compact,knife=0x362C337E,0x241C85A2,0x4321
local k17,unmeasured=0x5875B5DC,0x5AAE9333
local legacy=0x893068AE
local ped,source,ordinary,secondPistol,clone,apple="ped","source","other","second pistol","clone","apple"
local selected,slot2,slot3=es9,0,compact
local selectedInstance,firstInstance,secondInstance
local handInstance
local attached,visible,ready,mirror,closed=false,false,false,false,false
local offhand,task,keys=nil,false,{}
local tick,render,unload
local events,logs,labels={},{},{}
local footerLabel
local footerProgress=0
local footerLabels={"Equip Dual Wield","Unequip Dual Wield"}
local builds,deletes,pauses=0,0,0
local calibrationRequests=0
local attachmentCount,lastGrip=0,nil
local expectedGrips={
    [es9]={.1025,.0340,.0331,-1.1079,-2.3614,-2.3914},
    [compact]={.1083,.0494,.0292,-1.2665,-2.5267,-2.6092},
    [k17]={.1325,.0325,.0438,-1.1079,-2.3615,-2.3915},
}
local now=0
local function runEvent(name,value)
    assert(events[name],name)(value)
end

local types={[source]=es9,[ordinary]=compact,[secondPistol]=es9,[clone]=es9}
local defaultInstances={[es9]=string.rep("K",16),[compact]=string.rep("D",16),
    [k17]=string.rep("P",16),[unmeasured]=string.rep("U",16)}
local actualClone=string.rep("R",16)
local function isClone(h) return h==actualClone end

local function drawnWeapon()
    if selected==compact or selected==k17 or selected==unmeasured then return ordinary end
    if selected==es9 then return if secondInstance and selectedInstance==secondInstance then secondPistol else source end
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
        just_pressed=function(k) return keys[k]=="pressed" end,
        pad_just_pressed=function() return false end,
        pad_axis=function() return 0 end,
    },
    events={
        on=function(name,callback) events[name]=callback end,
        emit=function(name,value)
            if name=="double_trouble:calibration:query" then
                runEvent("double_trouble:calibration:status",false)
                return
            end
            if name=="double_trouble:calibration:toggle" then
                calibrationRequests+=1
                return
            end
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
                deletes+=1
            elseif value==1 and not ready then
                ready=true
                types[clone]=selected
                builds+=1
                runEvent("double_trouble:replica:ready",string.rep("52",16))
            elseif value==2 then
                assert(attached and ready)
                visible=true
            elseif value==3 then visible=false pauses+=1 end
        end,
    },
    ui={
        on_hud=function(fn) render=fn end,
        viewport_size=function() return 1920,1080 end,
        available=function() return true end,
        draw_line=function() end,
        draw_rect=function() end,
        draw_rect_outline=function() end,
        draw_text=function(_,_,label) table.insert(labels,label) end,
    },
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
            if name=="ENTITY::DOES_ENTITY_EXIST" then return a==ped or a==source or a==ordinary or a==secondPistol or a==apple or (isClone(a) and ready) end
            if name=="WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX" then
                if b==0 then return drawnWeapon() end
                if b==2 then return if slot2==es9 then source elseif slot2==compact or slot2==k17 or slot2==unmeasured then ordinary else nil end
                if b==3 then return if slot3==es9 then secondPistol elseif slot3==compact then ordinary else nil end
            end
            if name=="WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT" then
                local instance=if c==0 then handInstance or selectedInstance or defaultInstances[selected]
                    elseif c==2 then firstInstance or defaultInstances[slot2]
                    else secondInstance or defaultInstances[slot3]
                if instance then buffer.writestring(b,0,instance) end
                return instance~=nil
            end
            if name=="WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT" then return types[if isClone(a) then clone else a] end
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
    for _=1,n do now+=.05 tick(.05) keys.Q=nil keys.F3=nil end
end
local function wheel(open,x,y)
    runEvent("double_trouble:wheel",open)
    if x then runEvent("double_trouble:wheel:cursor",{x,y}) end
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
wheel(true,.413,.225)
render()
assert(#labels==0, "The weapon wheel must not draw a custom prompt")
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
wheel(true,.413,.225)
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
wheel(true,.413,.225)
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
wheel(true,.413,.225)
assert(not mirror and not visible)
assert(footerLabel=="Unequip Dual Wield")
hold(12)
assert(footerLabel=="Equip Dual Wield", "Unequip must update the command while the wheel is open")
wheel(false)
step(10)
assert(not mirror and not visible and deletes==1)

wheel(true,.559,.331)
hold(12)
wheel(false)
step(20)
assert(builds==1, "A different closed-wheel selection must discard the hold")
wheel(true,.559,.331)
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

wheel(true,.413,.225)
keys.Q="pressed"
step(1)
assert(not footerLabel, "The native command must stay off the Items tab")
assert(footerProgress==0)
hold(12)
selected=es9
wheel(false)
step(12)
assert(builds==2, "The Items tab must never create a replica")
wheel(true,.413,.225)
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
wheel(true,.413,.225)
runEvent("double_trouble:wheel:state",16)
step(1)
assert(not footerLabel, "The native command must stay out of Customize")
hold(12)
wheel(false)
step(12)
assert(builds==3 and not mirror, "The shortcut must leave the native Customize actions alone")
wheel(true,.559,.331)
hold(12)
wheel(false)
step(20)
assert(builds==3 and not mirror, "Closing on a different instance must discard the hold")
wheel(true,.413,.225)
hold(12)
wheel(false)
step(12)
assert(builds==4 and mirror)

selectedInstance=secondInstance
step(12)
assert(builds==4 and not mirror, "Equipping an identical model must leave its setting untouched")
wheel(true,.413,.225)
assert(footerLabel=="Unequip Dual Wield")
runEvent("double_trouble:wheel:state",1)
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
assertGrip(es9)
selectedInstance=firstInstance
step(2)
assert(builds==6 and mirror and visible, "Both instances reuse the model's grip and keep independent settings")
assertGrip(es9)
wheel(true,.413,.225)
hold(12)
wheel(false)
step(12)
assert(builds==6 and not mirror)
selectedInstance=secondInstance
step(12)
assert(builds==7 and mirror, "Disabling one instance must leave the other enabled")
selected,slot2,slot3=unmeasured,unmeasured,0
firstInstance,secondInstance,selectedInstance=nil,nil,nil
types[ordinary]=unmeasured
local buildsBefore=builds
wheel(true,.413,.225)
assert(not footerLabel, "An unmeasured shortarm must not offer Dual Wield")
hold(12)
assert(not footerLabel and footerProgress==0)
wheel(false)
step(6)
assert(builds==buildsBefore and not visible and not mirror, "An unmeasured shortarm must not draw a replica")
selected,slot2=k17,k17
types[ordinary]=k17
wheel(true,.413,.225)
assert(footerLabel=="Equip Dual Wield", "The K17 must be eligible after importing its one-hand grip")
hold(12)
wheel(false)
step(6)
assert(builds==buildsBefore+1 and visible and mirror)
assertGrip(k17)
selected,slot2=es9,es9
wheel(true,.413,.225)
assert(footerLabel)
unload()
assert(not footerLabel)
wheel(false)
keys.F3="pressed"
step(1)
keys.DOWN="pressed"
step(5)
keys.DOWN=nil
keys.ENTER="pressed"
step(1)
keys.ENTER=nil
assert(calibrationRequests==1, "F3 must start the optional calibration through its own menu row")
print("VISE mock OK: native footer states, fixed weapon grips and per-instance settings, interaction pause, death and no inventory mutation")
