#pragma once
#include <cstdint>

// Everything read out of CrimsonDesert.exe. First on 10 September 2026 from
// exe 1.0.0.2760; re-derived on 11 September from 1.0.0.2850 after the game
// patched itself overnight and every address below moved at once; and again
// on 17 September from 1.0.0.2944, which also grew some structs by 8 bytes.
//
// A game patch moves all of it. Nothing below is dereferenced until a runtime
// check agrees: a vtable must name its class through RTTI, a function must
// start with the bytes the analysis saw, or the value is found again at
// runtime by RTTI or by byte pattern. Re-derive the constants with
// docs/investigations/rebase.py, which finds each one in a new exe and says
// which changed.
//
// 2949, the 21 September patch, put sixteen bytes into the code somewhere
// between 0x495700 and 0xD77700. Everything above that moved by exactly 0x10
// and everything below it, the two client pin functions included, did not.
// Each address below was checked by reading its recorded prologue out of the
// new exe rather than by assuming the shift. Vtables, the physics facade, the
// frame offset and the level gimmick manager's global did not move at all.
//
// 2976, the 23 September patch, moved the vtables as well, by amounts that
// differ from class to class, and the globals in both directions. It changed
// no struct offset this mod reads. Every value below was found again the way
// it was first found (RTTI, a vtable slot, a deserializer's call, a prologue)
// and checked against the new exe; the two client pin functions are the only
// code that did not move.
//
// 3392, the DLC build of 29 October, is the first patch that changed layout
// as well as addresses. Both map roots grew from 185 to 188 slots, so the
// update, the icon dispatcher and the remover moved to 36, 174 and 175, and
// 170 and 171 now hold the one-instruction stub (ret 0) that fills empty
// slots. Several structs grew: the gimmick component, its sub-object, the
// save's gimmick record, the level gimmick table's elements and the camera.
// The values below are taken from the patch-dlc catalog for 3392 and each was
// found again in the exe by what it does; 2976 is no longer supported.
//
// 3424, the patch of 30 October, moved addresses only. rebase.py found every
// slot number and struct offset unchanged and the 23 addresses below moved.
//
// 3446, the second patch of 30 October, moved 24 addresses by about 0x3000 and
// grew the root control's allocation from 0xD98 to 0xDA0. Every slot number,
// struct offset and table stride rebase.py checks is where 3424 had it.
//
// 3460, the patch of 31 October, moved 25 addresses by 0x9C0 to 0x5BF0 and
// renamed two sections (.tls$ is .trace, .debug is .didata), which nothing
// here looks up by name. Slots, struct offsets and the stride are unchanged.
//
// 3462, the patch of 1 November, moved 19 of them again by 0x330 to 0x1000
// and left every slot, struct offset and the stride where 3460 had them.
//
// 3479, the second patch of 1 November, moved five functions down by 0x50 to
// 0xD0 and nothing else: every vtable, global, slot and offset reads the same
// as on 3462. The create and the server remove are checked at a fixed address,
// so a 3462 build on 3479 keeps its pins but cannot take the game's own
// markers off.
//
// 4014, the patch of 11 December (2.07.01), moved five functions up by 0xD0
// and nothing else this mod reads: every vtable, global, slot and offset is
// where 3999 had it, so a value below marked 3999 holds on 4014 too.
//
// 4090, the patch of 17 December (2.07.02), moved the data this time: every
// vtable, global and the physics facade moved by 0x3000 to 0x4100, the
// section names changed again, and the root control grew from 0xDA0 to 0xDA8
// bytes. No slot number and no struct offset moved (rebase.py, and shiftmap.py
// on nine classes). The 26 vtables of classes without RTTI are the second
// table below, picked by build, and the earlier table stays for 3999 and
// 4014. Nothing here finds a section by name.
//
// The full write-up is in FEASIBILITY.md.

namespace gs::sig
{
    constexpr const char* kExeVersion = "1.0.0.4090";

    // 3840, the 26 November patch, changed layouts the mod reads and left the
    // older builds' alone, so a few values come in two generations. The
    // fourth part of the exe's version goes in through SelectBuild once at
    // startup, before any of them is read (LogGameBuild in core/mod.cpp). A
    // build that cannot be read gets the newest generation. The kOff3732_
    // names keep the older values; the plain kOff_ names are 3840's, which is
    // what rebase.py checks against.
    constexpr unsigned kBuildNewLayout = 3840;
    inline unsigned g_build = 0;
    inline void SelectBuild(unsigned build) { g_build = build; }
    inline bool NewLayout() { return g_build == 0 || g_build >= kBuildNewLayout; }

    // 2.07.00, exe 1.0.0.3999, took the RTTI out of the exe: 2,208 complete
    // object locators are left of 15,805, and the map roots, the alert root
    // and the camera are the only classes this mod names that kept theirs.
    // Every other class is found from kNoRttiVtables below, which game/rtti.cpp
    // consults when a vtable has no locator. It also grew the gimmick component
    // by 0x40 below +0x4A3, so the offsets that sit above that come in three
    // generations (3732, 3840 to 3850, 3999) and are picked by build. A build
    // that cannot be read gets the newest.
    constexpr unsigned kBuild3999 = 3999;
    inline bool Layout3999() { return g_build == 0 || g_build >= kBuild3999; }

    // 2.07.02, exe 1.0.0.4090, moved every vtable and grew the root control by
    // eight bytes. 4014 and older keep the earlier values.
    constexpr unsigned kBuild4090 = 4090;
    inline bool Layout4090() { return g_build == 0 || g_build >= kBuild4090; }

    // The two root UI controls that own every map icon. Slot 36 is the per frame
    // update, slot 174 creates an icon (35 and 170 through 2976). The vtables are also found by RTTI at
    // runtime when these are stale.
    constexpr uintptr_t kWorldMapVtable = 0x05C603D8;   // 4090; 0x05C5CD88 on 3999 and 4014; 0x05C19A20 on 3850; 0x05C19A30 on 3840; 0x05A8CCA0 on 3732
    constexpr uintptr_t kMiniMapVtable  = 0x05C640A8;   // 4090; 0x05C61FA8 on 3999 and 4014; 0x05C1F678 on 3850; 0x05C1F688 on 3840; 0x05A91AA0 on 3732

    constexpr const char* kWorldMapClass = ".?AVUIGamePlayControlRootWorldMap@uiCommonScript@pa@@";
    constexpr const char* kMiniMapClass  = ".?AVUIGamePlayControlRootMiniMap@uiCommonScript@pa@@";

    // On 3392 the base class gained a slot before 16, one at 42 and two at 158,
    // so 35 became 36 and 170 became 174. Each was matched by what it does: the
    // update copies its float out of xmm1 first, and the dispatcher calls the
    // slot before it and the slot before the update, as on 2976 ([173, 35]
    // where it was [169, 34]).
    constexpr int kSlotUpdate     = 36;   // void __fastcall(this, float) on the world map
    constexpr int kSlotCreateIcon = 174;  // the map icon dispatcher

