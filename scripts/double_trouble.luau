-- Double Trouble 0.7.0-dev. VISE 1.1.0, story mode 1.0.2.1.
local call=vise.native.call
local emit=vise.events.emit
local mirrorEvent="double_trouble:pose"
local replicaEvent="double_trouble:replica"
local debugView={mirror=true,bones=false,fingers=false,measure=false,capture=0}
local wheel={open=false,items=false,progress=0,slots={}}
local mode={enabled={},grips={}}

local function log(message)
    vise.log("[Double Trouble] "..message)
end
local function exists(handle)
    return handle~=nil and vise.native.handle_valid(handle) and call("ENTITY::DOES_ENTITY_EXIST","h->b",handle)
end
local function weaponAt(ped,point)
    return call("WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX","h,i32->h",ped,point)
end
local function isShortarm(id)
    -- Legacy catalog entries remain inert in saves that used the old version.
    return id~=0 and id~=0x893068AE and id~=0x62725AA5 and call("WEAPON::_IS_WEAPON_A_SHORTARM","u32->b",id)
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
local fallbackGrip={0.0998,0.0232,0.0392,-1.1166,-2.4233,-2.4213}

local function difference(a,b)
    return {a[1]-b[1],a[2]-b[2],a[3]-b[3]}
end
local function dot(a,b)
    return a[1]*b[1]+a[2]*b[2]+a[3]*b[3]
end
local function axis(point,origin)
    local d=difference(point,origin)
    local length=math.sqrt(dot(d,d))
    if not (length>.8 and length<1.2) then return end
    return {d[1]/length,d[2]/length,d[3]/length},length
end
local function cross(a,b)
    return {a[2]*b[3]-a[3]*b[2],a[3]*b[1]-a[1]*b[3],a[1]*b[2]-a[2]*b[1]}
end
local function mirroredGrip(ped,source)
    local function hand(x,y,z)
        return {call("PED::GET_PED_BONE_COORDS","h,i32,v3->v3",ped,rightTag,x,y,z)}
    end
    local function weapon(x,y,z)
        return {call("ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS","h,v3->v3",source,x,y,z)}
    end
    local pivot=hand(0,0,0)
    local hx,sx=axis(hand(1,0,0),pivot)
    local hy,sy=axis(hand(0,1,0),pivot)
    local hz,sz=axis(hand(0,0,1),pivot)
    if not hx or not hy or not hz or dot(cross(hx,hy),hz)<.99 then return end
    local origin=weapon(0,0,0)
    local p=difference(origin,pivot)
    if not (dot(p,p)<.25^2) then return end
    -- The right and left bind hands differ by a reflection across local Z.
    -- The replica keeps the same model, so flip its lateral Y axis as well.
    local function reflectLocal(v)
        return {dot(hx,v),dot(hy,v),-dot(hz,v)}
    end
    local wx,wy=axis(weapon(1,0,0),origin),axis(weapon(0,-1,0),origin)
    if not wx or not wy or math.abs(dot(wx,wy))>.01 then return end
    local off,x,y=reflectLocal(p),reflectLocal(wx),reflectLocal(wy)
    local z=cross(x,y)
    -- Attachment rotation order 2 is ZXY. At the singularity use yaw only.
    local rx=math.asin(math.clamp(y[3],-1,1))
    local ry,rz=0,math.atan2(x[2],x[1])
    if math.abs(y[3])<.999999 then
        ry,rz=math.atan2(-x[3],z[3]),math.atan2(-y[1],y[2])
    end
    -- The socket applies the skeleton scale to the local attachment offset.
    return {off[1]/sx,off[2]/sy,off[3]/sz,rx,ry,rz,xAxis=x,yAxis=y}
end

local function sameGrip(a,b,distance,minAxisDot)
    return a and b and distanceSquared(a[1],a[2],a[3],b[1],b[2],b[3])<=distance^2
        and dot(a.xAxis,b.xAxis)>=minAxisDot and dot(a.yAxis,b.yAxis)>=minAxisDot
end

local function prepareGrip(ped,source,dt)
    mode.gripWait-=dt
    mode.gripIn=(mode.gripIn or 0)-dt
    if mode.gripIn<=0 then
        mode.gripIn=.08
        local grip=mirroredGrip(ped,source)
        -- The hand and weapon caches can briefly disagree during a draw.
        -- Resolve a local mount before showing the replica, then retain it.
        if sameGrip(grip,mode.gripCandidate,.006,.999) then
            mode.grip=grip
            mode.grips[mode.instance]=grip
        end
        mode.gripCandidate=grip
    end
    if mode.gripWait<=0 then mode.grip=mode.grip or fallbackGrip end
    if mode.grip then
        mode.gripCandidate,mode.gripIn=nil,nil
    end
