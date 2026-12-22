local f3,hints=false,0
local keyPressed,drawHud=nil,nil
local menuLabels={}
local drawnLines=0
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
local prop=string.rep("c",16)
local lh,rh=nil,copy
local grips={}
local fixed=0
local pulses=0
local aiming,mode=false,nil
local reloading,firing=false,false
local speed=0
local itemInteraction=false
local nativeInteraction=false
local partnerLinked=true
local refreshPoint
local partnerVisible,partnerAlpha,partnerDrawable=false,255,true
local holsterVisible,partnerRendering=false,false
local appearanceRequests=0
local stockHidesPartner=false
local shortComponentAttempts,shortComponents=0,nil
local shortPartner,shortComponentsRequests=0,0
local returnedVisibility=0
local genericWeapon,rebuiltMarker=nil,false
local crouch=0
local ambiguous=false
local jointTags={
    skel_r_upperarm=101,skel_l_upperarm=102,
    skel_r_forearm=103,skel_l_forearm=104,
    skel_r_hand=105,skel_l_hand=106,
    skel_r_clavicle=107,skel_l_clavicle=108,
    mh_sternum=109,mh_ribupper=110,mh_ribmid=111,
}
local sampledJoints={
    [101]={9.54,20.25,3.5},[102]={9.50,19.75,3.5},
    [103]={9.62,20.25,3.3},[104]={9.65,19.75,3.3},
    [105]={9.74,20.25,3.1},[106]={9.69,19.75,3.1},
    [107]={9.44,20.20,3.5},[108]={9.50,19.80,3.5},
    [109]={9.86,20.01,3.4},[110]={10,20.01,3.4},[111]={10,20.01,3.2},
}
local vise={
    on_unload=function(fn) assert(type(fn)=="function") end,
    ui={
        available=function() return true end,
        on_hud=function(fn) drawHud=fn end,
        viewport_size=function() return 1920,1080 end,
        draw_rect=function() end,
        draw_text=function(_,_,label) menuLabels[label]=true end,
        draw_line=function() drawnLines+=1 end,
    },
    events={emit=function(topic,on)
        if topic=="double_trouble:short:partner" then
            assert(type(on)=="number" and on~=0x893068AE)
            shortPartner=on
            return
        end
        if topic=="double_trouble:short:components" then
            assert(genericWeapon==shortPartner and (on==2 or on==3 or on==12 or on==13))
            shortComponentsRequests+=1
            return
        end
        if topic=="double_trouble:short:refresh" then
            refreshPoint=on
            return
        end
        if topic=="double_trouble:es9:display" then
            if on==0 or on==1 then
                assert(slotMap[on]==chosen and chosen~=0x893068AE and mode==false)
                returnedVisibility+=1
                partnerVisible=true
            else
                assert((on==2 or on==3) and chosen==0x893068AE and mode==true and not nativeInteraction and not itemInteraction)
                appearanceRequests+=1
            end
            return
        end
        assert(topic=="double_trouble:es9" and type(on)=="boolean")
        mode=on
        if on then
            assert(chosen==0x893068AE and lh~=prop and rh~=prop and not itemInteraction and not nativeInteraction)
            pulses+=1
        end
    end},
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
    input={just_pressed=function(key)
        if key=="F3" then local pressed=f3 f3=false return pressed end
        if keyPressed==key then keyPressed=nil return true end
        return false
    end,pad_is_down=function() return down end},
    hot={take=function() return nil end, keep=function(fn) hot=fn end},
    on_tick=function(fn) tick=fn end,
    joaat=function(name)
        if name=="weaponspec_double_trouble_short_default" then return 0x893068AE end
        if name=="weaponspec_double_trouble_long_default" then return 0x62725AA5 end
        if jointTags[name] then return jointTags[name] end
        return if string.find(name,"NEXT") then 1 else 2
    end,
    log=function(s) table.insert(records,s) end,
    native={
        resolve=function() return if api then "resolved" else nil end,
        available=function() return online end,
        handle_valid=function(ped) return ped==123 or ped==original or ped==copy or ped==prop end,
        call=function(name,sig,a,b,c,d,e,f,g,flags,blendIn,blendOut)
            calls+=1
            if string.find(name,"ANIM_DICT",1,true) or name=="TASK::PLAY_ENTITY_SCRIPTED_ANIM" then
                error("current-pose path must not stream or play a clip")
            end
            if name=="PED::IS_PED_RELOADING" then return reloading end
            if name=="PED::IS_PED_SHOOTING" then return firing end
            if name=="VISE::_SHOW_HINT" then
                assert(buffer.tostring(a)=="Double Trouble\0" and buffer.readu8(b,buffer.len(b)-1)==0)
                hints+=1
                return 1
            end
            if name=="PED::_IS_PED_AIMING" or name=="PLAYER::IS_PLAYER_FREE_AIMING" then return aiming end
            if name=="TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION" then
                assert(sig=="h,b->b" and b==false)
                return itemInteraction
            end
            if name=="PLAYER::IS_PLAYER_DEAD" then return dead end
            if name=="ENTITY::IS_ENTITY_DEAD" then return false end
            if name=="PAD::IS_CONTROL_PRESSED" then return false end
            if name=="PAD::DISABLE_CONTROL_ACTION" then return end
            if name=="GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD" then
                assert(sig=="v3,buf,buf->b")
                buffer.writef32(d,0,.3)
                buffer.writef32(e,0,.5)
                return true
            end
            if name=="ENTITY::GET_ENTITY_SPEED" then return speed end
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
            if name=="ENTITY::DOES_ENTITY_EXIST" then return a==player or a==original or a==copy or a==prop end
            if name=="WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX" then
                if not slotMap or not slotMap[b] then return nil end
                return if slotMap[b]==0x893068AE or slotMap[b]==0x62725AA5 then copy else original
            end
            if name=="WEAPON::_GET_WEAPON_TYPE_FROM_OBJECT" then
                if genericWeapon then return if a==original or rebuiltMarker then genericWeapon else 0x893068AE end
                if chosen==0x893068AE then return if a==original then 0x362C337E else chosen end
                return if a==original then 0xA4C51AAE else 0x62725AA5 end
            if name=="WEAPON::_IS_WEAPON_MOD_ON_WEAPON_OBJECT" then
                if b==shortComponents then return a==original or shortComponentAttempts>=2 end
                return b==0x4024A027 and (a==original or applied>0)
            end
            if name=="WEAPON::_ADD_WEAPON_OBJECT_COMPONENTS" then
                assert(a==copy and buffer.readu32(b,8)==1 and buffer.readu32(b,16)==4)
                local part=buffer.readu32(b,40)
                if part==shortComponents then shortComponentAttempts+=1 else assert(part==0x4024A027) applied+=1 end
                return true
            end
            if name=="ENTITY::IS_ENTITY_VISIBLE" then assert(a==original) return partnerVisible end
            if name=="ENTITY::IS_ENTITY_VISIBLE_TO_SCRIPT" then assert(a==original) return not stockHidesPartner end
            if name=="ENTITY::SET_ENTITY_VISIBLE" then
                assert(a==original and type(b)=="boolean")
                partnerVisible=b and not stockHidesPartner
                return
            end
            if name=="ENTITY::GET_ENTITY_ALPHA" then assert(a==original) return partnerAlpha end
            if name=="ENTITY::DOES_ENTITY_HAVE_DRAWABLE" then assert(a==original) return partnerDrawable end
            if name=="TASK::GET_IS_TASK_ACTIVE" then assert(a==player and b==0x00D) return nativeInteraction end
            if name=="ENTITY::GET_ENTITY_MODEL" then
                if genericWeapon and a==copy and not rebuiltMarker then return "old marker model" end
                return "matching"
            end
            if name=="PED::GET_PED_BONE_INDEX" then
                if sampledJoints[b] then return b end
                if b==2 then return 30 end -- diagnostic joints use the mocked skeleton
                if b==0x052EA8FA or b==0xB409B89D-4294967296 then return -1 end
                if b==0xA49BBD43-4294967296 then return 30 end
                assert(b==0xB35ABA83-4294967296)
                return 51
            end
            if name=="ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND" then return lh end
            if name=="ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND" then return rh end
            -- Ped at (10,20,2), local right along world +Y and forward along -X.
            if name=="ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE" then
                if sampledJoints[b] then return table.unpack(sampledJoints[b]) end
                assert(a==player and (b==30 or b==51))
                return 9.5,if b==30 then 19.75 else 20.25,3.5-crouch
            end
            if name=="ENTITY::GET_ENTITY_COORDS" then
                assert(a==copy)
                return 9.5,if ambiguous then 20 else 19.76,3.5-crouch
            end
            if name=="ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS" then return c-20,10-b,d-2 end
            if name=="PED::GET_PED_BONE_COORDS" then
                local y=if b==0xA49BBD43-4294967296 then 19.75 else 20.25
                return 9.5-d,y+c,3.5-crouch+e
            end
            if name=="ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS" then
                if a==player then return 10-c,20+b,2+d end
                local y=if lh==copy or not rh then 19.75 else 20.25
                return 9.5-c,y+b,3.4-crouch+d
            end
            if name=="ENTITY::ATTACH_ENTITY_TO_ENTITY" then
                assert(a==original and b==player and lh~=prop and rh~=prop and (slotMap[0]==chosen or slotMap[1]==chosen))
                table.insert(grips,c)
                if math.abs(f+0.1)<0.001 then
                    fixed+=1
                    assert(math.abs(d)<0.001 and math.abs(e)<0.001 and math.abs(math.abs(blendIn)-math.pi)<0.001)
                else left+=1 end
                return
            end
            if name=="ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY" then return a==original and partnerLinked end
            if name=="WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY" then
                assert(a==player and b~=0)
                if holsterVisible~=c then holsterVisible,partnerRendering=c,c end
                return
            end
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
local function press()
    local before=#grants
    f3=true
    tick(1/60)
    assert(not f3)
    assert(#grants==before)
    drawHud()
    assert(menuLabels["Adicionar opções ao armeiro"])
    keyPressed="ENTER"
    tick(1/60)
end
api=true
press()
advance(44)
assert(#grants==0)
ready,api=true,false
press()
advance(8)
assert(#grants==0)
api=true
advance(160)
assert(#grants==0 and not unlocks[1])
press()
assert(hints>0)
assert(#grants==2 and grants[1]==0x893068AE)
owned[grants[1]]=true
press()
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
assert(#grants==2)
press()
press()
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
    lh=prop
    advance(3)
    assert(not hot().hand)
    carry=0
    lh=nil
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
-- The grip stops when the hand becomes busy.
local marker,es9=grants[1],0x362C337E
slotMap={[0]=marker,[2]=es9}
chosen=marker
advance(2)
local prior,attached=fixed,#grips
assert(mode==true)
local baseline=pulses
for _=1,70 do tick(1/60) end
assert(mode==true and pulses==baseline+70 and hot().hand.fixed and fixed==prior)
assert(hot().hand.target=="left" and #grips==attached and grips[#grips]==30)
lh=original
crouch=0.5
tick(1/60)
assert(mode==true)
aiming=true
tick(1/60)
assert(mode==true)
firing=true
tick(1/60)
assert(mode==true)
firing,aiming=false,false
reloading=true
tick(1/60)
assert(mode==true)
reloading=false
for _,newSpeed in ipairs({0,1.2,5.5,.12,0}) do
    speed=newSpeed
    tick(1/60)
    assert(mode==true)
end
lh=prop
tick(1/60)
assert(not hot().hand and mode==false)
advance(2)
assert(not hot().hand and mode==false)
lh=nil
advance(1)
assert(hot().hand.source=="right" and mode==true)
-- An occupied carry slot does not mean the left hand is occupied. Keep the
-- pickup task in control even during the interval before its bag is attached.
carry=1
tick(1/60)
assert(not hot().hand and mode==false)
advance(1)
assert(not hot().hand and mode==false)
lh=prop
advance(3)
assert(not hot().hand and mode==false)
carry=2
advance(3)
assert(not hot().hand and mode==false)
carry,lh,nativeInteraction=1,nil,true -- visual exits before the task finishes
advance(1)
assert(not hot().hand and mode==false)
nativeInteraction=false
advance(1)
assert(hot().hand and mode==true and partnerRendering and partnerVisible)
advance(3)
assert(hot().hand and mode==true and carry==1)
nativeInteraction=true -- stow starts while the hands and carry count still look unchanged
tick(1/60)
assert(not hot().hand and mode==false)
carry=0
advance(2)
assert(not hot().hand and mode==false)
nativeInteraction=false
advance(1)
assert(hot().hand and mode==true)
nativeInteraction=true -- another action, e.g. closing the trunk with no bags
tick(1/60)
assert(not hot().hand and mode==false)
advance(1)
assert(not hot().hand and mode==false)
nativeInteraction=false
advance(1)
assert(hot().hand and mode==true)
-- Prepare the first draw. Right-hand components can be applied before the
-- inventory partner has a drawable, even when the engine confirms them late.
slotMap,chosen={[0]=es9,[3]=marker},es9
advance(1)
assert(not hot().hand and mode==false)
shortComponents,partnerDrawable=0x505E4B62,false
slotMap,chosen={[0]=marker,[2]=es9},marker
advance(1)
assert(hot().hand and mode==true and shortComponentAttempts==1)
partnerDrawable=true
advance(1)
assert(shortComponentAttempts==2)
assert(hot().hand and mode==true and partnerRendering and partnerVisible and partnerAlpha==255)
assert(chosen==marker and #requests==1)
-- If the engine keeps the attached weapon hidden, request the holster visibility
-- change during draw. The retry must be bounded and keep the existing attachment.
local beforeHidden,binds=appearanceRequests,#grips
stockHidesPartner,partnerVisible=true,false
advance(8)
assert(hot().hand and mode==true and appearanceRequests==beforeHidden+1 and #grips==binds)
stockHidesPartner=false
-- The wheel selects the regular item while the original object is still in
-- its holster. Recover it only after that same handle moves into the hand.
local returnsBefore=returnedVisibility
stockHidesPartner,partnerVisible=true,false
chosen=es9
advance(1)
assert(not hot().hand and mode==false and returnedVisibility==returnsBefore)
slotMap={[0]=es9,[3]=marker}
advance(1)
assert(partnerVisible and returnedVisibility==returnsBefore+1 and mode==false)
stockHidesPartner=false
slotMap,chosen={[0]=marker,[2]=es9},marker
advance(1)
assert(hot().hand and mode==true)
-- Compare the same character with the mirror off and back on, and draw joints.
local function menuKey(key)
    keyPressed=key
    tick(.05)
end
f3=true
tick(.05)
menuKey("DOWN")
menuKey("ENTER")
assert(not hot().hand and mode==false)
menuKey("ENTER")
menuKey("DOWN")
menuKey("ENTER")
local previousLines=drawnLines
drawHud()
assert(drawnLines>previousLines)
menuKey("ENTER") -- turn the overlay off
menuKey("UP")
menuKey("UP") -- return to the grant row
menuKey("ESCAPE")
advance(1)
assert(hot().hand.source=="right" and mode==true)
f3=true
tick(.05)
menuKey("UP") -- wrap from the first row to the log capture
menuKey("ENTER")
advance(49)
local logged=table.concat(records)
assert(string.find(logged,"joint capture started",1,true))
assert(string.find(logged,"joints mirror=true linked=true",1,true))
assert(string.find(logged,"elbowPeakCm=3.61 wristPeakCm=5.39",1,true))
assert(string.find(logged,"leftYCm=31.00 rightYCm=26.00 plane=torso anchor=sternum",1,true))
assert(string.find(logged,"joint capture complete",1,true))
f3=true
tick(.05)
menuKey("DOWN") -- return to the armory action for later tests
menuKey("ESCAPE")
-- An item task gets the left arm before the object is attached.
itemInteraction=true
tick(1/60)
assert(not hot().hand and mode==false and carry==0)
advance(2)
assert(not hot().hand and mode==false)
itemInteraction=false
advance(1)
assert(hot().hand.source=="right" and mode==true)
-- A detached partner must never keep the native left-hand reservation active.
partnerLinked=false
local beforeDetached=pulses
tick(1/60)
assert(not hot().hand and mode==false and pulses==beforeDetached)
partnerLinked=true
advance(1)
assert(hot().hand.source=="right" and mode==true)
local beforeSwitch=#grips
-- Hand switch while the inventory still reports the marker at point 0.
lh,rh=copy,nil
tick(1/60)
assert(not hot().hand)
advance(1)
assert(not hot().hand and mode==false and #grips==beforeSwitch)
for _=1,40 do tick(1/60) end
assert(fixed==prior and not hot().hand)
rh=prop
advance(2)
assert(not hot().hand)
rh=nil
slotMap={[1]=marker,[3]=es9}
advance(1)
assert(not hot().hand and mode==false)
carry=1
tick(1/60)
assert(not hot().hand)
carry=0
advance(1)
assert(not hot().hand)
lh,rh=nil,nil
slotMap={[0]=marker,[3]=es9}
ambiguous=true
advance(1)
assert(not hot().hand)
ambiguous=false
advance(1)
assert(not hot().hand)
chosen=es9
tick(1/60)
assert(not hot().hand)
lh,rh=nil,copy
crouch=0
-- The same inventory entry can use a pistol, a revolver or another shortarm.
-- Wait for a rebuilt marker and preserve single-weapon behavior on wheel changes.
for i,id in ipairs({0x5875B5DC,0x63900E61,0x817F229B}) do
    local markerPoint=if i%2==1 then 2 else 3
    local partnerPoint=5-markerPoint
    genericWeapon,rebuiltMarker=id,false
    slotMap,chosen={[partnerPoint]=id},0
    advance(1)
    assert(shortPartner==id and not hot().hand)
    slotMap[markerPoint]=es9
    advance(1)
    assert(shortPartner==0 and not hot().hand)
    slotMap,chosen={[markerPoint]=marker,[partnerPoint]=id},0
    advance(1)
    assert(shortPartner==id and allowed[marker] and not hot().hand)
    local requestsBefore,partsBefore=#requests,shortComponentsRequests
    slotMap,chosen={[0]=marker,[partnerPoint]=id},marker
    refreshPoint=nil
    advance(1)
    assert(not hot().hand and mode==false and refreshPoint==partnerPoint)
    rebuiltMarker=true
    refreshPoint=nil
    advance(2)
    assert(hot().hand.partner==id and hot().hand.point==partnerPoint and mode==true and refreshPoint==nil)
    assert(shortComponentsRequests==partsBefore+2 and #requests==requestsBefore)
    nativeInteraction=true
    tick(1/60)
    assert(not hot().hand and mode==false)
    nativeInteraction=false
    advance(1)
    assert(hot().hand and mode==true)
    slotMap,chosen={[0]=id,[markerPoint]=marker},id
    advance(1)
    assert(shortPartner==id and not hot().hand and mode==false and #requests==requestsBefore)
end
slotMap,chosen={[2]=marker},0
advance(3)
assert(shortPartner==0 and not allowed[marker])
genericWeapon=nil
-- A respawn may reuse the exact same handle and inventory number.
slotMap={}
chosen=0
dead=true
press()
advance(60)
assert(#grants==4)
dead=false
owned[grants[1]]=true
advance(39)
assert(#grants==4)
advance(70)
assert(#grants==4)
press()
assert(#grants==5 and grants[5]==0x62725AA5)
-- Loading another slot invalidates both receipts, even with no dead frame.
generation+=1
owned={}
advance(14)
generation+=1
advance(39)
assert(#grants==5)
advance(95)
assert(#grants==5 and not unlocks[generation])
press()
assert(#grants==7 and grants[6]==0x893068AE and grants[7]==0x62725AA5)
-- Attached items win over the quantity query after a reload.
generation+=1
slotMap={[3]=grants[1],[9]=grants[2]}
advance(70)
press()
assert(#grants==7)
assert(hot().generation==generation)
-- A mission-only inventory must not receive the mod's normal story items.
local normal=inv
inv=-805306367
generation+=1
slotMap={}
press()
advance(80)
assert(#grants==7 and not unlocks[generation])
inv=normal
reject=true
advance(140)
assert(#grants==7)
press()
assert(#grants==9 and not unlocks[generation])
reject=false
press()
assert(#grants==10 and grants[9]==0x62725AA5 and grants[10]==0x893068AE)
assert(unlocks[1]=="DT1:893068AE,62725AA5" and unlocks[generation]==unlocks[1])
fail=true
tick(.25)
assert(string.find(records[#records],"sampling suspended"))
local count=calls
tick(.25)
assert(count==calls)
assert(not string.find(table.concat(records),"grip skipped"))
assert(pulses>0 and mode==false)
print("VISE mock OK: manual F3, ES9 current-pose mirror across movement, aim, reload and firing, hand transfers, item interactions, crouch, catalog, GUID, four slot directions, pictures, wheel, carry, respawn, save loads, duplicate prevention and fail-stop")