    // And the slot next door, which takes one away.
    //
    // Found by following what the mod's own pins are made of. Slot 171 is
    // 3476 bytes at RVA 0x00D308F0 and it calls 0x00D2FED0, which takes the
    // root and a key, finds that key's bucket in the icon map at root+0x3B0,
    // and moves the bucket's contents out from under it. Its prologue homes
    // the same three arguments slot 170's does, in the same order:
    //
    //   mov dword ptr [rsp + 0x20], r9d   ; the fourth argument, a dword
    //   mov qword ptr [rsp + 0x18], r8    ; the key, read as sixteen bytes
    //   mov word ptr [rsp + 0x10], dx     ; the icon type, by value here
    //
    // So removing a pin is the same three values the mod already passes to
    // create one, and the mod knows every key it has ever used.
    //
    // On 2944 slot 171 is 0x00DB8AE0, 3476 bytes again with the same prologue,
    // but the bucket lookup is inlined into it: it reads its own table off the
    // root at +0x198 onwards, and root+0x3B0 is now a list the update walks.
    // On 2976 it is 0x00DB8A60, the same size and prologue.
    //
    // On 3392 it is slot 175, 0x00F56E80, 0xCD0 bytes, with the same sixteen
    // prologue bytes and the same Ghidra signature. Slot 171 is now the ret 0
    // stub, which is why rebase.py finds the remover by that prologue rather
    // than by its index.
    constexpr int kSlotRemoveIcon = 175;
    constexpr uintptr_t kRemoveIconBody = 0x0101B2A0;   // 4090; 0x0101AA60 on 4014; 0x0101A990 on 3999; 0x00FFE410 on 3850; 3840; 0x00F96880 on 3732

    // Who asked for a removal. Two functions call the same slot and only
    // one of them is the player pressing delete: the icon builder removes
    // an icon before it replaces one of the same key, and the remover next
    // door is the delete itself. Session a hundred and five caught both a
    // second apart, from +0x00D66C24 and +0x00D778EB.
    //
    // A record only; no code reads these. They are still the 2850 values. On
    // 2944 slot 171 has thirteen callers instead of two, and 0x00DD3540 is only
    // the likeliest remover by shape. A spy log of a real delete settles it.
    constexpr uintptr_t kIconRemoverLo = 0x00D77710;
    constexpr uintptr_t kIconRemoverHi = 0x00D77942;

    // The alert system root, which owns every on-screen message the game
    // shows: toasts, region changes, item pickups, level ups.
    //
    // Slot 144 is the one that matters (146 on 3392, below). It is 974 bytes at RVA 0x00F36100
    // (0x00FBE3B0 on 2944 and 0x00FBE330 on 2976, the same three strings) and
    // it names three strings outright, "Toast", "BountyHunter" and
    // "TimerGauge", comparing each against a string it pulls out of its fourth
    // argument. That argument is a list: a tag byte, a data pointer at +8, a
    // count at +0x10, and entries of 0x18 bytes, walked until one has 0x0F in
    // its first byte. So it is the entry point that turns "show an alert
    // called X" into an actual widget, and a call with "Toast" in that list is
    // a popup.
    //
    // What the list looks like filled in is what this build is for. The spy
    // forwards every call unchanged and writes down what went past, which is
    // exactly how slot 170 and the map pin were solved in sessions seven to
    // ten.
    //
    // 3392 grew the vtable to 172 slots and the function moved to slot 146,
    // 0x01162560, 984 bytes, still naming the same three strings. 144 is the
    // ret 0 stub.
    constexpr uintptr_t kAlertRootVtable = 0x05CB95F0;   // 4090; 0x05CB5B30 on 3999 and 4014; 0x05C73210 on 3850; 0x05C73220 on 3840; 0x05AE45E0 on 3732
    constexpr const char* kAlertRootClass = ".?AVUIGamePlayControlRootAlertSystem@uiCommonScript@pa@@";
    constexpr int kSlotAlertCall = 146;   // of 172

    // The game's own marker list, and the two functions that change it.
    //
    // I could not delete the mod's pins, and the reason is that they were
    // never markers. The mod builds a UI icon directly on the map root, which
    // draws correctly and belongs to nothing, so the game's own delete has
    // nothing to delete. His hand-placed markers go somewhere else first: a
    // submodule hanging off the player that keeps one growable list per icon
    // kind, and the map is drawn from that.
    //
    // The chain, from re-pinmarker-flow.md, traced through the Ack that
    // commits a marker the server confirmed:
    //   submodule = *(*(actor + 0x68) + 0x168)
    //   the list for a kind is at submodule + 0xC8 + kind * 16
    //   a record is 24 bytes: int64 id, float x, y, z, then two flag bytes
    // Which list holds them was wrong here for four builds. 0x15 is real, but
    // it is the icon key's kind and a fixed tag in a notification, not an
    // index into this submodule: the only code that ever creates a marker
    // reaches list 0 or list 1 and no other, and 0x15 fails the range checks
    // that same function applies to its own inputs. List 0 is a marker, list 1
    // is a traced marker, and list 0x15 was empty every session because
    // nothing writes to it.
    // The client copy's writer, and the one function in this whole feature
    // that was documented correctly from the first pass. The acknowledgement
    // calls it to put the server's answer into the client component, which is
    // the copy the map's own UI reads, so a marker the mod creates has to go
    // through here as well or the UI never learns it exists.
    //
    //   0x4260C0(this = client submodule, int32* outError, uint8 kind,
    //            struct { const void* records; int32 count; }*)
    //
    // Find or insert by id, so calling it twice with one id is an update.
    constexpr uintptr_t kPinUpsert = 0x005B18B0;   // 4090; 0x005B16B0 on 3999 and 4014; 0x0059ABC0 on 3850; 3840; 0x0056A070 on 3732. (submodule, &err, kind, &{records, count})
    constexpr uint8_t   kPinUpsertPrologue[12] = {
        0x44, 0x88, 0x44, 0x24, 0x18,   // mov [rsp+0x18], r8b   the kind
        0x48, 0x89, 0x54, 0x24, 0x10,   // mov [rsp+0x10], rdx   the error out
        0x53, 0x55,                     // push rbx, rbp
    };
    // And the client copy's eraser, which is what the acknowledgement calls
    // when the server agrees a marker is gone. Read off its own prologue:
    //
    //   0x426360(this = client submodule, int32* outError, const int64* id,
    //            uint8 kind)
    //
    // Not found leaves a sentinel and writes an error, and changes nothing.
    //
    // 3392 compiled it with a different prologue and register allocation and
    // nothing else: still the fifth direct call of the Ack's slot 2, with the
    // same arguments after the same actor gates and the same list walk in
    // 24-byte steps. These fifteen bytes are not unique in the image (149
    // hits), so they are only ever compared at this address.
    constexpr uintptr_t kPinRemove = 0x005B1B80;   // 4090; 0x005B1980 on 3999 and 4014; 0x0059AE90 on 3850; 3840; 0x0056A340 on 3732. (submodule, &err, &id, kind)
    constexpr uint8_t   kPinRemovePrologue2[15] = {
        0x48, 0x89, 0x5C, 0x24, 0x08,   // mov [rsp+0x08], rbx
        0x48, 0x89, 0x74, 0x24, 0x10,   // mov [rsp+0x10], rsi
        0x55, 0x57,                     // push rbp, rdi
        0x41, 0x54, 0x41,               // push r12, and the first byte of push r14
    };

