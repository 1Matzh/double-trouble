-- VISE development test. Use the F3 menu in free roam to measure the game's stock
-- shortarms on the playable character in a disposable test save.
-- The test is excluded from the mod package.
local WeaponHelpers=require("weapon_helpers")
local call=vise.native.call
local rightHand=0xB35ABA83-4294967296
local leftHand=0xA49BBD43-4294967296
local excludedSpecs={[0x893068AE]=true,[0x62725AA5]=true,[0xD17E2826]=true} -- Metal detector and legacy mod items
local referenceGrips={
    [0x362C337E]={.1025,.0340,.0331,-1.1079,-2.3614,-2.3914},
    [0x241C85A2]={.1083,.0494,.0292,-1.2665,-2.5267,-2.6092},
}
-- The VISE Menu catalog and stock carry profiles cover runner versions
-- where the weapon-info enumerator is unavailable.
local catalog={
    0x362C337E,0x241C85A2, -- ES9 and W-10 reference weapons must run first
    0x63701876,0x29EB8AE0,0xB46F4EFE,0x5875B5DC,0x58A6DAA2,0x9FCAD864,0xA0F6D6A7,0x7F0243FE,
    0x63900E61,0xB0942FB7,0x796A1F2A,0xA96D4140,0x40C2BFB8,
    0x78F78BAD,0x5EA6E528,0x3B209582,0x42A2194A,0x9B877501,0xEDDA1BF8,0x817F229B,
    0xF591E1D5,0xCECD88AB,
}
local calibrationEvent="double_trouble:calibration"
local run
local toggleRequested=false

local function reportStatus()
    vise.events.emit(calibrationEvent..":status",run~=nil)
end

vise.events.on(calibrationEvent..":query",reportStatus)
vise.events.on(calibrationEvent..":toggle",function() toggleRequested=true end)

local function log(message)
    vise.log("[DTcalibrate] "..message)
end

local function dot(a,b)
    return a[1]*b[1]+a[2]*b[2]+a[3]*b[3]
end

local function delta(a,b)
    return {a[1]-b[1],a[2]-b[2],a[3]-b[3]}
end

local function cross(a,b)
    return {a[2]*b[3]-a[3]*b[2],a[3]*b[1]-a[1]*b[3],a[1]*b[2]-a[2]*b[1]}
end

local function axis(point,origin)
    local direction=delta(point,origin)
    local length=math.sqrt(dot(direction,direction))
    if not (length>.8 and length<1.2) then return end
    return {direction[1]/length,direction[2]/length,direction[3]/length},length
end

