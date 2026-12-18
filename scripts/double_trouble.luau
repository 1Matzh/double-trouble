-- Double Trouble 0.6.0-dev. VISE 0.6.2, story catalog 1.0.2.1.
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
        return feedback("Aguarde o carregamento e pressione F3 novamente.")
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
    if failed>0 then return feedback("Inclusão incompleta. Tente F3 novamente.") end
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
    log(string.format("pose %s leftX=%.3f leftYZ=%.3f,%.3f right=%.3f,%.3f,%.3f pitch=%.1f index=%.1f ring=%.1f leftIndex=%.1f leftRing=%.1f",
        stage,lx,ly,lz,x,y,z,math.deg(math.asin(math.clamp(tip-base,-1,1))),span(0x48509005),span(0xD21B25F4),
        leftSpan(0x05280537),leftSpan(0x4A5811E6)))
end
local function releaseHand()
    local hand=attempted.hand
    if not hand then return end
    attempted.hand=nil
    if hand.signalled then vise.events.emit("double_trouble:es9",false) end
    -- Never hide a partner that has moved into the primary hand.
    if exists(hand.ped) and exists(hand.handle) and entityAt(hand.ped,0)~=hand.handle and entityAt(hand.ped,1)~=hand.handle
        and entityAt(hand.ped,hand.point)==hand.handle then
        visibility(hand.ped,hand.point,false)
        if hand.visible then visibility(hand.ped,hand.point,true) end
        vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",hand.handle,hand.visible)
    end
    log("dual released "..hand.family)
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
    h.gripVersion=2
    log(string.format("grip fixed %s off=%.4f,%.4f,%.4f angle=%.4f,%.4f,%.4f",h.target,
        fit[1],fit[2],fit[3],fit[4],fit[5],fit[6]))
end

local reversePlay=false
local function lateralRange(hand,seconds)
    local t=hand.range
    if not t then
        t={elapsed=0,next=0,low={},high={}}
        hand.range=t
    end
    t.elapsed+=seconds
    if t.elapsed<t.next then return end
    t.next+=.06
    local function lateral(tag)
        local x,y,z=vise.native.call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",hand.ped,tag,0,0,0)
        local side=vise.native.call("ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS","h,v3->v3",hand.ped,x,y,z)
        return side*1000
    end
    local le,re=lateral(0x052EA8FA),lateral(0xB409B89D-4294967296)
    local lw,rw=lateral(sides.left.tag),lateral(sides.right.tag)
    for i,value in ipairs({le,re,lw,rw,lw-le,rw-re}) do
        t.low[i]=math.min(t.low[i] or value,value)
        t.high[i]=math.max(t.high[i] or value,value)
    end
    if t.elapsed>=1 then
        local function span(i) return t.high[i]-t.low[i] end
        log(string.format("lateral mm L/R reverse=%s elbow=%.1f/%.1f wrist=%.1f/%.1f relative=%.1f/%.1f run=%s",
            tostring(reversePlay),span(1),span(2),span(3),span(4),span(5),span(6),tostring(hand.running)))
        hand.range=nil
    end
end
local aimControl=vise.joaat("INPUT_AIM")
local function mirrorFrame(hand,seconds)
    local ped=hand.ped
    if vise.native.call("PLAYER::PLAYER_PED_ID","->h")~=ped or not exists(ped)
        or vise.native.call("PLAYER::IS_PLAYER_DEAD","i32->b",0)
        or vise.native.call("WEAPON::GET_SELECTED_PED_WEAPON","h->u32",ped)~=pairsByFamily.short[3]
        or vise.native.call("ENTITY::_GET_NUMBER_OF_FILLED_CARRY_SLOTS","h->u32",ped)>0
        or entityAt(ped,hand.drawn)~=hand.weapon or entityAt(ped,hand.point)~=hand.handle
        or exists(entityAt(ped,1-hand.drawn)) then return false end
    local side,reason=dominantSide(ped,hand.weapon,hand.handle,hand.source)
    if side~=hand.source then
        log("mirror paused "..reason)
        return false
    end
    if side=="right" and hand.target=="left" then
        if hand.gripVersion~=2 then pinGrip(hand,leftES9) end
        hand.signalled=true
        if vise.input.just_pressed("F4") then
            reversePlay=not reversePlay
            hand.range=nil
            feedback(if reversePlay then "F4 - Ciclo reverso" else "F4 - Passo alternado")
        end
        local taskAim=vise.native.call("PED::_IS_PED_AIMING","h->b",ped)
            or vise.native.call("PLAYER::IS_PLAYER_FREE_AIMING","i32->b",0)
        local pressed=vise.native.call("PAD::IS_CONTROL_PRESSED","i32,u32->b",0,aimControl)
        -- A held trigger can be released while the aim task is still running.
        -- Retain task-only aim when the game never reported a pressed control.
        if pressed or not taskAim then hand.released=false
        elseif hand.pressed and hand.aiming then hand.released=true end
        hand.pressed=pressed
        local aiming=taskAim and not hand.released
        local speed=vise.native.call("ENTITY::GET_ENTITY_SPEED","h->f32",ped)
        hand.walking=speed>(if hand.walking then 0.08 else 0.18)
        hand.running=speed>(if hand.running then 2.3 else 2.8)
        if aiming then hand.exitTime=0
        elseif hand.aiming then hand.exitTime=0.24
        else hand.exitTime=math.max(0,(hand.exitTime or 0)-seconds) end
        local mode=if aiming then "aim" elseif hand.exitTime>0 or hand.released then "release"
            elseif hand.running then "run" elseif hand.walking then "walk" else true
        vise.events.emit("double_trouble:es9",if aiming or hand.exitTime>0 then "aim"
            elseif mode=="run" then (if reversePlay then "runReverse" else "run")
            elseif mode=="walk" then (if reversePlay then "reverse" else "walk") else true)
        if mode~=hand.mode then hand.range=nil end
        if mode=="walk" or mode=="run" then pcall(lateralRange,hand,seconds) else hand.range=nil end
        if mode~=hand.mode then
            hand.mode=mode
            log(string.format("ES9 mode=%s task=%s input=%s speed=%.2f",
                tostring(mode),tostring(taskAim),tostring(pressed),speed))
        end
        if mode=="release" and hand.exitTime>0 then pcall(sampleGrip,hand,"release") end
        if aiming~=hand.aiming then
            hand.aiming=aiming
            log("ES9 aim="..tostring(aiming))
            hand.aimFrames=0
        end
        if aiming then
            hand.aimFrames+=1
            if hand.aimFrames==15 or hand.aimFrames==60 then pcall(sampleGrip,hand,"aim") end
        end
        hand.frames+=1
        if hand.frames%60==12 and (hand.frames<600 or mode=="walk") then
            pcall(sampleGrip,hand,"FK")
        end
    end
    return true
