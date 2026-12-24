// Offline logic test for TruAchievements (v0.8.37 source; covers v0.8.22-v0.8.37):
// unified anchor-prefiltered script scanner (single pass, fresh snapshot,
// generation-protected apply, no redundant rescan), Master Survivalist from the
// Arctic finale native call only, worker thread handoff, custom toast WAV sound
// + game chime DRM/FSB4 decode, footer prompts, font UV inset, input block,
// Title Update text loading, Swan Diver 14/17/18 f16 un-gate, masked signatures,
// native awards.
#include "../src/TruAchievements.cpp"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) {
    if (ok) { ++g_pass; printf("PASS %s\n", what); }
    else { ++g_fail; printf("FAIL %s\n", what); }
}
static int Seen(int id) { int s = AchievementSlot(id); return s >= 0 ? (int)g_seen[s] : -1; }

// v0.8.31 S3 hook wrapper harness: fake original poll + thiscall invoker.
static void* g_testHookFn = nullptr;
static DWORD g_callThis = 0, g_callArg3 = 0, g_callRet = 0;
static void* g_callBuf = nullptr;
static int g_callMax = 0;
static int g_fakeThis = 0, g_fakeBufAddr = 0, g_fakeMax = 0, g_fakeFlag = 0, g_fakeRet = 0;
static void CallHookViaGlobals() {
    __asm {
        push ebx
        mov eax, g_callArg3
        mov edx, g_callMax
        mov ebx, g_callBuf
        push eax
        push edx
        push ebx
        mov ecx, g_callThis
        call dword ptr [g_testHookFn]
        mov g_callRet, eax
        pop ebx
    }
}
__declspec(naked) void FakePollTramp() {
    __asm {
        mov g_fakeThis, ecx
        mov eax, dword ptr [esp + 4]
        mov g_fakeBufAddr, eax
        mov eax, dword ptr [esp + 8]
        mov g_fakeMax, eax
        mov eax, dword ptr [esp + 0xc]
        mov g_fakeFlag, eax
        mov eax, g_fakeRet
        ret 0xc
    }
}
static void ResetState() {
    memset((void*)g_seen, 0, sizeof(g_seen));
    memset((void*)g_earnedPersisted, 0, sizeof(g_earnedPersisted));
    g_pendingHead = g_pendingTail = 0;
}

struct FakeSw { DWORD addr, guardAddr, setAddr; };

static FakeSw MakeFakeSw(unsigned char* p, const DWORD* words, const BYTE* mask, int len,
                         DWORD guardOff, DWORD guardOld, DWORD setOff, DWORD stickyInsn) {
    FakeSw f = {0};
    memset(p, 0, 0x300);
    for (int i = 0; i < len; ++i) {
        DWORD w = mask[i] ? words[i] : 0x12345000u + (DWORD)i;
        *(DWORD*)(p + i * 4) = w;
    }
    *(DWORD*)(p + guardOff) = guardOld;
    *(DWORD*)(p + setOff - 8) = stickyInsn;
    *(DWORD*)(p + setOff - 4) = 0x65000000u;
    *(DWORD*)(p + setOff) = 0x55667788u;
    *(DWORD*)(p + 0x1c) = 0x11223344u;
    f.addr = (DWORD)(uintptr_t)p;
    f.guardAddr = f.addr + guardOff;
    f.setAddr = f.addr + setOff;
    return f;
}

static void PollStep(const char* a, const char* b) {
    ProgressSnap p, c;
    memset(&p, 0, sizeof(p)); memset(&c, 0, sizeof(c));
    p.obj = c.obj = 0x1234; p.level = c.level = 0;
    strcpy_s(p.levelName, sizeof(p.levelName), a);
    strcpy_s(c.levelName, sizeof(c.levelName), b);
    p.hardDifficulty = c.hardDifficulty = 2.0f;
    OnProgressChange(p, c);
}
static void ResetPollerCtx() {
    ResetState();
    g_persistEnabled = false;
    g_chapters = true;
    g_prologueActive = false;
    g_mainGameSeen = false;
}


// ---- v0.8.24 device-hook slot tests (C1/C2/C3) ----
static int g_fakeResetCalls = 0;
static int g_fakeEndCalls = 0;
static HRESULT STDMETHODCALLTYPE FakeOrigReset(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*) {
    ++g_fakeResetCalls; return S_OK;
}
static HRESULT STDMETHODCALLTYPE FakeOrigEndScene(IDirect3DDevice9*) {
    ++g_fakeEndCalls; return S_OK;
}
static HRESULT STDMETHODCALLTYPE FakeForeignEndScene(IDirect3DDevice9*) { return S_OK; }
static HRESULT STDMETHODCALLTYPE FakeForeignReset(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*) { return S_OK; }

struct FakeHookDev {
    void** vt;
    void* devMem;
    void* vtMem;
};
static FakeHookDev MakeFakeHookDev(void* origEnd, void* origReset) {
    FakeHookDev d;
    d.devMem = VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    d.vtMem = VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    memset(d.devMem, 0, 0x1000);
    memset(d.vtMem, 0, 0x1000);
    d.vt = (void**)d.vtMem;
    *(void**)d.devMem = (void*)d.vt;
    d.vt[42] = origEnd;
    d.vt[16] = origReset;
    return d;
}
static IDirect3DDevice9* HookDevPtr(const FakeHookDev& d) {
    return (IDirect3DDevice9*)d.devMem;
}

// v0.8.34 WAV builder helpers for the custom-sound tests.
static void TestPutLe16(unsigned char* p, uint16_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}
static void TestPutLe32(unsigned char* p, uint32_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}
static size_t BuildTestWav(unsigned char* out, size_t cap, uint16_t formatTag,
                           uint16_t channels, uint32_t rate, uint16_t bits,
                           bool extensible, const unsigned char* data, size_t dataLen) {
    size_t fmtSize = extensible ? 40u : 16u;
    size_t total = 12u + 8u + fmtSize + 8u + dataLen + (dataLen & 1u);
    if (!out || total > cap) return 0;
    memset(out, 0, total);
    memcpy(out, "RIFF", 4);
    TestPutLe32(out + 4, (uint32_t)(total - 8u));
    memcpy(out + 8, "WAVE", 4);
    size_t p = 12u;
    memcpy(out + p, "fmt ", 4);
    TestPutLe32(out + p + 4u, (uint32_t)fmtSize);
    unsigned char* f = out + p + 8u;
    uint16_t blockAlign = (uint16_t)(channels * (bits / 8u));
    TestPutLe16(f, extensible ? (uint16_t)0xFFFEu : formatTag);
    TestPutLe16(f + 2, channels);
    TestPutLe32(f + 4, rate);
    TestPutLe32(f + 8, rate * (uint32_t)blockAlign);
    TestPutLe16(f + 12, blockAlign);
    TestPutLe16(f + 14, bits);
    if (extensible) {
        TestPutLe16(f + 16, 22u);
        TestPutLe16(f + 18, bits);
        TestPutLe32(f + 20, 0u);
        TestPutLe32(f + 24, formatTag);
        static const unsigned char kTail[12] = {
            0x00, 0x00, 0x10, 0x00, 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71
        };
        memcpy(f + 28, kTail, sizeof(kTail));
    }
    p += 8u + fmtSize;
    memcpy(out + p, "data", 4);
    TestPutLe32(out + p + 4u, (uint32_t)dataLen);
    if (dataLen) memcpy(out + p + 8u, data, dataLen);
    return total;
}


// ---- v0.8.37 unified script scanner test helpers ----
static DWORD EmitValidScriptPatternCopy(unsigned char* q, const ScriptPattern& pat) {
    for (int i = 0; i < pat.len; ++i) {
        DWORD w = (pat.mask && !pat.mask[i]) ? (0x77000000u + (DWORD)i * 31u) : pat.words[i];
        memcpy(q + i * 4, &w, 4);
    }
    switch (pat.family) {
    case SCRIPT_PAT_HINT: {
        DWORD op = 0x65000000u;
        memcpy(q + kHint11SigToOperand - 4, &op, 4);
        memcpy(q + kHint12OperandOff - 4, &op, 4);
        break;
    }
    case SCRIPT_PAT_SR: {
        const SrSigInfo& sig = kSrSigs[pat.localIdx];
        memcpy(q + sig.guardOff, &sig.guardOld, 4);
        DWORD call = 0x66000000u, check = 0x65000000u;
        if (sig.isFinish) {
            memcpy(q + sig.successPrintOff - 4, &call, 4);
            memcpy(q + sig.checkOff - 4, &check, 4);
        } else {
            memcpy(q + sig.startPrintOff - 4, &call, 4);
        }
        break;
    }
    case SCRIPT_PAT_SD: {
        const SdSigInfo& sig = kSdSigs[pat.localIdx];
        memcpy(q + sig.guardOff, &sig.guardOld, 4);
        DWORD op = 0x65000000u;
        memcpy(q + sig.probeOff - 4, &op, 4);
        break;
    }
    case SCRIPT_PAT_SW: {
        if (pat.localIdx == 3) {
            const SwSigInfo& sig = kSwKrakenStartSig;
            memcpy(q + sig.guardOff, &sig.guardOld, 4);
        } else {
            const SwSigInfo& sig = kSwSigs[pat.localIdx];
            memcpy(q + sig.guardOff, &sig.guardOld, 4);
            DWORD op = 0x65000000u;
            DWORD sticky = (pat.localIdx == 0) ? 0x140000d4u : 0x140000b8u;
            memcpy(q + sig.setOff - 4, &op, 4);
            memcpy(q + sig.setOff - 8, &sticky, 4);
            DWORD entry = 0x12345000u + (DWORD)pat.localIdx;
            memcpy(q + 0x1c, &entry, 4);
        }
        break;
    }
    case SCRIPT_PAT_CH: {
        const ChSigInfo& sig = kChSigs[pat.localIdx];
        memcpy(q + sig.guardOff, &sig.guardOld, 4);
        break;
    }
    }
    return (DWORD)(uintptr_t)q;
}

static void CorruptMaskedPatternWord(unsigned char* q, const ScriptPattern& pat) {
    int idx = -1;
    for (int i = 0; i < pat.len; ++i) {
        if ((!pat.mask || pat.mask[i]) && i != pat.anchorIdx) { idx = i; break; }
    }
    if (idx >= 0) {
        DWORD w = 0;
        memcpy(&w, q + idx * 4, 4);
        w ^= 0x11111111u;
        memcpy(q + idx * 4, &w, 4);
    }
}

static void CorruptScriptPatternValidation(unsigned char* q, const ScriptPattern& pat) {
    switch (pat.family) {
    case SCRIPT_PAT_HINT: {
        DWORD bad = 0x66000000u;
        memcpy(q + kHint11SigToOperand - 4, &bad, 4);
        break;
    }
    case SCRIPT_PAT_SR:
        memcpy(q + kSrSigs[pat.localIdx].guardOff, "\x09\x00\x00\x64", 4);
        break;
    case SCRIPT_PAT_SD:
        memcpy(q + kSdSigs[pat.localIdx].guardOff, "\x09\x00\x00\x64", 4);
        break;
    case SCRIPT_PAT_SW:
        if (pat.localIdx == 3) memcpy(q + kSwKrakenStartSig.guardOff, "\x09\x00\x00\x64", 4);
        else memcpy(q + kSwSigs[pat.localIdx].guardOff, "\x09\x00\x00\x64", 4);
        break;
    case SCRIPT_PAT_CH:
        memcpy(q + kChSigs[pat.localIdx].guardOff, "\x09\x00\x00\x64", 4);
        break;
    }
}

static volatile LONG g_testStaleHookCalls = 0;
static void TestBumpScanGenerationHook() {
    InterlockedIncrement(&g_testStaleHookCalls);
    PublishScanInput(0x7777u, "l9_changed");
}

