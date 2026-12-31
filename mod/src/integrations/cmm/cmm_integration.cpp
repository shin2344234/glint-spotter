#include "integrations/cmm/cmm_integration.h"

#include <Windows.h>

#include <cctype>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include <crimson_mod_menu.hpp>

#include "core/log.h"
#include "core/settings.h"
#include "version.h"

// ---------------------------------------------------------------------------
// Crimson Mod Menu integration — "mod owned INI" pattern.
//
// Runtime detection of CrimsonModMenu.asi via GetModuleHandleW determines
// whether the integration activates. When the host is absent, Initialize
// logs and returns without registering anything.
//
// The mod reads GlintSpotter.ini exactly once at startup (Settings::Load) and
// never re-reads it. CMM therefore acts purely as an editor for that file:
// get_tab_content reads current values from a working copy seeded from
// Settings::Get(), on_setting_changed updates the working copy, and
// on_save_config writes the working copy back to GlintSpotter.ini, preserving
// comments and keys this integration does not manage. Every item carries
// requires_restart=1 because the running session cannot pick up changes.
// ---------------------------------------------------------------------------

namespace
{

    crimson::v1::ModHostSession g_session;
    HMODULE             g_self = nullptr;
    std::wstring        g_iniPath;

    // The mod id registered with the host. Stable across versions.
    const char* const kModId = "glint_spotter";


    // Holds the values CMM displays and edits. Seeded from Settings::Get()
    // on first use (see EnsureSeeded). The live Settings::Values is never
    // modified; changes are written to the INI on save and take effect on
    // the next launch.
    std::mutex           g_workingMutex;
    bool                 g_seeded = false;
    gs::Settings::Values g_working;

    // Seed the working copy from the live settings on first use. Initialize
    // runs before WorkerBody calls Settings::Load, so Settings::Get() returns
    // defaults at Initialize time. The first GetTabContent call happens when
    // the user opens the CMM page — long after Settings::Load has completed —
    // so seeding lazily there captures the actual loaded INI values.
    void EnsureSeeded() noexcept
    {
        std::lock_guard<std::mutex> lock(g_workingMutex);
        if (g_seeded) return;
        g_working = gs::Settings::Get();
        g_seeded = true;
    }

    // ---- INI path — same derivation as settings.cpp IniPathFor ----

    std::wstring IniPathFor(HMODULE self)
    {
        wchar_t buf[MAX_PATH]{};
        const DWORD n = GetModuleFileNameW(self, buf, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) return L"";
        std::wstring p(buf, n);
        const size_t dot = p.find_last_of(L'.');
        const size_t slash = p.find_last_of(L"\\/");
        if (dot != std::wstring::npos && (slash == std::wstring::npos || dot > slash)) p.resize(dot);
        return p + L".ini";
    }

    // ---- Chord bitmask <-> text — mirrors settings.cpp ChordBits/ChordText ----
    // ChordText ----
    // Local copies of the parsing/formatting logic from settings.cpp, needed
    // here because those functions are in an anonymous namespace.

    uint16_t ChordBitsFromText(const char* s)
    {
        struct Named { const char* name; uint16_t bit; };
        static const Named kButtons[] = {
            {"UP", 0x0001}, {"DOWN", 0x0002}, {"LEFT", 0x0004}, {"RIGHT", 0x0008},
            {"START", 0x0010}, {"BACK", 0x0020}, {"LS", 0x0040}, {"RS", 0x0080},
            {"LB", 0x0100}, {"RB", 0x0200}, {"A", 0x1000}, {"B", 0x2000},
            {"X", 0x4000}, {"Y", 0x8000},
        };
        uint16_t bits = 0;
        char word[16];
        size_t w = 0;
        for (const char* p = s;; ++p)
        {
            if (*p && *p != '+' && *p != ',' && *p != ' ')
            {
                if (w + 1 < sizeof(word)) word[w++] = static_cast<char>(toupper(static_cast<unsigned char>(*p)));
                continue;
            }
            word[w] = 0;
            if (w)
                for (const Named& b : kButtons)
                    if (strcmp(word, b.name) == 0) { bits |= b.bit; break; }
            w = 0;
            if (!*p) break;
        }
        return bits;
    }

    void ChordTextFromBits(uint16_t bits, char* out, size_t cap)
    {
        struct Named { uint16_t bit; const char* name; };
        static const Named kButtons[] = {
            {0x0100, "LB"}, {0x0200, "RB"}, {0x0040, "LS"}, {0x0080, "RS"},
            {0x1000, "A"},  {0x2000, "B"},  {0x4000, "X"},  {0x8000, "Y"},
            {0x0001, "UP"}, {0x0002, "DOWN"}, {0x0004, "LEFT"}, {0x0008, "RIGHT"},
            {0x0010, "START"}, {0x0020, "BACK"},
        };
        out[0] = 0;
        size_t w = 0;
        for (const Named& b : kButtons)
        {
            if (!(bits & b.bit)) continue;
            const size_t need = strlen(b.name) + (w ? 1 : 0);
            if (w + need + 1 >= cap) break;
            if (w) { out[w++] = '+'; }
            memcpy(out + w, b.name, strlen(b.name));
            w += strlen(b.name);
            out[w] = 0;
        }
        if (out[0] == 0 && cap > 0) { strncpy_s(out, cap, "RB+LB+A", _TRUNCATE); }
    }

