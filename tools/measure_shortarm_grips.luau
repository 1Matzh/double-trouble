-- Double Trouble
-- Copyright (c) 2026 1Matzh. All rights reserved.
-- Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
-- See LICENSE in the repository or the release package for the full terms.

-- VISE development test. Press F3 in free roam to measure the game's stock
-- shortarms on the playable character in a disposable test save.
-- The test is excluded from the mod package.
local WeaponHelpers=require("weapon_helpers")
local uniqueVariants=require("shortarm_variants")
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
    0x5AAE9333,0x6AF53031,
}
local calibrationEvent="double_trouble:calibration"
local shortarmPoints={0,2,3}
local guidBuffer=buffer.create(16)
local emptyGuid=string.rep("\0",16)
local testCopyRemoveReason=0x8C646009 -- Stock inventory removal reason on 1.0.2.1.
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
    local queue,known,baseSpecs={},{},{}
    local function add(id)
        if not known[id] and not excludedSpecs[id] and call("WEAPON::IS_WEAPON_VALID","u32->b",id)
           and call("WEAPON::_IS_WEAPON_A_SHORTARM","u32->b",id) then
            known[id]=true
            table.insert(baseSpecs,id)
            table.insert(queue,{spec=id})
        end
    end
    for _,id in ipairs(catalog) do add(id) end
    for _,id in ipairs(WeaponHelpers.list()) do add(id) end
    if #baseSpecs==0 then return end
    for _,id in ipairs(baseSpecs) do
        local family=uniqueVariants[id]
        if not family then continue end
        for _,variant in ipairs(family.variants) do
            local wanted={[variant.id]=true}
            for _,mod in ipairs(variant.mods) do wanted[mod]=true end
            local extras={}
            for _,slot in ipairs(family.slots) do
                local used=false
                for _,mod in ipairs(slot) do
                    if wanted[mod] then used=true break end
                end
                if used then
                    for _,mod in ipairs(slot) do
                        if not wanted[mod] then table.insert(extras,mod) end
                    end
                end
            end
            table.insert(queue,{spec=id,variant=variant,extras=extras})
        end
    end
    return queue,#baseSpecs
end

local function hasMod(source,mod)
    return call("WEAPON::_IS_WEAPON_MOD_ON_WEAPON_OBJECT","h,u32->b",source,mod)
end