int main(int argc, char** argv) {
    // v0.8.23 startup crash fix: watchdog must not retain a stale device pointer.
    {
        char srcPath[MAX_PATH] = {0};
        GetModuleFileNameA(nullptr, srcPath, MAX_PATH);
        char* slash = strrchr(srcPath, '\\');
        if (slash) strcpy_s(slash + 1, sizeof(srcPath) - (size_t)(slash + 1 - srcPath),
                            "..\\..\\..\\..\\extras\\truachievements\\src\\TruAchievements.cpp");
        FILE* sf = nullptr;
        bool readOk = fopen_s(&sf, srcPath, "rb") == 0 && sf != nullptr;
        char* sbuf = nullptr;
        size_t slen = 0;
        if (readOk) {
            fseek(sf, 0, SEEK_END); long flen = ftell(sf); fseek(sf, 0, SEEK_SET);
            if (flen > 0) {
                sbuf = (char*)malloc((size_t)flen + 1);
                if (sbuf && fread(sbuf, 1, (size_t)flen, sf) == (size_t)flen) {
                    sbuf[flen] = 0; slen = (size_t)flen;
                }
            }
            fclose(sf);
        }
        check(sbuf != nullptr && slen > 0, "v0.8.23: source readable for crash-fix invariants");
        if (sbuf) {
            check(strstr(sbuf, "g_lastDevice") == nullptr,
                  "v0.8.23: no g_lastDevice stale pointer in source");
            check(strstr(sbuf, "IsBadReadPtr(active, sizeof(void*))") != nullptr,
                  "v0.8.23/v0.8.24: watchdog validates active device with IsBadReadPtr");
            check(strstr(sbuf, "if (!active) active =") == nullptr,
                  "v0.8.23: watchdog has no saved-device fallback");
            check(strstr(sbuf, "static CRITICAL_SECTION g_vtLock;") != nullptr &&
                  strstr(sbuf, "InitializeCriticalSection(&g_vtLock);") != nullptr,
                  "v0.8.24: vtable slot lock declared and initialized");
            check(strstr(sbuf, "too many device vtables") == nullptr,
                  "v0.8.24: slot-full watchdog log removed (slots are reused)");
            check(strstr(sbuf, "if (d3d && AddressInModule(vt[42], d3d))") != nullptr,
                  "v0.8.24: EndScene rehook guarded by pristine d3d9 module check");
            const char* idf = strstr(sbuf, "static void InstallDeviceHooks(IDirect3DDevice9* dev) {");
            const char* idfEnd = idf ? strstr(idf, "static HRESULT STDMETHODCALLTYPE HookReset") : nullptr;
            const char* slotW = idfEnd ? strstr(idf, "slot.vtbl = vt;") : nullptr;
            const char* vtW = idfEnd ? strstr(idf, "vt[42] = reinterpret_cast<void*>(&HookEndScene);") : nullptr;
            check(idfEnd != nullptr && slotW != nullptr && vtW != nullptr && slotW < vtW && vtW < idfEnd,
                  "v0.8.24: InstallDeviceHooks fills slot before writing vt[42]");
            check(strstr(sbuf, "static int g_overlayToggleVk = VK_F1;") != nullptr &&
                  strstr(sbuf, "VK_F6") == nullptr && strstr(sbuf, "\"F6\"") == nullptr,
                  "v0.8.25: toggle key default is F1; no F6 default/label left");
            check(strstr(sbuf, "ReadIniInt(\"Overlay\", \"ToggleKey\", VK_F1)") != nullptr &&
                  strstr(sbuf, "ToggleKeyLabel") != nullptr,
                  "v0.8.25: ini fallback is F1 and footer key label is dynamic");
            check(strstr(sbuf, "if (gameForeground && down && !g_prevToggleDown)") != nullptr &&
                  strstr(sbuf, "if (gameForeground && comboDown && !g_prevPadComboDown)") != nullptr &&
                  strstr(sbuf, "if (g_menuOpen && gameForeground)") != nullptr,
                  "v0.8.25: toggle, pad combo and tab keys gated on game foreground");
            check(strstr(sbuf, "static int g_srMode = 2;") != nullptr &&
                  strstr(sbuf, "static int g_sdMode = 2;") != nullptr &&
                  strstr(sbuf, "static int g_combatProxy = 2;") != nullptr &&
                  strstr(sbuf, "static int g_climbProxy = 2;") != nullptr,
                  "v0.8.26: Xbox-rule modes default live (2)");
            check(strstr(sbuf, "static int g_dlc2HintProxy = 0;") != nullptr &&
                  strstr(sbuf, "static int g_swMode = 0;") != nullptr &&
                  strstr(sbuf, "static int g_swProxy = 0;") != nullptr,
                  "v0.8.26: PC-only proxies stay off by default");
            check(strstr(sbuf, "ReadIniBool(\"Achievements\", \"Enabled\", false)") != nullptr &&
                  strstr(sbuf, "ReadIniBool(\"Achievements\", \"Dlc2HintProxy\", false)") != nullptr,
                  "v0.8.26: Enabled and Dlc2HintProxy fall back to off");
            check(strstr(sbuf, "ReadIniInt(\"Achievements\", \"Dlc2SpeedRun\", 2)") != nullptr &&
                  strstr(sbuf, "ReadIniInt(\"Achievements\", \"BaseSpeedDemon\", 2)") != nullptr &&
                  strstr(sbuf, "ReadIniInt(\"Achievements\", \"CombatProxy\", 2)") != nullptr &&
                  strstr(sbuf, "ReadIniInt(\"Achievements\", \"ClimberProxy\", 2)") != nullptr,
                  "v0.8.26: Xbox-rule mode ini fallbacks are live (2)");
            check(strstr(sbuf, "AchievementUnavailableRequirement") != nullptr &&
                  strstr(sbuf, "const char* unavailableReq = earned ? nullptr : AchievementUnavailableRequirement(slot);") != nullptr &&
                  strstr(sbuf, "int earnedCount = 0, earnedScore = 0, totalScore = 0, unavailableCount = 0;") != nullptr &&
                  strstr(sbuf, "else if (AchievementUnavailableRequirement(i))") != nullptr &&
                  strstr(sbuf, "UNAVAILABLE = cannot be earned with current [Achievements] options") != nullptr,
                  "v0.8.26: panel marks unearned unavailable rows and counts them");
            check(strstr(sbuf, "static const float kUiDescPx = 22.0f;") != nullptr &&
                  strstr(sbuf, "static const float kUiNamePx = 28.0f;") != nullptr &&
                  strstr(sbuf, "static const float kUiHeaderPx = 26.0f;") != nullptr &&
                  strstr(sbuf, "static const float kUiKeycapPx = 18.0f;") != nullptr,
                  "v0.8.27: drawn text sizes raised (desc 22 px, name 28, header 26, keycap 18)");
            check(strstr(sbuf, "static void BuildUiFonts(float scale)") != nullptr &&
                  strstr(sbuf, "g_fontSmall = AddFontOrFallback(\"segoeui.ttf\", (float)UiDrawPx(kUiDescPx, scale), def);") != nullptr &&
                  strstr(sbuf, "g_fontBody = AddFontOrFallback(\"segoeui.ttf\", (float)UiDrawPx(kUiNamePx, scale), def);") != nullptr &&
                  strstr(sbuf, "BuildUiFonts(uiScale);") != nullptr &&
                  strstr(sbuf, "BuildUiFonts(s);") != nullptr,
                  "v0.8.27: fallback TTF fonts are built at drawn pixel sizes and rebuilt on scale change");
            check(strstr(sbuf, "static bool UseGameFont(void)") != nullptr &&
                  strstr(sbuf, "if (UseGameFont()) { GameTextDraw") != nullptr &&
                  strstr(sbuf, "if (UseGameFont()) return GameTextWidthPx(text, cellPx);") != nullptr &&
                  strstr(sbuf, "UseGameFontAtPx") == nullptr,
                  "v0.8.29: TRU game font from mods\\generalbank.drm is used for all panel text when loaded");
            check(strstr(sbuf, "kAchievementDesc") == nullptr &&
                  strstr(sbuf, "kAchImageBySlot") == nullptr &&
                  strstr(sbuf, "kIconNames") == nullptr &&
                  strstr(sbuf, "Master Survivalist") == nullptr &&
                  strstr(sbuf, "Swan Diver I") == nullptr &&
                  strstr(sbuf, "dlc2_shadow_combat.png") == nullptr &&
                  strstr(sbuf, "Prologue successfully completed") == nullptr &&
                  strstr(sbuf, "Complete the game on hardest possible settings") == nullptr &&
                  strstr(sbuf, "Game Type") == nullptr,
                  "v0.8.30: embedded official achievement/icon tables removed from source");
            check(strstr(sbuf, "struct AchInfo {") != nullptr &&
                  strstr(sbuf, "const char* desc;") != nullptr &&
                  strstr(sbuf, "static bool ParseTuAchievementMetadataBuffer") != nullptr &&
                  strstr(sbuf, "LoadRuntimeAchievementMetadata();") != nullptr &&
                  strstr(sbuf, "FindEnglishXstr") != nullptr &&
                  strstr(sbuf, "ReadBe16(rec + 10)") != nullptr &&
                  strstr(sbuf, "UiTextFitted") != nullptr &&
                  strstr(sbuf, "float descMaxW = width - (iconSize + 14.0f * s) - 8.0f * s;") != nullptr &&
                  strstr(sbuf, "static bool ParseLooseIconName") != nullptr &&
                  strstr(sbuf, "kFallbackIconKeyBase") != nullptr &&
                  strstr(sbuf, "row_01.png") != nullptr,
                  "v0.8.30: fallback table + runtime XACH/XSTR parser + width guard + split icon key ranges present");
            check(strstr(sbuf, "kRvaCombinedInputPoll = 0x483db0 - 0x400000") != nullptr &&
                  strstr(sbuf, "kCombinedInputPollHead[6]") != nullptr &&
                  strstr(sbuf, "0x8b, 0x6c, 0x24, 0x10") != nullptr &&
                  strstr(sbuf, "HookCombinedInputPoll") != nullptr &&
                  strstr(sbuf, "InstallInputBlockHook") != nullptr &&
                  strstr(sbuf, "ZeroInputRecordValues") != nullptr &&
                  strstr(sbuf, "OnCombinedInputPoll") != nullptr &&
                  strstr(sbuf, "ret 0xc") != nullptr &&
                  strstr(sbuf, "if (!InstallInputBlockHook())") != nullptr,
                  "v0.8.31: S3 panel input block hook (0x483db0) present and installed");
            check(strstr(sbuf, "static bool AnyPadConnected(void)") != nullptr &&
                  strstr(sbuf, "if ((int)g_lastInputDevice == kInputPad && g_padComboEnabled && AnyPadConnected()) return kInputPad;") != nullptr &&
                  strstr(sbuf, "case WM_MOUSEMOVE:") == nullptr &&
                  strstr(sbuf, "padActivity = true;") != nullptr &&
                  strstr(sbuf, "st.Gamepad.sThumbRX") != nullptr &&
                  strstr(sbuf, "st.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD") != nullptr &&
                  strstr(sbuf, "if (gameForeground && !AnyPadConnected() && (int)g_lastInputDevice == kInputPad)") != nullptr &&
                  strstr(sbuf, "overlay: prompt device %s") != nullptr,
                  "v0.8.32: connected pad prompts, full-axis pad activity, no mouse-move prompt flip, disconnect fallback");
            check(strstr(sbuf, "float u0 = ((float)g->x + 0.5f) / g_uiFontAtlasW;") != nullptr &&
                  strstr(sbuf, "float v0 = ((float)g->y + 0.5f) / g_uiFontAtlasH;") != nullptr &&
                  strstr(sbuf, "float u1 = ((float)(g->x + g->adv) - 0.5f) / g_uiFontAtlasW;") != nullptr &&
                  strstr(sbuf, "float v1 = ((float)((uint32_t)g->y + (uint32_t)g_uiFontCellH) - 0.5f) / g_uiFontAtlasH;") != nullptr,
                  "v0.8.32: TRU font glyph quads inset by half a texel to prevent atlas neighbor bleed");
            check(strstr(sbuf, "#include <mmsystem.h>") != nullptr &&
                  strstr(sbuf, "static bool g_toastSoundEnabled = true;") != nullptr &&
                  strstr(sbuf, "ReadIniBool(\"Overlay\", \"ToastSound\", true)") != nullptr &&
                  strstr(sbuf, "ToastSoundKindForPack(a->pack)") != nullptr &&
                  strstr(sbuf, "PlayToastSound(playSoundKind)") != nullptr &&
                  strstr(sbuf, "waveOutOpen(&h, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL)") != nullptr &&
                  strstr(sbuf, "FindDrmSectionData(drm, dlen, 6, cand[i].waveId, &secLen)") != nullptr,
                  "v0.8.33: runtime toast chime (DRM wave scan + FSB4 IMA decode + WinMM waveOut) wired to toasts");
            check(strstr(sbuf, "static char g_toastSoundFile[MAX_PATH];") != nullptr &&
                  strstr(sbuf, "GetPrivateProfileStringA(\"Overlay\", \"ToastSoundFile\", \"\", toastSoundFileRaw") != nullptr &&
                  strstr(sbuf, "CleanToastSoundFileSetting(toastSoundFileRaw, g_toastSoundFile, sizeof(g_toastSoundFile))") != nullptr &&
                  strstr(sbuf, "static bool DecodeWavToPcm(") != nullptr &&
                  strstr(sbuf, "static bool ResolveToastSoundFilePath(") != nullptr &&
                  strstr(sbuf, "static bool LoadCustomToastSoundPcm(void)") != nullptr &&
                  strstr(sbuf, "ActiveToastPcm") != nullptr &&
                  strstr(sbuf, "ToastSoundFile=%s") != nullptr &&
                  strstr(sbuf, "if (!g_toastSoundEnabled) return;") != nullptr,
                  "v0.8.34: ToastSoundFile option, WAV decode, custom/fallback selection and mute gate present");
            check(strstr(sbuf, "static DWORD WINAPI ScriptScanThread(LPVOID)") != nullptr &&
                  strstr(sbuf, "SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL)") != nullptr &&
                  strstr(sbuf, "PublishScanInput(cur.obj, cur.levelName)") != nullptr &&
                  strstr(sbuf, "CreateThread(nullptr, 0, ScriptScanThread, nullptr, 0, nullptr)") != nullptr &&
                  strstr(sbuf, "UpdateHintTargets(cur.levelName)") == nullptr &&
                  strstr(sbuf, "UpdateSpeedRunTargets(cur.obj, cur.levelName)") == nullptr &&
                  strstr(sbuf, "UpdateSpeedDemonTargets(cur.obj, cur.levelName)") == nullptr &&
                  strstr(sbuf, "UpdateSwanTargets(cur.obj, cur.levelName)") == nullptr &&
                  strstr(sbuf, "UpdateChapterTargets(cur.obj, cur.levelName)") == nullptr &&
                  strstr(sbuf, "GetScanInputSnapshot(&obj, levelName, sizeof(levelName), &gen)") != nullptr &&
                  strstr(sbuf, "RunScriptScanCycle(SCRIPT_FAM_ALL, obj, levelName, gen, true)") != nullptr,
                  "v0.8.35: progress poller no longer blocks on script memory scans (worker thread owns scans)");
            check(strstr(sbuf, "// ==================== UNIFIED SCRIPT SCAN ENGINE (v0.8.37)") != nullptr &&
                  strstr(sbuf, "static void ScanPatternMask(DWORD patternMask, ScriptScanHit* hits, int maxHits, int* hitCount)") != nullptr &&
                  strstr(sbuf, "static void ScanPatternRegion(const unsigned char* p, size_t size, DWORD patternMask,") != nullptr &&
                  strstr(sbuf, "static void EnsureScriptPatternCatalog()") != nullptr &&
                  strstr(sbuf, "SCRIPT_ANCHOR_BUCKETS 64") != nullptr &&
                  strstr(sbuf, "static const int kScriptAnchorIdx[SCRIPT_SCAN_PATTERN_COUNT]") != nullptr &&
                  strstr(sbuf, "g_scanInputGen") != nullptr &&
                  strstr(sbuf, "RunScriptScanCycle(SCRIPT_FAM_HINT, 0, levelName, 0, false)") != nullptr &&
                  strstr(sbuf, "RunScriptScanCycle(SCRIPT_FAM_SR, obj, levelName, 0, false)") != nullptr &&
                  strstr(sbuf, "RunScriptScanCycle(SCRIPT_FAM_SD, obj, levelName, 0, false)") != nullptr &&
                  strstr(sbuf, "RunScriptScanCycle(SCRIPT_FAM_SW, obj, levelName, 0, false)") != nullptr &&
                  strstr(sbuf, "RunScriptScanCycle(SCRIPT_FAM_CH, obj, levelName, 0, false)") != nullptr &&
                  strstr(sbuf, "if (checkGen && !ScanGenerationCurrent(expectedGen))") != nullptr &&
                  strstr(sbuf, "RestoreScriptScanState(&backup)") != nullptr &&
                  strstr(sbuf, "discarded stale pass") != nullptr,
                  "v0.8.37: unified single-pass anchor-prefiltered scanner with generation-protected snapshot apply");
            check(strstr(sbuf, "TruAchievements 0.8.37 init. Enabled=%ld") != nullptr &&
                  strstr(sbuf, "if (cur.difficulty == cur.hardDifficulty)") == nullptr &&
                  strstr(sbuf, "Announce(\"state-endgame\", 2") == nullptr &&
                  strstr(sbuf, "Announce(\"state-endgame\", 46, detail)") != nullptr &&
                  strstr(sbuf, "stickybool 0x12c check") != nullptr &&
                  strstr(sbuf, "hardest-difficulty achievement 2 at game end if difficulty==hardest") == nullptr &&
                  strstr(sbuf, "stickybool 0x2c=hardest-difficulty") == nullptr &&
                  strstr(sbuf, "legacyDifficulty=%.2f (hardestConstant=%.2f, logged only)") != nullptr,
                  "v0.8.36 (kept in v0.8.37): Master Survivalist id 2 no longer uses the PC-dead difficulty float; poller keeps id 46 only");
            check(strstr(sbuf, "Toast notifications on live unlocks") == nullptr &&
                  strstr(sbuf, "Earned state kept in TruAchievements.state") != nullptr &&
                  strstr(sbuf, "Treasures %lu/179") == nullptr &&
                  strstr(sbuf, "DLC 2: treasures %lu/20") == nullptr,
                  "v0.8.33: footer drops toast note and achievement rows drop duplicate CURRENT SAVE counters");
            check(strstr(sbuf, "\"Clear all three bike speedruns\"") != nullptr &&
                  strstr(sbuf, "\"Beat the Refinery speedrun\"") != nullptr &&
                  strstr(sbuf, "\"Beat the second speedrun in Lara's Shadow\"") != nullptr &&
                  strstr(sbuf, "base game") == nullptr &&
                  strstr(sbuf, "timed route") == nullptr &&
                  strstr(sbuf, "timed bike route") == nullptr,
                  "v0.8.30: fallback descriptions omit base-game wording and use speedrun");
            check(strstr(sbuf, "dl->PushClipRect(ImVec2(L.listX, L.rowsTop), ImVec2(L.listX + L.listW, L.rowsBottom), true);") != nullptr &&
                  strstr(sbuf, "static float PanelMaxScroll(int tab, float s, float viewH)") != nullptr &&
                  strstr(sbuf, "static float ClampPanelScroll(float scroll, float maxScroll)") != nullptr &&
                  strstr(sbuf, "g_panelScroll[g_menuTab]") != nullptr &&
                  strstr(sbuf, "case WM_MOUSEWHEEL:") != nullptr &&
                  strstr(sbuf, "static LRESULT CALLBACK OverlayWndProc") != nullptr,
                  "v0.8.27: list clipped and scrollable (wheel via WndProc subclass, keys, pad, scrollbar)");
            check(strstr(sbuf, "static int EffectivePromptDevice(void)") != nullptr &&
                  strstr(sbuf, "EffectivePromptDevice() == kInputPad") != nullptr &&
                  strstr(sbuf, "if ((int)g_lastInputDevice == kInputPad && g_padComboEnabled && AnyPadConnected()) return kInputPad;") != nullptr &&
                  strstr(sbuf, "ToggleKeyLabel(toggleLabel, sizeof(toggleLabel));") != nullptr &&
                  strstr(sbuf, "DrawKeycap(dl, cx, y, kwToggle, keyH, s, toggleLabel") != nullptr &&
                  strstr(sbuf, "static void NoteInputDevice(int device)") != nullptr,
                  "v0.8.27: footer prompts follow last-used device, configured toggle key and PadCombo");
            check(strstr(sbuf, "DrawKeycap(dl, cx, y, kwLB, keyH, s, \"LB\"") != nullptr &&
                  strstr(sbuf, "DrawKeycap(dl, cx, y, kwRB, keyH, s, \"RB\"") != nullptr &&
                  strstr(sbuf, "DrawKeycap(dl, cx, y, kwQ, keyH, s, \"Q\"") != nullptr &&
                  strstr(sbuf, "DrawKeycap(dl, cx, y, kwE, keyH, s, \"E\"") != nullptr &&
                  strstr(sbuf, "\"F6\"") == nullptr && strstr(sbuf, "VK_F6") == nullptr,
                  "v0.8.27: keyboard prompts show Q/E and dynamic key; pad LB/RB confined to pad branch; no F6");
            check(strstr(sbuf, "static const ULONGLONG kPadProbeIntervalMs = 2000;") != nullptr &&
                  strstr(sbuf, "static bool g_padConnected[4]") != nullptr &&
                  strstr(sbuf, "static ULONGLONG g_padNextProbe[4]") != nullptr &&
                  strstr(sbuf, "static bool PadSlotNeedsPoll(bool connected, ULONGLONG now, ULONGLONG nextProbeTick)") != nullptr &&
                  strstr(sbuf, "if (!PadSlotNeedsPoll(g_padConnected[u], now, g_padNextProbe[u])) continue;") != nullptr &&
                  strstr(sbuf, "g_padNextProbe[u] = now + kPadProbeIntervalMs;") != nullptr,
                  "v0.8.28: XInput polls connected slots every frame and empty slots every 2 s");
            check(strstr(sbuf, "g_lastPadResult") == nullptr &&
                  strstr(sbuf, "pad user=%lu buttons=0x%04X") == nullptr &&
                  strstr(sbuf, "Log(\"overlay: pad user=%lu XInputGetState result=%lu\"") == nullptr &&
                  strstr(sbuf, "Log(\"overlay: pad user=%lu %s (XInputGetState result=%lu)\"") != nullptr,
                  "v0.8.28: per-button/per-frame XInput log spam removed; connection changes logged only");
            free(sbuf);
        }
    }


    // ---- v0.8.25 default key F1 + dynamic key label ----
    {
        char kb[32];
        g_overlayToggleVk = VK_F1;
        ToggleKeyLabel(kb, sizeof(kb));
        check(strcmp(kb, "F1") == 0, "v0.8.25: default toggle key label is F1");
        g_overlayToggleVk = VK_F12;
        ToggleKeyLabel(kb, sizeof(kb));
        check(strcmp(kb, "F12") == 0, "v0.8.25: F12 label is F12");
        g_overlayToggleVk = VK_F1;
    }

    remove("test_v0100.log"); remove("test_v0100.state"); remove("test_v0100.swan");
    strcpy_s(g_logPath, sizeof(g_logPath), "test_v0100.log");
    strcpy_s(g_statePath, sizeof(g_statePath), "test_v0100.state");
    g_persistEnabled = true; g_toastLockInit = true; g_stateLockInit = true;
    InitializeCriticalSection(&g_stateLock); InitializeCriticalSection(&g_toastLock);
    ResetState();

    // ---- v0.8.24 hook fixes C1/C2/C3: recursion guard, slot reuse, locking ----
    InitializeCriticalSection(&g_vtLock);
    g_vtLockInit = true;
    g_overlayInited = 0;
    g_overlayInitFailed = 1; // HookEndScene test: skip ImGui init, just call orig
    {
        FakeHookDev d0 = MakeFakeHookDev((void*)&FakeOrigEndScene, (void*)&FakeOrigReset);
        InstallDeviceHooks(HookDevPtr(d0));
        check(g_vtSlotCount == 1 && g_vtSlots[0].vtbl == d0.vt &&
              g_vtSlots[0].origEndScene == &FakeOrigEndScene &&
              g_vtSlots[0].origReset == &FakeOrigReset,
              "v0.8.24: first device fills slot 0 with orig targets");
        check(d0.vt[42] == (void*)&HookEndScene && d0.vt[16] == (void*)&HookReset,
              "v0.8.24: EndScene vt[42] and Reset vt[16] hooked");
        g_fakeResetCalls = 0; g_fakeEndCalls = 0;
        HRESULT rr = HookReset(HookDevPtr(d0), nullptr);
        check(rr == S_OK && g_fakeResetCalls == 1,
              "v0.8.24: HookReset finds slot and calls origReset");
        HRESULT er = HookEndScene(HookDevPtr(d0));
        check(er == S_OK && g_fakeEndCalls == 1,
              "v0.8.24: HookEndScene finds slot and calls origEndScene");

        // C1: foreign EndScene/Reset hook above ours must NOT be re-wrapped.
        d0.vt[42] = (void*)&FakeForeignEndScene;
        d0.vt[16] = (void*)&FakeForeignReset;
        EnterCriticalSection(&g_vtLock);
        EnsureDeviceSlotHooksLocked(g_vtSlots[0]);
        LeaveCriticalSection(&g_vtLock);
        check(d0.vt[42] == (void*)&FakeForeignEndScene &&
              g_vtSlots[0].origEndScene == &FakeOrigEndScene,
              "v0.8.24: foreign EndScene hook is left alone (no recursion)");
        check(d0.vt[16] == (void*)&FakeForeignReset &&
              g_vtSlots[0].origReset == &FakeOrigReset,
              "v0.8.24: foreign Reset hook is left alone (no recursion)");

        // C1: pristine d3d9.dll entry is re-wrapped and orig updated.
        // Use an address inside the d3d9 module image: Direct3DCreate9's export
        // may be forwarded outside d3d9.dll in the 32-bit environment.
        HMODULE d3dm = LoadLibraryA("d3d9.dll");
        void* d3dEntry = d3dm ? (void*)((unsigned char*)d3dm + 0x1000) : nullptr;
        check(d3dm != nullptr && d3dEntry != nullptr,
              "v0.8.24: d3d9.dll available for rehook test");
        if (d3dEntry) {
            d0.vt[42] = d3dEntry;
            d0.vt[16] = d3dEntry;
            EnterCriticalSection(&g_vtLock);
            EnsureDeviceSlotHooksLocked(g_vtSlots[0]);
            LeaveCriticalSection(&g_vtLock);
            check(d0.vt[42] == (void*)&HookEndScene &&
                  g_vtSlots[0].origEndScene == (EndSceneFn)d3dEntry,
                  "v0.8.24: pristine d3d9 EndScene entry is re-hooked");
            check(d0.vt[16] == (void*)&HookReset &&
                  g_vtSlots[0].origReset == (ResetFn)d3dEntry,
                  "v0.8.24: pristine d3d9 Reset entry is re-hooked");
        }

        // C2/C3: fill all 8 slots, then reuse slots instead of stopping.
        FakeHookDev ds[9];
        for (int i = 0; i < 9; ++i)
            ds[i] = MakeFakeHookDev((void*)&FakeOrigEndScene, (void*)&FakeOrigReset);
        for (int i = 0; i < 7; ++i) InstallDeviceHooks(HookDevPtr(ds[i]));
        check(g_vtSlotCount == 8, "v0.8.24: slot table reaches 8 entries");
        InstallDeviceHooks(HookDevPtr(ds[7]));
        check(g_vtSlotCount == 8 && g_vtSlots[0].dev == HookDevPtr(ds[7]) &&
              g_vtSlots[0].vtbl == ds[7].vt &&
              ds[7].vt[42] == (void*)&HookEndScene && ds[7].vt[16] == (void*)&HookReset,
              "v0.8.24: 9th vtable reuses slot 0 and installs hooks");
        // same-vtable new device binds to existing slot, no count growth
        FakeHookDev same = MakeFakeHookDev((void*)&FakeOrigEndScene, (void*)&FakeOrigReset);
        same.vt = ds[7].vt;
        *(void**)same.devMem = (void*)same.vt;
        InstallDeviceHooks(HookDevPtr(same));
        check(g_vtSlotCount == 8 && g_vtSlots[0].dev == HookDevPtr(same),
              "v0.8.24: new device on existing vtable reuses slot");
        // next distinct vtable rotates to slot 1
        InstallDeviceHooks(HookDevPtr(ds[8]));
        check(g_vtSlotCount == 8 && g_vtSlots[1].dev == HookDevPtr(ds[8]) &&
              ds[8].vt[42] == (void*)&HookEndScene && ds[8].vt[16] == (void*)&HookReset,
              "v0.8.24: slot reuse rotates to slot 1");
        // evicted vtable still works through the global fallback orig targets.
        g_fakeResetCalls = 0; g_fakeEndCalls = 0;
        HookReset(HookDevPtr(d0), nullptr);
        HookEndScene(HookDevPtr(d0));
        check(g_fakeResetCalls == 1 && g_fakeEndCalls == 1,
              "v0.8.24: evicted vtable hooks still reach orig via fallbacks");
    }
    {
        FILE* lf = nullptr;
        bool tooMany = false;
        if (fopen_s(&lf, "test_v0100.log", "r") == 0 && lf) {
            char lb[1024];
            while (fgets(lb, sizeof(lb), lf)) {
                if (strstr(lb, "too many device vtables")) tooMany = true;
            }
            fclose(lf);
        }
        check(!tooMany, "v0.8.24: log has no repeated 'too many device vtables' line");
    }


    unsigned char* mem = (unsigned char*)VirtualAlloc(nullptr, 0x8000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    check(mem != nullptr, "VirtualAlloc synthetic heap");
    if (!mem) return 1;
    memset(mem, 0, 0x8000);
    FakeSw kr = MakeFakeSw(mem + 0x100, kSwKrakenWords, kSwKrakenMask, 36, 0x1a0, 0x64000090, 0x224, 0x140000d4u);
    FakeSw sl = MakeFakeSw(mem + 0x600, kSwShipLWords, kSwShipLMask, 36, 0x1a0, 0x64000040, 0x224, 0x140000b8u);
    FakeSw sr = MakeFakeSw(mem + 0xb00, kSwShipRWords, kSwShipRMask, 36, 0x1a0, 0x64000040, 0x224, 0x140000b8u);
    FakeSw cl = MakeFakeSw(mem + 0x1000, kSwShipRWords, kSwShipRMask, 36, 0x1a0, 0x64000040, 0x224, 0x140000f0u);
    FakeSw ks = MakeFakeSw(mem + 0x1400, kSwKrakenStartWords, kSwKrakenStartMask, 36, 0x1b0, 0x64000014, 0x224, 0x140000d4u);
    *(DWORD*)(uintptr_t)(ks.addr + 0x194) = 0x6400001cu; // start script's own diving guard
    *(DWORD*)(uintptr_t)(kr.addr + 0x1b0) = 0x6400008bu; *(DWORD*)(uintptr_t)(sl.addr + 0x1b0) = 0x6400003bu;
    *(DWORD*)(uintptr_t)(sr.addr + 0x1b0) = 0x6400003bu; *(DWORD*)(uintptr_t)(cl.addr + 0x1b0) = 0x6400003bu;

    g_swMode = 0;
    UpdateSwanTargets(1, "l1_kraken_room");
    check(*(DWORD*)(uintptr_t)kr.guardAddr == 0x64000090 && *(DWORD*)(uintptr_t)cl.guardAddr == 0x64000040 &&
          *(DWORD*)(uintptr_t)ks.guardAddr == 0x64000014, "mode 0 leaves guards untouched");
    check(InterlockedCompareExchange(&g_swSetCount, 0, 0) == 0, "mode 0 finds nothing");

    check(*(DWORD*)(uintptr_t)(kr.addr + 0x1b0) == 0x6400008bu && *(DWORD*)(uintptr_t)(ks.addr + 0x194) == 0x6400001cu,
          "proxy OFF leaves diving-check guards untouched");
    g_swMode = 1;
    UpdateSwanTargets(1, "l1_kraken_room");
    check((g_swFoundMask & 0x1F) == 0x1F, "probe finds Kraken + Ship left + Cliff + Ship right + Kraken start signatures (mask 0x1F)");
    check(*(DWORD*)(uintptr_t)kr.guardAddr == 0x64000000 && *(DWORD*)(uintptr_t)sl.guardAddr == 0x64000000 &&
          *(DWORD*)(uintptr_t)sr.guardAddr == 0x64000000 && *(DWORD*)(uintptr_t)cl.guardAddr == 0x64000000 &&
          *(DWORD*)(uintptr_t)ks.guardAddr == 0x64000000, "all swan f16 guards patched (incl. Kraken start 4715)");
    check(*(DWORD*)(uintptr_t)(ks.addr + 0x194) == 0x6400001cu,
          "v0.8.22: Kraken start trigger's own diving-check guard stays intact");
    check(InterlockedCompareExchange(&g_swSetCount, 0, 0) >= 4, "setter op65 operands recorded (4 copies)");
    OnSwanOp66(kr.addr + 0x1c);
    check(InterlockedCompareExchange(&g_swEntryCount, 0, 0) >= 4, "entry op66 operands recorded (4 copies)");
    OnOp0cCall(0x0c00001c, (DWORD)(uintptr_t)mem + 0x2000);
    OnSwanOp65(kr.setAddr);
    check(Seen(14) == 0, "success trigger log path does not award in probe");
    OnAchievementCall(13, 0x401234);
    OnAchievementCall(14, 0x401234);
    OnAchievementCall(15, 0x401234);
    check(Seen(14) == 0 && Seen(17) == 0 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 0, "mode 1 DRY-RUN suppresses native awards 14/17/18");
    g_swProxy = 1;
    UpdateSwanTargets(10, "l1_kraken_room");
    check(*(DWORD*)(uintptr_t)(kr.addr + 0x1b0) == 0x6400008bu && *(DWORD*)(uintptr_t)(sl.addr + 0x1b0) == 0x6400003bu &&
          *(DWORD*)(uintptr_t)(sr.addr + 0x1b0) == 0x6400003bu && *(DWORD*)(uintptr_t)(cl.addr + 0x1b0) == 0x6400003bu &&
          *(DWORD*)(uintptr_t)(ks.addr + 0x194) == 0x6400001cu,
          "v0.8.22: SwanDiverProxy=1 keeps diving-check guards intact (Kraken 4716/4715, ShipL, ShipR, Cliff)");
    OnAchievementCall(13, 0x401234);
    check(Seen(14) == 0, "mode 1 DRY-RUN still suppresses award with proxy ON");
    g_swProxy = 0;

    g_swMode = 2;
    ResetState();
    OnAchievementCall(13, 0x401234);
    check(Seen(14) == 1 && Seen(17) == 0 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 1, "first spot native call index 13 -> 14");
    OnAchievementCall(14, 0x401234);
    check(Seen(17) == 1 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 2, "second spot native call index 14 -> 17");
    OnAchievementCall(15, 0x401234);
    check(Seen(18) == 1 && g_pendingTail - g_pendingHead == 3, "third spot native call index 15 -> 18");
    OnAchievementCall(15, 0x401234);
    check(g_pendingTail - g_pendingHead == 3, "repeated native call -> no duplicates");

    // v0.8.22: with SwanDiverProxy live the verified spot count is the sole
    // source for 14/17/18; the script's own native swan call is logged only so
    // a single dive cannot award 14 and then 17.
    ResetState(); g_swMode = 2; g_swProxy = 1; g_swDoneMask = 0;
    g_pendingHead = g_pendingTail = 0;
    OnAchievementCall(13, 0x401234);
    OnAchievementCall(14, 0x401234);
    OnAchievementCall(15, 0x401234);
    check(Seen(14) == 0 && Seen(17) == 0 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 0,
          "v0.8.22: proxy live -> script native swan calls 13..15 logged only, no award");
    UpdateSwanTargets(11, "l1_kraken_room");
    OnSwanOp66(kr.addr + 0x1c);
    *(BYTE*)(mem + 0x2000 + 0x1c) = 1;
    OnOp0cCall(0x0c00001c, (DWORD)(uintptr_t)mem + 0x2000);
    check(Seen(14) == 1 && Seen(17) == 0 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 1,
          "v0.8.22: one verified Kraken dive awards only 14 via proxy");
    OnAchievementCall(14, 0x401234);
    check(Seen(14) == 1 && Seen(17) == 0 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 1,
          "v0.8.22: same dive's native call index 14 -> id 17 does not double-award");
    // v0.8.22: proxy off keeps the script native-call award path.
    ResetState(); g_swMode = 2; g_swProxy = 0; g_chapters = true;
    g_pendingHead = g_pendingTail = 0;
    OnAchievementCall(15, 0x401234);
    check(Seen(18) == 1 && g_pendingTail - g_pendingHead == 1,
          "v0.8.22: proxy off -> native swan call still awards (index 15 -> 18)");
    // v0.8.22: long detail strings must not trip sprintf_s / MarkAchievement.
    char longDetail[600];
    memset(longDetail, 'x', sizeof(longDetail) - 1);
    longDetail[sizeof(longDetail) - 1] = 0;
    ResetState(); g_persistEnabled = false; g_swProxy = 1;
    MarkAchievement(12, "test-long-detail", longDetail, false);
    check(Seen(12) == 1 && g_pendingTail - g_pendingHead == 1,
          "v0.8.22: MarkAchievement accepts a 599-char detail without crashing");
    g_swProxy = 0;

    LONG before = InterlockedCompareExchange(&g_swSetCount, 0, 0);
    UpdateSwanTargets(2, "l1_kraken_room");
    check(InterlockedCompareExchange(&g_swSetCount, 0, 0) == before, "new progress object rescans patched copies without duplicates");
    UpdateSwanTargets(3, "l3_maitop");
    check(InterlockedCompareExchange(&g_swSetCount, 0, 0) == 0, "leaving swan levels clears targets");
    UpdateSwanTargets(4, "l2_cliffclimb");
    check((g_swFoundMask & 0x4) == 0x4 && InterlockedCompareExchange(&g_swSetCount, 0, 0) >= 2, "cliff level scan ready (mask 0x4)");

    // v0.8.20: a triggerplane crossing alone (callback entry) is not a dive and
    // must never count or award, even in live proxy mode.
    ResetState(); g_swMode = 2; g_swProxy = 1; g_swDoneMask = 0;
    g_pendingHead = g_pendingTail = 0;
    UpdateSwanTargets(20, "l1_kraken_room");
    OnSwanOp66(kr.addr + 0x1c);
    check(g_pendingTail - g_pendingHead == 0 && g_swDoneMask == 0 && Seen(14) == 0,
          "v0.8.20: callback entry alone (pole jump) does not count or award");
    *(BYTE*)(mem + 0x2000 + 0x1c) = 0;
    OnOp0cCall(0x0c00001c, (DWORD)(uintptr_t)mem + 0x2000);
    check(g_pendingTail - g_pendingHead == 0 && g_swDoneMask == 0 && Seen(14) == 0,
          "v0.8.20: op0c diving member 0 -> no verified spot, no award");
    // Real dive: the script's own diving member is 1 when the callback runs.
    *(BYTE*)(mem + 0x2000 + 0x1c) = 1;
    OnOp0cCall(0x0c00001c, (DWORD)(uintptr_t)mem + 0x2000);
    check(g_swDoneMask == 1 && Seen(14) == 1 && Seen(17) == 0 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 1,
          "v0.8.20: op0c diving member 1 -> Kraken verified -> Swan Diver I (14)");
    OnSwanOp65(kr.setAddr);
    check(g_swDoneMask == 1 && g_pendingTail - g_pendingHead == 1,
          "v0.8.20: setter after verified spot is idempotent");
    OnOp0cCall(0x0c00001c, (DWORD)(uintptr_t)mem + 0x2000);
    check(g_pendingTail - g_pendingHead == 1, "v0.8.20: repeated op0c read does not duplicate award");

    // Op0c hook available only for a callback that was armed by OnSwanOp66.
    OnOp0cCall(0x0c000024, (DWORD)(uintptr_t)mem + 0x3000); // unarmed: must be ignored
    check(g_swDoneMask == 1 && Seen(17) == 0, "v0.8.20: unarmed op0c read ignored");
    OnSwanOp66(sl.addr + 0x1c);
    *(BYTE*)(mem + 0x3000 + 0x24) = 1;
    OnOp0cCall(0x0c000024, (DWORD)(uintptr_t)mem + 0x3000);
    check(g_swDoneMask == 3 && Seen(17) == 1 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 2,
          "v0.8.20: Ship verified spot -> Swan Diver II (17)");
    OnSwanOp66(cl.addr + 0x1c);
    *(BYTE*)(mem + 0x4000 + 0x18) = 1;
    OnOp0cCall(0x0c000018, (DWORD)(uintptr_t)mem + 0x4000);
    check(g_swDoneMask == 7 && Seen(18) == 1 && g_pendingTail - g_pendingHead == 3,
          "v0.8.20: Cliff verified spot -> Master Swan Diver (18)");

    // Op0c hooked but the member is 0 for a spot not yet verified: no bit.
    ResetState(); g_swMode = 2; g_swProxy = 1; g_swDoneMask = 0;
    *(BYTE*)(mem + 0x3000 + 0x24) = 0;
    g_pendingHead = g_pendingTail = 0;
    UpdateSwanTargets(21, "l1_kraken_room");
    OnSwanOp66(sl.addr + 0x1c);
    OnOp0cCall(0x0c000024, (DWORD)(uintptr_t)mem + 0x3000);
    check(g_swDoneMask == 0 && Seen(14) == 0 && Seen(17) == 0 && g_pendingTail - g_pendingHead == 0,
          "v0.8.20: Ship callback with diving member 0 -> no verified spot, no award");
    // If the stickybool was already set from a previous genuine dive, the script
    // skips its setter but still executes op0c; a nonzero member verifies the spot.
    OnSwanOp66(sl.addr + 0x1c);
    *(BYTE*)(mem + 0x3000 + 0x24) = 1;
    OnOp0cCall(0x0c000024, (DWORD)(uintptr_t)mem + 0x3000);
    check(g_swDoneMask == 2 && Seen(14) == 1 && Seen(17) == 0 && g_pendingTail - g_pendingHead == 1,
          "v0.8.20: verified Ship spot alone -> 14 (count 1)");

    // Setter path without the op0c hook: reaching the stickybool setter proves
    // the script's intact diving guard passed, so the spot verifies.
    ResetState(); g_swMode = 2; g_swProxy = 1; g_swDoneMask = 0;
    g_pendingHead = g_pendingTail = 0;
    UpdateSwanTargets(22, "l1_kraken_room");
    OnSwanOp65(kr.setAddr);
    check(g_swDoneMask == 1 && Seen(14) == 1 && g_pendingTail - g_pendingHead == 1,
          "v0.8.20: setter reached (dive guard passed) verifies Kraken and awards 14");
    OnSwanOp65(sl.setAddr);
    check(g_swDoneMask == 3 && Seen(17) == 1 && Seen(18) == 0 && g_pendingTail - g_pendingHead == 2,
          "v0.8.20: setter chain Ship -> 17 (cross-level distinct spots)");
    OnSwanOp65(cl.setAddr);
    check(g_swDoneMask == 7 && Seen(18) == 1 && g_pendingTail - g_pendingHead == 3,
          "v0.8.20: setter chain Cliff -> 18");
    OnSwanOp65(cl.setAddr);
    check(g_pendingTail - g_pendingHead == 3, "v0.8.20: repeated setter -> no duplicate");

    // Probe/dry-run: verified spots are logged but neither persisted nor awarded.
    ResetState(); g_swMode = 1; g_swProxy = 1; g_swDoneMask = 0;
    *(BYTE*)(mem + 0x2000 + 0x1c) = 1;
    g_pendingHead = g_pendingTail = 0;
    UpdateSwanTargets(23, "l1_kraken_room");
    OnSwanOp66(kr.addr + 0x1c);
    OnOp0cCall(0x0c00001c, (DWORD)(uintptr_t)mem + 0x2000);
    OnSwanOp65(kr.setAddr);
    check(g_swDoneMask == 0 && Seen(14) == 0 && g_pendingTail - g_pendingHead == 0,
          "v0.8.20: probe mode verified path does not persist mask or award");

    // Sidecar format: legacy untrusted mask is ignored; verified format loads.
    g_swDoneMask = 7;
    { FILE* f = nullptr; fopen_s(&f, "test_v0100.swan", "w"); if (f) { fprintf(f, "5\n"); fclose(f); } }
    LoadSwanMask();
    check(g_swDoneMask == 0, "v0.8.20: legacy .swan mask ignored (verified-only format)");
    { FILE* f = nullptr; fopen_s(&f, "test_v0100.swan", "w"); if (f) { fprintf(f, "swan2 3\n"); fclose(f); } }
    LoadSwanMask();
    check(g_swDoneMask == 3, "v0.8.20: verified swan2 mask loaded");
    g_swProxy = 0;

    // v0.8.20 combat entry context test (no raw CombatProbe logging)
    {
        check(kRvaCombatTracker == 0x23aaa0u, "combat tracker RVA constant is 0x23aaa0");
        check(kCombatTrackerHead[0] == 0x53 && kCombatTrackerHead[1] == 0x55 && kCombatTrackerHead[2] == 0x8b &&
              kCombatTrackerHead[3] == 0x6c && kCombatTrackerHead[4] == 0x24 && kCombatTrackerHead[5] == 0x0c,
              "combat tracker prologue signature matches installed tru.exe");
        check(kRvaCombatAfter == 0x23ab6bu, "combat after-score RVA constant is 0x23ab6b");
        check(kCombatAfterHead[0] == 0x8b && kCombatAfterHead[1] == 0x4e && kCombatAfterHead[2] == 0x30 &&
              kCombatAfterHead[3] == 0x83 && kCombatAfterHead[4] == 0xc4 && kCombatAfterHead[5] == 0x1c,
              "combat after-score signature matches installed tru.exe");
        unsigned char* ev = mem + 0x2000;
        memset(ev, 0, 0x100);
        DWORD* evd = (DWORD*)ev;
        DWORD victim = (DWORD)(uintptr_t)(mem + 0x2800);
        memset((void*)(uintptr_t)victim, 0, 0x340);
        DWORD fakeP = (DWORD)(uintptr_t)(mem + 0x3200);
        DWORD fakeVt = (DWORD)(uintptr_t)(mem + 0x3300);
        DWORD fakeState = (DWORD)(uintptr_t)(mem + 0x3400);
        *(DWORD*)(uintptr_t)(victim + 0x2d0) = fakeP;
        *(DWORD*)(uintptr_t)fakeP = fakeVt;
        *(DWORD*)(uintptr_t)(fakeVt + 0x2ec) = fakeState;
        *(float*)(uintptr_t)(fakeState + 0x2c64) = 0.75f;
        *(DWORD*)(uintptr_t)(fakeState + 0x2c7c) = 0x3;
        *(DWORD*)(uintptr_t)(fakeState + 0x54) = 4;
        *(DWORD*)(mem + 0x2e00) = 0x777;
        evd[0x30 / 4] = victim;
        evd[0x34 / 4] = 0;
        DWORD args[5] = { 0x11111111u, victim, (DWORD)(uintptr_t)(mem + 0x2d00), (DWORD)(uintptr_t)ev, (DWORD)(uintptr_t)(mem + 0x2e00) };
        g_combatProbeCount = 0;
        OnCombatProbeEntry(args);
        check(InterlockedCompareExchange(&g_combatProbeCount, 0, 0) == 1, "OnCombatProbeEntry increments event counter");
        check(g_combatCurEv == (DWORD)(uintptr_t)ev && g_combatCurVictim == victim && g_combatCurState == fakeState,
              "OnCombatProbeEntry captures event/victim/state context for the proxy");
        DWORD bits = 0; memcpy(&bits, &g_combatCurH64Before, 4);
        float hb = 0.0f; memcpy(&hb, &bits, 4);
        check(hb == 0.75f, "OnCombatProbeEntry captures h64 before score call");
        // non-lethal after callback with proxy on must not change counters or award
        g_combatProxy = 1;
        memset(&g_combat, 0, sizeof(g_combat));
        OnCombatAfter(fakeState, (DWORD)(uintptr_t)(mem + 0x2e00), (DWORD)(uintptr_t)ev, victim);
        g_combatProxy = 0;
        check(g_combat.weapons == 0 && g_combat.roadkill == 0 && g_combat.grenadeCount == 0,
              "OnCombatAfter non-lethal hit (h64 0.75 -> 0.75) changes nothing");
        // lethal after callback with proxy on: weapons count increments (in-memory dry-run)
        evd[0x6c / 4] = 0x00010000u; // b6e = byte at ev+0x6e = bits 16..23 of dword 0x6c
        *(float*)(uintptr_t)(fakeState + 0x2c64) = 0.75f;
        OnCombatProbeEntry(args);      // captures h64 before = 0.75
        *(float*)(uintptr_t)(fakeState + 0x2c64) = -10.0f; // score call drops it to <= 0
        g_combatProxy = 1;
        OnCombatAfter(fakeState, (DWORD)(uintptr_t)(mem + 0x2e00), (DWORD)(uintptr_t)ev, victim);
        g_combatProxy = 0;
        check(g_combat.weapons == 1, "OnCombatAfter lethal headshot increments weapons counter (in-memory mode 1)");
        memset(&g_combat, 0, sizeof(g_combat));
    }

    // v0.8.20 combat proxy pure-logic + sidecar tests
    {
        CombatProxyVars v; memset(&v, 0, sizeof(v));
        CombatProxyResult r;
        CombatProxyEvent e; memset(&e, 0, sizeof(e));
        // lethal grenade kills: same inst/serial, chk=2 => 1 (none), 2 -> 30, 3 -> 31 + done, 4 -> ignored
        e.inst = 0xd02780; e.instSerial = 0x154; e.grenadeCheck = 2; e.h64Before = 2.0f; e.h64After = -998.0f;
        CombatProxyStep(&v, &e, &r);
        check(r.kill == 1 && r.action == 2 && r.count == 1 && r.awardId == 0 && v.grenadeCount == 1 && v.grenadeObj == 0xd02780 && v.grenadeSerial == 0x154,
              "proxy grenade kill 1: new object stored, count=1, no award");
        e.h64After = -768.0f;
        CombatProxyStep(&v, &e, &r);
        check(r.action == 2 && r.count == 2 && r.awardId == 30 && r.masterId == 0 && v.grenadierDone == 0,
              "proxy grenade kill 2: same obj+serial => id 30 (Grenadier)");
        e.h64After = -348.0f;
        CombatProxyStep(&v, &e, &r);
        check(r.action == 2 && r.awardId == 31 && r.masterId == 31 && v.grenadierDone == 1 && v.grenadeCount == 0,
              "proxy grenade kill 3: id 31 (Master Grenadier), done flag set, count reset");
        e.h64After = -532.0f;
        CombatProxyStep(&v, &e, &r);
        check(r.kill == 1 && r.action == 0 && r.awardId == 0,
              "proxy grenade kill 4: ignored after Master Grenadier done");
        // new grenade object resets count; different serial of same ptr also resets
        memset(&v, 0, sizeof(v));
        e.instSerial = 0x185;
        CombatProxyStep(&v, &e, &r);
        check(r.action == 2 && r.count == 1 && v.grenadeCount == 1, "proxy grenade new object resets count to 1");
        CombatProxyStep(&v, &e, &r);
        check(r.count == 2 && r.awardId == 30, "proxy grenade same object second kill => id 30");
        e.instSerial = 0x1b8;
        CombatProxyStep(&v, &e, &r);
        check(r.action == 2 && r.count == 1 && r.awardId == 0 && v.grenadeSerial == 0x1b8 && v.grenadeCount == 1,
              "proxy grenade same ptr new serial resets count to 1");
        // non-lethal hit gate
        memset(&v, 0, sizeof(v)); e.inst = 0; e.headshot = 1; e.h64Before = 540.0f; e.h64After = 360.0f;
        CombatProxyStep(&v, &e, &r);
        check(r.kill == 0 && r.action == 0 && v.weapons == 0, "proxy non-lethal hit is ignored (health gate)");
        // exact 0 after counts as lethal (Xbox <= 0)
        e.h64Before = 180.0f; e.h64After = 0.0f; e.headshot = 0;
        CombatProxyStep(&v, &e, &r);
        check(r.kill == 1 && r.action == 0, "proxy h64==0 counts as lethal but b6e=0 is not counted");
        // weapons: headshot lethal 1 -> 37, 10 -> 38 + done
        memset(&v, 0, sizeof(v));
        e.inst = 0; e.instSerial = 0; e.grenadeCheck = 0; e.headshot = 1; e.h64Before = 540.0f; e.h64After = -3256.5f;
        for (int i = 1; i <= 10; ++i) {
            CombatProxyStep(&v, &e, &r);
            if (i == 1) check(r.action == 1 && r.count == 1 && r.awardId == 37 && r.masterId == 0, "proxy weapons kill 1 => id 37 (Weapons Expert)");
            else if (i == 10) check(r.action == 1 && r.count == 10 && r.awardId == 38 && r.masterId == 38 && v.weaponsDone == 1, "proxy weapons kill 10 => id 38 (Weapons Master), done flag");
            else if (r.awardId != 0) check(false, "proxy weapons intermediate kill must not award");
        }
        CombatProxyStep(&v, &e, &r);
        check(r.action == 0 && v.weapons == 10, "proxy weapons kill 11 ignored after master done");
        // roadkill: non-grenade inst == bike => 1 -> 28, 5 -> 29 + done
        memset(&v, 0, sizeof(v));
        e.inst = 0xbeef0001; e.instSerial = 0x77; e.grenadeCheck = 0; e.headshot = 0; e.bikeObj = 0xbeef0001; e.h64Before = 500.0f; e.h64After = -100.0f;
        for (int i = 1; i <= 5; ++i) {
            CombatProxyStep(&v, &e, &r);
            if (i == 1) check(r.action == 3 && r.count == 1 && r.awardId == 28 && r.masterId == 0, "proxy roadkill 1 => id 28 (Roadkiller)");
            else if (i == 5) check(r.action == 3 && r.count == 5 && r.awardId == 29 && r.masterId == 29 && v.roadkillDone == 1, "proxy roadkill 5 => id 29 (Master Roadkiller), done flag");
            else if (r.awardId != 0) check(false, "proxy roadkill intermediate must not award");
        }
        CombatProxyStep(&v, &e, &r);
        check(r.action == 0 && v.roadkill == 5, "proxy roadkill 6 ignored after master done");
        // inst != bike and grenade check fails => no action
        memset(&v, 0, sizeof(v));
        e.inst = 0xbeef0002; e.bikeObj = 0xbeef0001; e.grenadeCheck = 0;
        CombatProxyStep(&v, &e, &r);
        check(r.kill == 1 && r.action == 0 && v.roadkill == 0, "proxy other non-grenade instigator ignored");
        // bike pointer 0 never counts
        memset(&v, 0, sizeof(v)); e.inst = 0x1234; e.bikeObj = 0;
        CombatProxyStep(&v, &e, &r);
        check(r.action == 0, "proxy bikeObj==0 never counts roadkill");
        // seed awards
        int ids[6];
        memset(&v, 0, sizeof(v)); v.weapons = 5; v.grenadierDone = 1;
        int ns = CombatProxySeedAwards(&v, ids, 6);
        check(ns == 3 && ids[0] == 37 && ids[1] == 30 && ids[2] == 31, "proxy seed awards: weapons=5 + grenadierDone => 37, 30, 31");
        memset(&v, 0, sizeof(v)); v.weapons = 10; v.weaponsDone = 1; v.roadkill = 5; v.roadkillDone = 1;
        ns = CombatProxySeedAwards(&v, ids, 6);
        check(ns == 4 && ids[0] == 37 && ids[1] == 38 && ids[2] == 28 && ids[3] == 29, "proxy seed awards: weapons=10 + roadkill=5 => 37,38,28,29");
        // sidecar roundtrip (uses g_combatPath override)
        strcpy_s(g_combatPath, sizeof(g_combatPath), "test_v0100.combat");
        memset(&g_combat, 0, sizeof(g_combat));
        g_combat.weapons = 5; g_combat.weaponsDone = 0; g_combat.grenadeObj = 0x154; g_combat.grenadeSerial = 0x9; g_combat.grenadeCount = 2; g_combat.grenadierDone = 1; g_combat.roadkill = 3; g_combat.roadkillDone = 0;
        SaveCombatSidecar();
        memset(&g_combat, 0, sizeof(g_combat));
        FILE* cf = nullptr;
        if (fopen_s(&cf, "test_v0100.combat", "r") == 0 && cf) {
            char line[160];
            while (fgets(line, sizeof(line), cf)) {
                char* eq = strchr(line, '=');
                if (!eq) continue;
                *eq = 0; int val = atoi(eq + 1); if (val < 0) val = 0;
                if (strcmp(line, "weapons") == 0) g_combat.weapons = val;
                else if (strcmp(line, "weapons_done") == 0) g_combat.weaponsDone = val ? 1 : 0;
                else if (strcmp(line, "grenade_obj") == 0) g_combat.grenadeObj = (DWORD)val;
                else if (strcmp(line, "grenade_serial") == 0) g_combat.grenadeSerial = (DWORD)val;
                else if (strcmp(line, "grenade_count") == 0) g_combat.grenadeCount = val;
                else if (strcmp(line, "grenadier_done") == 0) g_combat.grenadierDone = val ? 1 : 0;
                else if (strcmp(line, "roadkill") == 0) g_combat.roadkill = val;
                else if (strcmp(line, "roadkill_done") == 0) g_combat.roadkillDone = val ? 1 : 0;
            }
            fclose(cf);
        }
        check(g_combat.weapons == 5 && g_combat.weaponsDone == 0 && g_combat.grenadeObj == 0x154 && g_combat.grenadeSerial == 9 &&
              g_combat.grenadeCount == 2 && g_combat.grenadierDone == 1 && g_combat.roadkill == 3 && g_combat.roadkillDone == 0,
              "combat sidecar save/parse roundtrip");
        remove("test_v0100.combat");
        memset(&g_combat, 0, sizeof(g_combat));
        g_combatPath[0] = 0;
    }

    // v0.8.20 climber proxy constants + pure threshold logic
    {
        check(kRvaClimbCtx395 == 0x35e350u, "climber ctx395 entry RVA constant is 0x35e350");
        check(kRvaClimbKickInc == 0x35e37fu, "climber kick increment RVA constant is 0x35e37f");
        check(kRvaClimbKickReset == 0x35e390u, "climber kick reset RVA constant is 0x35e390");
        check(kClimbCtx395Head[0] == 0x51 && kClimbCtx395Head[1] == 0x56 && kClimbCtx395Head[2] == 0x8b &&
              kClimbCtx395Head[3] == 0x74 && kClimbCtx395Head[4] == 0x24 && kClimbCtx395Head[5] == 0x0c,
              "climber ctx395 entry signature matches installed tru.exe");
        check(kClimbKickIncHead[0] == 0x83 && kClimbKickIncHead[1] == 0x86 && kClimbKickIncHead[2] == 0xec &&
              kClimbKickIncHead[3] == 4 && kClimbKickIncHead[4] == 0 && kClimbKickIncHead[5] == 0 && kClimbKickIncHead[6] == 1,
              "climber kick increment signature matches installed tru.exe");
        check(kClimbKickResetHead[0] == 0x8b && kClimbKickResetHead[1] == 0x44 && kClimbKickResetHead[2] == 0x24 &&
              kClimbKickResetHead[3] == 4 && kClimbKickResetHead[4] == 0xc7 && kClimbKickResetHead[5] == 0x80 &&
              kClimbKickResetHead[6] == 0xec && kClimbKickResetHead[7] == 4 && kClimbKickResetHead[13] == 0,
              "climber kick reset signature matches installed tru.exe");
        int ids[4];
        check(ClimbAwardsForCount(1, 2, 4, ids, 4) == 0, "climber count 1: no award");
        check(ClimbAwardsForCount(2, 2, 4, ids, 4) == 1 && ids[0] == 21, "climber count 2: id 21 (Climber)");
        check(ClimbAwardsForCount(3, 2, 4, ids, 4) == 1 && ids[0] == 21, "climber count 3: id 21 only");
        check(ClimbAwardsForCount(4, 2, 4, ids, 4) == 2 && ids[0] == 21 && ids[1] == 22, "climber count 4: id 21 + id 22 (Master Climber)");
        check(ClimbAwardsForCount(8, 2, 4, ids, 4) == 2 && ids[0] == 21 && ids[1] == 22, "climber count 8: both thresholds");
    }

    // v0.8.20 chapter signature tables: ids/index mapping and guard old values
    {
        check(CH_SIG_COUNT == 9, "chapter sig table has 9 entries");
        check(ChapterIdForPrefix(1) == 40 && ChapterIdForPrefix(3) == 42 && ChapterIdForPrefix(7) == 46,
              "chapter id mapping l1->40 l3->42 l7->46");
        check(kChSigs[0].index == 0 && kChSigs[0].id == 1, "chapter sig 0 = Prologue index 0 id 1");
        check(kChSigs[2].index == 2 && kChSigs[2].id == 41 && kChSigs[2].guardOff == 0x50, "chapter sig 2 = Thailand index 2 id 41 guard 0x50");
        check(kChSigs[3].index == 3 && kChSigs[3].id == 42 && kChSigs[3].name[0] == 'C', "chapter sig 3 = Croft Manor index 3 id 42");
        check(kChSigs[6].index == 6 && kChSigs[7].index == 6 && kChSigs[6].id == 45 && kChSigs[7].id == 45 && kChSigs[7].guardOff == 0x10,
              "chapter sigs 6/7 = Andaman Sea index 6 id 45 (guard 0x14 / 0x10)");
        check(kChSigs[8].index == 7 && kChSigs[8].id == 46 && kChSigs[8].guardOld == 0x6400002du && kChSigs[8].guardOff == 0x20,
              "chapter sig 8 = Arctic index 7 id 46 outer f16 guard 0x6400002d at +0x20");
        check(kChSigs[1].guardOld == 0x64000004u && kChSigs[3].guardOld == 0x64000004u && kChSigs[7].guardOld == 0x64000004u,
              "other chapter guards are 0x64000004");
        // op64 guard words are wildcarded in the byte signatures
        check(kChPrologueMask[0x14 / 4] == 0 && kChCroftMask[0x14 / 4] == 0 && kChArcticMask[0x20 / 4] == 0,
              "guard words are wildcards in chapter signatures");
        // call instruction words are part of the signatures
        check(kChPrologueMask[0x20 / 4] == 1 && kChPrologueWords[0x20 / 4] == 0x65000000u &&
              kChCroftMask[0x20 / 4] == 1 && kChCroftWords[0x20 / 4] == 0x65000000u &&
              kChArcticMask[0x48 / 4] == 1 && kChArcticWords[0x48 / 4] == 0x65000000u,
              "achievement call op words are included in chapter signatures");
    }

    // v0.8.20 chapter signature buffer scan + guard patch + scan gating
    {
        unsigned char* chm = (unsigned char*)VirtualAlloc(nullptr, 0x20000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        check(chm != nullptr, "VirtualAlloc chapter scan buffer");
        if (chm) {
            memset(chm, 0, 0x20000);
            DWORD lasts[CH_SIG_COUNT];
            for (int k = 0; k < CH_SIG_COUNT; ++k) {
                const ChSigInfo& sig = kChSigs[k];
                unsigned char* p = chm + 0x100 + k * 0x200;
                for (int i = 0; i < sig.len; ++i) {
                    DWORD w = sig.mask[i] ? sig.words[i] : (0x51000000u + (DWORD)(k * 100 + i));
                    memcpy(p + i * 4, &w, 4);
                }
                DWORD g = sig.guardOld;
                memcpy(p + sig.guardOff, &g, 4);
                lasts[k] = (DWORD)(uintptr_t)(p + sig.guardOff);
            }
            // negative copy: corrupt a masked word -> must not match; bad guard copy -> must not patch
            unsigned char* bad = chm + 0x1800;
            {
                const ChSigInfo& sig = kChSigs[3];
                for (int i = 0; i < sig.len; ++i) {
                    DWORD w = sig.mask[i] ? sig.words[i] : 0x60000000u;
                    memcpy(bad + i * 4, &w, 4);
                }
                DWORD g = 0x64000009u; // not guardOld and not patched
                memcpy(bad + sig.guardOff, &g, 4);
                DWORD wbad = sig.words[2] ^ 0x11111111u;
                if (sig.mask[2]) memcpy(bad + 2 * 4, &wbad, 4);
            }
            unsigned char* corrupt = chm + 0x1a00;
            {
                const ChSigInfo& sig = kChSigs[1];
                for (int i = 0; i < sig.len; ++i) {
                    DWORD w = sig.mask[i] ? sig.words[i] : 0x61000000u;
                    memcpy(corrupt + i * 4, &w, 4);
                }
                DWORD g = sig.guardOld;
                memcpy(corrupt + sig.guardOff, &g, 4);
                DWORD wbad = sig.words[7] ^ 0x1u; // 0x0f0002b8 -> mismatch
                memcpy(corrupt + 7 * 4, &wbad, 4);
            }

            // gating: Chapters=off must not scan or patch
            g_chapters = false;
            g_chFoundMask = 0; g_chLoggedFoundMask = 0; g_chLastScanTick = 0; g_chScanAttempts = 0;
            g_chScanObj = 0; g_chScanLevel[0] = 0;
            UpdateChapterTargets(900, "l1_ship_sinking_hall");
            check(g_chFoundMask == 0 && *(DWORD*)(uintptr_t)lasts[0] == 0x64000004u, "Chapters=off leaves chapter guards untouched");

            g_chapters = true;
            g_chFoundMask = 0; g_chLoggedFoundMask = 0; g_chLastScanTick = 0; g_chScanAttempts = 0;
            g_chScanObj = 0; g_chScanLevel[0] = 0;
            UpdateChapterTargets(901, "l1_ship_sinking_hall");
            int allPatched = 1;
            for (int k = 0; k < CH_SIG_COUNT; ++k) {
                if (*(DWORD*)(uintptr_t)lasts[k] != 0x64000000u) allPatched = 0;
            }
            check(allPatched, "chapter scan patches all 9 f16 guards 0x6400xxxx -> 0x64000000");
            check((g_chFoundMask & ((1u << CH_SIG_COUNT) - 1)) == ((1u << CH_SIG_COUNT) - 1),
                  "chapter scan sets foundMask bits for all 9 signatures");
            check(*(DWORD*)(bad + kChSigs[3].guardOff) == 0x64000009u, "unexpected guard value is never patched");
            check(*(DWORD*)(corrupt + kChSigs[1].guardOff) == 0x64000004u, "corrupted masked word prevents guard patch");
            // second scan (same level, forced tick) must not double-patch or change guard values
            g_chLastScanTick = 0;
            UpdateChapterTargets(901, "l1_ship_sinking_hall");
            int stillPatched = 1;
            for (int k = 0; k < CH_SIG_COUNT; ++k) {
                if (*(DWORD*)(uintptr_t)lasts[k] != 0x64000000u) stillPatched = 0;
            }
            check(stillPatched, "already patched chapter copies stay 0x64000000 on rescan");
            // restore guards so later tests are unaffected, then free buffer
            for (int k = 0; k < CH_SIG_COUNT; ++k) {
                DWORD g = kChSigs[k].guardOld;
                memcpy((void*)(uintptr_t)lasts[k], &g, 4);
            }
            VirtualFree(chm, 0, MEM_RELEASE);
        }
    }

    // v0.8.20 chapter native-call awards (index 0..8 -> ids 1, 40..46, 2) gated by Chapters
    {
        ResetState(); g_persistEnabled = false; g_chapters = true;
        g_pendingHead = g_pendingTail = 0;
        OnAchievementCall(1, 0x401234);
        check(Seen(40) == 1 && g_pendingTail - g_pendingHead == 1, "native index 1 awards id 40 (Mediterranean) at the script call");
        for (int idx = 0; idx <= 8; ++idx) OnAchievementCall(idx, 0x401234);
        check(Seen(1) == 1 && Seen(41) == 1 && Seen(42) == 1 && Seen(43) == 1 && Seen(44) == 1 &&
              Seen(45) == 1 && Seen(46) == 1 && Seen(2) == 1,
              "native indices 0..8 award ids 1,40,41,42,43,44,45,46,2");
        LONG evBefore = g_events;
        OnAchievementCall(3, 0x401234);
        check(g_events == evBefore, "repeated chapter native call is idempotent");
        ResetState(); g_chapters = false;
        OnAchievementCall(3, 0x401234);
        check(Seen(42) == 0 && g_pendingTail - g_pendingHead == 0, "Chapters=off suppresses chapter native awards");
        g_chapters = true;
    }

    // v0.8.20 poller prologue context state machine (fallback)
    {
        // fresh-save full chapter sequence
        ResetPollerCtx();
        PollStep("", "L3_main_bedroom");
        check(g_prologueActive && !g_mainGameSeen, "fresh prologue: L3_main_bedroom enters prologue context");
        check(Seen(1) == 0 && Seen(40) == 0 && Seen(42) == 0, "fresh prologue baseline awards nothing");
        PollStep("L3_main_bedroom", "l3_bedroom_hall");
        PollStep("l3_bedroom_hall", "l3_main_hall");
        check(g_prologueActive && Seen(1) == 0, "within prologue: no award yet");
        PollStep("l3_main_hall", "l1_seatop");
        check(Seen(1) == 1 && !g_prologueActive && g_mainGameSeen, "prologue exit l3_main_hall -> l1_seatop awards id 1");
        PollStep("l1_ship_sinking_hall", "l2_cliffclimb");
        check(Seen(40) == 1, "poll fallback l1 -> l2 awards id 40");
        PollStep("l2_cliffclimb", "l3_caverns_start");
        check(Seen(41) == 1, "poll fallback l2 -> l3_caverns_start awards id 41");
        PollStep("l3_caverns_start", "l3_chapel");
        PollStep("l3_chapel", "l3_stairhall");
        PollStep("l3_stairhall", "l3_secretchamber");
        PollStep("l3_secretchamber", "l3_chamberrockhall");
        check(Seen(42) == 0, "Croft Manor sub-levels do not award id 42 early");
        PollStep("l3_chamberrockhall", "l3_main_bedroom");
        check(!g_prologueActive && g_mainGameSeen, "Croft Manor l3_main_bedroom is NOT Prologue context");
        check(Seen(42) == 0 && Seen(1) == 1, "Croft Manor l3_main_bedroom transition awards nothing");
        PollStep("l3_main_bedroom", "l3_bedroom_hall");
        if (g_pendingTail != g_pendingHead) { g_pendingHead = g_pendingTail; }
        PollStep("l3_bedroom_hall", "l3_main_hall");
        PollStep("l3_main_hall", "l4_trailstart");
        check(Seen(42) == 1, "Croft Manor finale l3_main_hall -> l4_trailstart awards id 42 (regression)");
        PollStep("l4_trailtube", "l5_startsnow");
        check(Seen(43) == 1, "poll fallback l4 -> l5 awards id 43");
        PollStep("l5_valaskjalf_entry", "l6_ship_exterior");
        check(Seen(44) == 1, "poll fallback l5 -> l6 awards id 44");
        PollStep("l6_ship_exterior", "l7_thin_ice");
        check(Seen(45) == 1, "poll fallback l6 -> l7 awards id 45");

        // reload during Croft Manor: chapter 40/41 persisted, startup at l3_main_bedroom
        ResetPollerCtx();
        g_earnedPersisted[AchievementSlot(40)] = 1;
        g_earnedPersisted[AchievementSlot(41)] = 1;
        PollStep("", "l3_main_bedroom");
        check(!g_prologueActive, "persisted chapters 40/41: startup l3_main_bedroom is not Prologue");
        PollStep("l3_main_bedroom", "l3_bedroom_hall");
        PollStep("l3_bedroom_hall", "l3_main_hall");
        check(Seen(42) == 0, "mid-Croft-Manor load: id 42 still pending before finale");
        PollStep("l3_main_hall", "l4_trailstart");
        check(Seen(42) == 1, "mid-Croft-Manor load: l3_main_hall -> l4_trailstart awards id 42");

        // saved game loaded at l4 then reaching Croft Manor l3_main_bedroom
        ResetPollerCtx();
        g_earnedPersisted[AchievementSlot(40)] = 1;
        g_earnedPersisted[AchievementSlot(41)] = 1;
        PollStep("", "l4_trailstart");
        PollStep("l4_trailstart", "l3_caverns_start");
        PollStep("l3_chamberrockhall", "l3_main_bedroom");
        check(!g_prologueActive, "session with main levels: Croft Manor l3_main_bedroom stays non-prologue");
        PollStep("l3_main_bedroom", "l3_bedroom_hall");
        PollStep("l3_bedroom_hall", "l3_main_hall");
        PollStep("l3_main_hall", "l4_trailstart");
        check(Seen(42) == 1, "loaded Croft Manor session awards id 42 on finale");

        // fresh prologue after an earlier main-game level was seen (in-session state)
        ResetPollerCtx();
        g_mainGameSeen = true;
        PollStep("l3_chamberrockhall", "l3_main_bedroom");
        check(!g_prologueActive, "in-session main game seen: l3_main_bedroom not treated as Prologue");

        // Prologue baseline must clear pending ids (fallback can re-announce after a fresh new game)
        ResetPollerCtx();
        PollStep("", "L3_main_bedroom");
        check(g_prologueActive && Seen(1) == 0, "second fresh prologue baseline pending again");
    }


    // ---- v0.8.26 C6: packaged defaults, unavailable panel state ----
    {
        int sr = g_srMode, sd = g_sdMode, cp = g_combatProxy, cl = g_climbProxy;
        int sw = g_swMode, swp = g_swProxy, hint = g_dlc2HintProxy;
        // Packaged defaults after Enabled=1 with mode keys absent.
        g_srMode = 2; g_sdMode = 2; g_combatProxy = 2; g_climbProxy = 2;
        g_swMode = 0; g_swProxy = 0; g_dlc2HintProxy = 0;
        int unavailableCount = 0;
        bool onlyExpectedUnavailable = true;
        for (int i = 0; i < kAchievementCount; ++i) {
            const char* req = AchievementUnavailableRequirement(i);
            int id = kAchievements[i].id;
            bool expected = (id == 14 || id == 17 || id == 18 || id == 57);
            if ((req != nullptr) != expected) onlyExpectedUnavailable = false;
            if (req) ++unavailableCount;
            if (expected) check(req != nullptr, "v0.8.26: default-off proxy achievements are unavailable");
        }
        check(kAchievementCount == 41 && onlyExpectedUnavailable && unavailableCount == 4,
              "v0.8.26: default options leave only 14/17/18/57 unavailable");
        check(AchievementUnavailableRequirement(-1) == nullptr &&
              AchievementUnavailableRequirement(kAchievementCount) == nullptr,
              "v0.8.26: availability helper rejects out-of-range slots");
        check(AchievementSlot(14) >= 0 &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "SwanDiver=2 + SwanDiverProxy=1") != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(57)), "Dlc2HintProxy=1") != nullptr,
              "v0.8.26: unavailable badges name the required option");
        // Enabling hint proxy makes 57 available.
        g_dlc2HintProxy = 1;
        check(AchievementUnavailableRequirement(AchievementSlot(57)) == nullptr,
              "v0.8.26: Dlc2HintProxy=1 makes 57 available");
        // Swan needs mode 2 and proxy 1; each missing option is named.
        g_swProxy = 1;
        check(AchievementUnavailableRequirement(AchievementSlot(14)) != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "needs SwanDiver=2") != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "Proxy") == nullptr,
              "v0.8.26: Swan mode 0 with proxy on names SwanDiver=2 only");
        g_swMode = 1;
        check(AchievementUnavailableRequirement(AchievementSlot(14)) != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "needs SwanDiver=2") != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "Proxy") == nullptr,
              "v0.8.26: Swan mode 1 with proxy on names SwanDiver=2 only");
        g_swMode = 0; g_swProxy = 0;
        check(AchievementUnavailableRequirement(AchievementSlot(14)) != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "SwanDiver=2 + SwanDiverProxy=1") != nullptr,
              "v0.8.26: Swan mode 0 + proxy 0 names both requirements");
        g_swMode = 2; g_swProxy = 0;
        check(AchievementUnavailableRequirement(AchievementSlot(14)) != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "needs SwanDiverProxy=1") != nullptr &&
              strstr(AchievementUnavailableRequirement(AchievementSlot(14)), "SwanDiver=2") == nullptr,
              "v0.8.26: Swan mode 2 without proxy names SwanDiverProxy=1 only");
        g_swProxy = 1;
        int swSlots[3] = { AchievementSlot(14), AchievementSlot(17), AchievementSlot(18) };
        bool swOk = true;
        for (int k = 0; k < 3; ++k) if (AchievementUnavailableRequirement(swSlots[k]) != nullptr) swOk = false;
        check(swOk, "v0.8.26: SwanDiver=2 + SwanDiverProxy=1 makes 14/17/18 available");
        // Each Xbox-rule mode uses live mode 2 (mode 0/1 unavailable).
        int climbSlots[2] = { AchievementSlot(21), AchievementSlot(22) };
        bool climbDry = true;
        for (int mode = 0; mode <= 1; ++mode) {
            g_climbProxy = mode;
            for (int k = 0; k < 2; ++k) {
                const char* req = AchievementUnavailableRequirement(climbSlots[k]);
                if (!req || strstr(req, "ClimberProxy=2") == nullptr) climbDry = false;
            }
        }
        check(climbDry, "v0.8.26: ClimberProxy 0 and 1 leave 21/22 unavailable");
        g_climbProxy = 2;
        check(AchievementUnavailableRequirement(AchievementSlot(21)) == nullptr &&
              AchievementUnavailableRequirement(AchievementSlot(22)) == nullptr,
              "v0.8.26: ClimberProxy=2 makes 21/22 available");
        int sdSlots[4] = { AchievementSlot(23), AchievementSlot(24), AchievementSlot(25), AchievementSlot(27) };
        bool sdDry = true;
        for (int mode = 0; mode <= 1; ++mode) {
            g_sdMode = mode;
            for (int k = 0; k < 4; ++k) {
                const char* req = AchievementUnavailableRequirement(sdSlots[k]);
                if (!req || strstr(req, "BaseSpeedDemon=2") == nullptr) sdDry = false;
            }
        }
        check(sdDry, "v0.8.26: BaseSpeedDemon 0 and 1 leave 23/24/25/27 unavailable");
        g_sdMode = 2;
        bool sdAvail = true;
        for (int k = 0; k < 4; ++k) if (AchievementUnavailableRequirement(sdSlots[k]) != nullptr) sdAvail = false;
        check(sdAvail, "v0.8.26: BaseSpeedDemon=2 makes 23/24/25/27 available");
        int combatIds[6] = { 28, 29, 30, 31, 37, 38 };
        bool combatDry = true;
        for (int mode = 0; mode <= 1; ++mode) {
            g_combatProxy = mode;
            for (int k = 0; k < 6; ++k) {
                const char* req = AchievementUnavailableRequirement(AchievementSlot(combatIds[k]));
                if (!req || strstr(req, "CombatProxy=2") == nullptr) combatDry = false;
            }
        }
        check(combatDry, "v0.8.26: CombatProxy 0 and 1 leave 28/29/30/31/37/38 unavailable");
        g_combatProxy = 2;
        bool combatAvail = true;
        for (int k = 0; k < 6; ++k)
            if (AchievementUnavailableRequirement(AchievementSlot(combatIds[k])) != nullptr) combatAvail = false;
        check(combatAvail, "v0.8.26: CombatProxy=2 makes 28/29/30/31/37/38 available");
        bool srDry = true;
        for (int mode = 0; mode <= 1; ++mode) {
            g_srMode = mode;
            const char* r55 = AchievementUnavailableRequirement(AchievementSlot(55));
            const char* r56 = AchievementUnavailableRequirement(AchievementSlot(56));
            if (!r55 || !r56 || strstr(r55, "Dlc2SpeedRun=2") == nullptr ||
                strstr(r56, "Dlc2SpeedRun=2") == nullptr) srDry = false;
        }
        check(srDry, "v0.8.26: Dlc2SpeedRun 0 and 1 leave 55/56 unavailable");
        g_srMode = 2;
        check(AchievementUnavailableRequirement(AchievementSlot(55)) == nullptr &&
              AchievementUnavailableRequirement(AchievementSlot(56)) == nullptr,
              "v0.8.26: Dlc2SpeedRun=2 makes 55/56 available");
        // Restore prior globals for any later checks.
        g_srMode = sr; g_sdMode = sd; g_combatProxy = cp; g_climbProxy = cl;
        g_swMode = sw; g_swProxy = swp; g_dlc2HintProxy = hint;
    }


    // ---- v0.8.27 S1/S2: larger fonts, scrolling, device-aware prompts ----
    {
        check(UiDrawPx(kUiDescPx, 1.0f) >= 22,
              "v0.8.27: 1080p description size is at least 22 px");
        check(UiDrawPx(kUiNamePx, 1.0f) == 28 && UiDrawPx(kUiNameDlcPx, 1.0f) == 30 &&
              UiDrawPx(kUiHeaderPx, 1.0f) == 26 && UiDrawPx(kUiKeycapPx, 1.0f) == 18,
              "v0.8.27: 1080p names/headers/keycap sizes raised");
        check(UiDrawPx(kUiDescPx, 2.0f) == 44 && UiDrawPx(kUiDescPx, 0.5f) == 11,
              "v0.8.27: drawn text size scales with display scale");
        check(PanelTabRowCount(0) == 31 && PanelTabRowCount(1) == 3 && PanelTabRowCount(2) == 7 &&
              PanelTabRowCount(0) + PanelTabRowCount(1) + PanelTabRowCount(2) == kAchievementCount,
              "v0.8.27: panel tab row counts cover all 41 achievements (31 base, 3 DLC1, 7 DLC2)");
        check(PanelRowHeight(0, 1.0f) > 43.0f && PanelRowHeight(2, 1.0f) > PanelRowHeight(0, 1.0f),
              "v0.8.27: row heights grow for the larger text (base and DLC)");
        float baseMax = PanelMaxScroll(0, 1.0f, 600.0f);
        check(baseMax == 31.0f * PanelRowHeight(0, 1.0f) - 600.0f,
              "v0.8.27: base list max scroll overflows the viewport");
        check(PanelMaxScroll(0, 1.0f, 5000.0f) == 0.0f,
              "v0.8.27: max scroll is zero when the list fits");
        check(ClampPanelScroll(-50.0f, baseMax) == 0.0f &&
              ClampPanelScroll(baseMax + 100.0f, baseMax) == baseMax &&
              ClampPanelScroll(123.0f, baseMax) == 123.0f &&
              ClampPanelScroll(50.0f, -1.0f) == 0.0f,
              "v0.8.27: scroll offset clamps to [0, max]");

        ImVec2 d720(1280.0f, 720.0f), d1080(1920.0f, 1080.0f), d4k(3840.0f, 2160.0f);
        PanelLayout L720 = ComputePanelLayout(d720, CalcScale(d720));
        PanelLayout L1080 = ComputePanelLayout(d1080, CalcScale(d1080));
        PanelLayout L4k = ComputePanelLayout(d4k, CalcScale(d4k));
        check(L720.px >= 0.0f && L720.py >= 0.0f && L4k.px >= 0.0f && L4k.py >= 0.0f &&
              L1080.px >= 0.0f && L1080.py >= 0.0f,
              "v0.8.27: panel fits at 720p, 1080p and 4K");
        check(L1080.rowsBottom > L1080.rowsTop + 100.0f &&
              L1080.rowsTop > L1080.tabLineY &&
              L1080.ySum >= L1080.ySub + L1080.subPx &&
              L1080.ySub >= L1080.yTitle + L1080.titlePx &&
              L1080.footerHintY > L1080.footerLineY &&
              L1080.footerNoteY > L1080.footerHintY,
              "v0.8.27: panel layout keeps title, tabs, list and footer lines separated");
        check(L1080.titlePx == 46.0f && L1080.subPx == 20.0f && L1080.headerPx == 26.0f,
              "v0.8.27: 1080p title stays at native 46 px, other headers enlarged");
        check(L4k.titlePx == 92.0f && L4k.subPx == 40.0f && L4k.headerPx == 52.0f &&
              L4k.ySub >= L4k.yTitle + L4k.titlePx &&
              L4k.rowsBottom > L4k.rowsTop,
              "v0.8.27: 4K layout scales text and rows without overlap");

        // Font build at actual drawn sizes (needs an ImGui context and Windows fonts).
        ImGui::CreateContext();
        BuildUiFonts(1.0f);
        bool atlasBuilt = ImGui::GetIO().Fonts->Build();
        bool fontsAtSize = atlasBuilt && g_uiBuiltScale == 1.0f &&
            g_fontSmall && g_fontSmall->FontSize == 22.0f &&
            g_fontBody && g_fontBody->FontSize == 28.0f &&
            g_fontBodyDlc && g_fontBodyDlc->FontSize == 30.0f &&
            g_fontDescDlc && g_fontDescDlc->FontSize == 24.0f &&
            g_fontHeader && g_fontHeader->FontSize == 26.0f &&
            g_fontKeycap && g_fontKeycap->FontSize == 18.0f &&
            g_fontHint && g_fontHint->FontSize == 20.0f &&
            g_fontStatus && g_fontStatus->FontSize == 20.0f &&
            g_fontNote && g_fontNote->FontSize == 17.0f &&
            g_fontToastSmall && g_fontToastSmall->FontSize == 18.0f &&
            g_fontBodyBold && g_fontBodyBold->FontSize == 24.0f;
        check(fontsAtSize, "v0.8.27: TTF fonts built at exact drawn 1080p pixel sizes");
        BuildUiFonts(2.0f);
        check(ImGui::GetIO().Fonts->Build() && g_uiBuiltScale == 2.0f && g_fontSmall && g_fontSmall->FontSize == 44.0f &&
              g_fontBody && g_fontBody->FontSize == 56.0f &&
              g_fontHeader && g_fontHeader->FontSize == 52.0f,
              "v0.8.27: rebuilding fonts for 4K uses doubled drawn sizes");
        ImGui::DestroyContext();
        g_fontTitle = g_fontHeader = g_fontSub = g_fontBody = g_fontBodyDlc = nullptr;
        g_fontBodyBold = g_fontSmall = g_fontDescDlc = g_fontScore = nullptr;
        g_fontBadge = g_fontHint = g_fontKeycap = g_fontStatus = g_fontNote = nullptr;
        g_fontToastSmall = nullptr;
        g_uiBuiltScale = 1.0f;


        // v0.8.29: the TRU game font is used whenever loaded; TTF is fallback only.
        {
            bool oldReady = g_uiFontReady;
            IDirect3DTexture9* oldTex = g_uiFontTex;
            g_uiFontReady = false;
            g_uiFontTex = nullptr;
            check(!UseGameFont(), "v0.8.29: TTF fallback used when game font is not loaded");
            g_uiFontReady = true;
            g_uiFontTex = (IDirect3DTexture9*)(uintptr_t)1;
            check(UseGameFont(), "v0.8.29: TRU game font used for panel text once loaded");
            g_uiFontReady = oldReady;
            g_uiFontTex = oldTex;
        }

        // Last-used device tracking and prompt selection.
        int oldDev = (int)g_lastInputDevice;
        bool oldPadCombo = g_padComboEnabled;
        bool oldPadConn[4] = { g_padConnected[0], g_padConnected[1], g_padConnected[2], g_padConnected[3] };
        g_padComboEnabled = true;
        for (int i = 0; i < 4; ++i) g_padConnected[i] = false;
        NoteInputDevice(kInputPad);
        check(EffectivePromptDevice() == kInputKeyboard,
              "v0.8.32: pad prompts need a connected controller");
        g_padConnected[0] = true;
        check((int)g_lastInputDevice == kInputPad && EffectivePromptDevice() == kInputPad,
              "v0.8.27/v0.8.32: pad activity with a connected pad selects pad footer prompts");
        NoteInputDevice(kInputKeyboard);
        check((int)g_lastInputDevice == kInputKeyboard && EffectivePromptDevice() == kInputKeyboard,
              "v0.8.27: keyboard/mouse activity selects keyboard footer prompts");
        NoteInputDevice(kInputPad);
        check(EffectivePromptDevice() == kInputPad,
              "v0.8.32: pad activity switches back to pad footer prompts");
        g_padConnected[0] = false;
        check(EffectivePromptDevice() == kInputKeyboard,
              "v0.8.32: disconnecting the last pad falls back to keyboard prompts");
        NoteInputDevice(kInputPad);
        g_padComboEnabled = false;
        check(EffectivePromptDevice() == kInputKeyboard,
              "v0.8.27: PadCombo=0 suppresses pad prompts (keyboard prompts shown)");
        g_padComboEnabled = oldPadCombo;
        for (int i = 0; i < 4; ++i) g_padConnected[i] = oldPadConn[i];
        g_lastInputDevice = oldDev;

        // Key repeat helper drives held-key scrolling without flooding.
        UiKeyRepeatState rs = { false, 0 };
        check(PanelKeyRepeat(&rs, true, 1000, 350, 70) == true &&
              PanelKeyRepeat(&rs, true, 1200, 350, 70) == false &&
              PanelKeyRepeat(&rs, true, 1400, 350, 70) == true &&
              PanelKeyRepeat(&rs, true, 1450, 350, 70) == false &&
              PanelKeyRepeat(&rs, true, 1480, 350, 70) == true &&
              PanelKeyRepeat(&rs, false, 1500, 350, 70) == false &&
              PanelKeyRepeat(&rs, true, 1600, 350, 70) == true,
              "v0.8.27: scroll key repeat has initial delay, repeat and release reset");

        // Configured toggle key labels, never F6.
        char kb[32];
        g_overlayToggleVk = VK_F1;
        ToggleKeyLabel(kb, sizeof(kb));
        check(strcmp(kb, "F1") == 0, "v0.8.27: footer toggle key label follows configured F1");
        g_overlayToggleVk = VK_F3;
        ToggleKeyLabel(kb, sizeof(kb));
        check(strcmp(kb, "F3") == 0, "v0.8.27: footer toggle key label follows configured F3");
        g_overlayToggleVk = VK_F1;
    }


    // ---- v0.8.28 C7: connected pads every frame, empty slots every 2 s ----
    {
        check(kPadProbeIntervalMs == 2000ULL,
              "v0.8.28: absent XInput slots are probed every 2 seconds");
        check(PadSlotNeedsPoll(true, 1000ULL, 999999ULL) &&
              PadSlotNeedsPoll(true, 5000000ULL, 999999ULL),
              "v0.8.28: connected slots are polled every frame");
        check(PadSlotNeedsPoll(false, 2000ULL, 2000ULL) &&
              !PadSlotNeedsPoll(false, 1999ULL, 2000ULL) &&
              !PadSlotNeedsPoll(false, 0ULL, 1ULL) &&
              PadSlotNeedsPoll(false, 3000ULL, 2000ULL),
              "v0.8.28: absent slots are polled only when the probe interval is due");
    }


    // ---- v0.8.30 T1: runtime TU texts + our own fallback labels ----
    {
        ResetAchievementRuntimeMeta();
        check(kAchievementCount == 41, "v0.8.30: 41 achievement slots");
        int s2 = AchievementSlot(2), s27 = AchievementSlot(27), s48 = AchievementSlot(48);
        int s53 = AchievementSlot(53), s57 = AchievementSlot(57);
        check(strcmp(AchName(s2), "Hardened Veteran") == 0 &&
              strcmp(AchDesc(s2), "Beat the whole game on the hardest difficulty") == 0,
              "v0.8.30: no-TU fallback label/description for id 2");
        check(strcmp(AchName(s27), "Legendary Runner") == 0 &&
              strcmp(AchDesc(s27), "Clear all three bike speedruns") == 0,
              "v0.8.30: no-TU fallback label/description for id 27");
        check(strcmp(AchName(s48), "Accomplished Adventurer") == 0 &&
              strcmp(AchDesc(s48), "Find the hidden relic and every treasure in Beneath the Ashes") == 0 &&
              strcmp(AchName(s53), "Flawless Hunter") == 0 &&
              strcmp(AchName(s57), "Master of the Shadows") == 0,
              "v0.8.30: no-TU fallback DLC labels/descriptions");
        bool allFallbackOk = true;
        for (int i = 0; i < kAchievementCount; ++i) {
            if (!AchName(i)[0] || !AchDesc(i)[0]) allFallbackOk = false;
            size_t dlen = strlen(AchDesc(i));
            if (dlen > 0 && AchDesc(i)[dlen - 1] == '.') allFallbackOk = false;
            if (ContainsNoCase(AchDesc(i), "base game") || ContainsNoCase(AchDesc(i), "timed route")) allFallbackOk = false;
        }
        check(allFallbackOk, "v0.8.30: all 41 fallbacks filled, no trailing period, no base-game/timed-route wording");
        check(AchScore(s2) == 100 && AchImageId(s2) == (kFallbackIconKeyBase + s2),
              "v0.8.30: no-TU fallback score and row-order icon key");

        check(!ParseTuAchievementMetadataBuffer(nullptr, 0),
              "v0.8.30: empty/missing TU buffer leaves fallback active");

        // Synthetic PE-like buffer: invalid decoy XACH header, foreign XSTR, English XSTR,
        // and a valid XACH record for id 2 (score 999, image 37, ids 100/101).
        unsigned char* buf = (unsigned char*)calloc(1, 2048);
        size_t p = 64;
        memcpy(buf + p, "XACH", 4); // invalid decoy (version 44, not real block)
        buf[p + 4] = 0; buf[p + 7] = 44; p += 40;
        // foreign XSTR block (scores low; non-ASCII bytes)
        {
            size_t q = p;
            memcpy(buf + q, "XSTR", 4);
            buf[q + 7] = 1; // version 1
            // one record id=100 "Spieltyp" (8 bytes)
            size_t recStart = q + 14;
            buf[recStart + 0] = 0; buf[recStart + 1] = 100;
            buf[recStart + 2] = 0; buf[recStart + 3] = 8;
            memcpy(buf + recStart + 4, "Spieltyp", 8);
            uint32_t blocksz = 10 + 4 + 8;
            buf[q + 8] = (unsigned char)(blocksz >> 24); buf[q + 9] = (unsigned char)(blocksz >> 16);
            buf[q + 10] = (unsigned char)(blocksz >> 8); buf[q + 11] = (unsigned char)blocksz;
            buf[q + 12] = 0; buf[q + 13] = 1;
            p = q + 4 + blocksz + 8;
        }
        // English XSTR block: ids 100, 101, 102, 103 with plenty of stopwords
        {
            size_t q = p;
            struct { uint16_t id; const char* s; } strs[] = {
                { 100, "Runtime Test Name for the player" },
                { 101, "Runtime test description with the words of the game and one more." },
                { 102, "Another test of the name" },
                { 103, "Another test of the description for the player and the game." },
            };
            size_t rp = q + 14;
            for (int k = 0; k < 4; ++k) {
                size_t ln = strlen(strs[k].s);
                buf[rp] = (unsigned char)(strs[k].id >> 8); buf[rp + 1] = (unsigned char)strs[k].id;
                buf[rp + 2] = (unsigned char)(ln >> 8); buf[rp + 3] = (unsigned char)ln;
                memcpy(buf + rp + 4, strs[k].s, ln);
                rp += 4 + ln;
            }
            size_t recBytes = rp - (q + 14);
            uint32_t blocksz = 10 + (uint32_t)recBytes;
            memcpy(buf + q, "XSTR", 4);
            buf[q + 4] = 0; buf[q + 5] = 0; buf[q + 6] = 0; buf[q + 7] = 1;
            buf[q + 8] = (unsigned char)(blocksz >> 24); buf[q + 9] = (unsigned char)(blocksz >> 16);
            buf[q + 10] = (unsigned char)(blocksz >> 8); buf[q + 11] = (unsigned char)blocksz;
            buf[q + 12] = 0; buf[q + 13] = 4;
            p = q + 4 + blocksz + 8;
        }
        // valid XACH block, one record id 2
        {
            size_t q = p;
            memcpy(buf + q, "XACH", 4);
            size_t rp = q + 14;
            buf[rp + 0] = 0; buf[rp + 1] = 2;       // id 2
            buf[rp + 2] = 0; buf[rp + 3] = 100;     // name string id
            buf[rp + 4] = 0; buf[rp + 5] = 101;     // desc string id
            buf[rp + 10] = 0; buf[rp + 11] = 37;    // XACH[5] image id
            buf[rp + 12] = 0x03; buf[rp + 13] = 0xE7; // XACH[6] score 999
            uint32_t blocksz = 10 + 36;
            buf[q + 4] = 0; buf[q + 5] = 0; buf[q + 6] = 0; buf[q + 7] = 1;
            buf[q + 8] = (unsigned char)(blocksz >> 24); buf[q + 9] = (unsigned char)(blocksz >> 16);
            buf[q + 10] = (unsigned char)(blocksz >> 8); buf[q + 11] = (unsigned char)blocksz;
            buf[q + 12] = 0; buf[q + 13] = 1;
            p = q + 4 + blocksz;
        }
        check(ParseTuAchievementMetadataBuffer(buf, p),
              "v0.8.30: synthetic TU XACH + English XSTR parsed (foreign block ignored)");
        check(strcmp(AchName(s2), "Runtime Test Name for the player") == 0 &&
              strcmp(AchDesc(s2), "Runtime test description with the words of the game and one more.") == 0 &&
              AchScore(s2) == 999 && AchImageId(s2) == 37,
              "v0.8.30: runtime name/description/score/image selected from TU record");
        check(strcmp(AchName(s27), "Legendary Runner") == 0 &&
              AchDesc(s27)[0] != 0 && AchScore(s27) == 10 &&
              AchImageId(s27) == (kFallbackIconKeyBase + s27),
              "v0.8.30: slots not in TU keep built-in fallbacks");
        ResetAchievementRuntimeMeta();
        check(strcmp(AchName(s2), "Hardened Veteran") == 0 && AchScore(s2) == 100 &&
              AchImageId(s2) == (kFallbackIconKeyBase + s2),
              "v0.8.30: reset restores fallback labels/scores/icons");

        // Loose PNG name convention: numeric files are Xbox image ids, row_XX
        // files are no-TU fallback rows; the two key ranges never collide.
        int pkey = 0;
        check(ParseLooseIconName("1", &pkey) && pkey == 1 &&
              ParseLooseIconName("41", &pkey) && pkey == 41 &&
              ParseLooseIconName("32768", &pkey) && pkey == 32768,
              "v0.8.30: numeric loose icon names keep Xbox image ids");
        check(ParseLooseIconName("row_01", &pkey) && pkey == kFallbackIconKeyBase &&
              ParseLooseIconName("ROW_41", &pkey) && pkey == kFallbackIconKeyBase + 40,
              "v0.8.30: row_XX loose icon names map to fallback row keys");
        check(!ParseLooseIconName("42", &pkey) && !ParseLooseIconName("0", &pkey) &&
              !ParseLooseIconName("row_00", &pkey) && !ParseLooseIconName("row_42", &pkey) &&
              !ParseLooseIconName("row_", &pkey) && !ParseLooseIconName("row_x", &pkey) &&
              !ParseLooseIconName("ach_1", &pkey),
              "v0.8.30: unrelated loose icon names are ignored");
        check(ParseLooseIconName("7", &pkey) &&
              pkey != AchImageId(AchievementSlot(40)) &&
              pkey == 7 && AchImageId(AchievementSlot(2)) == kFallbackIconKeyBase + AchievementSlot(2),
              "v0.8.30: no-TU image-id files cannot land on a fallback row by accident");

        // XACH without any XSTR: score/image still apply, labels/descriptions fall back.
        int mutated = 0;
        for (size_t i = 0; i + 4 <= p; ++i) {
            if (memcmp(buf + i, "XSTR", 4) == 0) { buf[i] = 'Y'; ++mutated; }
        }
        check(mutated == 2, "v0.8.30: synthetic buffer had two XSTR blocks to disable");
        check(ParseTuAchievementMetadataBuffer(buf, p),
              "v0.8.30: XACH accepted when no English XSTR exists");
        check(strcmp(AchName(s2), "Hardened Veteran") == 0 &&
              strcmp(AchDesc(s2), "Beat the whole game on the hardest difficulty") == 0 &&
              AchScore(s2) == 999 && AchImageId(s2) == 37,
              "v0.8.30: XACH-only keeps fallback text, still reads score/image");
        ResetAchievementRuntimeMeta();
        unsigned char junk[96];
        memset(junk, 0, sizeof(junk));
        check(!ParseTuAchievementMetadataBuffer(junk, sizeof(junk)),
              "v0.8.30: zeroed buffer rejected; fallbacks remain");
        free(buf);

        // Optional real-TU check when a path is passed (never hardcoded; not needed for CI).
        if (argc > 1) {
            FILE* tf = nullptr;
            bool realOk = false;
            if (fopen_s(&tf, argv[1], "rb") == 0 && tf) {
                fseek(tf, 0, SEEK_END); long fl = ftell(tf); fseek(tf, 0, SEEK_SET);
                if (fl > 0) {
                    unsigned char* tb = (unsigned char*)malloc((size_t)fl);
                    if (tb && fread(tb, 1, (size_t)fl, tf) == (size_t)fl) {
                        realOk = ParseTuAchievementMetadataBuffer(tb, (size_t)fl);
                    }
                    free(tb);
                }
                fclose(tf);
            }
            int filled = 0;
            for (int i = 0; i < kAchievementCount; ++i)
                if (g_achName[i][0] && g_achDesc[i][0] && g_achScore[i] > 0 && g_achImageId[i] > 0) ++filled;
            check(realOk && filled == kAchievementCount,
                  "v0.8.30: real TU file parsed all 41 runtime names/descriptions/scores/icons");
            ResetAchievementRuntimeMeta();
        }
    }


    // ---- v0.8.31 S3: panel input blocking on PCCombinationInputDevice poll ----
    {
        struct InputRec { unsigned int type, code, stamp, valueBits; };
        InputRec recs[4];
        memset(recs, 0, sizeof(recs));
        recs[0].type = 1; recs[0].code = 0x40; recs[0].stamp = 111; recs[0].valueBits = 0x3f800000u; // key down
        recs[1].type = 1; recs[1].code = 0x41; recs[1].stamp = 222; recs[1].valueBits = 0;            // key up
        recs[2].type = 2; recs[2].code = 0x08; recs[2].stamp = 333; recs[2].valueBits = 0x3f000000u; // axis 0.5
        recs[3].type = 1; recs[3].code = 0x44; recs[3].stamp = 444; recs[3].valueBits = 0x3e800000u; // trigger 0.25

        bool held = false;
        int n = ZeroInputRecordValues(recs, 4, 4, &held);
        check(n == 4 && held == true &&
              recs[0].type == 1 && recs[0].code == 0x40 && recs[0].stamp == 111 &&
              recs[0].valueBits == 0 && recs[1].valueBits == 0 &&
              recs[2].valueBits == 0 && recs[3].valueBits == 0 &&
              recs[1].code == 0x41 && recs[1].stamp == 222 && recs[2].code == 0x08 &&
              recs[2].stamp == 333 && recs[3].code == 0x44 && recs[3].stamp == 444,
              "v0.8.31: input record pass zeroes +0xc only, keeps type/code/timestamp");

        memset(recs, 0, sizeof(recs));
        recs[0].type = 2; recs[0].valueBits = 0x3f800000u;
        n = ZeroInputRecordValues(recs, 1, 1, &held);
        check(n == 1 && held == false && recs[0].valueBits == 0,
              "v0.8.31: analog axis is zeroed but does not hold the release latch");

        memset(recs, 0, sizeof(recs));
        recs[0].type = 1; recs[0].valueBits = 0;
        recs[1].type = 1; recs[1].valueBits = 0x80000000u; // -0.0 counts as released
        n = ZeroInputRecordValues(recs, 2, 1, &held);
        check(n == 1 && held == false && recs[1].valueBits == 0x80000000u,
              "v0.8.31: input record pass honours maxCount and treats -0.0 as released");

        // State machine through OnCombinedInputPoll.
        g_overlayEnabled = true;
        InterlockedExchange(&g_overlayHookInstalled, 1);
        g_menuOpen = true;
        InterlockedExchange(&g_inputBlockLatch, 0);
        InterlockedExchange(&g_inputBlockActiveLogged, 0);
        memset(recs, 0, sizeof(recs));
        recs[0].type = 1; recs[0].valueBits = 0x3f800000u;
        recs[1].type = 2; recs[1].valueBits = 0x3f000000u;
        OnCombinedInputPoll(recs, 2, 2);
        check(InterlockedCompareExchange(&g_inputBlockLatch, 0, 0) == 1 &&
              recs[0].valueBits == 0 && recs[1].valueBits == 0,
              "v0.8.31: panel open zeroes polled game input values and arms the latch");

        g_menuOpen = false;
        recs[0].valueBits = 0x3f800000u; // key still held after closing
        recs[1].valueBits = 0x3f000000u;
        OnCombinedInputPoll(recs, 2, 2);
        check(InterlockedCompareExchange(&g_inputBlockLatch, 0, 0) == 1 &&
              recs[0].valueBits == 0 && recs[1].valueBits == 0,
              "v0.8.31: closing panel with key held keeps blocking the game");

        recs[0].valueBits = 0;           // key released, stick still displaced
        recs[1].valueBits = 0x3f000000u;
        OnCombinedInputPoll(recs, 2, 2);
        check(InterlockedCompareExchange(&g_inputBlockLatch, 0, 0) == 0 &&
              recs[0].valueBits == 0 && recs[1].valueBits == 0,
              "v0.8.31: latch releases when keys/buttons are up (axes ignored for release)");

        recs[0].valueBits = 0x3f800000u; // next poll passes through untouched
        recs[1].valueBits = 0x3f000000u;
        OnCombinedInputPoll(recs, 2, 2);
        check(recs[0].valueBits == 0x3f800000u && recs[1].valueBits == 0x3f000000u,
              "v0.8.31: after release the next poll reaches the game unmodified");

        g_menuOpen = true;
        g_overlayEnabled = false;
        recs[0].valueBits = 0x3f800000u;
        OnCombinedInputPoll(recs, 2, 2);
        check(recs[0].valueBits == 0x3f800000u,
              "v0.8.31: input block inactive when overlay is disabled");
        g_overlayEnabled = true;
        InterlockedExchange(&g_overlayHookInstalled, 0);
        OnCombinedInputPoll(recs, 2, 2);
        check(recs[0].valueBits == 0x3f800000u,
              "v0.8.31: input block inactive when overlay hook is not installed");
        InterlockedExchange(&g_overlayHookInstalled, 1);
        g_menuOpen = false;
        recs[0].valueBits = 0; recs[1].valueBits = 0;
        OnCombinedInputPoll(recs, 2, 2);
        InterlockedExchange(&g_inputBlockLatch, 0);
        InterlockedExchange(&g_inputBlockActiveLogged, 0);
    }

    // Assembly-level wrapper check: thiscall args, return count and ret 0xc.
    {
        struct InputRec { unsigned int type, code, stamp, valueBits; };
        InputRec recs[2];
        memset(recs, 0, sizeof(recs));
        recs[0].type = 1; recs[0].code = 0x40; recs[0].stamp = 111; recs[0].valueBits = 0x3f800000u;
        recs[1].type = 2; recs[1].code = 0x08; recs[1].stamp = 222; recs[1].valueBits = 0x3f000000u;
        g_combinedInputTramp = (void*)&FakePollTramp;
        g_testHookFn = (void*)&HookCombinedInputPoll;
        g_callThis = 0x12345678u;
        g_callBuf = recs;
        g_callMax = 2;
        g_callArg3 = 0xABCD1234u;
        g_fakeRet = 2;
        g_overlayEnabled = true;
        InterlockedExchange(&g_overlayHookInstalled, 1);
        g_menuOpen = false;
        InterlockedExchange(&g_inputBlockLatch, 0);
        InterlockedExchange(&g_inputBlockActiveLogged, 0);
        CallHookViaGlobals();
        check(g_callRet == 2 && g_fakeThis == (int)0x12345678u &&
              g_fakeBufAddr == (int)(uintptr_t)recs && g_fakeMax == 2 &&
              g_fakeFlag == (int)0xABCD1234u &&
              recs[0].valueBits == 0x3f800000u && recs[1].valueBits == 0x3f000000u,
              "v0.8.31: naked hook forwards this/args to original, returns count untouched when closed");
        g_menuOpen = true;
        CallHookViaGlobals();
        check(g_callRet == 2 && g_fakeThis == (int)0x12345678u &&
              g_fakeFlag == (int)0xABCD1234u &&
              recs[0].valueBits == 0 && recs[1].valueBits == 0 &&
              InterlockedCompareExchange(&g_inputBlockLatch, 0, 0) == 1,
              "v0.8.31: naked hook zeroes returned record values while panel open");
        g_menuOpen = false;
        InterlockedExchange(&g_inputBlockLatch, 0);
        InterlockedExchange(&g_inputBlockActiveLogged, 0);
        g_combinedInputTramp = nullptr;
    }

    // ---- v0.8.33 unlock toast chime: pack mapping, DRM scan, FSB4 IMA decode ----
    {
        check(ToastSoundKindForPack("base") == 0 && ToastSoundKindForPack("dlc1") == 0 &&
              ToastSoundKindForPack("dlc2") == 1 && ToastSoundKindForPack(nullptr) == 0,
              "v0.8.33: base/Ash toasts select wave 4545 kind, Lara's Shadow selects wave 926 kind");
        ToastSoundSource cs[4];
        memset(cs, 0, sizeof(cs));
        int n0 = ToastSoundCandidates(0, cs, 4);
        check(n0 == 3 && strcmp(cs[0].fileName, "dlc2_checkpoint.drm") == 0 && cs[0].waveId == 4545u &&
              strcmp(cs[1].fileName, "dlc2_checkpoint.drm") == 0 && cs[1].waveId == 926u &&
              strcmp(cs[2].fileName, "generalbank.drm") == 0 && cs[2].waveId == 926u,
              "v0.8.33: base/Ash candidates: wave 4545 then 926 fallback (DLC2 bank, generalbank)");
        memset(cs, 0, sizeof(cs));
        int n1 = ToastSoundCandidates(1, cs, 4);
        check(n1 == 2 && strcmp(cs[0].fileName, "dlc2_checkpoint.drm") == 0 && cs[0].waveId == 926u &&
              strcmp(cs[1].fileName, "generalbank.drm") == 0 && cs[1].waveId == 926u,
              "v0.8.33: Lara's Shadow candidates: wave 926 from DLC2 bank then generalbank");
        memset(cs, 0, sizeof(cs));
        check(ToastSoundCandidates(0, cs, 1) == 1 && cs[0].waveId == 4545u,
              "v0.8.33: candidate list honours maxOut");

        // Synthetic decoded DRM: two sections, the wave section is the second.
        const size_t kDrmSize = 4096;
        unsigned char* drm = (unsigned char*)calloc(1, kDrmSize);
        check(drm != nullptr, "v0.8.33: synthetic DRM buffer allocated");
        if (drm) {
            uint32_t ver = 19, nsec = 2, namesz = 0, padsz = 0;
            memcpy(drm, &ver, 4);
            memcpy(drm + 4, &namesz, 4);
            memcpy(drm + 8, &padsz, 4);
            memcpy(drm + 20, &nsec, 4);
            // section 0: texture type 5 id 7, 8-byte payload at 64
            const size_t r0 = 24;
            int32_t ssz0 = 8;
            uint32_t sid0 = 7;
            memcpy(drm + r0, &ssz0, 4);
            drm[r0 + 4] = 5;
            memcpy(drm + r0 + 12, &sid0, 4);
            // section 1: wave type 6 id 4545, 40-byte payload at 72
            const size_t r1 = 24 + 20;
            int32_t ssz1 = 40;
            uint32_t sid1 = 4545;
            memcpy(drm + r1, &ssz1, 4);
            drm[r1 + 4] = 6;
            memcpy(drm + r1 + 12, &sid1, 4);
            memset(drm + 64, 0x11, 8);
            memset(drm + 72, 0xA5, 40);
            drm[72 + 39] = 0x5A;
            size_t outLen = 123;
            const unsigned char* found = FindDrmSectionData(drm, kDrmSize, 6, 4545, &outLen);
            check(found == drm + 72 && outLen == 40 && found[0] == 0xA5 && found[39] == 0x5A,
                  "v0.8.33: DRM section scan locates wave type=6 id=4545 payload");
            check(FindDrmSectionData(drm, kDrmSize, 6, 9999, &outLen) == nullptr && outLen == 0,
                  "v0.8.33: DRM section scan rejects unknown wave id");
            check(FindDrmSectionData(drm, kDrmSize, 5, 4545, &outLen) == nullptr,
                  "v0.8.33: DRM section scan matches section type");
            check(FindDrmSectionData(drm, 80, 6, 4545, &outLen) == nullptr,
                  "v0.8.33: DRM section scan rejects truncated payload");
            free(drm);
        }

        // Synthetic PC Wave section: 16-byte pre-header + FSB4 + 80-byte sample
        // header + two 36-byte IMA blocks (128 declared samples).
        unsigned char wave[16 + 0x30 + 80 + 72 + 16];
        memset(wave, 0, sizeof(wave));
        uint32_t preRate = 44100u;
        memcpy(wave, &preRate, 4);
        unsigned char* fsb = wave + 16;
        memcpy(fsb, "FSB4", 4);
        uint32_t one = 1, shsz = 80, dsz = 72, mode = 0x22, length = 128, deffreq = 44100;
        memcpy(fsb + 4, &one, 4);
        memcpy(fsb + 8, &shsz, 4);
        memcpy(fsb + 12, &dsz, 4);
        memcpy(fsb + 20, &mode, 4);
        unsigned char* sh = fsb + 0x30;
        memcpy(sh + 32, &length, 4);
        memcpy(sh + 52, &deffreq, 4);
        uint16_t nch = 1;
        memcpy(sh + 62, &nch, 2);
        unsigned char* blocks = fsb + 0x30 + 80;
        // block 0: pred=100, idx=0, zero nibbles -> constant 100 (step 7, diff 0)
        blocks[0] = 100;
        // block 1: pred=-50, idx=4, first low nibble = 1 (step 11 -> diff 1+2=3) -> -47
        int16_t pred1 = -50;
        memcpy(blocks + 36, &pred1, 2);
        blocks[36 + 2] = 4;
        blocks[36 + 4] = 0x01;
        short* pcm = nullptr;
        int count = -1, rate = 0;
        bool okDec = DecodeWaveSectionToPcm(wave, sizeof(wave), &pcm, &count, &rate);
        check(okDec && pcm && count == 128 && rate == 44100 &&
              pcm[0] == 100 && pcm[63] == 100 && pcm[64] == -50 && pcm[65] == -47,
              "v0.8.33: synthetic Wave/FSB4 IMA ADPCM decodes expected PCM (sample header, nibble order)");
        free(pcm);

        // Small trailing alignment padding (16 bytes, like wave 4545) is accepted.
        uint32_t padDsz = 88u;
        memcpy(fsb + 12, &padDsz, 4);
        pcm = nullptr; count = -1; rate = 0;
        check(DecodeWaveSectionToPcm(wave, sizeof(wave), &pcm, &count, &rate) &&
              pcm && count == 128 && rate == 44100 && pcm[64] == -50 && pcm[65] == -47,
              "v0.8.33: FSB4 decoder accepts sub-block trailing alignment padding");
        free(pcm);
        memcpy(fsb + 12, &dsz, 4);

        // Declared length trims the decoded sample count.
        uint32_t shortLen = 100;
        memcpy(sh + 32, &shortLen, 4);
        pcm = nullptr; count = -1; rate = 0;
        check(DecodeWaveSectionToPcm(wave, sizeof(wave), &pcm, &count, &rate) && pcm && count == 100,
              "v0.8.33: FSB4 decoder trims output to the declared sample length");
        free(pcm);
        memcpy(sh + 32, &length, 4);

        // Rejections: pre-header rate mismatch, wrong magic, two channels, bad size.
        uint32_t wrongRate = 48000u;
        memcpy(wave, &wrongRate, 4);
        pcm = (short*)0x1; count = 7; rate = 7;
        check(!DecodeWaveSectionToPcm(wave, sizeof(wave), &pcm, &count, &rate) &&
              pcm == nullptr && count == 0 && rate == 0,
              "v0.8.33: Wave/FSB4 decode rejects pre-header sample-rate mismatch");
        memcpy(wave, &preRate, 4);
        fsb[0] = 'X';
        check(!DecodeWaveSectionToPcm(wave, sizeof(wave), &pcm, &count, &rate),
              "v0.8.33: FSB4 decode rejects non-FSB4 magic");
        fsb[0] = 'F';
        uint16_t stereo = 2;
        memcpy(sh + 62, &stereo, 2);
        check(!DecodeWaveSectionToPcm(wave, sizeof(wave), &pcm, &count, &rate),
              "v0.8.33: FSB4 decode rejects stereo/non-mono waves");
        memcpy(sh + 62, &nch, 2);
        uint32_t hugeDsz = 0x7FFFFFFFu;
        memcpy(fsb + 12, &hugeDsz, 4);
        check(!DecodeWaveSectionToPcm(wave, sizeof(wave), &pcm, &count, &rate),
              "v0.8.33: FSB4 decode rejects truncated/oversized data size");
    }

    // ---- v0.8.34 custom toast sound: path resolution, WAV decode, selection ----
    {
        char rp[MAX_PATH];
        check(ResolveToastSoundFilePath("  \"sounds\\ding.wav\"  ", "C:\\Games\\TRU", rp, sizeof(rp)) &&
              strcmp(rp, "C:\\Games\\TRU\\sounds\\ding.wav") == 0,
              "v0.8.34: custom path trims quotes/space and resolves relative to game folder");
        check(ResolveToastSoundFilePath("sounds/ding.wav", "C:\\Games\\TRU\\", rp, sizeof(rp)) &&
              strcmp(rp, "C:\\Games\\TRU\\sounds/ding.wav") == 0,
              "v0.8.34: relative path joins without doubling a trailing folder slash");
        check(ResolveToastSoundFilePath("D:\\Audio\\pop.wav", "C:\\Games\\TRU", rp, sizeof(rp)) &&
              strcmp(rp, "D:\\Audio\\pop.wav") == 0,
              "v0.8.34: absolute custom toast path is used as-is");
        check(ResolveToastSoundFilePath("\\\\server\\share\\a.wav", "C:\\Games\\TRU", rp, sizeof(rp)) &&
              strcmp(rp, "\\\\server\\share\\a.wav") == 0,
              "v0.8.34: UNC custom toast path is used as-is");
        check(!ResolveToastSoundFilePath("   \"\"  ", "C:\\Games\\TRU", rp, sizeof(rp)) && rp[0] == 0,
              "v0.8.34: empty/blank custom toast path resolves to unset");
        check(!ResolveToastSoundFilePath("relative.wav", "", rp, sizeof(rp)) && rp[0] == 0,
              "v0.8.34: relative custom path without game folder is rejected");
        check(!ResolveToastSoundFilePath("relative.wav", "C:\\Games\\TRU", rp, 8),
              "v0.8.34: too-long resolved custom path is rejected");

        const size_t kWavCap = 512u * 1024u;
        unsigned char* wav = (unsigned char*)malloc(kWavCap);
        check(wav != nullptr, "v0.8.34: WAV test buffer allocated");
        if (wav) {
            short* pcm = nullptr;
            int frames = -1, rate = 0, ch = 0;
            bool ok = false;
            size_t wl = 0;

            // 16-bit mono PCM, exact samples.
            unsigned char d16[6];
            TestPutLe16(d16, 0x1234u); TestPutLe16(d16 + 2, 0xFFFEu); TestPutLe16(d16 + 4, 0x7FFFu);
            wl = BuildTestWav(wav, kWavCap, 1, 1, 48000, 16, false, d16, sizeof(d16));
            pcm = nullptr; frames = -1; rate = 0; ch = 0;
            ok = DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch);
            check(ok && pcm && frames == 3 && rate == 48000 && ch == 1 &&
                  pcm[0] == 0x1234 && pcm[1] == -2 && pcm[2] == 32767,
                  "v0.8.34: 16-bit mono PCM WAV decodes to exact 16-bit PCM");
            free(pcm);

            // 8-bit unsigned stereo.
            unsigned char d8[4] = { 0x00, 0x80, 0xFF, 0xC0 };
            wl = BuildTestWav(wav, kWavCap, 1, 2, 22050, 8, false, d8, sizeof(d8));
            pcm = nullptr; frames = -1; rate = 0; ch = 0;
            ok = DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch);
            check(ok && pcm && frames == 2 && rate == 22050 && ch == 2 &&
                  pcm[0] == -32768 && pcm[1] == 0 && pcm[2] == 32512 && pcm[3] == 16384,
                  "v0.8.34: 8-bit unsigned stereo PCM converted to interleaved 16-bit PCM");
            free(pcm);

            // 24-bit signed mono (including negative full-scale).
            unsigned char d24[9] = { 0x56, 0x34, 0x12, 0x00, 0x00, 0x80, 0x00, 0x00, 0xFF };
            wl = BuildTestWav(wav, kWavCap, 1, 1, 32000, 24, false, d24, sizeof(d24));
            pcm = nullptr; frames = -1; rate = 0; ch = 0;
            ok = DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch);
            check(ok && pcm && frames == 3 && rate == 32000 && ch == 1 &&
                  pcm[0] == 4660 && pcm[1] == -32768 && pcm[2] == -256,
                  "v0.8.34: 24-bit signed PCM decode/sign-extension is correct");
            free(pcm);

            // 32-bit signed integer stereo.
            unsigned char d32[16];
            TestPutLe32(d32, 0x12345678u); TestPutLe32(d32 + 4, 0xFFFF0000u);
            TestPutLe32(d32 + 8, 0x80000000u); TestPutLe32(d32 + 12, 0x7FFFFFFFu);
            wl = BuildTestWav(wav, kWavCap, 1, 2, 44100, 32, false, d32, sizeof(d32));
            pcm = nullptr; frames = -1; rate = 0; ch = 0;
            ok = DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch);
            check(ok && pcm && frames == 2 && rate == 44100 && ch == 2 &&
                  pcm[0] == 4660 && pcm[1] == -1 && pcm[2] == -32768 && pcm[3] == 32767,
                  "v0.8.34: 32-bit signed PCM stereo decodes with correct scaling");
            free(pcm);

            // 32-bit IEEE float mono including clipping, zero and NaN.
            uint32_t fbits[7] = {
                0x3F000000u, 0xBF000000u, 0x3F800000u, 0xBF800000u,
                0x00000000u, 0x3E800000u, 0x7FC00000u
            };
            unsigned char df[28];
            for (int i = 0; i < 7; ++i) TestPutLe32(df + (size_t)i * 4u, fbits[i]);
            wl = BuildTestWav(wav, kWavCap, 3, 1, 48000, 32, false, df, sizeof(df));
            pcm = nullptr; frames = -1; rate = 0; ch = 0;
            ok = DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch);
            check(ok && pcm && frames == 7 && rate == 48000 && ch == 1 &&
                  pcm[0] == 16384 && pcm[1] == -16384 && pcm[2] == 32767 && pcm[3] == -32768 &&
                  pcm[4] == 0 && pcm[5] == 8192 && pcm[6] == 0,
                  "v0.8.34: 32-bit float WAV converts/clamps to 16-bit PCM (NaN -> silence)");
            free(pcm);

            // WAVE_FORMAT_EXTENSIBLE PCM stereo.
            unsigned char de[8];
            TestPutLe16(de, 100u); TestPutLe16(de + 2, (uint16_t)(-100));
            TestPutLe16(de + 4, 200u); TestPutLe16(de + 6, (uint16_t)(-200));
            wl = BuildTestWav(wav, kWavCap, 1, 2, 48000, 16, true, de, sizeof(de));
            pcm = nullptr; frames = -1; rate = 0; ch = 0;
            ok = DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch);
            check(ok && pcm && frames == 2 && rate == 48000 && ch == 2 &&
                  pcm[0] == 100 && pcm[1] == -100 && pcm[2] == 200 && pcm[3] == -200,
                  "v0.8.34: WAVE_FORMAT_EXTENSIBLE PCM subformat accepted");
            free(pcm);

            // WAVE_FORMAT_EXTENSIBLE float subformat.
            unsigned char de4[8];
            TestPutLe32(de4, 0x3F000000u); TestPutLe32(de4 + 4, 0xBF000000u);
            wl = BuildTestWav(wav, kWavCap, 3, 1, 48000, 32, true, de4, sizeof(de4));
            pcm = nullptr; frames = -1; rate = 0; ch = 0;
            ok = DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch);
            check(ok && pcm && frames == 2 && pcm[0] == 16384 && pcm[1] == -16384,
                  "v0.8.34: WAVE_FORMAT_EXTENSIBLE IEEE float subformat accepted");
            free(pcm);

            // Rejections: bad/truncated containers and unsupported formats.
            wl = BuildTestWav(wav, kWavCap, 1, 1, 48000, 16, false, d16, sizeof(d16));
            wav[0] = 'X';
            pcm = (short*)0x1; frames = 7; rate = 7; ch = 7;
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch) &&
                  pcm == nullptr && frames == 0 && rate == 0 && ch == 0,
                  "v0.8.34: WAV parser rejects non-RIFF and clears outputs");
            wav[0] = 'R';
            check(!DecodeWavToPcm(wav, 10, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects truncated header");
            pcm = nullptr;
            check(!DecodeWavToPcm(wav, wl - 1u, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects truncated RIFF/chunk data");
            uint32_t badRiff = (uint32_t)(wl + 10u);
            TestPutLe32(wav + 4, badRiff);
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects RIFF size beyond file length");
            wl = BuildTestWav(wav, kWavCap, 1, 1, 48000, 16, false, d16, sizeof(d16));
            TestPutLe32(wav + 32, 4u); // fmt blockAlign mismatch
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects wrong block alignment");
            wl = BuildTestWav(wav, kWavCap, 2, 1, 48000, 16, false, d16, sizeof(d16));
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects ADPCM/unsupported format tags");
            wl = BuildTestWav(wav, kWavCap, 1, 3, 48000, 16, false, d16, sizeof(d16));
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects more than two channels");
            wl = BuildTestWav(wav, kWavCap, 3, 1, 48000, 16, false, d16, sizeof(d16));
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects non-32-bit float");
            wl = BuildTestWav(wav, kWavCap, 1, 1, 48000, 16, false, d16, 3u);
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects partial sample frames");
            wl = BuildTestWav(wav, kWavCap, 1, 1, 48000, 16, false, d16, 0u);
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects empty data chunk");
            // Missing fmt chunk: RIFF/WAVE + a valid data chunk only.
            memset(wav, 0, 64);
            memcpy(wav, "RIFF", 4); TestPutLe32(wav + 4, 40u); memcpy(wav + 8, "WAVE", 4);
            memcpy(wav + 12, "data", 4); TestPutLe32(wav + 16, 4u);
            TestPutLe16(wav + 20, 1u); TestPutLe16(wav + 22, 2u);
            check(!DecodeWavToPcm(wav, 32u, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects missing fmt chunk");
            // Extensible with a wrong subformat GUID tail.
            wl = BuildTestWav(wav, kWavCap, 1, 1, 48000, 16, true, d16, 2u);
            wav[12 + 8 + 28] ^= 0xFFu;
            check(!DecodeWavToPcm(wav, wl, &pcm, &frames, &rate, &ch),
                  "v0.8.34: WAV parser rejects wrong WAVE_FORMAT_EXTENSIBLE subformat GUID");
            // Odd-sized JUNK chunk with pad before data is skipped.
            {
                unsigned char oddWav[128];
                memset(oddWav, 0, sizeof(oddWav));
                unsigned char d2[2]; TestPutLe16(d2, 0x1111u);
                size_t fw = BuildTestWav(oddWav, sizeof(oddWav), 1, 1, 8000, 16, false, d2, 2u);
                // BuildTestWav layout: 12 RIFF + 8 fmt + 16 fmt + 8 data + 2 data = 46.
                // Insert 3-byte JUNK + pad before the data chunk (shift 10 bytes).
                memmove(oddWav + 36 + 8 + 4, oddWav + 36, fw - 36);
                memcpy(oddWav + 36, "JUNK", 4);
                TestPutLe32(oddWav + 40, 3u);
                oddWav[44] = 0xAAu; oddWav[45] = 0xBBu; oddWav[46] = 0xCCu; oddWav[47] = 0u;
                size_t fw2 = fw + 12u;
                TestPutLe32(oddWav + 4, (uint32_t)(fw2 - 8u));
                pcm = nullptr; frames = 0; rate = 0; ch = 0;
                check(DecodeWavToPcm(oddWav, fw2, &pcm, &frames, &rate, &ch) &&
                      pcm && frames == 1 && pcm[0] == 0x1111,
                      "v0.8.34: WAV parser skips odd-sized JUNK chunk with RIFF pad byte");
                free(pcm);
            }
            // Duration bound: 8 kHz 8-bit mono, exactly 30 s accepted, 30 s + 1 frame rejected.
            {
                unsigned char* big = (unsigned char*)calloc(1, 250000u);
                if (big) {
                    size_t frames30 = 8000u * 30u;
                    size_t w30 = BuildTestWav(wav, kWavCap, 1, 1, 8000, 8, false, big, frames30);
                    pcm = nullptr; frames = 0; rate = 0; ch = 0;
                    ok = DecodeWavToPcm(wav, w30, &pcm, &frames, &rate, &ch);
                    check(ok && pcm && frames == (int)frames30 && rate == 8000 && ch == 1,
                          "v0.8.34: 30 s WAV accepted at the duration limit");
                    free(pcm);
                    size_t w31 = BuildTestWav(wav, kWavCap, 1, 1, 8000, 8, false, big, frames30 + 1u);
                    pcm = nullptr; frames = 0; rate = 0; ch = 0;
                    check(!DecodeWavToPcm(wav, w31, &pcm, &frames, &rate, &ch),
                          "v0.8.34: WAV longer than 30 s rejected");
                    free(big);
                }
            }

            // File load/caching/selection using a temp file in a temp game folder.
            char prevLog[MAX_PATH], prevSetting[MAX_PATH];
            strcpy_s(prevLog, sizeof(prevLog), g_logPath);
            strcpy_s(prevSetting, sizeof(prevSetting), g_toastSoundFile);
            char tmpDir[MAX_PATH] = {0};
            if (GetTempPathA(MAX_PATH, tmpDir) > 0) {
                char tag[64];
                sprintf_s(tag, sizeof(tag), "truach_v0834_%lu", (unsigned long)GetCurrentProcessId());
                char wavRel[64];
                sprintf_s(wavRel, sizeof(wavRel), "%s.wav", tag);
                char wavAbs[MAX_PATH], logAbs[MAX_PATH];
                sprintf_s(wavAbs, sizeof(wavAbs), "%s%s", tmpDir, wavRel);
                sprintf_s(logAbs, sizeof(logAbs), "%s%s.log", tmpDir, tag);
                unsigned char dsmall[4];
                TestPutLe16(dsmall, 0x0100u); TestPutLe16(dsmall + 2, 0xFF00u);
                size_t swl = BuildTestWav(wav, kWavCap, 1, 1, 44100, 16, false, dsmall, sizeof(dsmall));
                FILE* wf = nullptr;
                bool wrote = swl > 0 && fopen_s(&wf, wavAbs, "wb") == 0 && wf &&
                    fwrite(wav, 1, swl, wf) == swl;
                if (wf) fclose(wf);
                size_t blen = 0;
                unsigned char* bsmall = ReadWholeFileBounded(wavAbs, swl - 1u, &blen);
                check(bsmall == nullptr && blen == 0,
                      "v0.8.34: bounded file reader rejects a file over the cap");
                free(bsmall);
                unsigned char* bok = ReadWholeFileBounded(wavAbs, swl, &blen);
                check(bok != nullptr && blen == swl,
                      "v0.8.34: bounded file reader accepts a file at the cap");
                free(bok);
                strcpy_s(g_logPath, sizeof(g_logPath), logAbs);
                CleanToastSoundFileSetting(wavRel, g_toastSoundFile, sizeof(g_toastSoundFile));
                g_customToastPcm.samples = nullptr; g_customToastPcm.count = 0;
                g_customToastPcm.rate = 0; g_customToastPcm.channels = 0;
                InterlockedExchange(&g_customToastState, 0);
                g_toastPcmState[0] = g_toastPcmState[1] = 0;
                bool loaded = wrote && LoadCustomToastSoundPcm();
                check(loaded && g_customToastPcm.samples && g_customToastPcm.count == 2 &&
                      g_customToastPcm.rate == 44100 && g_customToastPcm.channels == 1 &&
                      g_customToastPcm.samples[0] == 256 && g_customToastPcm.samples[1] == -256,
                      "v0.8.34: custom WAV loader reads a relative file from the game folder");
                InterlockedExchange(&g_customToastState, loaded ? 1 : 0);
                check(ActiveToastPcm(0) == &g_customToastPcm && ActiveToastPcm(1) == &g_customToastPcm,
                      "v0.8.34: loaded custom sound overrides both base/DLC1 and DLC2 toast kinds");
                InterlockedExchange(&g_customToastState, -1);
                check(ActiveToastPcm(0) == &g_toastPcm[0] && ActiveToastPcm(1) == &g_toastPcm[1],
                      "v0.8.34: failed/absent custom sound falls back to the game chime kind");
                free(g_customToastPcm.samples);
                g_customToastPcm.samples = nullptr; g_customToastPcm.count = 0;
                g_customToastPcm.rate = 0; g_customToastPcm.channels = 0;
                DeleteFileA(wavAbs);
                DeleteFileA(logAbs);
            }
            strcpy_s(g_logPath, sizeof(g_logPath), prevLog);
            strcpy_s(g_toastSoundFile, sizeof(g_toastSoundFile), prevSetting);
            InterlockedExchange(&g_customToastState, 0);
            g_toastPcmState[0] = g_toastPcmState[1] = 0;
            free(wav);
        }
    }

    // ---- v0.8.36 Master Survivalist: poller never awards id 2; native finale call only ----
    {
        ResetPollerCtx();
        ProgressSnap p, c;
        memset(&p, 0, sizeof(p)); memset(&c, 0, sizeof(c));
        p.obj = c.obj = 0x3636; p.level = c.level = 0;
        strcpy_s(p.levelName, sizeof(p.levelName), "l7_yggdrasil_end");
        strcpy_s(c.levelName, sizeof(c.levelName), "l1_seatop");
        p.difficulty = c.difficulty = 2.0f;
        p.hardDifficulty = c.hardDifficulty = 2.0f;
        OnProgressChange(p, c);
        check(Seen(46) == 1 && Seen(2) == 0,
              "v0.8.36: endgame poller fallback awards id 46 only, never id 2 from the difficulty float");
        ResetPollerCtx();
        OnAchievementCall(8, 0x401234);
        check(Seen(2) == 1 && Seen(46) == 0,
              "v0.8.36: Master Survivalist id 2 comes only from the Arctic finale native call (index 8)");
    }

    // ---- v0.8.35/v0.8.37 script scan worker handoff + generation ----
    {
        DWORD o = 0;
        char ln[64] = "x";
        check(!GetScanInput(&o, ln, sizeof(ln)),
              "v0.8.35: scan input unavailable before the lock is initialized");
        InitializeCriticalSection(&g_scanInputLock);
        g_scanInputLockInit = true;
        g_scanInputObj = 0;
        g_scanInputLevel[0] = 0;
        g_scanInputValid = false;
        g_scanInputGen = 0;
        check(!GetScanInput(&o, ln, sizeof(ln)) && ln[0] == 0,
              "v0.8.35: scan input invalid before the first snapshot");
        PublishScanInput(0x1234u, "l3_main_bedroom");
        check(GetScanInput(&o, ln, sizeof(ln)) && o == 0x1234u &&
              strcmp(ln, "l3_main_bedroom") == 0,
              "v0.8.35: scan worker receives latest progress object and level name");
        LONG gen0 = 0, gen1 = 0, gen2 = 0;
        check(GetScanInputSnapshot(&o, ln, sizeof(ln), &gen0) && gen0 == 1,
              "v0.8.37: first published snapshot starts generation at 1");
        PublishScanInput(0x1234u, "l3_main_bedroom");
        check(GetScanInputSnapshot(&o, ln, sizeof(ln), &gen1) && gen1 == gen0,
              "v0.8.37: republishing the same object/level keeps the generation unchanged");
        PublishScanInput(0x1235u, "l3_main_bedroom");
        check(GetScanInputSnapshot(&o, ln, sizeof(ln), &gen2) && gen2 == gen0 + 1,
              "v0.8.37: object/level change increments the snapshot generation");
        PublishScanInput(0x5678u, "");
        check(GetScanInput(&o, ln, sizeof(ln)) && o == 0x5678u && ln[0] == 0,
              "v0.8.35: scan worker accepts an empty level name (menu/loading)");
        check(!GetScanInput(nullptr, ln, sizeof(ln)) &&
              !GetScanInput(&o, nullptr, sizeof(ln)) &&
              !GetScanInput(&o, ln, 0) &&
              !GetScanInputSnapshot(nullptr, ln, sizeof(ln), nullptr) &&
              !GetScanInputSnapshot(&o, nullptr, sizeof(ln), nullptr) &&
              !GetScanInputSnapshot(&o, ln, 0, nullptr),
              "v0.8.35: scan input getter rejects null/zero buffers");

        // v0.8.37: a pass whose generation changes mid-scan is discarded:
        // no guard patch and no scan state (foundMask/counters/level) committed.
        EnsureScriptPatternCatalog();
        unsigned char* srm = (unsigned char*)VirtualAlloc(nullptr, 0x4000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        check(srm != nullptr, "v0.8.37: VirtualAlloc stale-scan test buffer");
        if (srm) {
            memset(srm, 0, 0x4000);
            unsigned char* q = srm + 0x100;
            DWORD addr = EmitValidScriptPatternCopy(q, g_scriptPatterns[SCRIPT_SCAN_SR_BASE + 0]);
            DWORD guardAddr = addr + kSrSigs[0].guardOff;
            check(*(DWORD*)(uintptr_t)guardAddr == kSrSigs[0].guardOld,
                  "v0.8.37: stale test SR copy starts with unpatched guard");
            strcpy_s(g_srScanLevel, sizeof(g_srScanLevel), "old_level");
            g_srScanObj = 0x1111u;
            g_srFoundMask = 0x2u;
            g_srLastScanTick = 12345u;
            g_srLoggedMissing = true;
            g_srFinishCount = 0;
            g_srStartCount = 0;
            LONG genBefore = 0;
            check(GetScanInputSnapshot(&o, ln, sizeof(ln), &genBefore) && genBefore > gen2,
                  "v0.8.37: snapshot getter exposes current generation after publish changes");
            g_testStaleHookCalls = 0;
            g_scriptScanMidPassHook = TestBumpScanGenerationHook;
            int rc = RunScriptScanCycle(SCRIPT_FAM_SR, 0x2222u, "dlc2_goo_room", genBefore, true);
            g_scriptScanMidPassHook = nullptr;
            check(rc == SCRIPT_SCAN_STALE &&
                  InterlockedCompareExchange(&g_testStaleHookCalls, 0, 0) == 1,
                  "v0.8.37: stale mid-scan generation change returns SCRIPT_SCAN_STALE");
            check(*(DWORD*)(uintptr_t)guardAddr == kSrSigs[0].guardOld,
                  "v0.8.37: stale generation pass leaves the SR guard unpatched");
            check(strcmp(g_srScanLevel, "old_level") == 0 && g_srScanObj == 0x1111u &&
                  g_srFoundMask == 0x2u && g_srLastScanTick == 12345u &&
                  g_srLoggedMissing && g_srStartCount == 0 && g_srFinishCount == 0,
                  "v0.8.37: stale generation pass restores scan state (no partial mutation)");
            VirtualFree(srm, 0, MEM_RELEASE);
        }
        DeleteCriticalSection(&g_scanInputLock);
        g_scanInputLockInit = false;
        g_scanInputValid = false;
        g_scanInputObj = 0;
        g_scanInputLevel[0] = 0;
    }

    // ---- v0.8.37 unified scanner: 26 anchors, negatives, noise timing ----
    {
        EnsureScriptPatternCatalog();
        check(g_scriptPatternCount == SCRIPT_SCAN_PATTERN_COUNT &&
              SCRIPT_SCAN_PATTERN_COUNT == 26,
              "v0.8.37: catalog registers all 26 script patterns (1 hint + 5 SR + 7 SD + 4 SW + 9 CH)");
        bool anchorsValid = true;
        for (int i = 0; i < SCRIPT_SCAN_PATTERN_COUNT; ++i) {
            const ScriptPattern& pat = g_scriptPatterns[i];
            if (pat.anchorIdx < 0 || pat.anchorIdx >= pat.len ||
                (pat.mask && !pat.mask[pat.anchorIdx]) || pat.anchorIdx != kScriptAnchorIdx[i] ||
                pat.anchorVal != pat.words[pat.anchorIdx]) anchorsValid = false;
        }
        check(anchorsValid, "v0.8.37: every pattern's anchor index is a masked word and matches kScriptAnchorIdx");

        const DWORD allMask = (1u << SCRIPT_SCAN_PATTERN_COUNT) - 1u;
        const size_t bufSize = 0x10000;
        unsigned char* buf = (unsigned char*)VirtualAlloc(nullptr, bufSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        check(buf != nullptr, "v0.8.37: VirtualAlloc positive/negative pattern buffer");
        if (buf) {
            const size_t stride = 0x600;
            const size_t firstOff = 0x100;
            DWORD expectedAddr[SCRIPT_SCAN_PATTERN_COUNT] = {0};
            memset(buf, 0, bufSize);
            for (int i = 0; i < SCRIPT_SCAN_PATTERN_COUNT; ++i) {
                expectedAddr[i] = EmitValidScriptPatternCopy(buf + firstOff + (size_t)i * stride, g_scriptPatterns[i]);
            }
            ScriptScanHit hits[SCRIPT_SCAN_MAX_HITS];
            int hitCount = 0;
            ScanPatternRegion(buf, bufSize, allMask, hits, SCRIPT_SCAN_MAX_HITS, &hitCount);
            int seenPat[SCRIPT_SCAN_PATTERN_COUNT] = {0};
            bool addrOk = true;
            for (int h = 0; h < hitCount; ++h) {
                int pi = hits[h].patternIdx;
                if (pi < 0 || pi >= SCRIPT_SCAN_PATTERN_COUNT) { addrOk = false; continue; }
                ++seenPat[pi];
                if (hits[h].codeAddr != expectedAddr[pi]) addrOk = false;
            }
            bool allFoundOnce = (hitCount == SCRIPT_SCAN_PATTERN_COUNT) && addrOk;
            for (int i = 0; i < SCRIPT_SCAN_PATTERN_COUNT; ++i) if (seenPat[i] != 1) allFoundOnce = false;
            check(allFoundOnce, "v0.8.37: positive anchor prefilter + verification finds all 26 synthetic pattern copies once");
            // Verify representative extracted fields per family.
            bool fieldsOk = true;
            for (int h = 0; h < hitCount; ++h) {
                const ScriptPattern& pat = g_scriptPatterns[hits[h].patternIdx];
                if (pat.family == SCRIPT_PAT_HINT) {
                    if (hits[h].operand1 != hits[h].codeAddr + kHint11SigToOperand ||
                        hits[h].operand2 != hits[h].codeAddr + kHint12OperandOff) fieldsOk = false;
                } else if (pat.family == SCRIPT_PAT_SR) {
                    if (hits[h].guard != kSrSigs[pat.localIdx].guardOld) fieldsOk = false;
                } else if (pat.family == SCRIPT_PAT_SD) {
                    if (hits[h].guard != kSdSigs[pat.localIdx].guardOld) fieldsOk = false;
                } else if (pat.family == SCRIPT_PAT_SW) {
                    if (pat.localIdx == 3) {
                        if (hits[h].guard != kSwKrakenStartSig.guardOld) fieldsOk = false;
                    } else if (hits[h].guard != kSwSigs[pat.localIdx].guardOld ||
                               hits[h].stickyInsn != ((pat.localIdx == 0) ? 0x140000d4u : 0x140000b8u)) fieldsOk = false;
                } else if (pat.family == SCRIPT_PAT_CH) {
                    if (hits[h].guard != kChSigs[pat.localIdx].guardOld) fieldsOk = false;
                }
            }
            check(fieldsOk, "v0.8.37: hit validation extracts hint operands / SR-SD-SW-CH guard / SW sticky instruction");

            // Negative 1: every copy has a corrupted non-anchor masked word.
            memset(buf, 0, bufSize);
            for (int i = 0; i < SCRIPT_SCAN_PATTERN_COUNT; ++i) {
                unsigned char* q = buf + firstOff + (size_t)i * stride;
                EmitValidScriptPatternCopy(q, g_scriptPatterns[i]);
                CorruptMaskedPatternWord(q, g_scriptPatterns[i]);
            }
            hitCount = 0;
            ScanPatternRegion(buf, bufSize, allMask, hits, SCRIPT_SCAN_MAX_HITS, &hitCount);
            check(hitCount == 0, "v0.8.37: negative buffer (corrupted masked word in all 26 copies) yields zero hits");

            // Negative 2: full signature matches but post-anchor validation metadata is wrong.
            memset(buf, 0, bufSize);
            for (int i = 0; i < SCRIPT_SCAN_PATTERN_COUNT; ++i) {
                unsigned char* q = buf + firstOff + (size_t)i * stride;
                EmitValidScriptPatternCopy(q, g_scriptPatterns[i]);
                CorruptScriptPatternValidation(q, g_scriptPatterns[i]);
            }
            hitCount = 0;
            ScanPatternRegion(buf, bufSize, allMask, hits, SCRIPT_SCAN_MAX_HITS, &hitCount);
            check(hitCount == 0, "v0.8.37: negative buffer (wrong guard/opcode metadata in all 26 copies) yields zero hits");
            VirtualFree(buf, 0, MEM_RELEASE);
        }

        // Large synthetic noise buffer: finds embedded copies and scans fast.
        const size_t noiseSize = 8u * 1024u * 1024u;
        unsigned char* noise = (unsigned char*)VirtualAlloc(nullptr, noiseSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        check(noise != nullptr, "v0.8.37: VirtualAlloc 8 MiB noise buffer");
        if (noise) {
            DWORD x = 0x12345678u;
            for (size_t off = 0; off < noiseSize; off += 4) {
                x = x * 1664525u + 1013904223u;
                memcpy(noise + off, &x, 4);
            }
            struct { int pat; size_t off; } embed[5] = {
                { 0, 0x10000u }, { 1, 0x200000u }, { 6, 0x400000u }, { 13, 0x600000u }, { 21, noiseSize - 0x20000u }
            };
            DWORD embedAddr[5];
            for (int k = 0; k < 5; ++k)
                embedAddr[k] = EmitValidScriptPatternCopy(noise + embed[k].off, g_scriptPatterns[embed[k].pat]);
            ScriptScanHit hits[SCRIPT_SCAN_MAX_HITS];
            int hitCount = 0;
            DWORD t0 = GetTickCount();
            ScanPatternRegion(noise, noiseSize, allMask, hits, SCRIPT_SCAN_MAX_HITS, &hitCount);
            DWORD elapsed = GetTickCount() - t0;
            bool foundAll = (hitCount == 5);
            for (int k = 0; k < 5; ++k) {
                bool found = false;
                for (int h = 0; h < hitCount; ++h)
                    if (hits[h].codeAddr == embedAddr[k] && hits[h].patternIdx == embed[k].pat) found = true;
                if (!found) foundAll = false;
            }
            check(foundAll, "v0.8.37: 8 MiB synthetic noise scan finds all 5 embedded script copies");
            check(elapsed < 2000u, "v0.8.37: 8 MiB anchor-prefiltered scan completes within 2 s (oracle: fast single pass)");
            VirtualFree(noise, 0, MEM_RELEASE);
        }
    }

    // ---- v0.8.37 combined worker cycle, fresh snapshot reset, no redundant rescan ----
    {
        EnsureScriptPatternCatalog();
        g_srMode = 2; g_sdMode = 2; g_swMode = 0; g_chapters = true;
        unsigned char* buf = (unsigned char*)VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        check(buf != nullptr, "v0.8.37: VirtualAlloc combined-cycle buffer");
        if (buf) {
            memset(buf, 0, 0x10000);
            g_sdScanLevel[0] = 0; g_sdScanObj = 0; g_sdFoundMask = 0; g_sdLastScanTick = 0;
            g_sdScanAttempts = 0; g_sdLoggedMissing = false; g_sdFinishCount = 0; g_sdStartCount = 0;
            g_chScanLevel[0] = 0; g_chScanObj = 0; g_chFoundMask = 0; g_chLoggedFoundMask = 0;
            g_chLastScanTick = 0; g_chScanAttempts = 0;
            size_t off = 0x100;
            DWORD gsd[3] = {0}, gch = 0;
            for (int k = 0; k < 3; ++k) {
                unsigned char* q = buf + off;
                EmitValidScriptPatternCopy(q, g_scriptPatterns[SCRIPT_SCAN_SD_BASE + k]);
                gsd[k] = (DWORD)(uintptr_t)q + kSdSigs[k].guardOff;
                off += 0x600;
            }
            unsigned char* qch = buf + off;
            EmitValidScriptPatternCopy(qch, g_scriptPatterns[SCRIPT_SCAN_CH_BASE + 4]);
            gch = (DWORD)(uintptr_t)qch + kChSigs[4].guardOff;
            off += 0x600;
            LONG pass0 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            int rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x2001u, "l4_ballcourt", 0, false);
            LONG pass1 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            check(rc == SCRIPT_SCAN_DONE && pass1 == pass0 + 1,
                  "v0.8.37: combined worker cycle scans SD + CH families in one memory pass");
            check((g_sdFoundMask & 0x7u) == 0x7u && (g_chFoundMask & (1u << 4)) != 0,
                  "v0.8.37: combined pass finds Xibalba speed demons and Mexico chapter expected masks");
            check(*(DWORD*)(uintptr_t)gsd[0] == 0x64000000u && *(DWORD*)(uintptr_t)gsd[1] == 0x64000000u &&
                  *(DWORD*)(uintptr_t)gsd[2] == 0x64000000u && *(DWORD*)(uintptr_t)gch == 0x64000000u,
                  "v0.8.37: combined pass patches all found guards in the same pass");
            rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x2001u, "l4_ballcourt", 0, false);
            LONG pass2 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            check(rc == SCRIPT_SCAN_IDLE && pass2 == pass1,
                  "v0.8.37: no redundant rescan once expected masks are complete");
            unsigned char* qex = buf + off;
            EmitValidScriptPatternCopy(qex, g_scriptPatterns[SCRIPT_SCAN_CH_BASE + 4]);
            DWORD gex = (DWORD)(uintptr_t)qex + kChSigs[4].guardOff;
            rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x2001u, "l4_ballcourt", 0, false);
            check(rc == SCRIPT_SCAN_IDLE && *(DWORD*)(uintptr_t)gex == kChSigs[4].guardOld,
                  "v0.8.37: ready level stays idle; newly loaded copy is not scanned until level/obj change");
            rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x2002u, "l4_ballcourt", 0, false);
            LONG pass3 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            check(rc == SCRIPT_SCAN_DONE && pass3 == pass2 + 1 &&
                  *(DWORD*)(uintptr_t)gex == 0x64000000u && (g_chFoundMask & (1u << 4)) != 0,
                  "v0.8.37: obj change resets masks and catches late-loaded copy (fresh snapshot)");
            VirtualFree(buf, 0, MEM_RELEASE);
        }
    }

    // ---- v0.8.37 chapter retry while expected script is missing ----
    {
        EnsureScriptPatternCatalog();
        g_srMode = 2; g_sdMode = 2; g_swMode = 0; g_chapters = true;
        unsigned char* buf = (unsigned char*)VirtualAlloc(nullptr, 0x4000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        check(buf != nullptr, "v0.8.37: VirtualAlloc chapter retry buffer");
        if (buf) {
            memset(buf, 0, 0x4000);
            g_chScanLevel[0] = 0; g_chScanObj = 0; g_chFoundMask = 0; g_chLoggedFoundMask = 0;
            g_chLastScanTick = 0; g_chScanAttempts = 0;
            LONG pass0 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            int rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x3001u, "l2_cliffclimb", 0, false);
            LONG pass1 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            check(rc == SCRIPT_SCAN_DONE && pass1 == pass0 + 1 &&
                  (g_chFoundMask & (1u << 2)) == 0 && g_chScanAttempts == 1,
                  "v0.8.37: chapter scan retries while expected Thailand finale is missing");
            rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x3001u, "l2_cliffclimb", 0, false);
            LONG pass2 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            check(rc == SCRIPT_SCAN_IDLE && pass2 == pass1,
                  "v0.8.37: chapter retry loop respects its 2 s interval");
            unsigned char* q = buf + 0x100;
            EmitValidScriptPatternCopy(q, g_scriptPatterns[SCRIPT_SCAN_CH_BASE + 2]);
            DWORD gq = (DWORD)(uintptr_t)q + kChSigs[2].guardOff;
            g_chLastScanTick = GetTickCount() - 3000u;
            rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x3001u, "l2_cliffclimb", 0, false);
            LONG pass3 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            check(rc == SCRIPT_SCAN_DONE && pass3 == pass2 + 1 && g_chScanAttempts == 2 &&
                  (g_chFoundMask & (1u << 2)) != 0 && *(DWORD*)(uintptr_t)gq == 0x64000000u,
                  "v0.8.37: chapter retry after interval finds and patches the late-loaded finale script");
            rc = RunScriptScanCycle(SCRIPT_FAM_ALL, 0x3001u, "l2_cliffclimb", 0, false);
            LONG pass4 = InterlockedCompareExchange(&g_scriptScanPassCount, 0, 0);
            check(rc == SCRIPT_SCAN_IDLE && pass4 == pass3,
                  "v0.8.37: chapter stops rescanning once its expected script is found");
            VirtualFree(buf, 0, MEM_RELEASE);
        }
    }

    VirtualFree(mem, 0, MEM_RELEASE);
    printf("RESULT pass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