    // Ids the mod gives its own markers. Far above anything the game hands
    // out, which is a small index into a bitmap, so the two can never be
    // confused and a request carrying one of these is the map asking the mod
    // to take a pin away.
    constexpr int64_t   kModIdBase = 0x40000000;
    constexpr uintptr_t kOff_Actor_Components = 0x68;
    constexpr uintptr_t kOff_Comp_PinSubmodule = 0x168;
    constexpr uintptr_t kOff_Pin_Lists         = 0xC8;
    // The icon key's kind for a marker. 0x16 on 3392, 0x15 through 2976. The
    // game draws its own icon for every marker the client copy takes, keyed
    // {id, this kind}, and the mod's icon is only replaced by it when the two
    // keys match. On 3392 the game's came through as 0x16 (the hand-placed
    // marker of 29 October, and all 18 of its icons for the mod's pins), so
    // while the mod still used 0x15 each pin was two icons: the mod's, in the
    // old style numbering, on top of the game's red diamond.
    constexpr int       kPinKind               = 0x16;
    constexpr int       kPinListKind           = 0;     // the list a marker lives in
    constexpr size_t    kPinRecord             = 24;

    // And the two calls that write it, which is what makes a marker real.
    //
    // Create takes the submodule, a dead second argument, the position, two
    // style bytes by pointer, and a byte choosing list 0 or list 1. It range
    // checks the style bytes, evicts the oldest record when the list is full,
    // assigns the id itself, appends the record and publishes the change. The
    // remove is the same shape with an id instead of a position. Both are
    // reached from the in-process wire and from nowhere else, which is why
    // neither has a caller a search of the image can find.
    //
    // The prologues below are checked against the running game before either
    // address is called. A patched exe fails the check and the mod goes back
    // to drawing pins it cannot delete.
    //
    // On 2944 all four of these functions were found again the way they were
    // first found: the TrocTr*PinMarker* classes by RTTI, each one's slot 2
    // deserializer, and the call it makes. The four deserializers and the
    // create, upsert and erase came out the same size to the byte as on 2850,
    // every prologue matched, and none of the offsets in this chain moved.
    // 2976 found them the same way: the create and the server remove moved by
    // 0x70, the upsert and the erase did not move, and the acknowledgements
    // still reach the submodule through +0x68 and +0x168.
    constexpr uintptr_t kPinCreate       = 0x02CDB120;   // 4090; 0x02CD8910 on 4014; 0x02CD8840 on 3999; 0x02CBB720 on 3850; 0x02CBB810 on 3840; 0x02B8BE50 on 3732
    constexpr uintptr_t kPinServerRemove = 0x02CDB5F0;   // 4090; 0x02CD8DE0 on 4014; 0x02CD8D10 on 3999; 0x02CBBBF0 on 3850; 0x02CBBCE0 on 3840; 0x02B8C320 on 3732
    constexpr uint8_t   kPinCreatePrologue[15] = {
        0x4C, 0x89, 0x4C, 0x24, 0x20,   // mov [rsp+0x20], r9
        0x4C, 0x89, 0x44, 0x24, 0x18,   // mov [rsp+0x18], r8
        0x48, 0x89, 0x54, 0x24, 0x10,   // mov [rsp+0x10], rdx
    };
    constexpr uint8_t   kPinRemovePrologue[10] = {
        0x44, 0x88, 0x44, 0x24, 0x18,   // mov [rsp+0x18], r8b
        0x48, 0x89, 0x54, 0x24, 0x10,   // mov [rsp+0x10], rdx
    };
    // Clear and the create keeps fifteen markers, set and it keeps five
    // hundred. Read only, and only so the log can say which cap applies. It is
    // the one cmp byte ptr [rip+...] inside the create.
    constexpr uintptr_t kPinOnlineFlag   = 0x0701AEF8;   // 4090; 0x07016E38 on 3999 and 4014; 0x07362958 on 3850; 0x073629D8 on 3840; 0x071BDD88 on 3732
    constexpr uintptr_t kOff_Pin_Owner   = 0x08;   // submodule + 8, the notify target

    // And the map's end of it: what the world map does when it is told a
    // marker exists.
    //
    // The map subscribes two small thunks to two events on the UI model,
    // 0xD79280 for an added marker and 0xD792C0 for a removed one, and each
    // forwards to a real handler. The add handler is this one. It is a
    // thousand bytes and the icon dispatcher is one call inside it, which is
    // exactly what the mod was skipping by calling the dispatcher itself: the
    // icon appeared and nothing else the map keeps about a marker existed.
    //
    // Its arguments come off the dispatcher's own direct-call path, and the
    // prologue agrees with every one of them:
    //
    //   rcx = the world map root      (mov rdi, rcx)
    //   rdx = the record's id, int64  (mov r15, rdx)
    //   r8  = the position, twelve bytes (mov r14, r8)
    //   r9b = the record's byte at +0x14 (movzx esi, r9b)
    //   arg5 = the byte at +0x15, arg6 = the byte at +0x16
    //
    // Unconfirmed on 2944. 0x00DC4420 has this prologue and calls slot 170 once
    // without removing first, but it takes the id as a word and the fourth
    // argument whole, which is not what 2850 did. Nothing calls this address,
    // and it no longer gates the marker calls: the prologue is shared by
    // hundreds of functions, so it never proved much.
    constexpr uintptr_t kMarkerAdded = 0x00DC4430;
    constexpr uint8_t   kMarkerAddedPrologue[16] = {
        0x48, 0x89, 0x5C, 0x24, 0x18,   // mov [rsp+0x18], rbx
        0x55, 0x56, 0x57,               // push rbp, rsi, rdi
        0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57,  // push r12..r15
    };