end

local function pauseReplica()
    mode.gripCandidate,mode.gripIn=nil,nil
    if not mode.showing then return end
    emit(mirrorEvent,false)
    emit(replicaEvent,3)
    mode.showing=false
end

local function releaseReplica()
    pauseReplica()
    if mode.source then emit(replicaEvent,0) end
    mode.source,mode.instance,mode.replica,mode.attachBone,mode.retry=nil,nil,nil,nil,nil
    mode.grip,mode.gripWait=nil,nil
end

vise.events.on("double_trouble:replica:ready",function(hex)
    if not mode.source or type(hex)~="string" or #hex~=32 or not string.match(hex,"^%x+$") then return end
    local replica=string.gsub(hex,"..",function(byte) return string.char(tonumber(byte,16)) end)
    if mode.replica~=replica then mode.attachBone=nil end
    mode.replica=replica
end)

local function availableHands(ped,source)
    if call("TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION","h,b->b",ped,false)
       or call("TASK::GET_IS_TASK_ACTIVE","h,i32->b",ped,0x00D) then return end
    local left=call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND","h->h",ped)
    local right=call("ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND","h->h",ped)
    if (left~=mode.replica and exists(left)) or (right~=source and exists(right)) then return end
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
    if wheel.open or not debugView.mirror then pauseReplica() return end
    local source=weaponAt(ped,0)
    if weaponType(source)~=selected then releaseReplica() return end
    if mode.source~=source or mode.instance~=instance then
        releaseReplica()
        mode.source,mode.instance,mode.gripWait=source,instance,.24
        mode.grip=mode.grips[instance]
    end
    local leftBone=availableHands(ped,source)
    if not leftBone then pauseReplica() return end
    if not mode.grip then prepareGrip(ped,source,dt) end
    if not exists(mode.replica) then
        if mode.showing then pauseReplica() end
        mode.retry=(mode.retry or 0)-dt
        if mode.retry<=0 then
            mode.retry=.25
            emit(replicaEvent,1)
        end
        return
    end
    local grip=mode.grip
    if not grip then return end
    if mode.attachBone~=leftBone or not call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",mode.replica,ped) then
        -- The native attachment owns the world transform from this point on.
        call("ENTITY::ATTACH_ENTITY_TO_ENTITY","h,h,i32,v3,v3,b,b,b,b,i32->",mode.replica,ped,leftBone,
            grip[1],grip[2],grip[3],grip[4],grip[5],grip[6],false,false,false,true,2)
        if not call("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY","h,h->b",mode.replica,ped) then pauseReplica() return end
        mode.attachBone=leftBone
        vise.log(string.format("[DTgrip] weapon=%08X fixed %s hand mount xyz=%.4f,%.4f,%.4f radians=%.4f,%.4f,%.4f",
            selected,if grip==fallbackGrip then "fallback" else "reflected",grip[1],grip[2],grip[3],grip[4],grip[5],grip[6]))
    end
    if not mode.showing then
        emit(replicaEvent,2)
        call("ENTITY::SET_ENTITY_VISIBLE","h,b->",mode.replica,true)
        mode.showing=true
    end
    emit(mirrorEvent,true)
end

local guid,record=buffer.create(16),buffer.create(64)
local emptyGuid=string.rep("\0",16)
local function readGuid()
    local key=buffer.tostring(guid)
    return if key~=emptyGuid then key else nil
end

local function currentInstance(ped)
    if call("WEAPON::_GET_CURRENT_PED_WEAPON_GUID","h,buf->b",ped,guid) then return readGuid() end
end

local function holsterWeapon(ped,point)
    if not call("WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT","h,buf,i32,b->b",ped,guid,point,false) then return end
    local instance=readGuid()
    if not instance then return end
    local id=weaponType(weaponAt(ped,point))
    if id==0 then
        local inventory=call("INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED","h->i32",ped)
        if call("INVENTORY::INVENTORY_GET_INVENTORY_ITEM","i32,buf,buf,b->b",inventory,guid,record,false)
           and buffer.readstring(record,0,16)==instance then
            id=buffer.readu32(record,16)
        end
    end
    return {id=id,instance=instance}
end

