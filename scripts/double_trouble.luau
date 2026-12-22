-- Double Trouble 0.6.0-dev. VISE 0.6.2, story catalog 1.0.2.1.
local function log(s)
    vise.log("[Double Trouble] " .. s)
end

local debugView={mirror=true,bones=false,fingers=false,measure=false,capture=0}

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
local function feedback(message)
    log(message)
    if vise.native.resolve("VISE::_SHOW_HINT") then
        pcall(vise.native.call,"VISE::_SHOW_HINT","buf,buf,f32,u32,u32,u32,u32->i32",
            buffer.fromstring("Double Trouble\0"),buffer.fromstring(message.."\0"),4,0,0,0,0)
    end
end
local function receipt(inventory,family)
    return "armory_"..tostring(inventory).."_"..family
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

-- One synchronous request. Never carry a key press across loads or characters.
local function requestArmory(ped,inventory,slots,selected,held)
    local generation,payload,err=vise.gameui.save_get(unlockName)
    if err or type(generation)~="number" or generation~=attempted.generation
        or not vise.native.call("ENTITY::DOES_ENTITY_EXIST","h->b",ped) then
        return feedback("Aguarde o carregamento e tente pelo menu F3.")
    end
    local reason=validated()
    if reason then
        log("armory blocked: "..reason)
        return feedback("Catálogo indisponível. Confira ViceRPF e VISE.")
    end
    local added,failed=0,0
    for _,pair in ipairs(variants) do
        local family,id=pair[1],pair[2]
        local key=receipt(inventory,family)
        local present=owns(ped,inventory,id) or selected==id or held==id
        for _,slot in pairs(slots) do
            if slot==id then present=true end
        end
        -- Stored items can report zero even after an accepted request.
        if present or attempted[key]=="accepted" then
            log("armory "..family.." skipped repeat")
        else
            local result=vise.native.call("VISE::_GIVE_ITEM_TO_PED","h,u32,i32,i32->i32",ped,id,1,3)
            log("armory "..family.." store request="..tostring(result))
            if result==1 then
                attempted[key]="accepted"
                added+=1
            else
                failed+=1
            end
        end
    end
    if failed>0 then return feedback("Inclusão incompleta. Tente pelo menu F3.") end
    if payload==nil then
        local ok,why=vise.gameui.save_set(unlockName,generation,unlockToken)
        if not ok then
            log("armory save failed "..tostring(why))
            return feedback("Falha ao registrar no save. Tente F3 novamente.")
        end
    elseif payload~=unlockToken then
        log("armory unknown save version preserved")
    end
    feedback(if added>0 then "Pedido aceito. Confira o armeiro e salve a partida." else "Opções já presentes ou solicitadas nesta partida.")
end