    // Size the factory allocates for a root control (0xC48 on 2760); a sanity
    // bound. 2944's factory at 0x00EC5AB0 asks for 0xC58, and so does 2976's.
    // 3392's asks for 0xD98 (mov ecx, 0xd98 at 0x0107FCFC), and so does 3424's.
    // 3446's asks for 0xDA0. Only the diff probe in tick.cpp reads this many.
    // What the root control's factory allocates: 0xDA8 on 4090, 0xDA0 from 3446
    // to 4014. Both map roots. The diff probe's buffer is the larger.
    constexpr size_t kRootControlSize = 0xDA8;
    constexpr size_t kRootControlSize4014 = 0xDA0;
    inline size_t RootControlSize() { return Layout4090() ? kRootControlSize : kRootControlSize4014; }

    // The third person camera mode: sixteen slots, slot 2 is Update(this, dt).
    // Slot 2's function is checked by its first bytes, not its address: the
    // update starts by reading the fade weight at this+0x338 and that read is
    // unique in the image. 3392 moved the weight to +0x358; the vtable is
    // still sixteen slots and the update still 290 bytes.
    constexpr uintptr_t kCameraTPSVtable   = 0x05CF42F8;   // 4090; 0x05CF07C8 on 3999 and 4014; 0x05CB3210 on 3850; 0x05CB3248 on 3840; 0x05B23C48 on 3732
    constexpr const char* kCameraTPSClass  = ".?AVPlayerCameraTPSMode@gameClientScript@pa@@";
    // 3840 put a new virtual in at slot 2 (456 bytes, reads +0x18C and the
    // frame global first) and the update went to slot 3 with the same 290
    // bytes. Through 3732 it is slot 2. camera.cpp looks through the first
    // kSlotCameraScan slots for the one that starts with the prologue below
    // and falls back to kSlotCameraUpdate, or kSlotCameraUpdate3732 on an
    // older build, when another mod's hook is in the slot.
    constexpr int       kSlotCameraUpdate  = 3;
    constexpr int       kSlotCameraUpdate3732 = 2;
    constexpr int       kSlotCameraScan    = 8;
    constexpr uintptr_t kCameraTPSUpdate   = 0x014907C0;   // 4090; 0x0148E210 on 4014; 0x0148E140 on 3999; 0x01468160 on 3850; 0x01468270 on 3840; 0x013E19C0 on 3732
    constexpr uint8_t   kCameraUpdatePrologue[22] = {
        0x48, 0x8B, 0xC4,                         // mov rax, rsp
        0x48, 0x89, 0x58, 0x08,                   // mov [rax+8], rbx
        0x57,                                     // push rdi
        0x48, 0x81, 0xEC, 0xD0, 0x00, 0x00, 0x00, // sub rsp, 0xD0
        0xC5, 0xFA, 0x10, 0x81, 0x58, 0x03, 0x00, // vmovss xmm0, [rcx+0x358]
    };
    // Where that read's displacement starts in the bytes above. The check skips
    // it: 2944 moved the field from +0x338 to +0x340 and changed nothing else,
    // and 3392 moved it again to +0x358.
    constexpr size_t    kCameraUpdateFieldAt = 19;
    // These three are read at the same offsets by paired functions in 2976
    // and 3392, but not through a register shown to be the camera, so they
    // are carried over rather than proved. The object grew 0xC bytes somewhere
    // between +0x88 and +0xC0 on 3392, above all three.
    constexpr uintptr_t kOff_Cam_Pivot     = 0x30;   // float3, then packed cell indices
    constexpr uintptr_t kOff_Cam_Quat      = 0x40;   // x, y, z, w
    constexpr uintptr_t kOff_Cam_Distance  = 0x50;

