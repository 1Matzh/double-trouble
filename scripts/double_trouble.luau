-- Double Trouble 0.5.9-dev. VISE 0.6.2, story catalog 1.0.2.1.
local function log(s)
    vise.log("[Double Trouble] " .. s)
end

-- Registration is independent of ownership.
local proposals = {
    short = "weaponspec_double_trouble_short_default",
    long = "weaponspec_double_trouble_long_default",
}
local function keyValid(id)
    return vise.native.call("ITEMDATABASE::_ITEMDATABASE_IS_KEY_VALID", "u32,i32->b", id, 0)
end

local function probe(label, id)
    local inCatalog = keyValid(id)
    local inWeapons = vise.native.call("WEAPON::IS_WEAPON_VALID", "u32->b", id)
    log(string.format("%s id=%08X item=%s weapon=%s", label,id,tostring(inCatalog),tostring(inWeapons)))
end

local function category(id)
    if vise.native.call("WEAPON::_IS_WEAPON_A_SHORTARM", "u32->b", id) then return "short" end
    if vise.native.call("WEAPON::_IS_WEAPON_A_LONGARM", "u32->b", id) then return "long" end
    return "other"
end

local function attached(ped, inventory, point)
    local guid = buffer.create(16)
    if not vise.native.call("WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT", "h,buf,i32,b->b", ped, guid, point, false) then
        return "-"
    end
    -- shared 00F35E / 00F369: output occupies 8 cells. 0DBF7D classifies the
    -- 32-bit item at +0x10. A GUID's type query instead returned a shared tag.
    local record = buffer.create(64)
    if not vise.native.call("INVENTORY::INVENTORY_GET_INVENTORY_ITEM", "i32,buf,buf,b->b",inventory,guid,record,false) then
        return "unresolved"
    end
    for offset=0,12,4 do
        if buffer.readu32(guid,offset) ~= buffer.readu32(record,offset) then return "guid-mismatch" end
    end
    local id = buffer.readu32(record,16)
    if id == 0 then return "no-id" end
    if not keyValid(id) then return string.format("%08X/unknown",id) end
    local family=category(id)
    return string.format("%08X/%s",id,family),id,family
end

local function owns(ped,inventory,id)
    local quantity=vise.native.call("INVENTORY::_INVENTORY_GET_ITEM_QUANTITY_WITH_ITEMID","i32,u32,b->u64",inventory,id,true)
    local count=tonumber(string.gsub(tostring(quantity),"^0[xX]",""),16)
    assert(count and count>=0 and count<65536,"invalid inventory count")
    local has=vise.native.call("WEAPON::HAS_PED_GOT_WEAPON","h,u32,i32,b->b",ped,id,-1,false)
    return count>0 or has, count, has
end

local variants={{"short",0x893068AE},{"long",0x62725AA5}}
-- A receipt from another process is not evidence for the loaded save.
local attempted=vise.hot.take() or {}
vise.hot.keep(function() return attempted end)
local unlockName="Double Trouble"
local unlockToken="DT1:893068AE,62725AA5"
local function saveUnlocks(s)
    if s.unlocked or s.ticks%8~=0 or s.ticks<40 then return end
    local generation,payload,err=vise.gameui.save_get(unlockName)
    if type(generation)~="number" or generation~=attempted.generation or err then return end
    if payload==unlockToken then
        log("armory unlocks restored generation="..generation)
        s.unlocked=true
    elseif payload~=nil then
        log("armory unknown save version preserved")
        s.unlocked=true
    else
        local ok,reason=vise.gameui.save_set(unlockName,generation,unlockToken)
        if ok then
            log("armory unlocks staged for next story save generation="..generation)
            s.unlocked=true
        elseif not s.saveWarning then
            log("armory unlock pending "..tostring(reason))
            s.saveWarning=true
        end
    end
end
local function receipt(inventory,family)
    return "armory_"..tostring(inventory).."_"..family
end

local function remember(key,status)
    attempted[key]=status
end
local function validated()
    if not keyValid(0x362C337E) or category(0x362C337E)~="short" then return "control" end
    for _,pair in ipairs(variants) do
        local family,id=pair[1],pair[2]
        if vise.joaat(proposals[family])~=id then return family.." hash mismatch" end
        if not keyValid(id) then return family.." missing in catalog_sp" end
        if not vise.native.call("WEAPON::IS_WEAPON_VALID","u32->b",id) then return family.." missing in weapon_metadata" end
        local actual=category(id)
        if actual~=family then return family.." category="..actual end
    end
    if not vise.native.resolve("VISE::_GIVE_ITEM_TO_PED") then return "VISE store unavailable" end
    return nil
