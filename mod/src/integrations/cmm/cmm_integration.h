#pragma once

// Crimson Mod Menu (CMM) integration for Glint Spotter.
//
// Runtime detection of CrimsonModMenu.asi via GetModuleHandleW determines
// whether the integration activates. When the host is loaded, this registers
// the mod's settings with the Crimson Mod Menu using the "mod owned INI"
// pattern: CMM acts as an editor for the existing GlintSpotter.ini, and
// on_save_config writes changes back to that same file. The mod keeps reading
// the INI once at startup; CMM changes take effect on the next launch.
//
// When CrimsonModMenu.asi is NOT present, Initialize returns without
// registering anything.

namespace gs::cmm
{
    // Called from Mod::Initialize (off the loader lock, on the main worker
    // thread) after the log has been started. Detects CrimsonModMenu.asi,
    // negotiates the C API, and registers the mod if the host is present.
    // No-op when the host is absent or the API negotiation fails.
    void Initialize(void* selfModule);

    // Called from Mod::Shutdown. Unregisters the mod from the host if it was
    // registered. Safe to call when Initialize never registered anything.
    void Shutdown(bool processExiting = false);
}