    // The gimmick component on world objects, and the byte the detect mode
    // event handler sets on it (slot 124 stores it at +0x45B, slot 7 reads it).
    // 2944 moved it to +0x463: slot 124, 0x008FD920, now writes
    // mov byte ptr [rbp+0x463], r15b with rbp the component. On 2976 slot 124
    // is 0x008FD980 and writes the same byte, and slot 7 still reads it.
    // 3392 put a slot in at 18 and sixteen bytes into the component before
    // +0x428: the writer is slot 125, 0x009E7640, mov byte ptr [rbp+0x473],
    // r15b, and slot 7, 0x009EF130, compares +0x473.
    // pa::LevelGimmickSceneObjectInfoManager is a singleton, and it keeps its
// own pointer in a module global. Slots 2 and 3 of its vtable are the setter
// and the clear, and both write the same address:
//
//   RVA 0x0154FAC0  mov qword ptr [rip + 0x56E2DF9], rcx ; ret
//   RVA 0x0154FAD0  mov qword ptr [rip + 0x56E2DE5], 0   ; ret
//
// Both resolve to RVA 0x06C328C0. On 2944 the slots are 0x015E28E0 and
// 0x015E28F0 and both write 0x06D6E428; on 2976 they are 0x015E2860 and
// 0x015E2870 and write 0x06D6E438. The lookup at RVA 0x00433370 then says how
// the records are reached:
//
//   mov edi, dword ptr [rcx]           the key, a plain index
//   mov rbx, qword ptr [rip+0x67FF535] the manager, the same global
//   cmp edi, dword ptr [rbx + 8]       against the count
//   lea rsi, [rdi*8]
//   mov rax, qword ptr [rbx + 0x58]    an array of record pointers
//   mov rax, qword ptr [rsi + rax]     array[key]
//
// Session sixty-two read 171 at manager+0x08 and a pointer at +0x58, which
// matches. This beats the heap sweep: one read of a fixed global instead of
// gigabytes of scanning.
// On 3392 the store in slot 2 goes to 0x071B2BE8, on 3424 to 0x071B4A50,
// on 3446 to 0x071B7A40, on 3460 to 0x071BBCD8, on 3462 to 0x071BCC88,
// on 3527 and 3549 to 0x071C3F10, on 3576 to 0x071C6130, on 3663 to
// 0x0724AD78. Since 3663 the plugin reads that store itself at startup
// (game/locate.cpp) and uses this value only when RTTI cannot name the class.
constexpr uintptr_t kLgsoManagerGlobal = 0x070AFC88;   // 4090; 0x070ABBC8 on 3999 and 4014; 0x073F63B0 on 3850; 0x073F6430 on 3840; 0x07250EF8 on 3732

// The special mode table's manager, SpecialModeStaticInfo. Its setter is
// RVA 0x0184C820, mov qword ptr [rip + 0x05521BC1], rcx ; ret, which writes
// here. Its loader, 0x0184C980, stores the header's row count at +0x08 and
// sizes the array at +0x58 to it, and the name hash it fills keeps each
// mode's row position, not its key, at node +0x08. That row is what the
// player's special mode component holds at +0x30 and what 0x004A2890 bounds
// against +0x08. Read once so the flash's mode check can refuse to run on a
// table that is not the one aim.cpp's row list was taken from.
//
// On 3392 the setter is 0x019870F0 and stores to 0x071B2BF0, eight bytes past
// the level gimmick manager. The table grew from 26 rows to 33, read out of
// package 0008 of both builds, and the bound at 0x00554A30 now takes the row
// by value in edx and still compares it against +0x08. On 3460 it sits 0x40
// below the level gimmick manager instead of eight bytes above it, and on
// 3462 too. On 3663 the setter is 0x019F3D30 and the global 0x0724AD30, the
// row count moved to +0x28 with the container change described at
// kOff_Lgso_Count, and the plugin finds the global through the setter at
// startup the same way as the level gimmick one.
constexpr uintptr_t kSpecialModeManagerGlobal = 0x070AFCA0;   // 4090; 0x070ABBE0 on 3999 and 4014; 0x073F63D0 on 3850; 0x073F6450 on 3840; 0x07250F10 on 3732
constexpr uint32_t kSpecialModeRows = 33;

// Globals that hold the ClientActorManager. The startup scan for them reads the
// whole image a pointer at a time, and while a world is loading that took 42 to
// 72 seconds on 22 September and four and a half minutes in hawkeye69's 1.1.24
// log, so the ready buzz came a minute or more after the world. Every 2944 and
// 2949 log found it at one of two, 0x06D69A38 and 0x06DDA900. The recorded ones
// are checked first, against the manager's vtable, and the scan only runs if
// none holds one.
//
// Nothing in the image writes the manager to a global with a plain move: its
// constructor's result goes to +0x10F8 of the object that owns it, and
// 0x00923600 reads it back as [[0x06D69190]+0x20]+0x10F8. So these cannot be
// read out of a new exe. A patched game costs the minute's wait and one scan,
// and the log line "manager ... via global +0x..." is the value to put here.
//
// 2976's is from Seth's 23 September playtest: three globals held the manager
// and the pick was +0x6DDA940, 0x40 past 2949's second value. On 2976
// 0x06D69A38, the other 2949 value, is JobInfoManager's singleton.
//
// 3392's is from Seth's 29 October playtest: three loads in two launches all
// found the manager via global +0x71AD468.
//
// 3424's came out of the exe. Nothing writes the global with a plain move,
// but four pieces of code in 3392 take its address (lea rcx at 0x003A6228,
// 0x00A2C553, 0x04BEEA73 and a static initializer at 0x053BC547), and the same
// code in 3424, matched with its displacements masked, points at 0x071AF2F8
// every time. The same match finds rebase.py's answers for the level gimmick
// global and the pin online flag. Seth's 30 October playtest found the manager
// there with no search.
//
// 3446's is the same match run from 3424: five references (0x003A6328,
// 0x00A2CD83, 0x00A2CD8F, 0x04BF0433, 0x053BE137) point at 0x071B22E8, the
// +0x2FF0 that the level gimmick, special mode and pin online globals moved
// by. Seth's 30 October playtest found the manager there with no scan.
//
// 3460's is the same match run from 3446: four references (0x003A6368,
// 0x00A2CE43, 0x00A2CE4F, 0x04BF1D33) point at 0x071B6548, +0x4260, the same
// shift as kPhysicsFrameOff. Seth's 31 October sessions found the manager
// there with no scan.
//
// 3462's is the same match run from 3460: five references (0x003A67E8,
// 0x00A2D993, 0x00A2D99F, 0x04BF5863, 0x053C4087) point at 0x071B74F8,
// +0xFB0, the shift of the level gimmick and special mode globals. Seth's
// session of 1 November found the manager there with no scan, its pools
// holding 31 entities once the world loaded.
//
// 3479 kept 3462's. 3527's is the same match run from 3479: four references
// (0x003A67E8, 0x00A2D963, 0x04BF5D73, 0x053C45F7) point at 0x071BE798,
// +0x72A0. 3549 kept it, with every reference at the same address.
// 3576's is the same match run from 3527: five references (0x003A70C8,
// 0x00A2E933, 0x00A2E93F, 0x04BFC7B3, 0x053CC248) point at 0x071C09A8,
// +0x2210. Not yet seen in play.
// 3663's is the same match run from 3576: five references point at
// 0x07245CA0, +0x852F8. Seth's 15 November sessions found the manager
// there with no scan.
// 3732's is 0x0724BE30. With no 3663 exe to match from, the match ran from
// 3576, and every one of the seven rip-relative references to 3576's
// 0x071C09A8 has its twin on 3732 pointing at 0x0724BE30: the static
// initializer that builds the manager (0x0544F827, 0x0544F838, 0x0544F851),
// its atexit thunk (0x04C7D393), and the two callers at 0x003AAB28 and
// 0x00A5F793. It is +0x6190 from 3663's, next to the +0x6180 the level
// gimmick global moved. Not yet seen in play.
// 3840's is 0x073F1830, matched from 3732's 0x0724BE30 by the same seven
// references: the static initializer (0x055D99C7, 0x055D99D8, 0x055D99F1),
// its atexit thunk (0x04DEC183) and the callers at 0x003B6148, 0x00A9F3D3 and
// 0x00A9F3DF all point there. The 23 static initializers of this shape come in
// the same order in both builds and this one is the first in each. The shift
// from 3732 is +0x1A5A00, where the level gimmick global moved +0x1A5538.
// Not yet seen in play.
// 3850 moved it -0x80 to 0x073F17B0, the same shift the level gimmick global
// took. globmatch.py from 3840 to 3850 lands every one of the references above
// that it can match on 0x073F17B0 (0x003B6148, 0x00A9F3D3, 0x00A9F3DF, the
// initializer at 0x055D98C7, 0x055D98D8 and 0x055D98F1, the thunk at 0x04DEC093).
// 3840 stays in the list so that build still finds it. Not yet seen in play.
// 3999's is 0x070A6FD0, from the one reference that could be carried over: the
// call site at 0x003B6148 on 3850 sits in a function funcdiff matched as moved,
// and the same instruction in it reads 0x070A6FD0 (globs.py in
// patch-dlc\work\glint-spotter\3999). One reference only, so it is a guess
// until a log says "manager ... via global +0x70A6FD0"; the recorded globals
// are checked against the manager's vtable before they are believed.
// 4090's is 0x070AB090, three of three references carried over by globs.py
// (patch-dlc\work\glint-spotter\4090); 0x070A6FD0 stays for 3999 and 4014.
constexpr uintptr_t kActorManagerGlobals[] = {0x070AB090, 0x070A6FD0, 0x073F17B0, 0x073F1830};
// 3663 changed the container every static table sits in, this one and the
// special mode table alike. +0x08 now holds the table's name, the row count
// is the u32 at +0x28, and the rows are 0x18-byte entries in an array whose
// pointer is at +0x20, each with its record pointer at entry +0x08. The
// resolver at 0x0057B490 reads it that way:
//
//   mov r8d, dword ptr [rcx]           the key
//   mov rcx, qword ptr [rip + ...]     this manager
//   cmp r8d, dword ptr [rcx + 0x28]    the row count
//   mov rax, qword ptr [rcx + 0x20]    the entries
//   lea rdx, [r8 + r8*2]
//   cmp qword ptr [rax + rdx*8 + 8], 0 the record, zero until the row is built
//
// A zero record means the game has not built that row yet, not that it is
// gone, so the read skips it and the count of rows it took goes in the log.
// Master Looter, Stamina Master and Flight Freedom read the same layout.
//
// 3840 changed the container again. The lookup is now a function (0x005B1FF0
// for the level gimmick table, 0x005B2530 for the special mode table, the
// same code instantiated twice) that reads the row count from +0x20 and the
// entries from +0x18, steps 0x30 bytes a row with lea r, [r+r*2]; shl r, 4,
// and returns the record pointer at row +0x20. Row +0x28 is set to the tick
// count plus 30000 each time a row is looked up. A row whose record is zero
// is loaded through 0x005B37F0 on first use, so the "not built yet" rule
// still holds. Whether a record is released again when that time runs out
// is not shown anywhere in those functions.
constexpr uintptr_t kOff_Lgso_Count    = 0x20;
constexpr uintptr_t kOff_Lgso_Rows     = 0x18;
constexpr uintptr_t kOff_Table_RowStride = 0x30;
constexpr uintptr_t kOff_Table_RowRecord = 0x20;
constexpr uintptr_t kOff3732_Lgso_Count    = 0x28;
constexpr uintptr_t kOff3732_Lgso_Rows     = 0x20;
constexpr uintptr_t kOff3732_Table_RowStride = 0x18;
constexpr uintptr_t kOff3732_Table_RowRecord = 0x08;

struct TableLayout { uintptr_t count, rows, stride, record; };
// The layout of a static table's container for the running build.
inline TableLayout Table()
{
    if (NewLayout()) return {kOff_Lgso_Count, kOff_Lgso_Rows, kOff_Table_RowStride, kOff_Table_RowRecord};
    return {kOff3732_Lgso_Count, kOff3732_Lgso_Rows, kOff3732_Table_RowStride, kOff3732_Table_RowRecord};
}

// A record's lists hold the placements. Session sixty-four's raw dump of
// record 0's list at +0x20 gives the layout outright:
//
//   +0x64  quaternion  (0.0000, 0.7292, 0.0000, 0.6843)   a unit rotation
//   +0x74  position    (-11896.2109, 713.9378, -2027.1711)
//   +0x80  scale       (1.0, 1.0, 1.0)
//
// and the next element repeats it at +0x12C, +0x13C, +0x148, so the stride is
// 0xC8. That is the same forty-byte Transform the .palevel files carry,
// quaternion then position then scale, sitting at +0x64 of a 200-byte record.
//
// The positions are real and far: (-11896, 714, -2027) and (-4442, 410,
// -3879) with the player near (-9711, 569, -4260), and they sit beside the
// gimmick map icons the game creates for itself out there.
//
// 2944 put sixteen bytes in front of the Transform. Seth's first session on
// it read record 0's first element as position (0, 0.729, 0), scale 0.68,
// which is that same quaternion, and the table came out as 1385 placements
// where 2850 had 17728, so no press and no flash found anything. The game's
// own walkers now step by 0xD8 (0x004985D0: add r14, 0xd8) and read the
// position at +0x84, +0x88, +0x8C, which puts the Transform at +0x74.
// 2976 did not change it: the walker at 0x00498976 still steps by 0xD8.
//
// 3392 took the same sixteen bytes out again. The functions that read the
// manager and step its elements all multiply by 0xD0 (0x0053F540,
// 0x00B8D300, 0x01802BC0, 0x02D8B730), and the walker at 0x02D8B730 reads
// the position at +0x74, +0x78, +0x7C, so the Transform is back at +0x64.
// The list header that walker reads moved from +0x20 to +0x58 of its record,
// still inside the 0x100 bytes ReadInto searches for the first list.
//
// 3663 took another sixteen bytes off the front. The readers step by 0xC0
// as lea r, [r+r*2]; shl r, 6, and the walker at 0x02DFF840 reads the
// position at +0x64, +0x68, +0x6C, so the Transform is at +0x54.
constexpr uintptr_t kOff_LgsoData_Stride   = 0xC0;
constexpr uintptr_t kOff_LgsoData_Transform = 0x54;
constexpr uintptr_t kOff_Transform_Pos      = 0x10;   // after the quaternion

constexpr uintptr_t kGimmickVtable         = 0x05BA3A38;   // 4090; 0x05BA0970 on 3999 and 4014; 0x05B57180 on 3850; 0x05B57190 on 3840; 0x059C8840 on 3732
    constexpr const char* kGimmickClass        = ".?AVClientGimmickActorComponent@pa@@";
    constexpr uintptr_t kOff_Comps_Gimmick     = 0x30;
    // 3840 grew the gimmick component by 0x28 above +0x430 and by smaller
    // steps between +0x270 and +0x430, see kOff_Gimmick_Sub. The glint byte
    // moved from +0x47B to +0x4A3.
    // 3999 moved it to +0x4E3: slot 130 writes it from r15b and slot 7 compares
    // it with 0, where 3850's slots were 126 and 7 (rebase.py finds both).
    constexpr uintptr_t kOff_Gimmick_DetectTgt = 0x4E3;
    constexpr uintptr_t kOff3850_Gimmick_DetectTgt = 0x4A3;
    constexpr uintptr_t kOff3732_Gimmick_DetectTgt = 0x47B;
    inline uintptr_t GimmickDetectTgt()
    {
        return Layout3999() ? kOff_Gimmick_DetectTgt : NewLayout() ? kOff3850_Gimmick_DetectTgt : kOff3732_Gimmick_DetectTgt;
    }