-- Positions are relative to the rendered viewport and match the two shortarm
-- cards. The wheel owns navigation and commits the real weapon selection.
local cards={{x=.413,y=.225},{x=.559,y=.331}}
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
    if not wheel.open then wheel.nativeFocus,wheel.customizing=nil,false end
end)
vise.events.on("double_trouble:wheel:cursor",function(position)
    if type(position)=="table" and type(position[1])=="number" and type(position[2])=="number" then
        wheel.cursor=cursorSlot(position[1],position[2])
    end
end)
vise.events.on("double_trouble:wheel:state",function(state)
    if type(state)~="number" or state%1~=0 then return end
    local focus=state%16
    if state<0 or state>26 or focus>10 then
        wheel.nativeFocus,wheel.customizing=nil,false
        return
    end
    wheel.nativeFocus=if focus<2 then focus+1 else 0
    wheel.customizing=state>=16
end)

local cameraAction=vise.joaat("INPUT_NEXT_CAMERA")
local holdSeconds=.5
local footerEvent="double_trouble:wheel:footer"
local footerState=0

local function previewEnabled(candidate)
    local choice=wheel.choice
    if choice and choice.instance==candidate.instance and choice.id==candidate.id then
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

local function updateWheel(ped,selected,instance,dt,blocked)
    local held=vise.input.is_down("V")
    if wheel.changed then
        wheel.changed=false
        wheel.progress,wheel.holding,wheel.latched=0,nil,held
        if wheel.open then
            wheel.choice,wheel.items,wheel.focus,wheel.scan=nil,false,nil,0
        else
            wheel.commit=if not blocked then wheel.choice else nil
            wheel.commitTime=.8
            wheel.confirmTime=0
            wheel.choice,wheel.cursor=nil,nil
        end
    end
    if blocked then
        hideWheelCommand()
        wheel.progress,wheel.holding,wheel.choice,wheel.commit=0,nil,nil,nil
        return
    end
    if not wheel.open then
        hideWheelCommand()
        if wheel.commit then
            wheel.commitTime-=dt
            local choice=wheel.commit
            local matches=instance==choice.instance and selected==choice.id
            wheel.confirmTime=if matches then wheel.confirmTime+dt else 0
            if wheel.confirmTime>=.15 then
                local enabled=choice.enabled
                mode.enabled[instance]=if enabled then selected else nil
                if not enabled then
                    mode.grips[instance]=nil
                    releaseReplica()
                end
                log(string.format("Dual Wield %s for %08X",enabled and "enabled" or "disabled",selected))
                wheel.commit=nil
            elseif wheel.commitTime<=0 then wheel.commit=nil end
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
        local first,second=holsterWeapon(ped,2),holsterWeapon(ped,3)
        if instance and (not first or first.instance~=instance) and (not second or second.instance~=instance) then
            local drawn=weaponType(weaponAt(ped,0))
            if drawn==selected and isShortarm(drawn) then
                local weapon={id=drawn,instance=instance}
                if not first then first=weapon elseif not second then second=weapon end
            end
        end
        wheel.slots[1]=if first and isShortarm(first.id) then first else nil
        wheel.slots[2]=if second and isShortarm(second.id) then second else nil
        wheel.scan=.10
    end
    local x,y=vise.input.pad_axis("RX"),vise.input.pad_axis("RY")
    if wheel.nativeFocus~=nil then
        wheel.focus=wheel.nativeFocus
    elseif x*x+y*y>.22 then
        wheel.focus=if y>.45 and x>-.40 then (if x>.33 then 2 else 1) else 0
    elseif wheel.cursor~=nil then
        wheel.focus=wheel.cursor
    elseif wheel.focus==nil then
        local first,second=wheel.slots[1],wheel.slots[2]
        wheel.focus=if first and first.instance==instance then 1 elseif second and second.instance==instance then 2 else 0
    end
    local candidate=if wheel.items then nil else wheel.slots[wheel.focus]
    if held and candidate then call("PAD::DISABLE_CONTROL_ACTION","i32,u32,b->",0,cameraAction,true) end
    if not held then
        wheel.latched,wheel.holding,wheel.progress=false,nil,0
    elseif not wheel.latched and candidate then
        if wheel.holding~=candidate.instance then wheel.holding,wheel.progress=candidate.instance,0 end
        wheel.progress=math.min(holdSeconds,wheel.progress+dt)
        if wheel.progress>=holdSeconds then
            local enabled=not previewEnabled(candidate)
            wheel.choice=if enabled~=(mode.enabled[candidate.instance]==candidate.id)
                then {id=candidate.id,instance=candidate.instance,enabled=enabled} else nil
            wheel.latched=true
        end
    elseif not candidate then
        wheel.holding,wheel.progress=nil,0
    end
    showWheelCommand(candidate)
