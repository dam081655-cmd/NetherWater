#pragma once
#include <cstddef>
#include <cstdint>

// Minecraft Bedrock 26.70 arm64, from the user's libminecraftpe.so (size 340430632).
// All addresses are RVAs (ELF virtual address).
namespace offsets {

// Function that builds the Nether dimension; uses the string "minecraft:nether".
inline constexpr std::uintptr_t kNetherDimensionCtor = 0x7ff8320;
inline constexpr std::uint32_t kNetherDimensionCtorBytes[] = {
    0xd10483ff, 0x6d0c23e9, 0xa90d7bfd, 0xa90e67fc, 0xa90f5ff8, 0xa91057f6, 0xa9114ff4, 0x910343fd};
// Primary vtable the constructor stores into the object.
inline constexpr std::uintptr_t kNetherDimensionVtable = 0x139efc18;

// UNCONFIRMED: two flags the Nether passes to the base constructor (0 and 1).
// The one set to 1 is the candidate for "water evaporates".
inline constexpr std::size_t kFlagOff = 0x176;
inline constexpr std::size_t kFlagOn = 0x177;

} // namespace offsets