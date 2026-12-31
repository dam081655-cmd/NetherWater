#include <link.h>
#include <sys/mman.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include <pl/memory/Hook.hpp>

namespace {

constexpr const char *kModuleId = "nether_water.module";

// Minecraft 26.70 arm64. Fungsi pembaca byte +0x178: ldrb w0,[x0,#0x178]; ret
constexpr std::uintptr_t kGetterRva = 0x1049f5d0;
// Isi asli mulai dari getter (getter lalu setter), untuk cek versi.
constexpr std::uint32_t kExpected[] = {0x3945e000, 0xd65f03c0, 0x3905e001, 0xd65f03c0};
constexpr std::uint32_t kPatched = 0x2a1f03e0; // mov w0, wzr (selalu false)

std::atomic<std::uint32_t *> gTarget{nullptr};
std::atomic_bool gActive{false};
std::atomic_bool gStarted{false};
std::mutex gLock;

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

bool writeInstruction(std::uint32_t *address, std::uint32_t value) {
    const auto pageSize = static_cast<std::uintptr_t>(sysconf(_SC_PAGESIZE));
    auto *page = reinterpret_cast<void *>(reinterpret_cast<std::uintptr_t>(address) & ~(pageSize - 1));
    if (mprotect(page, pageSize, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) return false;
    __atomic_store_n(address, value, __ATOMIC_SEQ_CST);
    mprotect(page, pageSize, PROT_READ | PROT_EXEC);
    __builtin___clear_cache(reinterpret_cast<char *>(address), reinterpret_cast<char *>(address + 1));
    return true;
}

void apply() {
    std::lock_guard<std::mutex> lock(gLock);
    auto *target = gTarget.load();
    if (!target) return;
    const bool on = gActive;
    if (!writeInstruction(target, on ? kPatched : kExpected[0]))
        return status("patch gagal, errno = " + std::to_string(errno));
    status(on ? "patch getter aktif, coba taruh air di Nether" : "patch dimatikan");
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
    std::uintptr_t base = 0;
    for (int i = 0; i < 600 && !(base = findMinecraft()); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (!base) return status("libminecraftpe.so tidak ditemukan");
    std::this_thread::sleep_for(std::chrono::seconds(1));

    auto *target = reinterpret_cast<std::uint32_t *>(base + kGetterRva);
    if (std::memcmp(target, kExpected, sizeof(kExpected)) != 0)
        return status("byte tidak cocok, tidak diubah (butuh 26.70)");
    gTarget = target;
    apply();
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
                 .onToggle([](std::string_view, bool enabled) {
                     gActive = enabled;
                     apply();
                 })
                 .registerModule())
            return false;
        gActive = true;
        if (!gStarted.exchange(true))
            std::thread(install).detach();
        else
            apply();
        return true;
    }

    bool disable() {
        gActive = false;
        apply(); // kembalikan instruksi asli
        pl::modmenu::unregisterModule(kModuleId);
        return true;
    }
    bool unload() { return disable(); }
};

} // namespace

PL_REGISTER_MOD(NetherWaterMod, NetherWaterMod::instance())