end

local menu={open=false,row=1}
local menuRows={
    {label="Shortarm mirroring", id="mirror"},
    {label="Show skeleton", id="bones"},
    {label="Show fingers", id="fingers"},
    {label="Arm measurements", id="measure"},
    {label="Log 12 seconds", id="capture"},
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
        else log("VISE overlay unavailable") end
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
        if id=="capture" then
            debugView.capture=12
            debugView.logIn=0
            debugView.elbowError,debugView.wristError,debugView.jointSamples=0,0,0
            menu.open=false
            log("joint capture started")
        else
            debugView[id]=not debugView[id]
            if id=="fingers" and debugView.fingers then debugView.bones=true end
            if id=="mirror" and not debugView.mirror and mode.showing then
                pauseReplica()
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
                tostring(debugView.mirror),tostring(mode.showing==true),speed,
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
        ui.draw_text(38,bottom+10,"Right",blue[1],blue[2],blue[3],1)
        ui.draw_text(132,bottom+10,"Left",orange[1],orange[2],orange[3],1)
        if debugView.measure then
            local l=joints.segments
            local function cm(n) return if n then string.format("%.1f",n) else "—" end
            ui.draw_text(38,bottom+34,"Upper arm   "..cm(l[1]).."  /  "..cm(l[2]).." cm",.9,.94,.99,1)
            ui.draw_text(38,bottom+53,"Forearm     "..cm(l[3]).."  /  "..cm(l[4]).." cm",.9,.94,.99,1)
        end
        if debugView.capture>0 then
            ui.draw_text(38,bottom+73,string.format("Recording log  %.0f s",debugView.capture),.95,.83,.56,1)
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
    ui.draw_text(x+20,y+38,"Diagnostics",.69,.76,.84,1)
    for i,row in ipairs(menuRows) do
        local py=y+61+(i-1)*rowHeight
        if i==menu.row then ui.draw_rect(x+12,py,width-24,32,.12,.27,.39,1,5) end
        ui.draw_text(x+23,py+8,row.label,.9,.95,1,1)
        if type(debugView[row.id])=="boolean" then
            local on=debugView[row.id]
            ui.draw_text(x+width-80,py+8,if on then "On" else "Off",.52,.83,.99,1)
        end
    end
    ui.draw_text(x+20,y+height-29,"↑ ↓ or D-pad   •   Enter / X   •   Esc / F3",.72,.80,.88,1)
end

if vise.ui then vise.ui.on_hud(drawDebug) end


local lastPed
vise.on_tick(function(dt)
    if not vise.native.available() then return end
    -- VISE may deliver game-scaled delta while the wheel runs in slow motion.
    local now=vise.time.clock()
    local seconds=if dt>0 and dt<.2 then dt else 1/60
    if wheel.time then seconds=math.clamp(now-wheel.time,0,.1) end
    wheel.time=now
    readMenu()
    local ped=call("PLAYER::PLAYER_PED_ID","->h")
    if not exists(ped) or call("PED::IS_PED_DEAD_OR_DYING","h,b->b",ped,true)
       or call("CAMERA::IS_SCREEN_FADED_OUT","->b") then
        hideWheelCommand()
        releaseReplica()
        table.clear(mode.enabled)
        table.clear(mode.grips)
        lastPed,wheel.commit,wheel.choice,wheel.scan=nil,nil,nil,0
        return
    end
    if lastPed and lastPed~=ped then
        hideWheelCommand()
        releaseReplica()
        table.clear(mode.enabled)
        table.clear(mode.grips)
        wheel.commit,wheel.choice,wheel.scan=nil,nil,0
    end
    lastPed=ped
    local selected=call("WEAPON::GET_SELECTED_PED_WEAPON","h->u32",ped)
    local needsInstance=wheel.open or wheel.changed or wheel.commit~=nil or next(mode.enabled)~=nil
    local instance=if needsInstance then currentInstance(ped) else nil
    updateWheel(ped,selected,instance,seconds,menu.open)
    if menu.open then pauseReplica() else updateReplica(ped,selected,instance,seconds) end
    readJoints(seconds)
end)
vise.on_unload(function()
    hideWheelCommand()
    releaseReplica()
end)
log("0.7.0-dev | Hold V in the weapon wheel | Per-weapon settings | F3 diagnostics")
