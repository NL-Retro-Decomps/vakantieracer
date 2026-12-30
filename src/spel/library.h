// Functions of Microsoft's library that tools/inventory.py could not name, for the comparison.

// LIBRARY: SPEL 0x004c8b9f
// _atoi

// The table of start-up functions, from __cinit (0x004c964c). The comparison needs its borders to
// pair the functions that set up the globals of each source file.
// GLOBAL: SPEL 0x004f0000
// ___xc_a

// GLOBAL: SPEL 0x004f06f8
// ___xc_z

// What the start-up functions of <iostream> call.
// LIBRARY: SPEL 0x004ba74f
// ??1Init@ios_base@std@@QAE@XZ

// LIBRARY: SPEL 0x004bac7f
// ??1_Winit@std@@QAE@XZ

// std::string. Template code of <string>, compiled into the objects of the game.
// LIBRARY: SPEL 0x00405bf0
// ?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z

// LIBRARY: SPEL 0x00405d20
// ?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z

// std::operator+(const std::string&, const char*)
// LIBRARY: SPEL 0x0045c6f0
// ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@PBD@Z

// std::operator+(const std::string&, const std::string&)
// LIBRARY: SPEL 0x0045f000
// ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@0@Z

// LIBRARY: SPEL 0x00405b80
// ?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z

// std::string::assign(const char*, size_type)
// LIBRARY: SPEL 0x00415b20
// ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z

// std::string::assign(const std::string&, size_type, size_type)
// LIBRARY: SPEL 0x00405980
// ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z

// std::string::string(const allocator&)
// LIBRARY: SPEL 0x004b3470
// ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV?$allocator@D@1@@Z

// GLOBAL: SPEL 0x004e02e0
// std::basic_string<char,std::char_traits<char>,std::allocator<char> >::npos

// LIBRARY: SPEL 0x00405e30
// ?_Split@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ

// LIBRARY: SPEL 0x00405bd0
// ?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z

// The empty text that _Nullstr returns.
// GLOBAL: SPEL 0x004e02dc
// ?_C@?1??_Nullstr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAPBDXZ@4DB

// LIBRARY: SPEL 0x004bb91d
// ?_Xran@std@@YAXXZ

// LIBRARY: SPEL 0x004c7f00
// _memmove

// What that code calls.
// LIBRARY: SPEL 0x004bb82a
// ??3@YAXPAX@Z

// LIBRARY: SPEL 0x004c8235
// ??2@YAPAXI@Z

// LIBRARY: SPEL 0x004bb835
// ?_Xlen@std@@YAXXZ

// LIBRARY: SPEL 0x0040dce0
// ?erase@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@II@Z

// LIBRARY: SPEL 0x0045c820
// ??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@PBDABV10@@Z

// LIBRARY: SPEL 0x00466270
// ?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHPBD@Z

// LIBRARY: SPEL 0x004662d0
// ?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHIIPBDI@Z

// LIBRARY: SPEL 0x00460f30
// ?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ID@Z

// LIBRARY: SPEL 0x00405d10
// ?max_size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ

// Every file that includes <string> has a start-up function that sets up std::ctype<wchar_t>::id,
// and this byte tells whether an earlier one did it already.
// GLOBAL: SPEL 0x0059bdb4
// ??_B?1???id@?$ctype@G@std@@$D@@9@51

// LIBRARY: SPEL 0x004b8060
// ??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ

// LIBRARY: SPEL 0x004ba108
// _DirectInputCreateA@16

// GLOBAL: SPEL 0x004e15b8
// IID_IDirectInputDevice2A