    // The reveal itself. ClientDetectActorComponent (block slot +0x50, on
    // characters and on anything else the flash can reveal) keeps a byte at
    // +0x1DA that a single toggle (0x8FBF30 on 2850) sets when it spawns the
    // DetectEffect on the actor's effect component and clears when it
    // removes it. Gimmicks without a detect component keep their reveal as
    // a list of active custom render values on the sub-object at gimmick
    // +0x438: count at +0x1B8, pushed and popped by the DetectLighting
    // handler. Static findings on 2850, checked by a second pass; live
    // confirmation is the next session's job.
    //
    // On 2944 the sub-object pointer moved to +0x440 (gimmick slot 123,
    // 0x008ED4A0, and the DetectLighting body at 0x09B3D7E0 both read it
    // there); its count at +0x1B8 did not move, and neither did the detect
    // component's +0x1DA (the toggle is 0x00976630, 796 bytes as before).
    // The gimmick's base constructor at 0x0E6412A0 leaves +0x3D0..+0x3D7
    // unwritten, the only hole in that range and the size of the shift, so
    // every gimmick field from +0x3D0 up moved by 8 and nothing below it did.
    // 2976 kept all of it: slot 123 (0x008ED500) reads +0x440, and the toggle
    // (0x00976690, 796 bytes) still writes +0x1DA.
    //
    // 3392 moved the pointer to +0x450: slot 124, 0x009D63B0, is
    // mov rax, [rcx+0x450]; mov byte ptr [rax+0x173], 1; ret, where 2976's
    // slot 123 set +0x16B. The sub-object itself grew eight bytes before
    // +0x16B, and every load of it followed by a use of +0x1B0..+0x1C8 moved
    // by eight, so the count goes from +0x1B8 to +0x1C0. That one is the
    // shift applied, not a read seen in code: no load of the sub-object in
    // either build was found followed by +0x1B8 itself. It only feeds the
    // lit count the log prints. The toggle, 0x00A76B70, still writes +0x1DA.
    //
    // 3663 grew the gimmick component by eight bytes between +0x400 and
    // +0x430. Pairing every slot's field reads with 3576's, everything at
    // +0x400 and below kept its offset and everything from +0x430 up moved by
    // eight, so the sub-object pointer is at +0x458 and the glint byte at
    // +0x47B. rebase.py finds both from the code. +0x270 and +0x3F2 did not move.
    //
    // 3732 took eight bytes out of the detect component above +0x110. The
    // toggle, the function that installs the DetectEffect delegate (vtable
    // 0x059CDEA0, taken at 0x00AAF33F), compares and stores +0x1D2 (0x00AAF228, 0x00AAF285) where
    // 3576's compared and stored +0x1DA (0x00A793E9, 0x00A79446). The code
    // that makes the FindDetectTargetTask stores it at +0x1C8 (0x0966247D),
    // +0x1D0 on 3576 (0x097D1726), and clears +0x1D0 and +0x1D4 where 3576
    // cleared +0x1D8 and +0x1DC.
    constexpr const char* kDetectClass          = ".?AVClientDetectActorComponent@pa@@";
    constexpr uintptr_t kOff_Comps_Detect       = 0x50;
    constexpr uintptr_t kOff_Detect_Lit         = 0x1D2;
    // 3840: slot 125 of the gimmick component sets +0x173 on the sub-object it
    // reads at +0x480, and slot 126 writes +0x4A3 from r15b where 3732's slot
    // 124 and 125 used +0x458 and +0x47B. Everything from +0x430 up moved by
    // 0x28, +0x2D4 to +0x40C by 0x10 and +0x270 to +0x28E by 8, from pairing
    // 92 of the 128 slot functions of the two builds instruction by
    // instruction. The sub-object's own +0x1C0 count has no anchor.
    // 3999: slot 129 sets +0x173 on the sub-object it reads at +0x4C0.
    constexpr uintptr_t kOff_Gimmick_Sub        = 0x4C0;
    constexpr uintptr_t kOff3850_Gimmick_Sub    = 0x480;
    constexpr uintptr_t kOff3732_Gimmick_Sub    = 0x458;
    inline uintptr_t GimmickSub()
    {
        return Layout3999() ? kOff_Gimmick_Sub : NewLayout() ? kOff3850_Gimmick_Sub : kOff3732_Gimmick_Sub;
    }
    constexpr uintptr_t kOff_GimmickSub_Active  = 0x1C0;

