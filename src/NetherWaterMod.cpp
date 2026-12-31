#include "GameOffsets.hpp"

#include <link.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include <pl/memory/Hook.hpp>

namespace {

constexpr const char *kModuleId = "nether_water.module";

// Byte yang dibaca fungsi 0x1049f5d0 sebelum jalur partikel uap (masih diuji).
constexpr std::size_t kEvapFlag = 0x178;

// Non-trivial destructor: returned through x8, like the game's shared_ptr.
struct SharedResult {
    std::uint8_t *object;
    void *control;
    ~SharedResult() {}
};
using Ctor = SharedResult (*)(void *, void *, void *, void *);

std::atomic<Ctor> gOriginal{nullptr};
std::atomic_bool gActive{false};
std::atomic_bool gStarted{false};
std::uintptr_t gBase = 0;

void status(const std::string &text) {
    if (auto *mod = ll::mod::NativeMod::current()) mod->getLogger().info("{}", text);
    pl::log::Logger::getOrCreate("NetherWater").info("{}", text);
    pl::modmenu::DrawCommand command;
    command.type = pl::modmenu::DrawCommandType::Text;
    command.x = 20;
    command.y = 200;
    command.size = 30;
    command.color = 0xFFFFFF00U;
    command.text = "NetherWater: " + text;
    pl::modmenu::submitDrawCommands(kModuleId, {&command, 1});
}

SharedResult ctorDetour(void *a, void *b, void *c, void *d) {
    SharedResult result = gOriginal.load()(a, b, c, d);
    if (!gActive) return result;
    std::uint8_t *object = result.object;
    std::uintptr_t vtable = 0;
    if (object) std::memcpy(&vtable, object, sizeof(vtable));
    if (vtable != gBase + offsets::kNetherDimensionVtable) {
        status("objek tidak cocok, tidak diubah");
    } else if (object[offsets::kFlagOff] != 0 || object[offsets::kFlagOn] != 1) {
        status("nilai flag tidak sesuai, tidak diubah");
    } else {
        int before = object[kEvapFlag];
        if (before == 1) object[kEvapFlag] = 0;
        status("flag 0x178 awal = " + std::to_string(before) + ", coba taruh air");
    }
    return result;
}

std::uintptr_t findMinecraft() {
    std::uintptr_t base = 0;
    dl_iterate_phdr(
        [](dl_phdr_info *info, std::size_t, void *out) {
            if (!info->dlpi_name || !std::strstr(info->dlpi_name, "libminecraftpe.so")) return 0;
            *static_cast<std::uintptr_t *>(out) = info->dlpi_addr;
            return 1;
        },
        &base);
    return base;
}

void install() {
    for (int i = 0; i < 600 && !(gBase = findMinecraft()); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (!gBase) return status("libminecraftpe.so tidak ditemukan");
    std::this_thread::sleep_for(std::chrono::seconds(1));

    auto *target = reinterpret_cast<void *>(gBase + offsets::kNetherDimensionCtor);
    if (std::memcmp(target, offsets::kNetherDimensionCtorBytes,
                    sizeof(offsets::kNetherDimensionCtorBytes)) != 0)
        return status("versi game tidak cocok (butuh 26.70)");

    static_assert(sizeof(gOriginal) == sizeof(void *));
    if (pl::memory::hook(target, reinterpret_cast<void *>(&ctorDetour), reinterpret_cast<void **>(&gOriginal)) != 0)
        return status("hook gagal");
    status("hook siap, masuk world lalu ke Nether");
}

class NetherWaterMod {
public:
    static NetherWaterMod &instance() {
        static NetherWaterMod mod;
        return mod;
    }
    bool load() { return true; }

    bool enable() {
        if (!pl::modmenu::ModuleBuilder(kModuleId, "Nether Water (eksperimen)")
                 .modId(ll::mod::NativeMod::current()->getId())
                 .description("Single player. Keluar-masuk world setelah on/off.")
                 .defaultEnabled(true)
                 .onToggle([](std::string_view, bool enabled) { gActive = enabled; })
                 .registerModule())
            return false;
        gActive = true;
        if (!gStarted.exchange(true)) std::thread(install).detach();
        return true;
    }

    bool disable() {
        gActive = false; // the hook stays and passes through
        pl::modmenu::unregisterModule(kModuleId);
        return true;
    }
    bool unload() { return disable(); }
};

} // namespace

PL_REGISTER_MOD(NetherWaterMod, NetherWaterMod::instance())