end

local function storeNext(s,ped,inventory,slots)
    if s.done and (s.unlocked or s.blocked) then return end
    s.ticks+=1
    if s.ticks<s.waitTicks or s.ticks%4~=0 then return end
    if not vise.native.call("ENTITY::DOES_ENTITY_EXIST","h->b",ped) then return end
    local reason=validated()
    if reason then
        if s.blocked~=reason then log("armory blocked: "..reason) end
        s.blocked=reason
        if s.ticks>=240 then s.done=true end
        return
    end
    saveUnlocks(s)
    if s.done then return end
    local family,id=variants[s.index][1],variants[s.index][2]
    local key=receipt(inventory,family)
    local present,count,has=owns(ped,inventory,id)
    for _,point in ipairs({0,1,2,3,9,10}) do
        if slots[point]==id then present=true end
    end
    if present then
        s.rejected=0
        remember(key,"seen")
        log(string.format("armory %s owned count=%d has=%s",family,count,tostring(has)))
        s.index+=1
        s.pending=nil
        s.done=s.index>#variants
        return
    end
    -- A stored item can be absent from both ped queries until equipped.
    -- An accepted request prevents duplicate deliveries, but is not proof of ownership.
    if attempted[key] then
        if s.pending and s.ticks-s.pending<12 then return end
        log("armory "..family.." receipt="..tostring(attempted[key]).." skipped repeat")
        s.index+=1
        s.pending=nil
        s.done=s.index>#variants
        return
    end
    -- VISE fit 3 stores the item without changing equipped slots.
    local result=vise.native.call("VISE::_GIVE_ITEM_TO_PED","h,u32,i32,i32->i32",ped,id,1,3)
    log("armory "..family.." store request="..tostring(result))
    if result==1 then
        s.rejected=0
        remember(key,"accepted")
        s.pending=s.ticks
    else
        s.rejected=(s.rejected or 0)+1
        if s.rejected<3 then
            s.ticks=s.waitTicks-8
        else
            log("armory "..family.." refused; continuing")
            s.rejected=0
            s.index+=1
            s.done=s.index>#variants
        end
    end
end

-- Each catalog entry is a native duplicate of one spec. Never substitute
-- a low-detail world prop when the two specs are incompatible.
local pairsByFamily={
    short={2,3,0x893068AE,0x362C337E,"CC576A68D33D7E54"},
    long={9,10,0x62725AA5,0xA4C51AAE,"0F7C9AB52274E539"},
}
local function loadIcon(pair)
    local name=string.format("%08X",pair[4])
    local key,why=vise.gameui.picture_load("double_trouble_icons/"..name..".png","dt_pair_"..name)
    if not key then return false,why end
    log("direct picture "..name.." key="..tostring(key).." expected="..pair[5])
    return true
end

local wheel=vise.joaat("INPUT_OPEN_WHEEL_MENU")
local wheelDown,navTime=false,0
local function exists(h)
    return h~=nil and vise.native.handle_valid(h) and vise.native.call("ENTITY::DOES_ENTITY_EXIST","h->b",h)
end
local function modelOf(h)
    return vise.native.call("ENTITY::GET_ENTITY_MODEL","h->u64",h)
end
local function visibility(ped,point,visible)
    vise.native.call("WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY","h,i32,b->",ped,point,visible)