local function measure(player,source)
    local function hand(x,y,z)
        return {call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",player,rightHand,x,y,z)}
    end
    local function model(x,y,z)
        return {call("ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS","h,v3->v3",source,x,y,z)}
    end
    local pivot=hand(0,0,0)
    local hx,sx=axis(hand(1,0,0),pivot)
    local hy,sy=axis(hand(0,1,0),pivot)
    local hz,sz=axis(hand(0,0,1),pivot)
    if not hx or not hy or not hz or dot(cross(hx,hy),hz)<.99 then return end
    local origin=model(0,0,0)
    local offset=delta(origin,pivot)
    if not (dot(offset,offset)<.25^2) then return end
    local function reflect(v)
        return {dot(hx,v),dot(hy,v),-dot(hz,v)}
    end
    -- Reflect the right hand's local Z and the model's lateral Y to get
    -- a proper rotation for the original (unreflected) model in the left hand.
    local mx,my=axis(model(1,0,0),origin),axis(model(0,-1,0),origin)
    if not mx or not my or math.abs(dot(mx,my))>.01 then return end
    local x,y=reflect(mx),reflect(my)
    local z=cross(x,y)
    local rx=math.asin(math.clamp(y[3],-1,1))
    local ry,rz=0,math.atan2(x[2],x[1])
    if math.abs(y[3])<.999999 then
        ry,rz=math.atan2(-x[3],z[3]),math.atan2(-y[1],y[2])
    end
    local p=reflect(offset)
    return {p[1]/sx,p[2]/sy,p[3]/sz,rx,ry,rz,x=x,y=y}
end

local function eligibleShortarms()
    local queue,known={},{}
    local function add(id)
        if not known[id] and not excludedSpecs[id] and call("WEAPON::IS_WEAPON_VALID","u32->b",id)
           and call("WEAPON::_IS_WEAPON_A_SHORTARM","u32->b",id) then
            known[id]=true
            table.insert(queue,id)
        end
    end
    for _,id in ipairs(catalog) do add(id) end
    for _,id in ipairs(WeaponHelpers.list()) do add(id) end
    if not (known[catalog[1]] and known[catalog[2]]) then return end
    return queue
end

local function finish(message)
    run=nil
    reportStatus()
    log(message)
end

local function leftHandBag(player)
    local bag=call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND","h->h",player)
    if bag and vise.native.handle_valid(bag) and call("ENTITY::DOES_ENTITY_EXIST","h->b",bag)
       and call("ENTITY::GET_CARRIABLE_ENTITY_STATE","h->u32",bag)==5 then return bag end
end

local function start(player)
    if not (player and vise.native.handle_valid(player))
       or call("PED::IS_PED_DEAD_OR_DYING","h,b->b",player,true)
       or call("CAMERA::IS_SCREEN_FADED_OUT","->b")
       or call("PED::IS_PED_IN_ANY_VEHICLE","h,b->b",player,false) then
        log("Load into free roam on foot before starting the test.")
        return
    end
    local bag=leftHandBag(player)
    if not bag then log("Hold a bag in the left hand before starting the test.") return end
    local queue=eligibleShortarms()
    if not queue then log("The two reference weapons are unavailable.") return end
    run={player=player,bag=bag,queue=queue,index=0,success=0,nextRead=0}
    reportStatus()
    log(string.format("Queued %d shortarms on the playable character. The test can replace inventory weapons.",#queue))
end

local function advance(now)
    while true do
        run.index+=1
        local id=run.queue[run.index]
        if not id then
            finish(string.format("Finished with %d/%d player one-hand captures.",run.success,#run.queue))
            return
        end
        log(string.format("Testing %d/%d: %08X.",run.index,#run.queue,id))
        local player=run.player
        if call("WEAPON::HAS_PED_GOT_WEAPON","h,u32,i32,b->b",player,id,0,false)
           or call("VISE::_GIVE_ITEM_TO_PED","h,u32,i32,i32->i32",player,id,1,2)==1 then
            run.id,run.source,run.candidate,run.samples=id,nil,nil,0
            run.deadline,run.nextEquip,run.nextRead=now+9,now+.5,now+.10
            run.waiting="Waiting for the weapon to draw."
            return
        end
        log(string.format("Skipped %08X. The game refused the test weapon.",id))
    end
end

local function referenceMatches(grip,reference)
    local shift=delta(grip,reference)
    if dot(shift,shift)>.012^2 then return false end
    for i=4,6 do
        if math.cos(grip[i]-reference[i])<math.cos(.07) then return false end
    end
    return true
end

local function sample(now)
    local ped,id=run.player,run.id
    if now>=run.deadline then
        log(string.format("Skipped %08X. %s",id,run.waiting))
        advance(now)
        return
    end
    local source=call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",ped,0)
    local drawn=source and vise.native.handle_valid(source) and call("ENTITY::DOES_ENTITY_EXIST","h->b",source)
        and call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",source)==id
    if not drawn or not call("ENTITY::IS_ENTITY_VISIBLE","h->b",source) then
        run.waiting=if drawn then "The weapon entity stayed invisible." else "The weapon did not draw."
        run.source,run.candidate,run.samples=nil,nil,0
        if now>=run.nextEquip and call("WEAPON::HAS_PED_GOT_WEAPON","h,u32,i32,b->b",ped,id,0,false) then
            call("WEAPON::SET_CURRENT_PED_WEAPON","h,u32,b,i32,b,b,i32->",ped,id,true,0,false,false,4)
            run.nextEquip=now+1
        end
        return
    end
    run.waiting="No stable grip was measured on the visible weapon."
    if source~=run.source then
        run.source,run.candidate,run.samples=source,nil,0
        run.nextRead=now+.65
        return
    end
    if call("ENTITY::GET_ENTITY_SPEED","h->f32",ped)>.18 or call("PED::_IS_PED_AIMING","h->b",ped)
       or call("PED::IS_PED_RELOADING","h->b",ped) then
        run.waiting="No stable neutral stance was measured. Stand still with the weapon lowered."
        run.candidate,run.samples=nil,0
        return
    end
    local grip=measure(ped,source)
    if not grip then
        run.candidate,run.samples=nil,0
        return
    end
    local candidate=run.candidate
    local shift=candidate and delta(grip,candidate)
    if not (shift and dot(shift,shift)<=.003^2 and dot(grip.x,candidate.x)>.999
            and dot(grip.y,candidate.y)>.999) then
        run.candidate,run.samples=grip,1
        return
    end
    run.samples+=1
    if run.samples<5 then return end
    local values=string.format("[0x%08X]={%.4f,%.4f,%.4f,%.4f,%.4f,%.4f},",
        id,grip[1],grip[2],grip[3],grip[4],grip[5],grip[6])
    local left={call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",ped,leftHand,0,0,0)}
    local right={call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",ped,rightHand,0,0,0)}
    local between=delta(left,right)
    local wristDistance=math.sqrt(dot(between,between))
    local separateHands=wristDistance>=.20
    if run.index<=2 or not separateHands then
        log(string.format("Pose %08X: wrists %.1f cm apart (%s).",
            id,wristDistance*100,if separateHands then "separate" else "close"))
    end
    if separateHands then
        run.success+=1
        local reference=referenceGrips[id]
        if reference then
            log((if referenceMatches(grip,reference) then "Reference matched. " else "One-hand grip differs from the existing reference. ")..values)
        end
        log("Measured player one-hand "..values)
    else
        log(string.format("Skipped %08X. Wrists did not separate in the sampled pose.",id))
    end
    advance(now)
end

vise.on_tick(function()
    if not run and not toggleRequested then return end
    if not vise.native.available() then return end
    local player=call("PLAYER::PLAYER_PED_ID","->h")
    if toggleRequested then
        toggleRequested=false
        if run then finish("Test cancelled.") else start(player) end
    end
    if not run then return end
    if player~=run.player or call("CAMERA::IS_SCREEN_FADED_OUT","->b")
       or call("PED::IS_PED_DEAD_OR_DYING","h,b->b",player,true)
       or call("PED::IS_PED_IN_ANY_VEHICLE","h,b->b",player,false) then
        finish("Test aborted after leaving the current scene.")
        return
    end
    local now=vise.time.clock()
    if now<run.nextRead then return end
    run.nextRead=now+.10
    if leftHandBag(player)~=run.bag then
        finish("Test stopped because the original bag left the left hand.")
    elseif run.id then sample(now)
    else advance(now) end
end)

log("Automatic player one-hand test available in the F3 diagnostics menu.")