    //
    // Each entry maps one CMM control to one member of Settings::Values and
    // one key in GlintSpotter.ini. The item key equals the INI key so the
    // on_save_config writer can map entries back to INI lines directly.

    using Values = gs::Settings::Values;

    struct BoolDef {
        const char* key;
        const char* title;
        const char* description;
        bool Values::* member;
        bool          def;
    };

    struct FloatDef {
        const char* key;
        const char* title;
        const char* description;
        float Values::* member;
        float def;
        float minValue;
        float maxValue;
        float step;
        const char* valueFormat;
    };

    // Key, Chord, Hold, Mark, Kinds, SoundFile, PinStyle, Logs and Watch need
    // custom get/set (VK code <-> key name, bitmask <-> chord text, char array
    // members, paired uint8_t, enum dropdown). They are handled specially in
    // the callbacks below rather than through these tables.

    // Section: Marking — section key "marking"
    const BoolDef kMarkingBools[] = {
        {"Rumble",      "Buzz the pad on a pin",
         "Buzzes the controller when a pin lands. The map is rarely open at that moment, so this is usually the only thing that tells you it worked.",
         &Values::rumble, true},
        {"DirectPad",   "Read PlayStation pads directly",
         "Reads a DualSense or DualShock 4 directly, so the chord and the buzz work without Steam Input. Off leaves those pads to Steam Input or DS4Windows.",
         &Values::directPad, true},
        {"RealMarkers", "Pins are removable map markers",
         "Makes each pin a marker the map can remove: put the cursor on it and the map offers Remove Marker. Off draws pins the old way and nothing removes them.",
         &Values::realMarkers, true},
        {"KeepPins",    "Keep pins across saves",
         "Keeps your pins in GlintSpotter.pins beside the plugin and puts them back when you load a save, since the game itself clears them.",
         &Values::keepPins, true},
        {"ClearTaken",  "Clear pins once taken",
         "Takes an automatic Glint pin off the map once the thing it marked has been picked up or finished.",
         &Values::clearTaken, true},
        {"Teleporters", "Mark unlocked teleporters",
         "Lets the flash mark teleporters, the abyss ruins, whatever the Kinds line says.",
         &Values::teleporters, true},
        {"PadGuard",    "Keep the buzz from being cut short",
         "Keeps the game's own writes to the controller's motors from cutting a buzz short. Turn it off if the game or an overlay misbehaves with it on.",
         &Values::padGuard, true},
        {"Sound",       "Play a sound on a pin",
         "Plays a sound when a pin lands, for keyboard play or alongside the buzz.",
         &Values::sound, false},
        {"Notice",      "Show a notice on a pin",
         "Shows \"Glint marked\" near the top of the screen for two seconds when a pin lands.",
         &Values::notice, false},
        {"PressKinds",  "Press marks only the Kinds list",
         "Off lets the key and the controller chord mark anything on the sight line. On makes them mark only what the Kinds line names, the same as Blinding Flash.",
         &Values::pressKinds, false},
    };

    const FloatDef kMarkingFloats[] = {
        {"ClearNear", "Clear pins once close",
         "A pin you place with the key or the pad chord comes off once you walk within this many metres of it. 0 leaves them there until you remove them.",
         &Values::clearNear, 10.0f, 0.0f, 1000.0f, 1.0f, "%.0f m"},
    };

    // Section: Aiming — section key "aiming"
    const FloatDef kAimingFloats[] = {
        {"Rod", "Press aim width",
         "How far either side of the sight line a press looks, in metres, the same at every distance. Larger finds more and is wrong more often.",
         &Values::rodMetres, 8.0f, 0.05f, 60.0f, 0.5f, "%.2f m"},
        {"PressReach", "Press aim distance",
         "How far out a press will look, in metres. Zero means no limit, or Reach when PressKinds is on.",
         &Values::pressReach, 0.0f, 0.0f, 20000.0f, 50.0f, "%.0f m"},
        {"AutoCone", "Automatic marker cone",
         "The automatic marker's cone, in degrees, used during Blinding Flash. Wider than a press on purpose.",
         &Values::autoConeDeg, 2.0f, 0.05f, 45.0f, 0.5f, "%.2f deg"},
        {"Reach", "Level gimmick distance ceiling",
         "A ceiling in metres on how far out the automatic marker will reach. Zero means none.",
         &Values::reach, 1500.0f, 0.0f, 20000.0f, 50.0f, "%.0f m"},
    };

