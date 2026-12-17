local tick,online,player,change,fail,step
local calls,records=0,{}
local inv=-1073741822
local ready,api=false,false
local grants,owned={},{}
local hot
local generation,dead,reject=1,false,false
local unlocks,allowed={},{}
local applied,left=0,0
local original,copy=string.rep("a",16),string.rep("b",16)
local slotMap,chosen,down,carry,images,requests=nil,908866430,false,0,{},{}
local vise={
    gameui={
        save_get=function(name) assert(name=="Double Trouble") return generation,unlocks[generation] end,
        save_set=function(name,gen,payload)
            assert(name=="Double Trouble" and gen==generation and not unlocks[gen])
            unlocks[gen]=payload
            return true
        end,
        picture_load=function(path,name) images[name]=path return name end,
        picture_bind=function(key,path) images[key]=path return true end,
        picture_release=function() return true end,
    },
    input={pad_is_down=function() return down end},
    hot={take=function() return nil end, keep=function(fn) hot=fn end},
    on_tick=function(fn) tick=fn end,
    joaat=function(name)
        if name=="weaponspec_double_trouble_short_default" then return 0x893068AE end
        if name=="weaponspec_double_trouble_long_default" then return 0x62725AA5 end
        return if string.find(name,"NEXT") then 1 else 2
    end,
    log=function(s) table.insert(records,s) end,
    native={
        resolve=function() return if api then "resolved" else nil end,
        available=function() return online end,
        handle_valid=function(ped) return ped==123 or ped==original or ped==copy end,
        call=function(name,sig,a,b,c,d,e,f,g)
            calls+=1
            if name=="PLAYER::IS_PLAYER_DEAD" then return dead end
            if name=="ENTITY::IS_ENTITY_DEAD" then return false end
            if name=="PAD::IS_CONTROL_PRESSED" then return false end
            if name=="PLAYER::IS_PLAYER_CONTROL_ON" then return true end
            if name=="ENTITY::_GET_NUMBER_OF_FILLED_CARRY_SLOTS" then return carry end
            if name=="WEAPON::SET_CURRENT_PED_WEAPON" then
                assert(a==player and c==true and d==0 and e==false and f==false and g==4)
                table.insert(requests,b)
                return
            end
            if name=="PAD::IS_CONTROL_JUST_PRESSED" then return step==b end
            if name=="WEAPON::_SET_ALLOW_WEAPON_FOR_PED" then
                assert(a==player and (b==0x893068AE or b==0x62725AA5))
                allowed[b]=c
                return
            end
            if name=="ENTITY::DOES_ENTITY_EXIST" then return a==player or a==original or a==copy end
            if name=="WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX" then
                if not slotMap or not slotMap[b] then return nil end
                return if slotMap[b]==0x893068AE or slotMap[b]==0x62725AA5 then copy else original
            end
            if name=="WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT" then
                if chosen==0x893068AE then return if a==original then 0x362C337E else chosen end
                return if a==original then 0xA4C51AAE else 0x62725AA5 end
            if name=="WEAPON::_IS_WEAPON_MOD_ON_WEAPON_OBJECT" then return b==0x4024A027 and (a==original or applied>0) end
            if name=="WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS" then
                assert(a==copy and buffer.readu32(b,8)==1 and buffer.readu32(b,16)==4 and buffer.readu32(b,40)==0x4024A027)
                applied+=1
                return true
            end
            if name=="ENTITY::IS_ENTITY_VISIBLE" then assert(a==original) return false end
            if name=="ENTITY::SET_ENTITY_VISIBLE" then assert(a==original and type(b)=="boolean") return end
            if name=="ENTITY::GET_ENTITY_MODEL" then return "matching" end
            if name=="PED::GET_PED_BONE_INDEX" then return 30 end
            if name=="ENTITY::ATTACH_ENTITY_TO_ENTITY" then
                assert(a==original and b==player and carry==0 and slotMap[0]==chosen)
                left+=1
                return
            end
            if name=="ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY" then return a==original end
            if name=="WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY" then assert(a==player and b~=0) return end
            if name=="PLAYER::PLAYER_PED_ID" then return player end
            if name=="INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED" then return inv end
            if name=="ITEMDATABASE::_ITEMDATABASE_IS_KEY_VALID" then return (ready or a~=0x893068AE) and a~=999 end
            if name=="WEAPON::IS_WEAPON_VALID" then return ready or a==0x62725AA5 or a==0x362C337E end
            if name=="INVENTORY::_INVENTORY_GET_ITEM_QUANTITY_WITH_ITEMID" then
                assert(a==inv and c==true)
                return if owned[b] then "0x0000000000000001" else "0x0000000000000000"
            end
            if name=="WEAPON::HAS_PED_GOT_WEAPON" then return false end
            if name=="VISE::_GIVE_ITEM_TO_PED" then
                assert(a==player and c==1 and d==3 and api and ready)
                table.insert(grants,b)
                if reject and b==0x893068AE then return 0 end
                return 1
            end
            if name=="WEAPON::GET_SELECTED_PED_WEAPON" then return chosen end
            if name=="WEAPON::_GET_WIELDED_PED_WEAPON" then return 0 end
            if name=="WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT" then
                assert(a==123 and buffer.len(b)==16 and d==false)
                if fail then error("unsupported") end
                buffer.writeu32(b,0,c+1)
                if slotMap then return slotMap[c]~=nil end
                return c~=1
            end
            if name=="INVENTORY::INVENTORY_GET_INVENTORY_ITEM" then
                assert(a==inv and buffer.len(c)==64 and d==false)
                local p=buffer.readu32(b,0)-1
                if p==0 and not slotMap then return false end
                buffer.copy(c,0,b,0,16)
                if p==10 and not slotMap then buffer.writeu32(c,12,42) end
                buffer.writeu32(c,16,if slotMap then slotMap[p] elseif p==2 then 908866430 elseif p==3 then change else 99)
                return true
            end
            if name=="WEAPON::_IS_WEAPON_A_SHORTARM" then return a~=99 and a~=0xA4C51AAE and a~=0x62725AA5 end
            if name=="WEAPON::_IS_WEAPON_A_LONGARM" then return a==99 or a==0xA4C51AAE or a==0x62725AA5 end
            error("unexpected call "..name)
        end,
    },
}
-- SCRIPT --
assert(#records==1)
tick(.25)
assert(calls==0)
online=true
tick(.25)
assert(#records==1)
player=123
change=605848994
tick(.25)
assert(string.find(records[2],"control id=362C337E item=true weapon=true",1,true))
assert(string.find(records[3],"candidate=short id=893068AE item=false weapon=false",1,true),records[3])
assert(string.find(records[4],"candidate=long id=62725AA5 item=true weapon=true",1,true))
assert(string.find(records[5],"p0=unresolved p1=- p2=362C337E/short p3=241C85A2/short p9=00000063/long p10=guid-mismatch",1,true),records[5])
tick(.25)
step=1
change=999
tick(.25)
assert(string.find(table.concat(records),"next item") and string.find(table.concat(records),"p3=000003E7/unknown"))
step=2
tick(.25)
assert(string.find(table.concat(records),"previous item"))
step=nil
local function advance(n)
    for _=1,n do tick(.25) end
end
api=true
advance(44)
assert(#grants==0)
ready,api=true,false
advance(8)
assert(#grants==0)
api=true
advance(16)
assert(#grants==1 and grants[1]==0x893068AE)
owned[grants[1]]=true
advance(12)
assert(#grants==2 and grants[2]==0x62725AA5)
owned[grants[2]]=true
advance(12)
change=grants[1]
tick(.25)
assert(string.find(table.concat(records),"dual wield short point=3",1,true))
change=999
inv+=1
advance(60)
assert(#grants==2)
inv+=1
owned={}
advance(160)
assert(#grants==4 and grants[3]==0x893068AE and grants[4]==0x62725AA5)
assert(string.find(table.concat(records),"skipped repeat"))
assert(hot()["armory_"..tostring(inv).."_long"]=="accepted")
player=nil
tick(.25)
player=123
advance(60)
assert(#grants==4)
for _,test in ipairs({{2,3,grants[1],0x362C337E},{3,2,grants[1],0x362C337E},{9,10,grants[2],0xA4C51AAE},{10,9,grants[2],0xA4C51AAE}}) do
    local a,b,marker,source=unpack(test)
    local before=left
    slotMap={[a]=marker,[b]=source}
    chosen=0
    advance(4)
    assert(allowed[marker] and not hot().hand)
    assert(images[string.format("dt_pair_%08X",source)]==string.format("double_trouble_icons/%08X.png",source))
    slotMap[a],slotMap[0],chosen=nil,marker,marker
    carry=1
    advance(3)
    assert(not hot().hand)
    carry=0
    advance(4)
    assert(left==before+1 and hot().hand.point==b and #requests==0)
    carry=1
    tick(.25)
    assert(not hot().hand)
    carry=0
    tick(.25)
    assert(hot().hand)
    chosen=source
    tick(.25)
    assert(not hot().hand)
    slotMap={[a]=marker,[0]=source}
    advance(4)
    assert(not hot().hand and #requests==0)
end
assert(applied==1)
slotMap={[0]=grants[1],[3]=0x362C337E}
chosen=grants[1]
advance(2)
assert(hot().hand.family=="short")
slotMap={[0]=0xA4C51AAE,[2]=chosen,[3]=0x362C337E}
chosen=0xA4C51AAE
tick(.25)
assert(not hot().hand and #requests==0)
slotMap={[0]=grants[1],[9]=0xA4C51AAE}
chosen=grants[1]
advance(10)
assert(not allowed[chosen] and not hot().hand and #requests==1 and requests[1]==0x5595784F)
-- A respawn may reuse the exact same handle and inventory number.
slotMap={}
chosen=0
dead=true
advance(60)
assert(#grants==4)
dead=false
owned[grants[1]]=true
advance(39)
assert(#grants==4)
advance(70)
assert(#grants==5 and grants[5]==0x62725AA5)
-- Loading another slot invalidates both receipts, even with no dead frame.
generation+=1
owned={}
advance(14)
generation+=1
advance(39)
assert(#grants==5)
advance(95)
assert(#grants==7 and grants[6]==0x893068AE and grants[7]==0x62725AA5)
-- Attached items win over the quantity query after a reload.
generation+=1
slotMap={[3]=grants[1],[9]=grants[2]}
advance(70)
assert(#grants==7)
assert(hot().generation==generation)
-- A mission-only inventory must not receive the mod's normal story items.
local normal=inv
inv=-805306367
generation+=1
slotMap={}
advance(80)
assert(#grants==7)
inv=normal
reject=true
advance(140)
assert(#grants==11 and grants[10]==0x893068AE and grants[11]==0x62725AA5)
assert(unlocks[1]=="DT1:893068AE,62725AA5" and unlocks[generation]==unlocks[1])
fail=true
tick(.25)
assert(string.find(records[#records],"sampling suspended"))
local count=calls
tick(.25)
assert(count==calls)
print("VISE mock OK: catalog, GUID, four slot directions, pictures, wheel, carry, respawn, save loads, duplicate prevention and fail-stop")




