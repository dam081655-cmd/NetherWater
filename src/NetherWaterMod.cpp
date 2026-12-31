#include <link.h>
#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include <pl/memory/Hook.hpp>

namespace {

constexpr const char *kModuleId = "nether_water.module";

// Minecraft 26.70 arm64. Fungsi pembaca byte +0x178: ldrb w0,[x0,#0x178]; ret
constexpr std::uintptr_t kGetterRva = 0x1049f5d0;
// Isi asli mulai dari getter: 3 pasang getter/setter (+0x178, +0x179, +0x17a).
// Dipakai untuk cek alamat dan untuk mencari ulang kalau alamatnya pindah.
constexpr std::uint32_t kExpected[] = {
    0x3945e000, 0xd65f03c0, 0x3905e001, 0xd65f03c0,
    0x3945e400, 0xd65f03c0, 0x3905e401, 0xd65f03c0,
    0x3945e800, 0xd65f03c0, 0x3905e801, 0xd65f03c0};
constexpr std::uint32_t kPatched = 0x2a1f03e0; // mov w0, wzr (selalu false)

std::atomic<std::uint32_t *> gTarget{nullptr};
std::atomic_bool gActive{false};
std::atomic_bool gStarted{false};
std::mutex gLock;

void status(const std::string &text) {
    if (auto *mod = ll::mod::NativeMod::current()) mod->getLogger().info("{}", text);
    pl::log::Logger::getOrCreate("NetherWater").info("{}", text);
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

struct Library {
    std::uintptr_t base = 0;
    std::vector<std::pair<std::uint32_t *, std::size_t>> code; // awal, jumlah instruksi
};

Library findMinecraft() {
    Library library;
    dl_iterate_phdr(
        [](dl_phdr_info *info, std::size_t, void *out) {
            if (!info->dlpi_name || !std::strstr(info->dlpi_name, "libminecraftpe.so")) return 0;
            auto &found = *static_cast<Library *>(out);
            found.base = info->dlpi_addr;
            for (int i = 0; i < info->dlpi_phnum; ++i) {
                const auto &header = info->dlpi_phdr[i];
                if (header.p_type == PT_LOAD && (header.p_flags & PF_X))
                    found.code.emplace_back(
                        reinterpret_cast<std::uint32_t *>(info->dlpi_addr + header.p_vaddr),
                        header.p_memsz / sizeof(std::uint32_t));
            }
            return 1;
        },
        &library);
    return library;
}

std::uint32_t *findGetter(const Library &library) {
    constexpr std::size_t length = std::size(kExpected);
    // Coba alamat 26.70 dulu (sudah terbukti).
    auto *known = reinterpret_cast<std::uint32_t *>(library.base + kGetterRva);
    for (const auto &[begin, count] : library.code)
        if (known >= begin && known + length <= begin + count &&
            std::memcmp(known, kExpected, sizeof(kExpected)) == 0)
            return known;
    // Versi lain: cari polanya, dan hanya pakai kalau cuma ada satu.
    std::uint32_t *found = nullptr;
    int total = 0;
    for (const auto &[begin, count] : library.code) {
        auto *end = begin + count;
        for (auto *p = begin;
             (p = std::search(p, end, std::begin(kExpected), std::end(kExpected))) != end; ++p) {
            found = p;
            ++total;
        }
    }
    status("pencarian pola, hasil = " + std::to_string(total));
    return total == 1 ? found : nullptr;
}

void install() {
    Library library;
    for (int i = 0; i < 600 && !(library = findMinecraft()).base; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (!library.base) return status("libminecraftpe.so tidak ditemukan");
    std::this_thread::sleep_for(std::chrono::seconds(1));

    auto *target = findGetter(library);
    if (!target) return status("fungsi tidak ditemukan, tidak diubah");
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