    // Section: Diagnostics — section key "diagnostics"
    const BoolDef kDiagBools[] = {
        {"Spy",     "Watch the map for its own icons",
         "Logs every map icon the game creates. The mod also needs this to find the map itself, so turning it off turns off marking.",
         &Values::spy, true},
        {"Verbose", "Verbose investigation logging",
         "Turns on the investigation output: the whole gimmick table as it loads, the string catalogue, the nearby entity listing. About a thousand log lines a minute. For bug reports only.",
         &Values::verbose, false},
        {"Scan",    "Walk the heap for the player's component",
         "Whether to walk the heap looking for the player's own component at startup. Can freeze the game for a second or two, once per launch.",
         &Values::scan, true},
        {"MiniPin", "Copy pins to the minimap",
         "Also copies each pin onto the minimap. Crashed the game in an earlier session; leave it off.",
         &Values::miniPin, false},
        {"RayFallback", "Guess a press from terrain",
         "Lets a press that the level gimmick table cannot answer guess a spot from terrain past where the game has any. The guess is an extrapolation, not a real find. Off.",
         &Values::rayFallback, false},
        {"Sweep",   "Sweep the heap for live objects",
         "Hunts for live objects by scanning the heap. Slow and no longer needed; it is what stalls the game a few seconds after launch. Off.",
         &Values::sweep, false},
        {"Guess",   "Guess a target when nothing is marked",
         "Pin the node nearest the crosshair when the game has not marked anything. Off: only what the game marks is pinned.",
         &Values::guess, false},
        {"Survey",  "Survey every candidate on a press",
         "One press at each place pins every candidate the old actor search found, labelled by distance. A diagnostic from before the level gimmick table. Set back to 0 once done.",
         &Values::survey, false},
    };

    const FloatDef kDiagFloats[] = {
        {"Radius", "Entity search radius",
         "A cap in metres on the nearby-object search. Zero means everything the game has loaded. Only used when Guess is on.",
         &Values::radius, 0.0f, 0.0f, 2000.0f, 10.0f, "%.0f m"},
    };

    // Watch dropdown options — matches the enum in settings.cpp.
    const char* const kWatchOptions[] = {
        "Off", "Flash flag", "Save list counts",
    };
    constexpr uint32_t kWatchOptionCount = 3;

    // Text items handled specially: Kinds, Mark, SoundFile, PinStyle

    //
    // The host deep-copies all strings and structs before a callback returns,
    // so these buffers only need to stay valid for the duration of each call.
    // They are static to avoid stack pressure from the item arrays.

    constexpr size_t kMaxItems = 48;
    CrimsonModSettingItem  g_items[kMaxItems];
    CrimsonModSection      g_sections[4];
    CrimsonModTabDescriptor g_tabs[1];
    CrimsonModTabList      g_tabList;
    CrimsonModTabContent   g_tabContent;

    // String storage for text-type current/default values.
    // These hold the formatted values so str_val pointers stay valid during
    // the callback. Sized for the largest settings strings (mark/kinds 512).
    char g_strBuf[kMaxItems][512];
    size_t g_strBufUsed = 0;

    const char* NextStrBuf(char (*buf)[512], size_t& used, const char* src)
    {
        if (used >= kMaxItems) return "";
        strncpy_s(buf[used], 512, src ? src : "", _TRUNCATE);
        const char* result = buf[used];
        ++used;
        return result;
    }


    void InitItem(CrimsonModSettingItem& item, const char* key, const char* title,
                  const char* desc, CrimsonControlType type)
    {
        memset(&item, 0, sizeof(item));
        item.key = key;
        item.title = title;
        item.description = desc;
        item.control_type = type;
        // The mod reads the INI once at startup; CMM edits take effect on the
        // next launch. requires_restart tells the host to show a restart notice.
        item.requires_restart = 1;
    }

    size_t BuildBoolItem(size_t idx, const BoolDef& def)
    {
        std::lock_guard<std::mutex> lock(g_workingMutex);
        CrimsonModSettingItem& item = g_items[idx];
        InitItem(item, def.key, def.title, def.description, CRIMSON_CONTROL_TOGGLE);
        item.default_value = crimson::Value(def.def);
        item.current_value = crimson::Value(g_working.*(def.member));
        return idx + 1;
    }

    size_t BuildFloatItem(size_t idx, const FloatDef& def)
    {
        std::lock_guard<std::mutex> lock(g_workingMutex);
        CrimsonModSettingItem& item = g_items[idx];
        InitItem(item, def.key, def.title, def.description, CRIMSON_CONTROL_SLIDER);
        item.default_value = crimson::Value(def.def);
        item.current_value = crimson::Value(g_working.*(def.member));
        item.constraints.min_value = def.minValue;
        item.constraints.max_value = def.maxValue;
        item.constraints.step = def.step;
        item.constraints.is_integer = 0;
        item.constraints.value_format = def.valueFormat;
        return idx + 1;
    }

    //
    // All callbacks run on the host's render thread. They must be fast and
    // exception-safe. Disk I/O is avoided except in on_save_config, where the
    // INI is small enough that an inline write is acceptable.