end

local function updatePairs(s,ped,slots,types,selected)
    local occupied=vise.native.call("ENTITY::_GET_NUMBER_OF_FILLED_CARRY_SLOTS","h->u32",ped)
    local family,point,drawn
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
        local activePoint=if slots[0]==marker then 0 elseif key=="short" and slots[1]==marker then 1 else nil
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
    if not family or occupied>0 or slots[1-drawn] then releaseHand() return end
    local pair=pairsByFamily[family]
    local weapon,partnerEntity=entityAt(ped,drawn),entityAt(ped,point)
    local hand=attempted.hand
    if hand and (hand.ped~=ped or hand.handle~=partnerEntity or hand.weapon~=weapon or hand.point~=point
        or hand.drawn~=drawn or hand.family~=family) then
        releaseHand()
        hand=nil
    end
    if not exists(weapon) or not exists(partnerEntity) or weapon==partnerEntity or modelOf(partnerEntity)~=modelOf(weapon)
        or vise.native.call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",weapon)~=pair[3]
        or vise.native.call("WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT","h->u32",partnerEntity)~=pair[4] then
        releaseHand()
        return
    end
    local source,method="right","long"
    if family=="short" then
        source,method=dominantSide(ped,weapon,partnerEntity,hand and hand.source)
        if not source then releaseHand() return end
    end
    if hand and hand.source~=source then releaseHand() hand=nil end
    if hand then
        if not vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",partnerEntity) then
            vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",partnerEntity,true)
        end
        return
    end
    local target=sides[source].other
    local bone=handIndex(ped,target)
    local sourceBone=if family=="short" then handIndex(ped,source) else nil
    if bone<0 or (sourceBone and (sourceBone<0 or sourceBone==bone)) then return end
    local profile=profiles[pair[4]]
    local ok,why=pcall(syncAppearance,{original=partnerEntity,handle=weapon,ped=ped,drawn=drawn})
    if not ok then log("appearance unavailable "..tostring(why)) end
    attempted.hand={ped=ped,handle=partnerEntity,weapon=weapon,point=point,family=family,drawn=drawn,
        source=source,target=target,sourceBone=sourceBone,targetBone=bone,frames=0,
        visible=vise.native.call("ENTITY::IS_ENTITY_VISIBLE","h->b",partnerEntity)}
    visibility(ped,point,true)
    vise.native.call("ENTITY::SET_ENTITY_VISIBLE","h,b->",partnerEntity,true)
    if family=="short" and target=="left" then
        pinGrip(attempted.hand,leftES9)
    else
        local flip=target=="left"
        vise.native.call("ENTITY::ATTACH_ENTITY_TO_ENTITY","h,h,i32,v3,v3,b,b,b,b,i32->",
            partnerEntity,ped,bone,profile.x,if flip then profile.y else -profile.y,-0.01,
            0,if flip then math.pi else 0,0,false,false,false,true,2)
    end
    local linked=vise.native.call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",partnerEntity,ped)
    log(string.format("dual %s equipped=%08X partner=%08X point=%d linked=%s side=%s->%s via=%s",
        family,pair[3],pair[4],point,tostring(linked),source,target,method))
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
    local manual=vise.input.just_pressed("F3")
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
    local hand=attempted.hand
    if not hand then return end
    if hand.family=="short" then
        local ok,active=pcall(mirrorFrame,hand,seconds)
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
log("0.6.0-dev VISE ES9 FK shoulder branches | manual armory F3")