end
-- Super400 UsableMods, including the Bruiser preset and its constituent entries.
local superMods={
    0x2B787839,0x3D091B62,0x4C8209B3,0xB82AF9A0,0x384679D9,0x4F9D0373,
    0xBF435C48,0xD964E748,0x83263ACC,0x8DB69623,0x6804493C,0x89A1BECB,
    0x44FB9C6F,0x6168BFF0,0xEE5BB9FF,0xE2FF7975,0xB3B79AE6,0x575FFEE9,
    0x691A225D,0xA2F43154,0x98991C9E,0xC64FF80B,0x68159061,0x79AB338C,
    0x32A6C9BA,0x27BFC105,0xBE1CE184,0xF3264B96,0x3256321F,0xFD8AAE9B,
    0x068AC0CF,0x807D0A04,0xEBE3E0D0,0x4BCA61CF,0x4024A027,0x0D6F81AE,
    0xF1B2AF2C,0x676DFFC4,
}
local es9Mods={
    0x01F12461,0x1032C0E4,0x505E4B62,0xEEC89F67,0x2AE4A682,0x03B35814,
    0x3C7FCAB1,0x94A6BC7F,0x5F5BC59F,0x97083091,0xA95914E4,0xB7F4B227,
    0xAA86174A,0x9377E92E,0x42B2465F,0x50C0E27C,0xEE48726A,0xBC8A0EEE,
    0x629F205A,0xD9E83DC4,0x78DCC30C,0x8DB9ECC6,0xA4226C5F,0x92DBC9D2,
    0x67D95084,0x798CF3EB,0x8E5FDF83,0x5987EB56,0xFDD8B912,0xC4EEF685,
    0x599A84FE,0xF823D5F4,0x026F10C5,0xA9E4615A,0x6C02DA1F,0x245634F2,
    0x7FB10CC7,
}
local profiles={
    [0x362C337E]={family="short",marker=0x893068AE,mods=es9Mods,x=0.09,y=0.03},
    [0xA4C51AAE]={family="long",marker=0x62725AA5,mods=superMods,x=0.14,y=0.05},
}
local function syncAppearance(obj)
    local src,dst=obj.original,obj.handle
    if src==dst or not exists(src) or not exists(dst) or modelOf(src)~=modelOf(dst)
        or not vise.native.call("ENTITY::DOES_ENTITY_EXIST","h->b",dst)
        or vise.native.call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",obj.ped,0)~=dst then return end
    local function kind(h)
        return bit32.band(vise.native.call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->i32",h),0xffffffff)
    end
    local function has(h,id)
        return vise.native.call("WEAPON::_IS_WEAPON_MOD_ON_WEAPON_OBJECT","h,u32->b",h,id)
    end
    local a,b=kind(src),kind(dst)
    local profile=profiles[a]
    if not profile or b~=profile.marker then return end
    local missing,keys={},{}
    for _,id in ipairs(profile.mods) do
        if has(src,id) then
            table.insert(keys,string.format("%08X",id))
            if not has(dst,id) then table.insert(missing,id) end
        end
    end
    log(string.format("appearance source=%08X copy=%08X mods=%s",a,b,table.concat(keys,",")))
    if #missing==0 then return end
    -- VISE 1.0.2.1 ScriptArray of u32, passed by value buffer for this synchronous call.
    local data=buffer.create(40+4*#missing)
    buffer.writeu32(data,8,#missing)
    buffer.writeu32(data,16,4)
    for i,id in ipairs(missing) do buffer.writeu32(data,40+4*(i-1),id) end
    local ok=vise.native.call("WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS","h,buf->b",dst,data)
    local matched=0
    for _,id in ipairs(missing) do if has(dst,id) then matched+=1 end end
    log(string.format("appearance applied=%s confirmed=%d/%d",tostring(ok),matched,#missing))
end
local function entityAt(ped,point)
    return vise.native.call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",ped,point)
end
local function releaseHand()
    local hand=attempted.hand
    if not hand then return end
    attempted.hand=nil
    -- Never hide a partner that has moved into the primary hand.
    if exists(hand.ped) and exists(hand.handle) and entityAt(hand.ped,0)~=hand.handle
        and entityAt(hand.ped,hand.point)==hand.handle then
        visibility(hand.ped,hand.point,false)
        if hand.visible then visibility(hand.ped,hand.point,true) end
        vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",hand.handle,hand.visible)
    end
    log("dual released "..hand.family)
end

local function updatePairs(s,ped,slots,types,selected)
    local occupied=vise.native.call("ENTITY::_GET_NUMBER_OF_FILLED_CARRY_SLOTS","h->u32",ped)
    local family,point
    if s.carry~=occupied then s.carry=occupied log("carry slots="..occupied) end
    for key,pair in pairs(pairsByFamily) do
        local state=s[key]
        if not state then state={age=0} s[key]=state end
        state.age+=1
        if not state.icon and (state.age==2 or state.age%20==0) then
            local ok,result=pcall(loadIcon,pair)
            state.icon=ok and result==true
            if not state.icon and state.age==2 then log("picture pending "..key) end
        end
        local marker,base=pair[3],pair[4]
        local partner
        for _,i in ipairs({pair[1],pair[2]}) do
            if slots[i]==base and types[i]==key then partner=i end
        end
        local allowed=partner~=nil or (slots[0]==base and types[0]==key)
        -- Avoid toggling permissions during the holster-to-hand transition.
        state.absent=if allowed then 0 else (state.absent or 0)+1
        if (allowed or state.absent>=3) and state.allowed~=allowed and keyValid(marker)
            and vise.native.call("WEAPON::IS_WEAPON_VALID","u32->b",marker) then
            vise.native.call("WEAPON::_SET_ALLOW_WEAPON_FOR_PED","h,u32,b->",ped,marker,allowed)
            state.allowed=allowed
            log("availability "..key.."="..tostring(allowed))
        end
        if slots[0]==marker and selected==marker then
            if partner then
                family,point=key,partner
                state.guarded=nil
            elseif state.absent>=3 and not state.guarded and not wheelDown and navTime<=0 and occupied==0 and not slots[1] then
                -- Invalid, already drawn marker: holster once. Never draw the other slot.
                state.guarded=true
                vise.native.call("WEAPON::SET_CURRENT_PED_WEAPON","h,u32,b,i32,b,b,i32->",ped,0x5595784F,true,0,false,false,4)
                log("orphan holstered "..key)
            end
        else state.guarded=nil end
    end
    if not family or occupied>0 or slots[1] then releaseHand() return end
    local pair=pairsByFamily[family]
    local right,left=entityAt(ped,0),entityAt(ped,point)
    local hand=attempted.hand
    if hand and (hand.ped~=ped or hand.handle~=left or hand.right~=right or hand.point~=point or hand.family~=family) then
        releaseHand()
        hand=nil
    end
    if not exists(right) or not exists(left) or right==left or modelOf(left)~=modelOf(right)
        or vise.native.call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",right)~=pair[3]
        or vise.native.call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",left)~=pair[4] then
        releaseHand()
        return
    end
    if hand then
        if not vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",left) then
            vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",left,true)
        end
        return
    end
    local bone=vise.native.call("PED::GET_PED_BONE_INDEX","h,i32->i32",ped,-1533297341)
    if bone<0 then return end
    local profile=profiles[pair[4]]
    local ok,why=pcall(syncAppearance,{original=left,handle=right,ped=ped})
    if not ok then log("appearance unavailable "..tostring(why)) end
    attempted.hand={ped=ped,handle=left,right=right,point=point,family=family,
        visible=vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",left)}
    visibility(ped,point,true)
    vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",left,true)
    vise.native.call("ENTITY::ATTACH_ENTITY_TO_ENTITY","h,h,i32,v3,v3,b,b,b,b,i32->",
        left,ped,bone,profile.x,profile.y,-0.01,0,math.pi,0,false,false,false,true,2)
    local linked=vise.native.call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",left,ped)
    log(string.format("dual %s equipped=%08X partner=%08X point=%d linked=%s",family,pair[3],pair[4],point,tostring(linked)))
    if not linked then releaseHand() end
end

local last, owner, session = nil, nil, nil
local function resetSession()
    releaseHand()
    last,owner,session=nil,nil,nil
    wheelDown,navTime=false,0
end

-- The VISE token is a recovery entitlement, never an inventory GUID or an equipped model.
-- A transient missing ped, unlike a death, must not cause another delivery.
local function checkLife(ped)
    local generation=vise.gameui.save_get("Double Trouble")
    if type(generation)=="number" and generation~=attempted.generation then
        if attempted.generation~=nil then
            resetSession()
            attempted={}
            log("armory save loaded generation="..tostring(generation))
        end
        attempted.generation=generation
    end
    local valid=vise.native.handle_valid(ped)
    if vise.native.call("PLAYER::IS_PLAYER_DEAD","i32->b",0)
        or (valid and vise.native.call("ENTITY::IS_ENTITY_DEAD","h->b",ped)) then
        if not attempted.dead then
            attempted.dead=owner or true
            attempted.recovering=true
            log("armory paused on death")
        end
        resetSession()
        return false
    end
    if not valid then resetSession() return false end
    return true
end

local function sample()
    local ped = vise.native.call("PLAYER::PLAYER_PED_ID", "->h")
    if not checkLife(ped) then return end
    local inventory = vise.native.call("INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED","h->i32",ped)
    if inventory == 0 or inventory == -1 or bit32.rshift(inventory,28)==0xD then
        resetSession()
        return
    end
    if attempted.dead then
        local previous=if type(attempted.dead)=="number" then attempted.dead else inventory
        for _,pair in ipairs(variants) do
            attempted[receipt(previous,pair[1])]=nil
        end
        attempted.dead=nil
        log("armory respawn; waiting for equipment")
    end
    local selected = vise.native.call("WEAPON::GET_SELECTED_PED_WEAPON", "h->u32", ped)
    local held = vise.native.call("WEAPON::_GET_WIELDED_PED_WEAPON", "h,b->u32", ped, false)
    if owner ~= inventory or session.ped~=ped then
        if owner then resetSession() end
        owner,last = inventory,nil
        -- Death cleanup can discard an item even after the first ten seconds.
        session={ped=ped,index=1,ticks=0,waitTicks=if attempted.recovering then 80 else 40}
        probe("control", 0x362C337E)
        probe("candidate=short",vise.joaat(proposals.short))
        probe("candidate=long",vise.joaat(proposals.long))
    end
    local fields = {string.format("selected=%08X held=%08X",selected,held)}
    -- Hands, holsters and back attachment points. Never infer UI focus from them.
    local slots,types={},{}
    for _,point in ipairs({0,1,2,3,9,10}) do
        local text,id,family=attached(ped,inventory,point)
        slots[point],types[point]=id,family
        table.insert(fields,"p"..point.."="..text)
    end
    local state = table.concat(fields," ")
    if state ~= last then
        log(state)
        for _,pair in ipairs(variants) do
            local family,id=pair[1],pair[2]
            local slot=string.match(state,string.format("p(%%d+)=%08X/",id))
            if slot or selected==id or held==id then
                if session.ticks>=session.waitTicks and slot then remember(receipt(inventory,family),"seen") end
                log(string.format("dual wield %s point=%s selected=%s held=%s",family,slot or "-",tostring(selected==id),tostring(held==id)))
            end
        end
        last = state
    end
    storeNext(session,ped,inventory,slots)
    if session.done then attempted.recovering=nil end
    updatePairs(session,ped,slots,types,selected)
end

local nextItem = vise.joaat("INPUT_HUD_QUICK_SELECT_NEXT_ITEM")
local prevItem = vise.joaat("INPUT_HUD_QUICK_SELECT_PREV_ITEM")
local function observe()
    local down=vise.native.call("PAD::IS_CONTROL_PRESSED","i32,u32->b",0,wheel)
        or vise.input.pad_is_down("L1")
    if wheelDown and not down then
        log("wheel released")
    end
    wheelDown=down
    if vise.native.call("PAD::IS_CONTROL_JUST_PRESSED", "i32,u32->b", 0, nextItem) then
        navTime=1
        log("next item")
    elseif vise.native.call("PAD::IS_CONTROL_JUST_PRESSED", "i32,u32->b", 0, prevItem) then
        navTime=1
        log("previous item")
    end
end

local stopped, elapsed = false, 0
vise.on_tick(function(dt)
    if stopped or not vise.native.available() then return end
    local seconds=if dt>0 and dt<1 then dt else 1/60
    navTime-=seconds
    local inputOk, inputError = pcall(observe)
    if not inputOk then
        pcall(releaseHand)
        stopped = true
        log("input suspended: " .. tostring(inputError))
        return
    end
    elapsed += if dt > 0 and dt < 1 then dt else 1/60
    -- Release a borrowed visual as soon as the user changes selection.
    if attempted.hand and elapsed < 0.25 then
        local h=attempted.hand
        local ok,selected=pcall(vise.native.call,"WEAPON::GET_SELECTED_PED_WEAPON","h->u32",h.ped)
        if ok and selected~=pairsByFamily[h.family][3] then pcall(releaseHand) end
    end
    if elapsed < 0.25 then return end
    elapsed = 0
    local ok, reason = pcall(sample)
    if not ok then
        pcall(releaseHand)
        stopped = true
        log("sampling suspended: " .. tostring(reason))
    end
end)
log("0.5.9-dev VISE native pairs ES9 and Super400; pose writes disabled")