-- The catalog keeps one marker per family. The short marker uses the paired
-- shortarm's weapon specification at runtime.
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
        or vise.native.call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",obj.ped,obj.drawn)~=dst then return end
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
    if #missing==0 then return #keys>0 end
    -- VISE 1.0.2.1 ScriptArray of u32, passed by value buffer for this synchronous call.
    local data=buffer.create(40+4*#missing)
    buffer.writeu32(data,8,#missing)
    buffer.writeu32(data,16,4)
    for i,id in ipairs(missing) do buffer.writeu32(data,40+4*(i-1),id) end
    local ok=vise.native.call("WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS","h,buf->b",dst,data)
    local pending={}
    for _,id in ipairs(missing) do
        if not has(dst,id) then table.insert(pending,string.format("%08X",id)) end
    end
    log(string.format("appearance applied=%s confirmed=%d/%d pending=%s",tostring(ok),#missing-#pending,#missing,
        table.concat(pending,",")))
    return #pending==0
end
local function entityAt(ped,point)
    return vise.native.call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",ped,point)
end
-- Sample the right side without changing it. Positions in ped space,
-- finger distance in mm and weapon inclination relative to horizontal.
local function sampleGrip(hand,stage)
    local function point(tag)
        if tag>=0x80000000 then tag-=4294967296 end
        local x,y,z=vise.native.call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",hand.ped,tag,0,0,0)
        return vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS","h,v3->v3",hand.ped,x,y,z)
    end
    local x,y,z=point(0xB35ABA83)
    local function span(tag)
        local a,b,c=point(tag)
        return math.sqrt((x-a)^2+(y-b)^2+(z-c)^2)*1000
    end
    local lx,ly,lz=point(0xA49BBD43)
    local function leftSpan(tag)
        local a,b,c=point(tag)
        return math.sqrt((lx-a)^2+(ly-b)^2+(lz-c)^2)*1000
    end
    local _,_,base=vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS","h,v3->v3",hand.weapon,0,0,0)
    local _,_,tip=vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS","h,v3->v3",hand.weapon,1,0,0)
    local ox,oy,oz=vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS","h,v3->v3",hand.handle,0,0,0)
    local gx,gy,gz=vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS","h,v3->v3",hand.ped,ox,oy,oz)
    local _,_,endZ=vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS","h,v3->v3",hand.handle,1,0,0)
    log(string.format("left shortarm %s wristToOrigin=%.1fmm pitch=%.1f",stage,
        1000*math.sqrt((gx-lx)^2+(gy-ly)^2+(gz-lz)^2),math.deg(math.asin(math.clamp(endZ-oz,-1,1)))))
    log(string.format("pose %s leftX=%.3f leftYZ=%.3f,%.3f right=%.3f,%.3f,%.3f pitch=%.1f index=%.1f ring=%.1f leftIndex=%.1f leftRing=%.1f",
        stage,lx,ly,lz,x,y,z,math.deg(math.asin(math.clamp(tip-base,-1,1))),span(0x48509005),span(0xD21B25F4),
        leftSpan(0x05280537),leftSpan(0x4A5811E6)))
end
local function releaseHand()
    local hand=attempted.hand
    if not hand then return end
    attempted.hand=nil
    if hand.signalled then vise.events.emit("double_trouble:es9",false) end
    local returning=hand.family=="short" and hand.signalled and hand.partner~=nil
    if returning then attempted.returnShort={handle=hand.handle,ped=hand.ped,kind=hand.partner,checks=0} end
    -- Never hide a partner that has moved into the primary hand.
    if exists(hand.ped) and exists(hand.handle) and entityAt(hand.ped,0)~=hand.handle and entityAt(hand.ped,1)~=hand.handle
        and entityAt(hand.ped,hand.point)==hand.handle
        and not (returning and vise.native.call("WEAPON::GET_SELECTED_PED_WEAPON","h->u32",hand.ped)==hand.partner) then
        visibility(hand.ped,hand.point,false)
        if hand.visible then visibility(hand.ped,hand.point,true) end
        vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",hand.handle,hand.visible)
    end
    log("dual released "..hand.family)
end

local function restoreRegularShort(ped,selected,slots)
    local weapon=attempted.returnShort
    if not weapon then return end
    if weapon.ped~=ped or not exists(weapon.handle) then
        attempted.returnShort=nil
        return
    end
    if selected~=weapon.kind then return end
    local point=if slots[0]==selected and entityAt(ped,0)==weapon.handle then 0
        elseif slots[1]==selected and entityAt(ped,1)==weapon.handle then 1 else nil
    if not point then return end
    if not vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",weapon.handle) then
        vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",weapon.handle,true)
        if not vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",weapon.handle) then
            vise.events.emit("double_trouble:es9:display",point)
        end
    end
    weapon.checks+=1
    local visible=vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",weapon.handle)
    if visible or weapon.checks>=3 then
        log(string.format("returned shortarm=%08X point=%d visible=%s",selected,point,tostring(visible)))
        attempted.returnShort=nil
    end
end

-- GTA VI hand tags. Resolve indices on this skeleton, never assume the
-- inventory attachment point is the anatomical side.
local sides={
    left={tag=0xA49BBD43-4294967296,other="right"},
    right={tag=0xB35ABA83-4294967296,other="left"},
}
local function handIndex(ped,side)
    return vise.native.call("PED::GET_PED_BONE_INDEX","h,i32->i32",ped,sides[side].tag)
end
local function wrist(ped,index)
    return vise.native.call("ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE","h,i32->v3",ped,index)
end
local function distanceSquared(x,y,z,a,b,c)
    return (x-a)^2+(y-b)^2+(z-c)^2
end

local function dominantSide(ped,weapon,partner,previous)
    -- Item interactions can start before the object is attached and report zero carry slots.
    if vise.native.call("TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION","h,b->b",ped,false) then
        return nil,"item interaction"
    end
    if vise.native.call("TASK::GET_IS_TASK_ACTIVE","h,i32->b",ped,0x00D) then
        return nil,"native interaction task"
    end
    local l=vise.native.call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND","h->h",ped)
    local r=vise.native.call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND","h->h",ped)
    -- The mod's own visual can be reported as a carried object on later frames.
    if (l~=weapon and l~=partner and exists(l)) or (r~=weapon and r~=partner and exists(r)) then
        return nil,"occupied"
    end
    if l==weapon and r==weapon then return nil,"transfer" end
    if l==weapon then return "left","attachment" end
    if r==weapon then return "right","attachment" end
    -- Some poses only report props. Infer the grip from proximity when clear.
    local li,ri=handIndex(ped,"left"),handIndex(ped,"right")
    if li<0 or ri<0 or li==ri then return nil,"skeleton" end
    local x,y,z=vise.native.call("ENTITY::GET_ENTITY_COORDS","h,b->v3",weapon,true)
    local dl=distanceSquared(x,y,z,wrist(ped,li))
    local dr=distanceSquared(x,y,z,wrist(ped,ri))
    if not (math.min(dl,dr)<0.35^2) then return nil,"out of reach" end
    if math.abs(math.sqrt(dl)-math.sqrt(dr))<0.045 then return previous,"ambiguous" end
    return if dl<dr then "left" else "right","proximity"
end

-- Left-hand calibration measured with the ES9. Reuse it on draw, even mid-stride.
local leftES9={0.0998,0.0232,0.0392,-1.1166,-2.4233,-2.4213}
local function pinGrip(h,fit)
    vise.native.call("ENTITY::ATTACH_ENTITY_TO_ENTITY","h,h,i32,v3,v3,b,b,b,b,i32->",
        h.handle,h.ped,h.targetBone,fit[1],fit[2],fit[3],fit[4],fit[5],fit[6],false,false,false,true,2)
    h.fixed=true
    log(string.format("grip fixed %s off=%.4f,%.4f,%.4f angle=%.4f,%.4f,%.4f",h.target,
        fit[1],fit[2],fit[3],fit[4],fit[5],fit[6]))
end

local function logShortVisibility(hand,stage)
    log(string.format("left shortarm visibility stage=%s partner=%08X point=%d visible=%s scriptVisible=%s drawable=%s alpha=%d",
        stage,hand.partner,hand.point,
        tostring(vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",hand.handle)),
        tostring(vise.native.call("ENTITY::IS_ENTITY_VISIBLE_TO_SCRIPT","h->b",hand.handle)),
        tostring(vise.native.call("ENTITY::DOES_ENTITY_HAVE_DRAWABLE","h->b",hand.handle)),
        vise.native.call("ENTITY::GET_ENTITY_ALPHA","h->i32",hand.handle)))
end

local function readCarry(s,ped)
    local count=vise.native.call("ENTITY::_GET_NUMBER_OF_FILLED_CARRY_SLOTS","h->u32",ped)
    if s.carry~=count then
        -- A pickup may fill a slot before the hand reports its object. Once the
        -- attachment settles, the occupied hand decides, regardless of back cargo.
        s.pickupSamples=if s.carry and count>s.carry then 2 else 0
        s.carry=count
        log("carry slots="..count)
    end
    return count
end

local function shortWait(s,reason)
    if s.shortWait~=reason then
        s.shortWait=reason
        if reason then log("left shortarm waiting: "..reason) end
    end
end

local function updateMirror(hand,seconds,s)
    local ped=hand.ped
    if not s or vise.native.call("PLAYER::PLAYER_PED_ID","->h")~=ped or not exists(ped)
        or vise.native.call("PLAYER::IS_PLAYER_DEAD","i32->b",0)
        or vise.native.call("WEAPON::GET_SELECTED_PED_WEAPON","h->u32",ped)~=pairsByFamily.short[3]
        or entityAt(ped,hand.drawn)~=hand.weapon or entityAt(ped,hand.point)~=hand.handle
        or exists(entityAt(ped,1-hand.drawn)) then return false end
    readCarry(s,ped)
    if s.pickupSamples>0 then return false end
    if not vise.native.call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",hand.handle,ped) then
        log("Shortarm hand reservation released: partner detached")
        return false
    end
    local side,reason=dominantSide(ped,hand.weapon,hand.handle,hand.source)
    if side~="right" or hand.target~="left" or side~=hand.source then
        log("mirror paused "..reason)
        return false
    end
    hand.signalled=true
    vise.events.emit("double_trouble:es9",true)
    hand.displayIn=(hand.displayIn or 0)-seconds
    hand.displayChecks=hand.displayChecks or 0
    if hand.displayChecks<3 and hand.displayIn<=0 then
        hand.displayIn=0.25
        hand.displayChecks+=1
        if hand.displayChecks==1 or not vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",hand.handle) then
            vise.events.emit("double_trouble:es9:display",hand.point)
        end
        if hand.displayChecks==2 then logShortVisibility(hand,"settled") end
    end

    -- Diagnostics only. Every weapon action uses the same mirror signal.
    local aiming=vise.native.call("PED::_IS_PED_AIMING","h->b",ped)
    local reloading=vise.native.call("PED::IS_PED_RELOADING","h->b",ped)
    local firing=vise.native.call("PED::IS_PED_SHOOTING","h->b",ped)
    if aiming~=hand.aiming or reloading~=hand.reloading or firing~=hand.firing then
        hand.aiming,hand.reloading,hand.firing=aiming,reloading,firing
        log(string.format("shortarm current pose partner=%08X aim=%s reload=%s fire=%s",hand.partner,
            tostring(aiming),tostring(reloading),tostring(firing)))
    end
    hand.sampleIn=(hand.sampleIn or 0)-seconds
    if hand.sampleIn<=0 then
        hand.sampleIn=1
        pcall(sampleGrip,hand,"current")
    end
    return true
end

local function setShortPartner(s,id)
    if s.shortPartner~=id then
        s.shortPartner=id
        vise.events.emit("double_trouble:short:partner",id or 0)
    end
end

local function updatePairs(s,ped,slots,types,selected)
    local occupied=readCarry(s,ped)
    local pickingUp=s.pickupSamples>0
    if pickingUp then s.pickupSamples-=1 end
    local family,point,drawn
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
        local partner,carried
        local carriedPoint
        local onlyShort, ambiguousShort
        for _,i in ipairs({pair[1],pair[2],0,1}) do
            local id=slots[i]
            if id and id~=marker and types[i]==key and (key=="short" or (id==base and i~=1)) then
                if i==pair[1] or i==pair[2] then
                    partner=i
                else
                    carried,carriedPoint=id,i
                end
                if key=="short" then
                    if onlyShort and id~=onlyShort then ambiguousShort=true end
                    onlyShort=onlyShort or id
                end
            end
        end
        local activePoint=if slots[0]==marker then 0 elseif key=="short" and slots[1]==marker then 1 else nil
        if key=="short" then
            local markerPoint=activePoint or (if slots[pair[1]]==marker then pair[1] elseif slots[pair[2]]==marker then pair[2] else nil)
            -- Configure the item before the game creates its object in the armory.
            -- With two ordinary shortarms there is no unique partner until the marker occupies a slot.
            setShortPartner(s,if markerPoint then (carried or (partner and slots[partner]))
                elseif not ambiguousShort then onlyShort else nil)
            local sourcePoint=carriedPoint or partner
            if markerPoint and markerPoint~=1 and sourcePoint and sourcePoint~=1 and not wheelDown
                and not pickingUp and occupied==0 and debugView.mirror then
                local current,sourceObject=entityAt(ped,markerPoint),entityAt(ped,sourcePoint)
                if exists(current) and exists(sourceObject) and current~=sourceObject and modelOf(current)~=modelOf(sourceObject) then
                    vise.events.emit("double_trouble:short:refresh",markerPoint*10+sourcePoint)
                end
            end
        end
        local allowed=partner~=nil or carried~=nil
        -- Avoid toggling permissions during the holster-to-hand transition.
        state.absent=if allowed then 0 else (state.absent or 0)+1
        if (allowed or state.absent>=3) and state.allowed~=allowed and keyValid(marker)
            and vise.native.call("WEAPON::IS_WEAPON_VALID","u32->b",marker) then
            vise.native.call("WEAPON::_SET_ALLOW_WEAPON_FOR_PED","h,u32,b->",ped,marker,allowed)
            state.allowed=allowed
            log("availability "..key.."="..tostring(allowed))
        end
        if activePoint and selected==marker then
            if partner then
                family,point,drawn=key,partner,activePoint
                state.guarded=nil
            elseif state.absent>=3 and not state.guarded and not wheelDown and navTime<=0 and occupied==0 and not slots[1] then
                -- Invalid, already drawn marker: holster once. Never draw the other slot.
                state.guarded=true
                vise.native.call("WEAPON::SET_CURRENT_PED_WEAPON","h,u32,b,i32,b,b,i32->",ped,0x5595784F,true,0,false,false,4)
                log("orphan holstered "..key)
            end
        else state.guarded=nil end
    end
    if family~="short" then
        shortWait(s,nil)
        s.shortAppearance=nil
    end
    local otherHand=family and (slots[1-drawn] or (family=="short" and exists(entityAt(ped,1-drawn))))
    if not family or otherHand or (family=="long" and occupied>0)
        or (family=="short" and (pickingUp or not debugView.mirror)) then
        if family=="short" then
            shortWait(s,if pickingUp then "carry pickup" elseif otherHand then "second drawn slot" else nil)
        end
        releaseHand()
        return
    end
    local pair=pairsByFamily[family]
    local partnerId=slots[point]
    local weapon,partnerEntity=entityAt(ped,drawn),entityAt(ped,point)
    local hand=attempted.hand
    if hand and (hand.ped~=ped or hand.handle~=partnerEntity or hand.weapon~=weapon or hand.point~=point
        or hand.drawn~=drawn or hand.family~=family or hand.partner~=partnerId) then
        releaseHand()
        hand=nil
    end
    if not exists(weapon) or not exists(partnerEntity) or weapon==partnerEntity then
        if family=="short" then shortWait(s,"weapon objects") end
        releaseHand()
        return
    end
    local equippedType=vise.native.call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",weapon)
    local storedType=vise.native.call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",partnerEntity)
    local equippedModel,storedModel=modelOf(weapon),modelOf(partnerEntity)
    if (equippedType~=pair[3] and (family~="short" or equippedType~=partnerId))
        or storedType~=partnerId or equippedModel~=storedModel then
        if family=="short" then
            shortWait(s,string.format("matching model partner=%08X drawn=%08X/%s stored=%08X/%s",
                partnerId,equippedType,tostring(equippedModel),storedType,tostring(storedModel)))
        end
        releaseHand()
        return
    end
    local source,method="right","long"
    if family=="short" then
        source,method=dominantSide(ped,weapon,partnerEntity,hand and hand.source)
        if source~="right" then
            shortWait(s,if source=="left" then "weapon in left hand" else method)
            releaseHand()
            return
        end
        -- The right-hand object can already accept its parts while the stored weapon's
        -- drawable is still being streamed. Check both on their own timelines.
        local appearance=s.shortAppearance
        if not appearance or appearance.original~=partnerEntity or appearance.handle~=weapon then
            appearance={original=partnerEntity,handle=weapon,ped=ped,drawn=drawn,retries=if partnerId==pair[4] then 6 else 2}
            s.shortAppearance=appearance
        end
        if appearance.retries>0 then
            if partnerId==pair[4] then
                local ok,matched=pcall(syncAppearance,appearance)
                appearance.retries=if ok and matched then 0 else appearance.retries-1
                if not ok then log("appearance unavailable "..tostring(matched)) end
            else
                vise.events.emit("double_trouble:short:components",point+10*drawn)
                appearance.retries-=1
            end
        end
    end
    if hand and hand.source~=source then releaseHand() hand=nil end
    if hand then
        if family=="long" and not vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",partnerEntity) then
            vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",partnerEntity,true)
        end
        return
    end
    local target=sides[source].other
    local bone=handIndex(ped,target)
    local sourceBone=if family=="short" then handIndex(ped,source) else nil
    if bone<0 or (sourceBone and (sourceBone<0 or sourceBone==bone)) then return end
    local profile=profiles[pair[4]]
    if family=="long" then
        local ok,why=pcall(syncAppearance,{original=partnerEntity,handle=weapon,ped=ped,drawn=drawn})
        if not ok then log("appearance unavailable "..tostring(why)) end
    end
    attempted.hand={ped=ped,handle=partnerEntity,weapon=weapon,point=point,family=family,drawn=drawn,
        source=source,target=target,sourceBone=sourceBone,targetBone=bone,partner=partnerId,
        visible=vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",partnerEntity)}
    visibility(ped,point,true)
    vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",partnerEntity,true)
    if family=="short" then
        shortWait(s,nil)
        attempted.hand.displayChecks=0
        pinGrip(attempted.hand,leftES9)
        logShortVisibility(attempted.hand,"draw")
    else
        local flip=target=="left"
        vise.native.call("ENTITY::ATTACH_ENTITY_TO_ENTITY","h,h,i32,v3,v3,b,b,b,b,i32->",
            partnerEntity,ped,bone,profile.x,if flip then profile.y else -profile.y,-0.01,
            0,if flip then math.pi else 0,0,false,false,false,true,2)
    end
    local linked=vise.native.call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",partnerEntity,ped)
    log(string.format("dual %s equipped=%08X partner=%08X point=%d linked=%s side=%s->%s via=%s",
        family,pair[3],partnerId,point,tostring(linked),source,target,method))
    if not linked then releaseHand() end
end

local last, owner, session = nil, nil, nil
local function resetSession()
    releaseHand()
    attempted.returnShort=nil
    if session then setShortPartner(session,nil) end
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
            log("armory paused on death")
        end
        resetSession()
        return false
    end
    if not valid then resetSession() return false end
    return true
end

local function sample(manual)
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
        log("armory respawn; manual F3 only")
    end
    local selected = vise.native.call("WEAPON::GET_SELECTED_PED_WEAPON", "h->u32", ped)
    local held = vise.native.call("WEAPON::_GET_WIELDED_PED_WEAPON", "h,b->u32", ped, false)
    if owner ~= inventory or session.ped~=ped then
        if owner then resetSession() end
        owner,last = inventory,nil
        -- Death cleanup can discard an item even after the first ten seconds.
        session={ped=ped}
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

                log(string.format("dual wield %s point=%s selected=%s held=%s",family,slot or "-",tostring(selected==id),tostring(held==id)))
            end
        end
        last = state
    end
    if manual then requestArmory(ped,inventory,slots,selected,held) end
    updatePairs(session,ped,slots,types,selected)
    restoreRegularShort(ped,selected,slots)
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

local menu={open=false,row=1}
local menuRows={
    {label="Adicionar opções ao armeiro", id="armory"},
    {label="Espelhamento das curtas", id="mirror"},
    {label="Mostrar esqueleto", id="bones"},
    {label="Mostrar dedos", id="fingers"},
    {label="Medidas dos braços", id="measure"},
    {label="Registrar 12 segundos no log", id="capture"},
}
local menuControls={}
for _,name in ipairs({
    "INPUT_FRONTEND_UP","INPUT_FRONTEND_DOWN","INPUT_FRONTEND_ACCEPT","INPUT_FRONTEND_CANCEL",
    "INPUT_FRONTEND_PAUSE","INPUT_FRONTEND_PAUSE_ALTERNATE","INPUT_PHONE","INPUT_JUMP","INPUT_SPRINT",
    "INPUT_ATTACK","INPUT_AIM",
}) do
    table.insert(menuControls,vise.joaat(name))
end

local function readMenu()
    if vise.input.just_pressed("F3") then
        if menu.open then menu.open=false
        elseif vise.ui and vise.ui.available() then menu.open=true
        else feedback("Overlay do VISE indisponível.") end
        return false
    end
    if not menu.open then return false end
    local function input(key,pad)
        return vise.input.just_pressed(key)
            or (vise.input.pad_just_pressed and vise.input.pad_just_pressed(pad))
    end
    for _,action in ipairs(menuControls) do
        vise.native.call("PAD::DISABLE_CONTROL_ACTION","i32,u32,b->",0,action,true)
    end
    if input("ESCAPE","CIRCLE") then menu.open=false
    elseif input("UP","DPAD_UP") then menu.row=(menu.row-2)%#menuRows+1
    elseif input("DOWN","DPAD_DOWN") then menu.row=menu.row%#menuRows+1
    elseif input("ENTER","CROSS") then
        local id=menuRows[menu.row].id
        if id=="armory" then menu.open=false return true end
        if id=="capture" then
            debugView.capture=12
            debugView.logIn=0
            debugView.elbowError,debugView.wristError,debugView.jointSamples=0,0,0
            menu.open=false
            log("joint capture started")
        else
            debugView[id]=not debugView[id]
            if id=="fingers" and debugView.fingers then debugView.bones=true end
            if id=="mirror" and not debugView.mirror and attempted.hand and attempted.hand.family=="short" then
                releaseHand()
            end
            log("debug "..id.."="..tostring(debugView[id]))
        end
    end
    return false
end

local gray,blue,orange={.75,.82,.88,1},{.30,.78,1,1},{1,.64,.31,1}
local boneNames,boneIds,links={},{},{}
local function boneId(name)
    if not boneIds[name] then
        local hash=vise.joaat(name)
        boneIds[name]=#boneNames+1
        table.insert(boneNames,if hash>=2147483648 then hash-4294967296 else hash)
    end
    return boneIds[name]
end
local function chain(color,isFinger,names)
    for i=2,#names do
        table.insert(links,{boneId(names[i-1]),boneId(names[i]),color,isFinger})
    end
end
chain(gray,false,{"skel_root","skel_pelvis"})
chain(gray,false,{"skel_root","skel_spine_root","skel_spine0","skel_spine1","skel_spine2","skel_spine3","skel_spine4",
    "skel_spine5","skel_spine6","skel_neck0","skel_neck1","skel_neck2","skel_head"})
for _,side in ipairs({"l","r"}) do
    local prefix="skel_"..side.."_"
    local color=if side=="l" then orange else blue
    chain(color,false,{"skel_spine6",prefix.."clavicle",prefix.."upperarm",prefix.."forearm",prefix.."hand"})
    chain(color,false,{"skel_pelvis",prefix.."thigh",prefix.."calf",prefix.."foot",prefix.."toe0"})
end
boneId("mh_sternum")
boneId("mh_ribupper")
boneId("mh_ribmid")
local mainBoneCount=#boneNames
for _,side in ipairs({"l","r"}) do
    local prefix="skel_"..side.."_"
    local color=if side=="l" then orange else blue
    for i=0,4 do
        chain(color,true,{prefix.."hand",prefix.."finger"..i.."0",prefix.."finger"..i.."1",prefix.."finger"..i.."2"})
    end
end

local joints={points={},segments={},indices={},nextSample=0,refresh=0,elapsed=0}
local sx,sy=buffer.create(8),buffer.create(8)
local function measure(points,side,from,to)
    local prefix="skel_"..side.."_"
    local a,b=points[boneIds[prefix..from]],points[boneIds[prefix..to]]
    if not a or not b then return nil end
    return 100*math.sqrt(distanceSquared(a[1],a[2],a[3],b[1],b[2],b[3]))
end
local function reflectionErrors(ped,points)
    local function modelPoint(name)
        local p=points[boneIds[name]]
        if not p then return nil end
        return vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS","h,v3->v3",ped,p[1],p[2],p[3])
    end
    local cx,cy,cz=modelPoint("mh_sternum")
    local ux,uy,uz=modelPoint("mh_ribupper")
    local mx,my,mz=modelPoint("mh_ribmid")
    if not cx or not ux or not mx then return nil,nil end
    local fx,fy,fz=cx-ux,cy-uy,cz-uz
    local upX,upY,upZ=ux-mx,uy-my,uz-mz
    local nx,ny,nz=fy*upZ-fz*upY,fz*upX-fx*upZ,fx*upY-fy*upX
    local normalLength=math.sqrt(nx*nx+ny*ny+nz*nz)
    local sidesLength=math.sqrt((fx*fx+fy*fy+fz*fz)*(upX*upX+upY*upY+upZ*upZ))
    if normalLength<=1e-7 or normalLength<.1*sidesLength then return nil,nil end
    nx,ny,nz=nx/normalLength,ny/normalLength,nz/normalLength
    local function errorFrom(part)
        local rx,ry,rz=modelPoint("skel_r_"..part)
        local lx,ly,lz=modelPoint("skel_l_"..part)
        if not rx or not lx then return nil end
        local d=2*((rx-cx)*nx+(ry-cy)*ny+(rz-cz)*nz)
        local err=100*math.sqrt(distanceSquared(rx-d*nx,ry-d*ny,rz-d*nz,lx,ly,lz))
        return err,100*ly,100*ry
    end
    local elbow=errorFrom("forearm")
    local wrist,leftY,rightY=errorFrom("hand")
    return elbow,wrist,leftY,rightY
end
local function readJoints(dt)
    local capturing=debugView.capture>0
    if not (debugView.bones or debugView.measure or capturing) then return end
    debugView.capture=math.max(0,debugView.capture-dt)
    joints.nextSample-=dt
    joints.elapsed+=dt
    if joints.nextSample>0 then return end
    local elapsed=joints.elapsed
    joints.elapsed=0
    joints.nextSample=.034
    local ped=vise.native.call("PLAYER::PLAYER_PED_ID","->h")
    if not exists(ped) then
        joints.points,joints.segments={},{}
        if capturing and debugView.capture==0 then log("joint capture complete") end
        return
    end
    local count=if debugView.bones and debugView.fingers then #boneNames else mainBoneCount
    joints.refresh-=elapsed
    if ped~=joints.ped or count~=joints.count or joints.refresh<=0 then
        joints.indices={}
        for i=1,count do
            joints.indices[i]=vise.native.call("PED::GET_PED_BONE_INDEX","h,i32->i32",ped,boneNames[i])
        end
        joints.ped,joints.count,joints.refresh=ped,count,1
    end
    local points={}
    for i,bone in ipairs(joints.indices) do
        if bone>=0 then
            local x,y,z=wrist(ped,bone)
            if x-x==0 and y-y==0 and z-z==0 then
                local p={x,y,z}
                if debugView.bones and vise.native.call("GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD",
                        "v3,buf,buf->b",x,y,z,sx,sy) then
                    local u,v=buffer.readf32(sx,0),buffer.readf32(sy,0)
                    if u>=0 and u<=1 and v>=0 and v<=1 then p[4],p[5]=u,v end
                end
                points[i]=p
            end
        end
    end
    local lengths={
        measure(points,"r","upperarm","forearm"), measure(points,"l","upperarm","forearm"),
        measure(points,"r","forearm","hand"), measure(points,"l","forearm","hand"),
    }
    joints.points,joints.segments=points,lengths
    if capturing then
        local elbow,wrist,leftY,rightY=reflectionErrors(ped,points)
        if elbow and wrist then
            debugView.elbowError=math.max(debugView.elbowError,elbow)
            debugView.wristError=math.max(debugView.wristError,wrist)
            debugView.jointSamples+=1
        end
        debugView.logIn-=elapsed
        if debugView.logIn<=0 or debugView.capture==0 then
            debugView.logIn=.25
            local speed=vise.native.call("ENTITY::GET_ENTITY_SPEED","h->f32",ped)
            log(string.format("joints mirror=%s linked=%s speed=%.2f upperR=%.1f upperL=%.1f foreR=%.1f foreL=%.1f cm elbowPeakCm=%.2f wristPeakCm=%.2f samples=%d leftYCm=%.2f rightYCm=%.2f plane=torso anchor=sternum",
                tostring(debugView.mirror),tostring(attempted.hand~=nil),speed,
                lengths[1] or -1,lengths[2] or -1,lengths[3] or -1,lengths[4] or -1,
                debugView.elbowError,debugView.wristError,debugView.jointSamples,leftY or 0,rightY or 0))
            debugView.elbowError,debugView.wristError,debugView.jointSamples=0,0,0
        end
        if debugView.capture==0 then log("joint capture complete") end
    end
end

local function drawDebug()
    local ui=vise.ui
    local w,h=ui.viewport_size()
    if w<=0 or h<=0 then return end
    if debugView.bones then
        local points=joints.points
        for _,edge in ipairs(links) do
            local a,b,c=points[edge[1]],points[edge[2]],edge[3]
            if a and b and a[4] and b[4] and (not edge[4] or debugView.fingers) then
                local x1,y1,x2,y2=a[4]*w,a[5]*h,b[4]*w,b[5]*h
                ui.draw_line(x1,y1,x2,y2,.05,.08,.12,.94,4)
                ui.draw_line(x1,y1,x2,y2,c[1],c[2],c[3],1,2)
                ui.draw_rect(x2-2,y2-2,4,4,c[1],c[2],c[3],1,2)
            end
        end
    end
    if debugView.bones or debugView.measure or debugView.capture>0 then
        local bottom=h-120
        ui.draw_rect(24,bottom,306,96,.05,.08,.12,.91,8)
        ui.draw_text(38,bottom+10,"Direita",blue[1],blue[2],blue[3],1)
        ui.draw_text(132,bottom+10,"Esquerda",orange[1],orange[2],orange[3],1)
        if debugView.measure then
            local l=joints.segments
            local function cm(n) return if n then string.format("%.1f",n) else "—" end
            ui.draw_text(38,bottom+34,"Braço      "..cm(l[1]).."  /  "..cm(l[2]).." cm",.9,.94,.99,1)
            ui.draw_text(38,bottom+53,"Antebraço  "..cm(l[3]).."  /  "..cm(l[4]).." cm",.9,.94,.99,1)
        end
        if debugView.capture>0 then
            ui.draw_text(38,bottom+73,string.format("Gravando o log  %.0f s",debugView.capture),.95,.83,.56,1)
        end
    end
    if not menu.open then return end
    local x,y=math.max(24,w*.045),math.max(38,h*.14)
    local width=math.min(444,w-x-24)
    local rowHeight=36
    local height=105+rowHeight*#menuRows
    ui.draw_rect(x,y,width,height,.045,.065,.095,.97,10)
    ui.draw_rect(x,y,4,height,.30,.78,1,1,2)
    ui.draw_text(x+20,y+15,"DOUBLE TROUBLE",.93,.97,1,1)
    ui.draw_text(x+20,y+38,"Armeiro e diagnóstico",.69,.76,.84,1)
    for i,row in ipairs(menuRows) do
        local py=y+61+(i-1)*rowHeight
        if i==menu.row then ui.draw_rect(x+12,py,width-24,32,.12,.27,.39,1,5) end
        ui.draw_text(x+23,py+8,row.label,.9,.95,1,1)
        if type(debugView[row.id])=="boolean" then
            local on=debugView[row.id]
            ui.draw_text(x+width-80,py+8,if on then "Ligado" else "Desligado",.52,.83,.99,1)
        end
    end
    ui.draw_text(x+20,y+height-29,"↑ ↓ ou direcional   •   Enter / X   •   Esc / F3",.72,.80,.88,1)
end

if vise.ui then vise.ui.on_hud(drawDebug) end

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
    local manual=readMenu()
    if manual or elapsed>=0.25 then
        elapsed=0
        local ok,reason=pcall(sample,manual)
        if not ok then
            pcall(releaseHand)
            stopped=true
            log("sampling suspended: "..tostring(reason))
            return
        end
    end
    local debugOk,debugError=pcall(readJoints,seconds)
    if not debugOk then
        debugView.bones,debugView.measure,debugView.capture=false,false,0
        joints.points,joints.segments={},{}
        log("joint diagnostics suspended: "..tostring(debugError))
    end
    local hand=attempted.hand
    if not hand then return end
    if hand.family=="short" then
        local ok,active=pcall(updateMirror,hand,seconds,session)
        if not ok or not active then
            pcall(releaseHand)
            if not ok then
                stopped=true
                log("mirror suspended: "..tostring(active))
            end
        end
    else
        local ok,selected=pcall(vise.native.call,"WEAPON::GET_SELECTED_PED_WEAPON","h->u32",hand.ped)
        if ok and selected~=pairsByFamily.long[3] then pcall(releaseHand) end
    end
end)
vise.on_unload(resetSession)
log("0.6.0-dev VISE shortarm current pose mirror | armory and world-space joint capture on F3")
