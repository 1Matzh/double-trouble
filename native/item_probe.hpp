#pragma once

// Read-only probe for the item interaction observed with a pistol equipped.
// The caller checks the target image and passes the existing FK input through.
namespace item_probe {

constexpr uint32_t itemTaskType = 0x162;
constexpr uint32_t es9 = 0x362c337e;
constexpr uint32_t dual = 0x893068ae;
constexpr uintptr_t brainRva = 0x04da10f0;
constexpr uintptr_t findTaskAtSlotRva = 0x04f3ea60;
constexpr size_t treeOffsets[] = {0x658, 0x650};
constexpr char const* joints[] = {
    "skel_l_upperarm", "skel_l_forearm", "skel_l_hand", "skel_l_finger10",
    "skel_r_upperarm", "skel_r_forearm", "skel_r_hand", "skel_r_finger10",
};

using Brain = void*(uint32_t);
using FindTaskAtSlot = void*(void*,uint32_t,int);
struct Task {
    uint32_t rootVtable, itemVtable, rootType, itemFlags, state;
    int activeSlot, itemSlot;
};
struct Trees {
    Task entries[2];
};
struct PoseSample {
    dt::V rotation[8];
    unsigned channels;
};

inline uintptr_t image;
inline Brain* brainFor;
inline FindTaskAtSlot* findTaskAtSlot;
inline std::atomic<void*> poseTarget{};
inline std::atomic_flag poseLock=ATOMIC_FLAG_INIT;
inline bool requested;
inline PoseSample sampled;
inline int indices[8]{};
inline double timeToSample;
inline double captureRemaining;
inline bool appleSeen;
inline bool faulted;

template<class T> T read(const void* ptr,size_t offset){
    T result;
    std::memcpy(&result,static_cast<const uint8_t*>(ptr)+offset,sizeof result);
    return result;
}

inline uint32_t vtableRva(const void* ptr){
    const auto address=read<uintptr_t>(ptr,0);
    return address>=image && address-image<184995840 ? uint32_t(address-image) : 0;
}

inline bool initialize(uintptr_t base){
    const uint8_t brainStart[]={0x89,0xc8,0x25,0x00,0x00,0x3e,0x00};
    const uint8_t searchStart[]={0x8b,0x05,0xf2,0x57,0xcf,0x02};
    if(std::memcmp(reinterpret_cast<const void*>(base+brainRva),brainStart,sizeof brainStart) ||
       std::memcmp(reinterpret_cast<const void*>(base+findTaskAtSlotRva),searchStart,sizeof searchStart))return false;
    image=base;
    brainFor=reinterpret_cast<Brain*>(base+brainRva);
    findTaskAtSlot=reinterpret_cast<FindTaskAtSlot*>(base+findTaskAtSlotRva);
    return true;
}

enum class TreeStatus { ok, noBrain, fault };

inline TreeStatus readTaskTrees(const void* ped,Trees& out){
    __try {
        const auto brain=brainFor(read<uint32_t>(ped,0x9c));
        if(!brain)return TreeStatus::noBrain;
        for(int i=0;i<2;++i){
            auto& entry=out.entries[i];
            entry.activeSlot=-1;
            entry.itemSlot=-1;
            const auto tree=read<void*>(brain,treeOffsets[i]);
            if(!tree)continue;
            entry.activeSlot=read<int>(tree,0x10);
            if(entry.activeSlot<0 || entry.activeSlot>=8)continue;
            const auto root=read<void*>(tree,0x20+size_t(entry.activeSlot)*8);
            if(root){
                entry.rootVtable=vtableRva(root);
                entry.rootType=read<uint32_t>(root,0xd0)&0x7ff;
            }
            // The state getter checks slot 1 in tree 658 and slot 3 in tree
            // 650. The active-slot getter can find the task in other slots.
            for(int slot : {entry.activeSlot,i==0?1:3}){
                const auto task=findTaskAtSlot(tree,itemTaskType,slot);
                if(!task)continue;
                entry.itemSlot=slot;
                entry.itemVtable=vtableRva(task);
                entry.itemFlags=read<uint32_t>(task,0xd0);
                const auto state=read<void*>(task,0x3f0);
                if(state)entry.state=read<uint32_t>(state,8);
                break;
            }
        }
        return TreeStatus::ok;
    } __except(EXCEPTION_EXECUTE_HANDLER){return TreeStatus::fault;}
}

inline PoseSample readPose(void* state,const float* frame,const dt::Record* records){
    PoseSample result{};
    __try {
        if(!frame || !records || !read<unsigned>(state,0x14))return result;
        const auto posed=read<unsigned>(state,0x1d8);
        const auto group=read<void*>(state,0x18);
        if(!group || !posed || posed>dt::maxBones)return result;
        const auto count=read<uint16_t>(group,0x6c);
        const auto data=read<uint8_t*>(state,0);
        if(!data || !count || count>dt::maxBones)return result;
        for(unsigned i=0;i<std::size(joints);++i){
            int index=indices[i];
            if(index<0 || index>=count)continue;
            int slot=read<int16_t>(data,posed*0x60+0x30+size_t(index)*2);
            if(slot<0 || unsigned(slot)>=posed)continue;
            auto q=dt::channel(frame,records[index].rot,{});
            if(!dt::unit(q))continue;
            result.rotation[i]=q;
            result.channels|=1u<<i;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER){return {};}
    return result;
}

inline void capture(void* state,const float* frame,const dt::Record* records){
    if(!state || state!=poseTarget.load() || poseLock.test_and_set())return;
    if(requested && state==poseTarget.load()){
        sampled=readPose(state,frame,records);
        requested=false;
    }
    poseLock.clear();
}

inline uint64_t model(vise::Host& host,vise::NativeHandle ped,uint64_t attachmentNative){
    vise::NativeCall c;
    c.push_handle(ped);
    if(host.invoke_native(attachmentNative,c)!=VISE_OK || !c.return_handle().valid())return 0;
    auto entity=c.return_handle();
    c.reset();
    c.push_handle(entity);
    return host.invoke_native(0x6DEF2C9A2589560Cull,c)==VISE_OK?c.return_u64():0;
}

inline void tick(vise::Host& host,double dt,
                 void* (*resolve)(vise::NativeHandle*),void* (*skeleton)(void*),
                 int (*indexOf)(vise::NativeHandle,const char*)){
    if(!image || faulted)return;
    if(appleSeen){
        captureRemaining-=dt;
        if(captureRemaining<=0){
            poseTarget=nullptr;
            faulted=true;
            host.log(VISE_LOG_INFO,"[DTitemCPP] capture complete");
            return;
        }
    }
    timeToSample-=dt;
    if(timeToSample>0)return;
    timeToSample=0.35;
    vise::NativeCall c;
    if(host.invoke_native(0x6471F11FF69D8A77ull,c)!=VISE_OK)return;
    auto player=c.return_handle();
    if(!player.valid()){poseTarget=nullptr;return;}
    c.reset();
    c.push_handle(player);
    if(host.invoke_native(0xA8FED2547BDA3A0Full,c)!=VISE_OK)return;
    uint32_t weapon=c.return_u32();
    c.reset();
    c.push_handle(player);
    c.push_bool(false);
    if(host.invoke_native(0x0742F4121381B7F0ull,c)!=VISE_OK)return;
    bool interaction=c.return_u32()!=0;
    if(weapon!=es9 && weapon!=dual && !interaction){poseTarget=nullptr;return;}
    void* ped=resolve(&player);
    if(!ped){poseTarget=nullptr;return;}
    Trees trees{};
    auto result=readTaskTrees(ped,trees);
    if(result==TreeStatus::noBrain){poseTarget=nullptr;return;}
    if(result==TreeStatus::fault){
        poseTarget=nullptr;
        faulted=true;
        host.log(VISE_LOG_WARN,"[DTitemCPP] task tree query unavailable, probe stopped");
        return;
    }
    uint32_t state=0,item=0;
    if(interaction){
        c.reset();
        c.push_handle(player);
        if(host.invoke_native(0x390A1492955C235Dull,c)==VISE_OK)state=c.return_u32();
        c.reset();
        c.push_handle(player);
        c.push_bool(true);
        if(host.invoke_native(0x442FF77C7FBBDA3Bull,c)==VISE_OK)item=c.return_u32();
    }
    if(!appleSeen && item==0x4406fed0){
        appleSeen=true;
        captureRemaining=90;
    }
    if(!interaction)timeToSample=1.0;
    c.reset();
    c.push_handle(player);
    float speed=host.invoke_native(0x5ACC207E04945AEFull,c)==VISE_OK?c.return_f32():0.f;
    auto leftModel=model(host,player,0xECDA45FE2912BC38ull);
    auto rightModel=model(host,player,0x562E4C2A72A20A2Full);
    const auto a=trees.entries[0],b=trees.entries[1];
    PoseSample pose{};
    auto target=skeleton(ped);
    if(!poseLock.test_and_set()){
        if(poseTarget.load()==target && !requested)pose=sampled;
        if(poseTarget.load()!=target){
            for(unsigned i=0;i<std::size(joints);++i)indices[i]=indexOf(player,joints[i]);
            poseTarget=target;
        }
        requested=target!=nullptr;
        poseLock.clear();
    }
    char line[780];
    std::snprintf(line,sizeof line,
        "[DTitemCPP] weapon=%08X item=%08X state=%08X active=%u speed=%.2f models=%016llX/%016llX "
        "tree658(slot=%d root=%03X@%08X itemSlot=%d table=%08X flags=%08X state=%08X) "
        "tree650(slot=%d root=%03X@%08X itemSlot=%d table=%08X flags=%08X state=%08X) pose=%02X",
        weapon,item,state,unsigned(interaction),double(speed),
        static_cast<unsigned long long>(leftModel),static_cast<unsigned long long>(rightModel),
        a.activeSlot,a.rootType,a.rootVtable,a.itemSlot,a.itemVtable,a.itemFlags,a.state,
        b.activeSlot,b.rootType,b.rootVtable,b.itemSlot,b.itemVtable,b.itemFlags,b.state,pose.channels);
    host.log(VISE_LOG_INFO,line);
    if(pose.channels){
        char rotations[420];
        int n=std::snprintf(rotations,sizeof rotations,"[DTitemCPP] FK prev");
        for(unsigned i=0;i<std::size(joints) && n>=0 && size_t(n)<sizeof rotations;++i){
            const auto q=pose.rotation[i];
            n+=std::snprintf(rotations+n,sizeof rotations-size_t(n)," %+.3f,%+.3f,%+.3f,%+.3f",
                double(q.x),double(q.y),double(q.z),double(q.w));
        }
        host.log(VISE_LOG_INFO,rotations);
    }
}

} // namespace item_probe
