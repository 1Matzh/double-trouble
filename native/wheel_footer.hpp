// Double Trouble
// Copyright (c) 2026 1Matzh. All rights reserved.
// Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
// See LICENSE in the repository or the release package for the full terms.

#pragma once

#include <windows.h>
#include <atomic>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string_view>

namespace dt {

class WheelFooter {
public:
    using Refresh = void(void*);
    static constexpr uintptr_t refreshRva = 0x22b04c0;
    static constexpr uint8_t refreshStart[] = {
        0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xec,0x58
    };

    enum class Update { idle, full, equip, unequip, fault };

    bool initialize(const uint8_t* image) {
        const uint8_t manager[] = {0x48,0x8b,0x05,0x29,0x40,0x1b,0x07,0xc3};
        const uint8_t submit[] = {0x56,0x57,0x48,0x83,0xec,0x28,0x4c,0x89,0x44,0x24,0x20};
        const uint8_t init[] = {0x56,0x48,0x83,0xec,0x20,0xc4,0xe2,0x79,0x18,0x05};
        const uint8_t remove[] = {0x48,0x81,0xec,0xa8,0x00,0x00,0x00,0xc5,0x79,0x7f};
        const uint8_t resolve[] = {0x56,0x57,0x53,0x44,0x0f,0xb6,0xc2,0x41,0xc1,0xe0,0x04};
        const uint8_t intern[] = {0x89,0xc8,0x48,0x8b,0x0d,0x27,0x85,0xa9,0x04};
        const uint8_t iconManager[] = {0x48,0x8b,0x05,0x81,0xc4,0xe7,0x08,0xc3};
        const uint8_t hasIcon[] = {0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x89,0xcf};
        const uint8_t updateIcon[] = {0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x83,0x3a,0x00};
        if (std::memcmp(image+managerRva,manager,sizeof manager) ||
            std::memcmp(image+submitRva,submit,sizeof submit) ||
            std::memcmp(image+initRva,init,sizeof init) ||
            std::memcmp(image+removeRva,remove,sizeof remove) ||
            std::memcmp(image+resolveRva,resolve,sizeof resolve) ||
            std::memcmp(image+internRva,intern,sizeof intern) ||
            std::memcmp(image+iconManagerRva,iconManager,sizeof iconManager) ||
            std::memcmp(image+hasIconRva,hasIcon,sizeof hasIcon) ||
            std::memcmp(image+updateIconRva,updateIcon,sizeof updateIcon))
            return false;
        image_=image;
        return true;
    }

    bool setCommand(std::string_view payload) {
        if (payload.empty()) return false;
        unsigned state{};
        const auto end=payload.data()+payload.size();
        const auto result=std::from_chars(payload.data(),end,state);
        if (result.ec!=std::errc{} || result.ptr!=end || state/1000>2 || state%1000>100 ||
            (state!=0 && state<1000)) return false;
        desired_.store(state,std::memory_order_relaxed);
        return true;
    }

    void setOpen(bool open) {
        open_.store(open,std::memory_order_relaxed);
        if (!open) desired_.store(0,std::memory_order_relaxed);
    }

    Update status() const { return status_.load(std::memory_order_relaxed); }
    bool dropAnchorFound() const { return dropAnchorFound_.load(std::memory_order_relaxed); }
    bool holdMeterFound() const { return holdMeterFound_.load(std::memory_order_relaxed); }

    void beforeRefresh(void* collection) {
        if (!image_ || disabled_.load(std::memory_order_relaxed)) return;
        const auto state=open_.load(std::memory_order_relaxed)
            ? desired_.load(std::memory_order_relaxed) : 0;
        if (!state && !submitted_.load(std::memory_order_relaxed)) {
            status_.store(Update::idle,std::memory_order_relaxed);
            return;
        }
        __try {
            const auto manager=function<void*()>(managerRva)();
            if (manager && static_cast<uint8_t*>(manager)+0x48==collection)
                status_.store(sync(collection,state/1000,state%1000),std::memory_order_relaxed);
        } __except(EXCEPTION_EXECUTE_HANDLER) {
            disabled_.store(true,std::memory_order_relaxed);
            status_.store(Update::fault,std::memory_order_relaxed);
        }
    }

private:
    static constexpr uintptr_t managerRva=0x6faeb0;
    static constexpr uintptr_t submitRva=0xb1e7d0;
    static constexpr uintptr_t initRva=0x1bd110;
    static constexpr uintptr_t removeRva=0x6fc300;
    static constexpr uintptr_t resolveRva=0x8e8930;
    static constexpr uintptr_t internRva=0x4f66800;
    static constexpr uintptr_t iconManagerRva=0xb1e740;
    static constexpr uintptr_t hasIconRva=0x2a53430;
    static constexpr uintptr_t updateIconRva=0xb1e750;
    static constexpr uint8_t holdStyle=1;
    static constexpr char promptId[]="DoubleTroubleWheelHold";
    // The View glyph is 39. Vodka displays the key bound to View, which defaults to V.
    static constexpr char iconToken[]="INPUT_39|PromptStyle=1,PromptId=DoubleTroubleWheelHold";
    static constexpr uint32_t category=0xd724b7e3;
    static constexpr size_t rowSize=0x2f8;
    static constexpr unsigned maxVisiblePrompts=12;

    template <class Fn>
    Fn* function(uintptr_t rva) const {
        return reinterpret_cast<Fn*>(const_cast<uint8_t*>(image_+rva));
    }

    template <class T>
    static T read(const void* ptr,size_t offset) {
        T value;
        std::memcpy(&value,static_cast<const uint8_t*>(ptr)+offset,sizeof value);
        return value;
    }

    template <class T>
    static void write(void* ptr,size_t offset,T value) {
        std::memcpy(static_cast<uint8_t*>(ptr)+offset,&value,sizeof value);
    }