    int GetModInfo(const char* /*lang*/, CrimsonModInfo* out, void* /*user*/) noexcept
    {
        if (!out) return 0;
        out->mod_name = "Glint Spotter";
        out->mod_description =
            "Puts a map marker on whatever you are looking at, either through "
            "the Blinding Flash skill or a key. Settings are stored in "
            "GlintSpotter.ini next to the plugin and take effect on restart.";
        return 1;
    }

    int GetTabs(const char* /*lang*/, CrimsonModTabList* out, void* /*user*/) noexcept
    {
        if (!out) return 0;
        g_tabs[0].key = "main";
        g_tabs[0].title = "Glint Spotter";
        g_tabList.tabs = g_tabs;
        g_tabList.tab_count = 1;
        *out = g_tabList;
        return 1;
    }

    int GetTabContent(const char* tabKey, const char* /*lang*/,
                      CrimsonModTabContent* out, void* /*user*/) noexcept
    {
        if (!out || !tabKey || strcmp(tabKey, "main") != 0) return 0;

        EnsureSeeded();
        g_strBufUsed = 0;
        size_t n = 0;

        {
            const size_t secStart = n;

            // Key (keybind) — special: VK code <-> key name
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "Key", "Mark key",
                         "The key that marks whatever the crosshair is on. A name: F1 to F24, a letter, a digit, Insert, Delete, Home, End, PageUp, PageDown, Pause, ScrollLock, Numpad0 to Numpad9.",
                         CRIMSON_CONTROL_KEYBIND);
                item.default_value = crimson::Value(0x78); // VK_F9
                item.current_value = crimson::Value(static_cast<int>(g_working.key));
                ++n;
            }