local function modArray(mods)
    local data=buffer.create(40+4*#mods)
    buffer.writeu32(data,8,#mods)
    buffer.writeu32(data,16,4)
    for i,mod in ipairs(mods) do buffer.writeu32(data,40+4*(i-1),mod) end
    return data
end

local function variantChanges(entry,source)
    local remove,add={},{}
    for _,mod in ipairs(entry.extras) do
        if hasMod(source,mod) then table.insert(remove,mod) end
    end
    for _,mod in ipairs(entry.variant.mods) do
        if not hasMod(source,mod) then table.insert(add,mod) end
    end
    return remove,add
end

local function identifyOwnedVariant(spec,source)
    local family=uniqueVariants[spec]
    if not family then return end
    local best=nil
    for _,variant in ipairs(family.variants) do
        if hasMod(source,variant.id) then return variant end
        local complete=true
        for _,mod in ipairs(variant.mods) do
            if not hasMod(source,mod) then complete=false break end
        end
        if complete and (not best or #variant.mods>#best.mods) then best=variant end
    end
    return best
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

local function guidAt(player,point)
    if not call("WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT","h,buf,i32,b->b",player,guidBuffer,point,false) then return end
    local guid=buffer.tostring(guidBuffer)
    if guid~=emptyGuid then return guid end
end

local function carriedGuids(player)
    local guids={}
    for _,point in ipairs(shortarmPoints) do
        local guid=guidAt(player,point)
        if guid then guids[guid]=true end
    end
    return guids
end

local function weaponSpec(object)
    if object and vise.native.handle_valid(object) and call("ENTITY::DOES_ENTITY_EXIST","h->b",object) then
        return call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",object)
    end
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
    local queue,bases=eligibleShortarms()
    if not queue then log("No eligible shortarms were found in the game catalog.") return end
    run={player=player,bag=bag,queue=queue,index=0,success=0,nextRead=0,testCopies={}}
    reportStatus()
    log(string.format("Queued %d configurations (%d shortarms, %d unique variants). The test can change inventory weapons.",
        #queue,bases,#queue-bases))
end

local function advance(now)
    while true do
        run.index+=1
        local entry=run.queue[run.index]
        if not entry then
            finish(string.format("Finished with %d/%d player one-hand captures.",run.success,#run.queue))
            return
        end
        local id=entry.spec
        local label=if entry.variant then string.format("%08X variant %08X",id,entry.variant.id)
                    else string.format("%08X",id)
        log(string.format("Testing %d/%d: %s.",run.index,#run.queue,label))
        local player=run.player
        local alreadyOwned=not entry.variant and call("WEAPON::HAS_PED_GOT_WEAPON","h,u32,i32,b->b",player,id,0,false)
        if entry.variant or alreadyOwned or call("VISE::_GIVE_ITEM_TO_PED","h,u32,i32,i32->i32",player,id,1,2)==1 then
            run.entry,run.label,run.source,run.candidate,run.samples=entry,label,nil,nil,0
            run.variantStage,run.variantRetryUntil=1,nil
            run.preexistingGuids,run.preexistingSource,run.copyGuid,run.retiringGuid=nil,nil,nil,nil
            run.copyConfirmed,run.copyInSlot=false,false
            run.deadline,run.nextEquip,run.nextRead=now+(if entry.variant then 14 else 9),now+.5,now+.10
            run.waiting="Waiting for the weapon to draw."
            if entry.variant then
                local copy=run.testCopies[id]
                if copy and carriedGuids(player)[copy] then
                    call("WEAPON::_REMOVE_WEAPON_FROM_PED_BY_GUID","h,buf,u32->i32",
                        player,buffer.fromstring(copy),testCopyRemoveReason)
                    run.retiringGuid=copy
                    run.waiting="The previous test copy did not leave the weapon slots."
                end
            elseif not alreadyOwned then
                log(string.format("Requested a test copy of base weapon %08X.",id))
            end
            return
        end
        log(string.format("Skipped %s. The game refused the test weapon.",label))
    end
end

local function requestVariantCopy(now,player,entry)
    local guids=carriedGuids(player)
    if run.retiringGuid and guids[run.retiringGuid] then return true end
    run.preexistingGuids=guids
    run.preexistingSource=call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",player,0)
    if call("VISE::_GIVE_ITEM_TO_PED","h,u32,i32,i32->i32",player,entry.spec,1,2)~=1 then return false end
    run.waiting="The requested copy did not appear as a new weapon instance."
    run.nextEquip=now+.5
    log(string.format("Requested a fresh base weapon for %s.",run.label))
    return true
end

local function freshDrawnCopy(now,player,entry,source,drawn)
    local guid=if drawn and source~=run.preexistingSource then guidAt(player,0) else nil
    if guid and not run.preexistingGuids[guid] and (not run.copyGuid or guid==run.copyGuid) then
        run.testCopies[entry.spec]=guid
        if not run.copyConfirmed then log("Confirmed a new weapon instance for "..run.label..".") end
        run.copyGuid=guid
        run.copyConfirmed=true
        return true
    end
    if now<run.nextEquip then return false end
    run.nextEquip=now+1
    for _,point in ipairs(shortarmPoints) do
        local candidate=guidAt(player,point)
        if not candidate or run.preexistingGuids[candidate] or (run.copyGuid and candidate~=run.copyGuid) then continue end
        local object=call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",player,point)
        if weaponSpec(object)~=entry.spec then continue end
        if not run.copyInSlot then log(string.format("Found a new weapon in slot %d for %s.",point,run.label)) end
        run.copyInSlot=true
        run.testCopies[entry.spec]=candidate
        if drawn then
            -- The hash-based equip can prefer the old instance of this spec.
            call("WEAPON::SET_CURRENT_PED_WEAPON_BY_GUID","h,buf,b,i32,b,b,i32->",
                player,buffer.fromstring(candidate),true,0,false,false,4)
            return false
        end
        break
    end
    if call("WEAPON::HAS_PED_GOT_WEAPON","h,u32,i32,b->b",player,entry.spec,0,false) then
        call("WEAPON::SET_CURRENT_PED_WEAPON","h,u32,b,i32,b,b,i32->",
            player,entry.spec,true,0,false,false,4)
    end
    return false
end

local function describeMods(mods)
    local ids={}
    for _,mod in ipairs(mods) do table.insert(ids,string.format("%08X",mod)) end
    return table.concat(ids,",")
end

local function configureVariant(now,entry,source)
    local remove,add=variantChanges(entry,source)
    if #remove==0 and #add==0 then return true end
    run.waiting=string.format("Unverified components. Missing [%s]. Conflicting [%s].",
        describeMods(add),describeMods(remove))
    run.candidate,run.samples=nil,0

    -- Give the native unique modifier a chance to resolve its own recipe.
    -- The explicit components cover variants that only expose the recipe.
    local stage=run.variantStage
    if (stage==1 or stage==3) and #remove>0 then
        call("WEAPON::_REMOVE_WEAPON_OBJECT_COMPONENTS","h,buf->b",source,modArray(remove))
        run.variantStage=stage+1
    elseif stage<=2 then
        call("WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS","h,buf->b",source,modArray({entry.variant.id}))
        run.variantStage=3
    elseif stage<=4 then
        if #add>0 then call("WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS","h,buf->b",source,modArray(add)) end
        run.variantStage,run.variantRetryUntil=5,now+2
    elseif now>=run.variantRetryUntil then
        return false,true
    end
    run.nextRead=now+.65
    return false,false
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
    local ped,entry=run.player,run.entry
    local id=entry.spec
    if now>=run.deadline then
        log(string.format("Skipped %s. %s",run.label,run.waiting))
        advance(now)
        return
    end
    if entry.variant and not run.preexistingGuids then
        if not requestVariantCopy(now,ped,entry) then
            log(string.format("Skipped %s. The game refused the new test copy.",run.label))
            advance(now)
        end
        return
    end
    local source=call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",ped,0)
    local drawn=weaponSpec(source)==id
    if entry.variant and not freshDrawnCopy(now,ped,entry,source,drawn) then
        run.waiting=if run.copyInSlot then "A new weapon reached the holster but was not drawn."
                    else "No new weapon instance was confirmed in the carry slots."
        run.source,run.candidate,run.samples=nil,nil,0
        return
    end
    if not drawn or not call("ENTITY::IS_ENTITY_VISIBLE","h->b",source) then
        run.waiting=if drawn then "The weapon entity stayed invisible." else "The weapon did not draw."
        run.source,run.candidate,run.samples=nil,nil,0
        if not entry.variant and now>=run.nextEquip and call("WEAPON::HAS_PED_GOT_WEAPON","h,u32,i32,b->b",ped,id,0,false) then
            call("WEAPON::SET_CURRENT_PED_WEAPON","h,u32,b,i32,b,b,i32->",ped,id,true,0,false,false,4)
            run.nextEquip=now+1
        end
        return
    end
    run.waiting="No stable grip was measured on the visible weapon."
    if source~=run.source then
        run.source,run.candidate,run.samples=source,nil,0
        run.variantStage,run.variantRetryUntil=1,nil
        run.nextRead=now+.65
        return
    end
    if entry.variant then
        local ready,exhausted=configureVariant(now,entry,source)
        if exhausted then
            log(string.format("Skipped %s. %s",run.label,run.waiting))
            advance(now)
        end
        if not ready then return end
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
    local left={call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",ped,leftHand,0,0,0)}
    local right={call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",ped,rightHand,0,0,0)}
    local between=delta(left,right)
    local wristDistance=math.sqrt(dot(between,between))
    local separateHands=wristDistance>=.20
    if run.index<=2 or not separateHands then
        log(string.format("Pose %s: wrists %.1f cm apart (%s).",
            run.label,wristDistance*100,if separateHands then "separate" else "close"))
    end
    if separateHands then
        run.success+=1
        local variant=entry.variant or identifyOwnedVariant(id,source)
        local values=string.format("{%.4f,%.4f,%.4f,%.4f,%.4f,%.4f}",
            grip[1],grip[2],grip[3],grip[4],grip[5],grip[6])
        if variant then
            local model=call("ENTITY::GET_ENTITY_MODEL","h->u64",source)
            log(string.format("Measured player one-hand variant [0x%08X][0x%08X]=%s model=%s",
                id,variant.id,values,tostring(model)))
            if not entry.variant then log("The owned weapon matched a unique configuration; no base grip was recorded.") end
        else
            local row=string.format("[0x%08X]=%s,",id,values)
            local reference=referenceGrips[id]
            if reference then
                log((if referenceMatches(grip,reference) then "Reference matched. " else "One-hand grip differs from the existing reference. ")..row)
            end
            log("Measured player one-hand "..row)
        end
    else
        log(string.format("Skipped %s. Wrists did not separate in the sampled pose.",run.label))
    end
    advance(now)
end

vise.on_tick(function()
    if vise.input.just_pressed("F3") then toggleRequested=true end
    if not run and not toggleRequested then return end
    if not vise.native.available() then return end
    local player=call("PLAYER::PLAYER_PED_ID","->h")
    if toggleRequested then
        toggleRequested=false
        if run then finish(string.format("Test cancelled at %d/%d after %d captures.",run.index,#run.queue,run.success))
        else start(player) end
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
    elseif run.entry then sample(now)
    else advance(now) end
end)

log("Press F3 in free roam to start or cancel the player one-hand test.")