    bool isDrop(const uint8_t* row) const {
        const auto actionCount=read<uint32_t>(row,0x2d8);
        if (actionCount>6) return false;
        constexpr uint32_t dropAction[]={0xea422238,0x73c198f7};
        constexpr uint32_t dropLootAction[]={0x2c66ca1f,0x11cbca75};
        const auto resolve=function<uint16_t(uint32_t,uint8_t)>(resolveRva);
        for (unsigned i=0;i<actionCount;i++) {
            const auto id=read<uint16_t>(row,0x2c0+i*4);
            if (!id) continue;
            // The input tables carry both the canonical and case-preserving action hashes.
            for (uint8_t inputTable=0;inputTable<4;inputTable++) {
                for (unsigned hash=0;hash<2;hash++)
                    if (id==resolve(dropAction[hash],inputTable) ||
                        id==resolve(dropLootAction[hash],inputTable)) return true;
            }
        }
        const auto label=reinterpret_cast<const char*>(row);
        return _strnicmp(label,"Drop",sizeof "Drop")==0 ||
               _strnicmp(label,"Soltar",sizeof "Soltar")==0;
    }

    bool owns(const void* row) const {
        return read<const void*>(row,0x2e0)==iconId_ && read<uint32_t>(row,0x2ec)==category;
    }

    void updateMeter(unsigned percent) {
        const auto manager=function<void*()>(iconManagerRva)();
        if (!manager || !function<bool(void*,const void*)>(hasIconRva)(manager,iconId_)) return;
        alignas(16) uint8_t descriptor[0x98]{};
        function<void(void*)>(initRva)(descriptor);
        write(descriptor,0x00,iconId_);
        write(descriptor,0x08,category);
        write(descriptor,0x0c,holdStyle);
        // The native icon manager passes this fraction to clockwiseGutterValue.
        write(descriptor,0x10,static_cast<float>(percent)*0.01f);
        function<void(void*,void*)>(updateIconRva)(manager,descriptor);
        if (percent>0) holdMeterFound_.store(true,std::memory_order_relaxed);
    }

    Update sync(void* collection,unsigned command,unsigned percent) {
        const auto capacity=read<uint32_t>(collection,0x18);
        const auto count=read<uint32_t>(collection,0x1c);
        auto rows=read<uint8_t*>(collection,0x20);
        if (count>capacity || capacity>1024 || (count && !rows))
            return Update::fault;

        if (command && !iconId_) {
            iconId_=function<const void*(uint32_t,const char*)>(internRva)(1,promptId);
            if (!iconId_) return Update::fault;
        }
        uint8_t* own=nullptr;
        const uint8_t* drop=nullptr;
        for (uint32_t i=0;i<count;i++) {
            const auto row=rows+i*rowSize;
            if (owns(row))
                own=row;
            else if (command && !drop && read<uint8_t>(row,0x2f2)==1 && isDrop(row))
                drop=row;
        }

        if (!command || (count>=maxVisiblePrompts && !own)) {
            if (own) {
                updateMeter(0);
                function<void(void*,uint32_t)>(removeRva)(collection,category);
            }
            submitted_.store(false,std::memory_order_relaxed);
            return command ? Update::full : Update::idle;
        }

        const char* text=command==2 ? "Unequip Dual Wield" : "Equip Dual Wield";
        if (drop) {
            const auto priority=read<int32_t>(drop,0x2e8);
            // Lower values come first. Use the next priority so the prompt sits beside Drop.
            order_=priority<std::numeric_limits<int32_t>::max() ? priority+1 : priority;
            dropAnchorFound_.store(true,std::memory_order_relaxed);
        }
        if (!own || read<uint8_t>(own,0x2f2)!=1 || read<int32_t>(own,0x2e8)!=order_ ||
            std::strcmp(reinterpret_cast<const char*>(own),text)!=0) {
            alignas(16) uint8_t descriptor[0x98]{};
            function<void(void*)>(initRva)(descriptor);
            write(descriptor,0x00,iconId_);
            write(descriptor,0x08,category);
            write(descriptor,0x0c,holdStyle);
            // The native registrar copies this borrowed UTF-8 label before returning.
            write(descriptor,0x38,text);
            write(descriptor,0x40,static_cast<uint16_t>(std::strlen(text)));
            write(descriptor,0x88,order_);
            function<void(void*,void*,const void*)>(submitRva)(collection,descriptor,iconId_);
            write<uint8_t>(collection,0x34,1); // Rebuild the native PromptRegistry list.

            // Registration can move the array. Find the entry again before writing its icon.
            rows=read<uint8_t*>(collection,0x20);
            const auto updated=read<uint32_t>(collection,0x1c);
            own=nullptr;
            if (rows && updated<=read<uint32_t>(collection,0x18) && updated<=1024)
                for (uint32_t i=0;i<updated;i++)
                    if (owns(rows+i*rowSize)) { own=rows+i*rowSize; break; }
        }

        if (!own) return Update::fault;
        static_assert(sizeof(iconToken)<=0x40);
        if (std::memcmp(own+0x200,iconToken,sizeof iconToken)) {
            std::memcpy(own+0x200,iconToken,sizeof iconToken);
            own[0x2f5]|=2u; // IconToken changed.
        }
        updateMeter(percent);
        submitted_.store(true,std::memory_order_relaxed);
        return command==2 ? Update::unequip : Update::equip;
    }

    const uint8_t* image_{};
    const void* iconId_{};
    int32_t order_{};
    std::atomic<unsigned> desired_{};
    std::atomic<bool> open_{},submitted_{},disabled_{},dropAnchorFound_{},holdMeterFound_{};
    std::atomic<Update> status_{Update::idle};
};

} // namespace dt