            // Chord (text) — special: bitmask <-> chord name string
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "Chord", "Controller mark chord",
                         "Controller buttons held together to mark whatever the crosshair is on. Names: A B X Y LB RB LS RS UP DOWN LEFT RIGHT BACK START, joined with +.",
                         CRIMSON_CONTROL_TEXT);
                item.default_value = crimson::Value("RB+LB+A");
                ChordTextFromBits(g_working.chord, g_strBuf[g_strBufUsed], 512);
                item.current_value = crimson::Value(g_strBuf[g_strBufUsed]);
                ++g_strBufUsed;
                item.constraints.max_length = 64;
                ++n;
            }

            // Hold (int slider) — special: uint32_t member
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "Hold", "Chord hold time",
                         "Milliseconds the controller chord must be held before it fires. Zero fires at once. Raise it if a mark ever lands during a fight.",
                         CRIMSON_CONTROL_SLIDER);
                item.default_value = crimson::Value(0);
                item.current_value = crimson::Value(static_cast<int>(g_working.holdMs));
                item.constraints.min_value = 0.0f;
                item.constraints.max_value = 5000.0f;
                item.constraints.step = 50.0f;
                item.constraints.is_integer = 1;
                item.constraints.value_format = "%d ms";
                ++n;
            }

            for (const BoolDef& def : kMarkingBools)  { if (n < kMaxItems) n = BuildBoolItem(n, def); }
            for (const FloatDef& def : kMarkingFloats) { if (n < kMaxItems) n = BuildFloatItem(n, def); }

            // Mark (text) — special: char array member
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "Mark", "Node names worth a pin",
                         "Comma list of node name fragments, matched anywhere in the prefab path, that count as worth marking.",
                         CRIMSON_CONTROL_TEXT);
                item.default_value = crimson::Value("clue,artifact,treasure,relic,chest,challenge,standstone,socket_collection,gather,ore,herb,flower,mushroom,useartifact,puzzle_attach,dial,crank,lever");
                item.current_value = crimson::Value(NextStrBuf(g_strBuf, g_strBufUsed, g_working.mark));
                item.constraints.max_length = 511;
                ++n;
            }

            // SoundFile (text) — special: char array member
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "SoundFile", "Pin sound file",
                         "The .wav to play when Sound is on, either a full path or a file name in bin64 beside the plugin. Left empty, it is the Windows Asterisk sound.",
                         CRIMSON_CONTROL_TEXT);
                item.default_value = crimson::Value("");
                item.current_value = crimson::Value(NextStrBuf(g_strBuf, g_strBufUsed, g_working.soundFile));
                item.constraints.max_length = 239;
                ++n;
            }

            // PinStyle (text) — special: two uint8_t members as "N,N"
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "PinStyle", "Pin marker picture",
                         "Which of the map's marker pictures a pin uses, as two numbers separated by a comma. 0,11 is the red diamond. The first is 0 to 13 and the second 0 to 14.",
                         CRIMSON_CONTROL_TEXT);
                item.default_value = crimson::Value("0,11");
                {
                    char styleBuf[16];
                    _snprintf_s(styleBuf, sizeof(styleBuf), _TRUNCATE, "%u,%u",
                                static_cast<unsigned>(g_working.pinStyle1),
                                static_cast<unsigned>(g_working.pinStyle2));
                    item.current_value = crimson::Value(NextStrBuf(g_strBuf, g_strBufUsed, styleBuf));
                }
                item.constraints.max_length = 15;
                ++n;
            }

            g_sections[0].key = "marking";
            g_sections[0].title = "Marking";
            g_sections[0].items = &g_items[secStart];
            g_sections[0].item_count = static_cast<uint32_t>(n - secStart);
            g_sections[0].collapsible = 1;
            g_sections[0].default_collapsed = 0;
            g_sections[0].sec_reserved[0] = 0;
            g_sections[0].sec_reserved[1] = 0;
        }

        {
            const size_t secStart = n;
            for (const FloatDef& def : kAimingFloats) { if (n < kMaxItems) n = BuildFloatItem(n, def); }

            // Kinds (text) — special: char array member
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "Kinds", "Level gimmick names worth a pin",
                         "Comma list of name fragments a level gimmick must match to earn a pin, case insensitive. Empty accepts anything that is not a bare level chunk.",
                         CRIMSON_CONTROL_TEXT);
                item.default_value = crimson::Value("vein_,challenge,mission,artifact,treasure,relic,clue,visione,titan,puzzle,standstone,socket");
                item.current_value = crimson::Value(NextStrBuf(g_strBuf, g_strBufUsed, g_working.kinds));
                item.constraints.max_length = 511;
                ++n;
            }

            g_sections[1].key = "aiming";
            g_sections[1].title = "Aiming";
            g_sections[1].items = &g_items[secStart];
            g_sections[1].item_count = static_cast<uint32_t>(n - secStart);
            g_sections[1].collapsible = 1;
            g_sections[1].default_collapsed = 0;
            g_sections[1].sec_reserved[0] = 0;
            g_sections[1].sec_reserved[1] = 0;
        }

        {
            const size_t secStart = n;
            for (const BoolDef& def : kDiagBools) { if (n < kMaxItems) n = BuildBoolItem(n, def); }
            for (const FloatDef& def : kDiagFloats) { if (n < kMaxItems) n = BuildFloatItem(n, def); }

            // Logs (number input) — special: int member, range 1-99
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "Logs", "Log files kept",
                         "How many GlintSpotter.log files to keep, this run's included, 1 to 99. 1 keeps one log and overwrites it at every launch.",
                         CRIMSON_CONTROL_NUMBER);
                item.default_value = crimson::Value(2);
                item.current_value = crimson::Value(g_working.logs);
                item.constraints.min_value = 1.0f;
                item.constraints.max_value = 99.0f;
                item.constraints.step = 1.0f;
                item.constraints.is_integer = 1;
                item.constraints.value_format = "%d";
                ++n;
            }

            // Watch (dropdown) — special: int enum 0/1/2
            // 2
            {
                std::lock_guard<std::mutex> lock(g_workingMutex);
                CrimsonModSettingItem& item = g_items[n];
                InitItem(item, "Watch", "Diagnostic watch",
                         "0 is off, 1 watches the Blinding Flash flag, 2 watches the save list counts.",
                         CRIMSON_CONTROL_DROPDOWN);
                item.default_value = crimson::Value(0);
                item.current_value = crimson::Value(g_working.watch);
                item.constraints.options = kWatchOptions;
                item.constraints.option_count = kWatchOptionCount;
                ++n;
            }

            g_sections[2].key = "diagnostics";
            g_sections[2].title = "Diagnostics";
            g_sections[2].items = &g_items[secStart];
            g_sections[2].item_count = static_cast<uint32_t>(n - secStart);
            g_sections[2].collapsible = 1;
            g_sections[2].default_collapsed = 1;
            g_sections[2].sec_reserved[0] = 0;
            g_sections[2].sec_reserved[1] = 0;
        }

        g_tabContent.sections = g_sections;
        g_tabContent.section_count = 3;
        *out = g_tabContent;
        return 1;
    }

    //
    // on_setting_changed updates the working copy only. The live Settings::
    // Values is never modified; changes take effect on the next launch when
    // Settings::Load reads the updated INI.

    bool ApplyValue(const char* itemKey, const CrimsonSettingValue& val) noexcept
    {
        EnsureSeeded();
        std::lock_guard<std::mutex> lock(g_workingMutex);

        // Special items first — Key, Chord, Hold, Mark, Kinds, SoundFile,
        // PinStyle, Logs, Watch
        // PinStyle、Logs、Watch
        if (strcmp(itemKey, "Key") == 0)
        {
            if (val.type != CRIMSON_VALUE_INT) return false;
            const int32_t vk = val.int_val;
            if (vk <= 0 || vk > 255) return false;
            g_working.key = static_cast<uint32_t>(vk);
            return true;
        }
        if (strcmp(itemKey, "Chord") == 0)
        {
            if (val.type != CRIMSON_VALUE_STRING || !val.str_val) return false;
            const uint16_t bits = ChordBitsFromText(val.str_val);
            if (bits == 0) return false;
            g_working.chord = bits;
            return true;
        }
        if (strcmp(itemKey, "Hold") == 0)
        {
            if (val.type != CRIMSON_VALUE_INT) return false;
            const int32_t h = val.int_val;
            if (h < 0 || h > 5000) return false;
            g_working.holdMs = static_cast<uint32_t>(h);
            return true;
        }
        if (strcmp(itemKey, "Mark") == 0)
        {
            if (val.type != CRIMSON_VALUE_STRING || !val.str_val) return false;
            strncpy_s(g_working.mark, sizeof(g_working.mark), val.str_val, _TRUNCATE);
            return true;
        }
        if (strcmp(itemKey, "Kinds") == 0)
        {
            if (val.type != CRIMSON_VALUE_STRING || !val.str_val) return false;
            strncpy_s(g_working.kinds, sizeof(g_working.kinds), val.str_val, _TRUNCATE);
            return true;
        }
        if (strcmp(itemKey, "SoundFile") == 0)
        {
            if (val.type != CRIMSON_VALUE_STRING || !val.str_val) return false;
            strncpy_s(g_working.soundFile, sizeof(g_working.soundFile), val.str_val, _TRUNCATE);
            return true;
        }
        if (strcmp(itemKey, "PinStyle") == 0)
        {
            if (val.type != CRIMSON_VALUE_STRING || !val.str_val) return false;
            int a = -1, b = -1;
            if (sscanf_s(val.str_val, "%d,%d", &a, &b) == 2 &&
                a >= 0 && a <= 13 && b >= 0 && b <= 14)
            {
                // 1,4 was the red diamond before the DLC renumbering; read it
                // as 0,11 the same way settings.cpp does.
                if (a == 1 && b == 4) { a = 0; b = 11; }
                g_working.pinStyle1 = static_cast<uint8_t>(a);
                g_working.pinStyle2 = static_cast<uint8_t>(b);
                return true;
            }
            return false;
        }
        if (strcmp(itemKey, "Logs") == 0)
        {
            if (val.type != CRIMSON_VALUE_INT) return false;
            const int32_t n = val.int_val;
            if (n < 1 || n > 99) return false;
            g_working.logs = n;
            return true;
        }
        if (strcmp(itemKey, "Watch") == 0)
        {
            if (val.type != CRIMSON_VALUE_INT) return false;
            const int32_t w = val.int_val;
            if (w < 0 || w > 2) return false;
            g_working.watch = w;
            return true;
        }

        for (const BoolDef& def : kMarkingBools)
        {
            if (strcmp(itemKey, def.key) != 0) continue;
            if (val.type != CRIMSON_VALUE_BOOL) return false;
            g_working.*(def.member) = (val.bool_val != 0);
            return true;
        }
        for (const BoolDef& def : kDiagBools)
        {
            if (strcmp(itemKey, def.key) != 0) continue;
            if (val.type != CRIMSON_VALUE_BOOL) return false;
            g_working.*(def.member) = (val.bool_val != 0);
            return true;
        }
        for (const FloatDef& def : kMarkingFloats)
        {
            if (strcmp(itemKey, def.key) != 0) continue;
            if (val.type != CRIMSON_VALUE_FLOAT && val.type != CRIMSON_VALUE_INT) return false;
            const float f = (val.type == CRIMSON_VALUE_FLOAT) ? val.float_val
                                                              : static_cast<float>(val.int_val);
            if (f < def.minValue || f > def.maxValue) return false;
            g_working.*(def.member) = f;
            return true;
        }
        for (const FloatDef& def : kAimingFloats)
        {
            if (strcmp(itemKey, def.key) != 0) continue;
            if (val.type != CRIMSON_VALUE_FLOAT && val.type != CRIMSON_VALUE_INT) return false;
            const float f = (val.type == CRIMSON_VALUE_FLOAT) ? val.float_val
                                                              : static_cast<float>(val.int_val);
            // Zero is always accepted where zero means "no limit" (matches
            // the range validation in settings.cpp ReadRow).
            const bool zeroIsOff = (strcmp(def.key, "PressReach") == 0) ||
                                   (strcmp(def.key, "Reach") == 0);
            if (!zeroIsOff && (f < def.minValue || f > def.maxValue)) return false;
            if (zeroIsOff && f != 0.0f && (f < 50.0f || f > def.maxValue)) return false;
            g_working.*(def.member) = f;
            return true;
        }
        for (const FloatDef& def : kDiagFloats)
        {
            if (strcmp(itemKey, def.key) != 0) continue;
            if (val.type != CRIMSON_VALUE_FLOAT && val.type != CRIMSON_VALUE_INT) return false;
            const float f = (val.type == CRIMSON_VALUE_FLOAT) ? val.float_val
                                                              : static_cast<float>(val.int_val);
            // Radius: zero means no cap; nonzero below 5 is rejected, matching
            // settings.cpp ReadRow.
            if (f != 0.0f && (f < 5.0f || f > def.maxValue)) return false;
            g_working.*(def.member) = f;
            return true;
        }
        return false;
    }

    void OnSettingChanged(const char* /*tabKey*/, const char* itemKey,
                          const CrimsonSettingValue* newValue, void* /*user*/) noexcept
    {
        if (!itemKey || !newValue) return;
        ApplyValue(itemKey, *newValue);
    }

    void OnResetDefaults(const char* tabKey, void* /*user*/) noexcept
    {
        EnsureSeeded();
        std::lock_guard<std::mutex> lock(g_workingMutex);
        // Reset the working copy to the compiled-in defaults.
        // tabKey==nullptr means "all tabs" (global reset).
        if (tabKey && strcmp(tabKey, "main") != 0) return;
        g_working = Values{};
    }

    //
    // "Mod owned INI" pattern: on_save_config writes the working copy to the
    // existing GlintSpotter.ini beside the plugin, preserving comments, unknown
    // keys, and keys this integration does not manage. Host persistence is NOT
    // used (EnableHostPersistence is never called).

    // Format one working-copy value as an INI line value string.
    std::string FormatIniValue(const char* key) noexcept
    {
        std::lock_guard<std::mutex> lock(g_workingMutex);
        char buf[512];

        if (strcmp(key, "Key") == 0)
        {
            // Write the key as a name (e.g. "F9"), matching WriteDefaults.
            const char* name = gs::Settings::KeyName(g_working.key);
            // KeyName returns names like "Scroll Lock" with spaces; the INI
            // reader normalizes spaces away, so this round-trips correctly.
            return name ? name : "F9";
        }
        if (strcmp(key, "Chord") == 0)
        {
            ChordTextFromBits(g_working.chord, buf, sizeof(buf));
            return buf;
        }
        if (strcmp(key, "Hold") == 0)
        {
            _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%u",
                        static_cast<unsigned>(g_working.holdMs));
            return buf;
        }
        if (strcmp(key, "Mark") == 0)  return g_working.mark;
        if (strcmp(key, "Kinds") == 0) return g_working.kinds;
        if (strcmp(key, "SoundFile") == 0) return g_working.soundFile;
        if (strcmp(key, "PinStyle") == 0)
        {
            _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%u,%u",
                        static_cast<unsigned>(g_working.pinStyle1),
                        static_cast<unsigned>(g_working.pinStyle2));
            return buf;
        }
        if (strcmp(key, "Logs") == 0)
        {
            _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%d", g_working.logs);
            return buf;
        }
        if (strcmp(key, "Watch") == 0)
        {
            _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%d", g_working.watch);
            return buf;
        }

        for (const BoolDef& def : kMarkingBools)
            if (strcmp(key, def.key) == 0)
                return (g_working.*(def.member)) ? "1" : "0";
        for (const BoolDef& def : kDiagBools)
            if (strcmp(key, def.key) == 0)
                return (g_working.*(def.member)) ? "1" : "0";
        for (const FloatDef& def : kMarkingFloats)
            if (strcmp(key, def.key) == 0)
            {
                _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%g",
                            static_cast<double>(g_working.*(def.member)));
                return buf;
            }
        for (const FloatDef& def : kAimingFloats)
            if (strcmp(key, def.key) == 0)
            {
                _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%g",
                            static_cast<double>(g_working.*(def.member)));
                return buf;
            }
        for (const FloatDef& def : kDiagFloats)
            if (strcmp(key, def.key) == 0)
            {
                _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%g",
                            static_cast<double>(g_working.*(def.member)));
                return buf;
            }
        return "";
    }

    // All INI keys this integration manages, in write order.
    const char* const kManagedKeys[] = {
        "Key", "Chord", "Hold",
        "Rumble", "DirectPad", "RealMarkers", "KeepPins", "ClearTaken",
        "Teleporters", "PadGuard", "Sound", "SoundFile", "Notice", "PressKinds",
        "ClearNear", "Mark", "PinStyle",
        "Rod", "PressReach", "AutoCone", "Reach", "Kinds",
        "Spy", "Verbose", "Scan", "MiniPin", "RayFallback", "Sweep",
        "Guess", "Survey", "Radius", "Logs", "Watch",
    };

    // Rewrite GlintSpotter.ini with the working-copy values. Lines for keys
    // this integration manages are replaced in place; all other lines
    // (comments, unknown keys, unmanaged keys) are preserved verbatim.
    // Managed keys not found in the existing file are appended under the
    // [GlintSpotter] section.
    bool WriteIni() noexcept
    {
        if (g_iniPath.empty()) return false;

        // Read the existing file line by line.
        std::vector<std::string> lines;
        {
            FILE* f = nullptr;
            if (_wfopen_s(&f, g_iniPath.c_str(), L"r") == 0 && f)
            {
                char line[2048];
                while (fgets(line, sizeof(line), f))
                {
                    // Strip trailing newline for consistent handling.
                    size_t len = strlen(line);
                    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
                        line[--len] = 0;
                    lines.emplace_back(line);
                }
                fclose(f);
            }
        }

        // Track which managed keys were found and replaced.
        bool replaced[sizeof(kManagedKeys) / sizeof(kManagedKeys[0])] = {};
        constexpr size_t kKeyCount = sizeof(kManagedKeys) / sizeof(kManagedKeys[0]);

        for (std::string& line : lines)
        {
            // Skip comments, blank lines, and section headers.
            const char* s = line.c_str();
            while (*s == ' ' || *s == '\t') ++s;
            if (*s == 0 || *s == ';' || *s == '#' || *s == '[') continue;

            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;

            // Extract the key (trimmed).
            std::string key = line.substr(0, eq);
            const size_t kb = key.find_first_not_of(" \t");
            const size_t ke = key.find_last_not_of(" \t");
            if (kb == std::string::npos) continue;
            key = key.substr(kb, ke - kb + 1);

            for (size_t i = 0; i < kKeyCount; ++i)
            {
                if (_stricmp(key.c_str(), kManagedKeys[i]) != 0) continue;
                // Replace the value, preserving the key and any inline comment.
                const std::string newVal = FormatIniValue(kManagedKeys[i]);
                line = key + "=" + newVal;
                replaced[i] = true;
                break;
            }
        }

        // Append any managed keys that were not found in the existing file.
        bool appendedSection = false;
        for (size_t i = 0; i < kKeyCount; ++i)
        {
            if (replaced[i]) continue;
            if (!appendedSection)
            {
                // Ensure the [GlintSpotter] section header exists.
                bool hasSection = false;
                for (const std::string& l : lines)
                    if (l.find("[GlintSpotter]") != std::string::npos) { hasSection = true; break; }
                if (!hasSection) { lines.emplace_back(""); lines.emplace_back("[GlintSpotter]"); }
                appendedSection = true;
            }
            lines.emplace_back(std::string(kManagedKeys[i]) + "=" + FormatIniValue(kManagedKeys[i]));
        }

        // Write back.
        FILE* f = nullptr;
        if (_wfopen_s(&f, g_iniPath.c_str(), L"w") != 0 || !f) return false;
        for (const std::string& line : lines)
            fputs(line.c_str(), f), fputc('\n', f);
        fclose(f);
        return true;
    }

    void OnSaveConfig(const CrimsonModConfigEntry* entries, uint32_t count, void* /*user*/) noexcept
    {
        EnsureSeeded();
        // Merge any entries from the snapshot into the working copy first.
        // The snapshot may be partial (only loaded tabs), so entries that are
        // present update the working copy; the working copy already holds the
        // complete state from on_setting_changed.
        if (entries)
        {
            for (uint32_t i = 0; i < count; ++i)
            {
                if (entries[i].item_key)
                    ApplyValue(entries[i].item_key, entries[i].value);
            }
        }

        // "Mod owned INI": write the complete working copy to GlintSpotter.ini.
        if (WriteIni())
            GS_LOG_OK("[cmm] settings saved to GlintSpotter.ini (mod owned INI); restart to apply");
        else
            GS_LOG_ERR("[cmm] failed to write GlintSpotter.ini");
    }

} // anonymous namespace

// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------

namespace gs::cmm
{
    void Initialize(void* selfModule)
    {
        g_self = static_cast<HMODULE>(selfModule);
        g_iniPath = IniPathFor(g_self);

        // The working copy is seeded lazily on first GetTabContent (see
        // EnsureSeeded), because Initialize runs before Settings::Load.

        if (!GetModuleHandleW(L"CrimsonModMenu.asi"))
        {
            GS_LOG("[cmm] CrimsonModMenu.asi not found; running standalone");
            return;
        }

        CrimsonModRegistration reg{};
        reg.abi_version = CRIMSON_MOD_SETTINGS_ABI_VERSION;
        reg.struct_size = sizeof(reg);
        reg.mod_id = kModId;
        reg.fallback_name = "Glint Spotter";
        reg.mod_version = GS_VERSION_STRING;
        reg.mod_author = "Seth";
        reg.has_homepage = 0;
        reg.user_data = nullptr;
        reg.get_mod_info = &GetModInfo;
        reg.get_tabs = &GetTabs;
        reg.get_tab_content = &GetTabContent;
        reg.on_setting_changed = &OnSettingChanged;
        reg.reset_defaults = &OnResetDefaults;
        reg.on_save_config = &OnSaveConfig;

        if (g_session.Register(reg))
        {
            GS_LOG_OK("[cmm] registered '%s' v%s with Crimson Mod Menu (mod owned INI pattern)",
                      kModId, GS_VERSION_STRING);
        }
        else
        {
            GS_LOG_ERR("[cmm] Crimson Mod Menu registration failed; running standalone");
        }
    }

    void Shutdown(bool processExiting)
    {
        if (g_session.IsRegistered())
        {
            g_session.Unregister(processExiting);
            GS_LOG("[cmm] unregistered '%s'", kModId);
        }
    }
}
