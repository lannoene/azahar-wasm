// Copyright 2017 Citra Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the license.txt file included.

#include <algorithm>

#include <boost/serialization/array.hpp>
#include <boost/serialization/base_object.hpp>
#include <boost/serialization/shared_ptr.hpp>
#include <boost/serialization/vector.hpp>
#include <boost/serialization/weak_ptr.hpp>
#include "audio_core/audio_types.h"
#include "audio_core/none/none.h"
#include "audio_core/sink.h"
#include "common/archives.h"
#include "common/assert.h"
#include "common/common_types.h"
#include "common/hash.h"
#include "common/logging/log.h"
#include "common/settings.h"
#include "core/core.h"
#include "core/core_timing.h"

using InterruptType = Service::DSP::InterruptType;

namespace AudioCore {

DspNone::DspNone(Core::System& system) : DspNone(system, system.Memory(), system.CoreTiming()) {}

template <class Archive>
void DspNone::serialize(Archive& ar, const unsigned int) {
    ar& boost::serialization::base_object<DspInterface>(*this);
}
SERIALIZE_IMPL(DspNone)

// The value below is the "perfect" mathematical ratio of ARM11 cycles per audio frame, samples per
// frame * teaklite cycles per sample * 2 ARM11 cycles/teaklite cycle
// (160 * 4096 * 2) = (1310720)
//
// This value has been verified against a rough hardware test with hardware and LLE
static constexpr u64 audio_frame_ticks = samples_per_frame * 4096 * 2ull; ///< Units: ARM11 cycles

DspNone::DspNone(Core::System& system, Memory::MemorySystem& memory, Core::Timing& timing)
    : DspInterface(system) {
    
    core_timing = &timing;
    tick_event =
        timing.RegisterEvent("AudioCore::DspNone::tick_event", [this](u64, s64 cycles_late) {
            interrupt_handler(InterruptType::Pipe, DspPipe::Audio);

            // Reschedule recurrent event
            const double time_scale =
                Settings::values.enable_realtime_audio
                    ? std::max(0.01, // Arbitrary small value to prevent time_scale from approaching zero
                               Core::System::GetInstance().GetStableFrameTimeScale())
                    : 1.0;
            s64 adjusted_ticks = static_cast<s64>(audio_frame_ticks / time_scale - cycles_late);
            core_timing->ScheduleEvent(adjusted_ticks, tick_event);
        });
    timing.ScheduleEvent(audio_frame_ticks, tick_event);
}
DspNone::~DspNone() {
    core_timing->UnscheduleEvent(tick_event, 0);
}

u16 DspNone::RecvData(u32 register_number) {
    // bool is_dsp_shutdown = false;
    return 0;
}

bool DspNone::RecvDataIsReady(u32 register_number) const {
    return true;
}

void DspNone::SetSemaphore(u16 semaphore_value) {
    // Do nothing in HLE
}

std::vector<u8> DspNone::PipeRead(DspPipe pipe_number, std::size_t length) {
    return std::vector<u8>(length);
}

size_t DspNone::GetPipeReadableSize(DspPipe pipe_number) const {
    return 0;
}

void DspNone::PipeWrite(DspPipe pipe_number, std::span<const u8> buffer) {
    //impl->PipeWrite(pipe_number, buffer);
}

std::array<u8, Memory::DSP_RAM_SIZE>& DspNone::GetDspMemory() {
    return fakemem;
}

void DspNone::SetInterruptHandler(
    std::function<void(Service::DSP::InterruptType type, DspPipe pipe)> handler) {
    interrupt_handler = handler;
}

void DspNone::LoadComponent(std::span<const u8> component_data) {
    // HLE doesn't need DSP program. Only log some info here
    LOG_INFO(Service_DSP, "Firmware hash: {:#018x}",
             Common::ComputeHash64(component_data.data(), component_data.size()));
    // Some versions of the firmware have the location of DSP structures listed here.
    if (component_data.size() > 0x37C) {
        LOG_INFO(Service_DSP, "Structures hash: {:#018x}",
                 Common::ComputeHash64(component_data.data() + 0x340, 60));
    }
}

void DspNone::UnloadComponent() {
    // Do nothing
}

} // namespace AudioCore