    // What makes a gimmick a thing the player can pick up, from Master
    // Looter, which has read these since build 2474: item data hangs at
    // +0xC0, gather data at +0xE0, and either one means the node yields
    // something. The node's own name is an engine string at +0x68 and the
    // locked byte at +0x3E2. These are what the blinding flash reveals.
    constexpr uintptr_t kOff_Gimmick_ItemData   = 0xC0;
    constexpr uintptr_t kOff_Gimmick_GatherData = 0xE0;
    constexpr uintptr_t kOff_Gimmick_NodeName   = 0x68;
    // Locked moved with the rest past +0x3D0, by that constructor's hole
    // rather than by an instruction that reads it: no code found reads this
    // byte directly. It only decides whether the log says "locked".
    // On 3392 its neighbours at +0x3E8, +0x3F0 and +0x3F4 moved by eight in
    // slot 11, so it is taken to be +0x3F2. Unproved, and still log only.
    // 3840: slot 11 reads +0x400, +0x408, +0x40C and +0x412 where 3732's read
    // +0x3F0, +0x3F8, +0x3FC and +0x402, so it is taken to be +0x402. Unproved.
    // 3999: slot 11 reads +0x448, +0x450, +0x454 and +0x45A where 3850's read
    // +0x400, +0x408, +0x40C and +0x412, so it is taken to be +0x44A. Unproved.
    constexpr uintptr_t kOff_Gimmick_Locked     = 0x44A;
    constexpr uintptr_t kOff3850_Gimmick_Locked = 0x402;
    constexpr uintptr_t kOff3732_Gimmick_Locked = 0x3F2;
    inline uintptr_t GimmickLocked()
    {
        return Layout3999() ? kOff_Gimmick_Locked : NewLayout() ? kOff3850_Gimmick_Locked : kOff3732_Gimmick_Locked;
    }

    // Knowledge. The reveal effect the flash plays is named for it
    // (fx_detectmode_knowledge_gimmick), and the audit traced
    // ClientKnowledgeActorComponent to block slot +0x150 (slot index 0x2A).
    // Session 36: the gimmick under the crosshair had no item or gather
    // data, which is what an object that yields something only after a
    // puzzle looks like, so knowledge is the better test.
    constexpr uintptr_t kOff_Comps_Knowledge    = 0x150;

    // The node's prefab path, which is what Master Looter identifies a node
    // by and what its log was still printing correctly on 2850 while this
    // mod saw nothing: "/object/cd_gimmick/00_common/item/gimmick_item_
    // trade_salt_02.prefab". Two routes to the same string; the first is the
    // one every node answered on in Master Looter's 6 September probe.
    constexpr uintptr_t kOff_Gimmick_Prefab     = 0x18;
    constexpr uintptr_t kOff_Prefab_Path        = 0x38;
    constexpr uintptr_t kOff_Gimmick_PrefabAlt  = 0x58;
    constexpr uintptr_t kOff_PrefabAlt_Path     = 0x18;

    // The game's ray cast wrapper (start, direction, distance in; hit distance
    // and normal out) and what it uses. Found at runtime by byte pattern, with
    // the facade and the frame offset decoded from its own RIP-relative
    // operands; these are the fallback and the record.
    constexpr uintptr_t kRayCastWrapper   = 0x03F05E90;   // 4090; 0x03F035E0 on 4014; 0x03F03510 on 3999; 0x03ED57F0 on 3850; 0x03ED58E0 on 3840; 0x03D75670 on 3732
    constexpr uintptr_t kPhysicsFacade    = 0x06EBC180;   // 4090; 0x06EB8180 on 3999 and 4014; 0x070BE188 on 3850; 3840; 0x06F1A290 on 3732
    constexpr uintptr_t kPhysicsFrameOff  = 0x07096030;   // 4090; 0x07091F70 on 3999 and 4014; 0x073DCA70 on 3850; 0x073DCAF0 on 3840; 0x07237470 on 3732
    constexpr int       kSlotCastRay      = 61;   // still 61 on 3392: the wrapper calls [rax+0x1E8]

