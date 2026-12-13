// Keybind Liberation: lets FINAL FANTASY VII REBIRTH's key settings accept Tab.
//
// While the key settings wait for a key, the game runs the pressed key's Windows key code through a hardcoded list of
// refused keys:
//
//   41 83 E8 09   sub r8d, 9       ; Tab
//   74 xx         je  refuse       ; <- replaced with two NOPs
//   41 83 E8 04   sub r8d, 4       ; Enter
//   74 xx         je  refuse
//   41 83 E8 18   sub r8d, 0x18    ; Left arrow, then Up, Right and Down
//   74 xx         je  refuse
//
// Without the first jump, Tab goes on to the game's normal "assign this key" code. The other keys are still refused,
// because the running subtraction is left in place.
//
// Built without the Windows SDK or a C runtime, so the few Windows functions used are declared here.

using u8 = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;
using u64 = unsigned long long;

extern "C"
{
__declspec(dllimport) int CloseHandle(void* handle);
__declspec(dllimport) void* CreateFileW(const wchar_t* path, u32 access, u32 share, void* security, u32 disposition,
                                        u32 flags, void* template_file);
__declspec(dllimport) int FlushInstructionCache(void* process, const void* address, u64 size);
__declspec(dllimport) void* GetCurrentProcess();
__declspec(dllimport) u32 GetModuleFileNameW(void* module, wchar_t* path, u32 size);
__declspec(dllimport) void* GetModuleHandleW(const wchar_t* name);
__declspec(dllimport) int VirtualProtect(void* address, u64 size, u32 protect, u32* old_protect);
__declspec(dllimport) int WriteFile(void* file, const void* data, u32 size, u32* written, void* overlapped);
}

namespace
{
constexpr u32 kPageExecuteReadWrite = 0x40;
constexpr u32 kGenericWrite = 0x40000000;
constexpr u32 kShareRead = 1;
constexpr u32 kCreateAlways = 2;
constexpr u32 kPatternSize = 17;
constexpr u32 kJumpOffset = 4; // the Tab jump, inside the pattern

void* g_this_dll = nullptr;

template <typename T>
T read(const u8* address)
{
    return *reinterpret_cast<const __unaligned T*>(address);
}

bool matches(const u8* p)
{
    const bool tab_jump = p[4] == 0x74 || (p[4] == 0x90 && p[5] == 0x90);
    return p[0] == 0x41 && p[1] == 0x83 && p[2] == 0xE8 && p[3] == 0x09 && tab_jump                 // Tab
        && p[6] == 0x41 && p[7] == 0x83 && p[8] == 0xE8 && p[9] == 0x04 && p[10] == 0x74            // Enter
        && p[12] == 0x41 && p[13] == 0x83 && p[14] == 0xE8 && p[15] == 0x18 && p[16] == 0x74;       // Left arrow
}

// The game exe's .text section, from its PE headers.
bool find_code(u8* image, u8*& begin, u32& size)
{
    if (!image || read<u16>(image) != 0x5A4D) return false; // "MZ"
    const u8* nt = image + read<u32>(image + 0x3C);
    if (read<u32>(nt) != 0x4550) return false; // "PE"

    const u16 section_count = read<u16>(nt + 6);
    const u8* section = nt + 24 + read<u16>(nt + 20);
    for (u16 i = 0; i < section_count; ++i, section += 40)
    {
        if (read<u32>(section) == 0x7865742E && read<u16>(section + 4) == 't') // ".text"
        {
            size = read<u32>(section + 8);
            begin = image + read<u32>(section + 12);
            return size >= kPatternSize;
        }
    }
    return false;
}

// Replaces KeybindLiberation.log in the mod's folder: <mod>\dlls\main.dll -> <mod>\KeybindLiberation.log
void write_log(const char* message, u32 address = 0)
{
    constexpr u32 kMaxPath = 1000;
    static const wchar_t kLogName[] = L"KeybindLiberation.log";
    wchar_t path[kMaxPath + sizeof(kLogName) / sizeof(wchar_t)];

    u32 length = GetModuleFileNameW(g_this_dll, path, kMaxPath);
    if (length == 0 || length >= kMaxPath) return;
    for (int separators = 0; length > 0; --length)
    {
        if (path[length - 1] == L'\\' && ++separators == 2) break;
    }
    if (length == 0) return;
    for (u32 i = 0; i < sizeof(kLogName) / sizeof(wchar_t); ++i) path[length + i] = kLogName[i];

    char text[256];
    u32 size = 0;
    auto append = [&](const char* s) { while (*s && size < sizeof(text)) text[size++] = *s++; };
    append("Keybind Liberation 1.0.0: ");
    append(message);
    if (address)
    {
        append(" (ff7rebirth_.exe+0x");
        char digit[2] = {'0', '\0'};
        for (int shift = 28; shift >= 0; shift -= 4)
        {
            if ((address >> shift) == 0) continue; // no leading zeros
            digit[0] = "0123456789ABCDEF"[(address >> shift) & 0xF];
            append(digit);
        }
        append(")");
    }
    append("\r\n");

    void* file = CreateFileW(path, kGenericWrite, kShareRead, nullptr, kCreateAlways, 0, nullptr);
    if (file == reinterpret_cast<void*>(~0ull)) return;
    u32 written;
    WriteFile(file, text, size, &written, nullptr);
    CloseHandle(file);
}

void allow_tab()
{
    u8* image = static_cast<u8*>(GetModuleHandleW(nullptr));
    u8* code;
    u32 code_size;
    if (!find_code(image, code, code_size))
    {
        write_log("nothing changed: could not read the game's code section.");
        return;
    }

    u8* found = nullptr;
    for (u8 *p = code, *last = code + code_size - kPatternSize; p <= last; ++p)
    {
        if (!matches(p)) continue;
        if (found)
        {
            write_log("nothing changed: the refused-keys check was found more than once. Unsupported game version?");
            return;
        }
        found = p;
    }
    if (!found)
    {
        write_log("nothing changed: the refused-keys check was not found. Unsupported game version?");
        return;
    }

    u8* jump = found + kJumpOffset;
    const u32 rva = static_cast<u32>(jump - image);
    if (jump[0] == 0x90)
    {
        write_log("Tab was already allowed.", rva);
        return;
    }

    u32 old_protect;
    if (!VirtualProtect(jump, 2, kPageExecuteReadWrite, &old_protect))
    {
        write_log("nothing changed: Windows refused to make the code writable.", rva);
        return;
    }
    jump[0] = 0x90;
    jump[1] = 0x90;
    VirtualProtect(jump, 2, old_protect, &old_protect);
    FlushInstructionCache(GetCurrentProcess(), jump, 2);
    write_log("Tab can now be assigned in the key settings.", rva);
}
} // namespace

// UE4SS calls this once when it starts the mod. It normally returns a mod object; UE4SS 3.0.1 skips all further calls
// into a mod that returns null, and this one has nothing more to do.
extern "C" __declspec(dllexport) void* start_mod()
{
    allow_tab();
    return nullptr;
}

// UE4SS does not load a mod without this export.
extern "C" __declspec(dllexport) void uninstall_mod(void*) {}

extern "C" int DllMain(void* module, u32 reason, void*)
{
    if (reason == 1) g_this_dll = module; // DLL_PROCESS_ATTACH
    return 1;
}