    // The vtables of the classes 3999 has no RTTI for, found by what is in
    // them: each 3850 vtable's slot functions taken through the function
    // matcher, the vtable starts read from the lea instructions that store a
    // vtable pointer, and the slot count and constructor checked against the
    // 3850 class (patch-dlc\catalog\3999\glint-spotter.md has the method and
    // what each rests on). game/rtti.cpp answers with these names when a vtable
    // has no locator, and game/typescan.cpp lists them beside the locators it
    // finds. Used only on 3999 and later.
    struct NoRttiVtable { uintptr_t rva; const char* name; };
    // 3999 and 4014: the vtables did not move between them.
    constexpr NoRttiVtable kNoRttiVtables[] = {
        {0x05BA0970, ".?AVClientGimmickActorComponent@pa@@"},
        {0x05B9F1F8, ".?AVClientActorManager@pa@@"},
        {0x05B719B8, ".?AVClientActor@pa@@"},
        {0x05BA4DC8, ".?AVClientDetectActorComponent@pa@@"},
        {0x05BA6AF0, ".?AVClientKnowledgeActorComponent@pa@@"},
        {0x05BA74F0, ".?AVClientMinimapActorComponent@pa@@"},
        {0x05B78B20, ".?AVClientSpecialModeActorComponent@pa@@"},
        {0x05BA7A08, ".?AVClientTransformSyncActorComponent@pa@@"},
        {0x05B9ED20, ".?AVClientUserActor@pa@@"},
        {0x05B791A0, ".?AVClientStatusActorComponent@pa@@"},
        {0x05BAD668, ".?AVClientUserLoginActorComponent@pa@@"},
        {0x05B9E7E0, ".?AVClientCharacterControlActorComponent@pa@@"},
        {0x05B70FC8, ".?AVClientChildOnlyInGameActor@pa@@"},
        {0x05E79E30, ".?AVFieldGimmickSaveData@pa@@"},
        {0x05E78970, ".?AVFieldSaveData@pa@@"},
        {0x05DAE9B8, ".?AVLevelGimmickSceneObjectInfoManager@pa@@"},
        {0x05DC0FA0, ".?AVSpecialModeInfoManager@pa@@"},
        {0x060DEFF8, ".?AVServerActorManager@pa@@"},
        {0x060D8E70, ".?AVServerChildOnlyInGameActor@pa@@"},
        {0x060D8290, ".?AVServerContentsMiscActorComponent@pa@@"},
        {0x060DECC8, ".?AVServerUserActor@pa@@"},
        {0x060DDAF8, ".?AVTrocTrCreateOrChangePinMarkerReq@pa@@"},
        {0x060DDB70, ".?AVTrocTrRemovePinMarkerReq@pa@@"},
        {0x05BECF28, ".?AVTrocTrCreateOrChangePinMarkerAck@pa@@"},
        {0x05BECF40, ".?AVTrocTrRemovePinMarkerAck@pa@@"},
        {0x060EA498, ".?AVTrocTrProcessPickUpItemOnceTimer@pa@@"},
    };

    // 4090: the same classes at their new places. vtfind2.py carries each old
    // vtable's slot functions through the function matcher and counts the
    // slots that land in one candidate; vtctor2.py reads the order of the lea
    // loads in the translated constructors. Where the two disagreed, what the
    // class does decided: slot 2 of each pin message calls the function with
    // the recorded prologue, the two managers' slot 2 store a global, the
    // gimmick, the contents misc component and the pick up message keep
    // behaviour rebase.py checks (patch-dlc\catalog\4090\glint-spotter.md).
    constexpr NoRttiVtable kNoRttiVtables4090[] = {
        {0x05BA3A38, ".?AVClientGimmickActorComponent@pa@@"},
        {0x05BA22C0, ".?AVClientActorManager@pa@@"},
        {0x05B74A40, ".?AVClientActor@pa@@"},
        {0x05BA7E80, ".?AVClientDetectActorComponent@pa@@"},
        {0x05BA9BA0, ".?AVClientKnowledgeActorComponent@pa@@"},
        {0x05BAA5A0, ".?AVClientMinimapActorComponent@pa@@"},
        {0x05B7BBC0, ".?AVClientSpecialModeActorComponent@pa@@"},
        {0x05BAAAB8, ".?AVClientTransformSyncActorComponent@pa@@"},
        {0x05BA1DE8, ".?AVClientUserActor@pa@@"},
        {0x05B7C248, ".?AVClientStatusActorComponent@pa@@"},
        {0x05BB0710, ".?AVClientUserLoginActorComponent@pa@@"},
        {0x05BA18A8, ".?AVClientCharacterControlActorComponent@pa@@"},
        {0x05B74048, ".?AVClientChildOnlyInGameActor@pa@@"},
        {0x05E7DAB8, ".?AVFieldGimmickSaveData@pa@@"},
        {0x05E7BB98, ".?AVFieldSaveData@pa@@"},
        {0x05DB26B0, ".?AVLevelGimmickSceneObjectInfoManager@pa@@"},
        {0x05DC4C10, ".?AVSpecialModeInfoManager@pa@@"},
        {0x060E2B08, ".?AVServerActorManager@pa@@"},
        {0x060DC5E0, ".?AVServerChildOnlyInGameActor@pa@@"},
        {0x060DBEF8, ".?AVServerContentsMiscActorComponent@pa@@"},
        {0x060E2930, ".?AVServerUserActor@pa@@"},
        {0x060E1958, ".?AVTrocTrCreateOrChangePinMarkerReq@pa@@"},
        {0x060E1910, ".?AVTrocTrRemovePinMarkerReq@pa@@"},
        {0x05BEFFA8, ".?AVTrocTrCreateOrChangePinMarkerAck@pa@@"},
        {0x05BEFFC0, ".?AVTrocTrRemovePinMarkerAck@pa@@"},
        {0x060EDC88, ".?AVTrocTrProcessPickUpItemOnceTimer@pa@@"},
    };

    // The table for the running build. Empty before 3999, which has locators.
    inline const NoRttiVtable* NoRttiTable(size_t& count)
    {
        if (Layout4090())
        {
            count = sizeof(kNoRttiVtables4090) / sizeof(kNoRttiVtables4090[0]);
            return kNoRttiVtables4090;
        }
        if (Layout3999())
        {
            count = sizeof(kNoRttiVtables) / sizeof(kNoRttiVtables[0]);
            return kNoRttiVtables;
        }
        count = 0;
        return kNoRttiVtables;
    }
}
