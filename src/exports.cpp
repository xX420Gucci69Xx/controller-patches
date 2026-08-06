/****************************************************************************/
// FF8 Analog Movement Patch
//
// Forwards every real export of the vanilla FF8 Steam AF3DN.P straight
// through to the renamed original DLL (see README.md - the original
// AF3DN.P must be renamed to AF3DN_orig.dll alongside this one). This DLL
// adds no behavior of its own to any of these; it only adds a DllMain
// (dllmain.cpp) that installs the input hooks once at process attach.
//
// Exact export names extracted from the AF3DN.P file originally shipped
// with the Steam 2013 EN release (18 exports; FF8_EN.exe's own import
// table only references the 8 non-decorated names, the rest are forwarded
// for completeness/safety in case anything else in the install uses them).
//
// A module-definition (.def) file would normally be the standard way to
// do this, but MSVC's linker silently fails to treat a *plain* (non name-
// mangled) EXPORTS forwarder entry as a cross-module forward once any real
// object files are linked in - it instead demands the name resolve as a
// real local symbol (LNK2001 "unresolved external symbol"), even though
// the identical syntax works fine for the mangled/decorated names, and
// works for plain names too as long as zero object files are linked (i.e.
// only in a from-.def-only shim DLL). Verified directly against this
// project's real object files rather than assumed. The linker /EXPORT
// pragma below reliably produces the same forwarded-export RVA without
// that quirk, so it's used for all 18 names uniformly.
/****************************************************************************/

#pragma comment(linker, "/export:?dotemuCreateFileA@@YGPAXPBDKKPAU_SECURITY_ATTRIBUTES@@KKPAX@Z=AF3DN_orig.?dotemuCreateFileA@@YGPAXPBDKKPAU_SECURITY_ATTRIBUTES@@KKPAX@Z")
#pragma comment(linker, "/export:?dotemuDeleteFileA@@YGHPBD@Z=AF3DN_orig.?dotemuDeleteFileA@@YGHPBD@Z")
#pragma comment(linker, "/export:?dotemuGetDriveTypeA@@YGIPBD@Z=AF3DN_orig.?dotemuGetDriveTypeA@@YGIPBD@Z")
#pragma comment(linker, "/export:_dotemuRegCloseKey@4=AF3DN_orig._dotemuRegCloseKey@4")
#pragma comment(linker, "/export:_dotemuRegDeleteValueA@8=AF3DN_orig._dotemuRegDeleteValueA@8")
#pragma comment(linker, "/export:_dotemuRegFlushKey@4=AF3DN_orig._dotemuRegFlushKey@4")
#pragma comment(linker, "/export:_dotemuRegOpenKeyExA@20=AF3DN_orig._dotemuRegOpenKeyExA@20")
#pragma comment(linker, "/export:_dotemuRegQueryValueExA@24=AF3DN_orig._dotemuRegQueryValueExA@24")
#pragma comment(linker, "/export:_dotemuRegSetValueExA@24=AF3DN_orig._dotemuRegSetValueExA@24")
#pragma comment(linker, "/export:dotemuCreateFileA=AF3DN_orig.dotemuCreateFileA")
#pragma comment(linker, "/export:dotemuDeleteFileA=AF3DN_orig.dotemuDeleteFileA")
#pragma comment(linker, "/export:dotemuGetDriveTypeA=AF3DN_orig.dotemuGetDriveTypeA")
#pragma comment(linker, "/export:dotemuRegCloseKey=AF3DN_orig.dotemuRegCloseKey")
#pragma comment(linker, "/export:dotemuRegDeleteValueA=AF3DN_orig.dotemuRegDeleteValueA")
#pragma comment(linker, "/export:dotemuRegFlushKey=AF3DN_orig.dotemuRegFlushKey")
#pragma comment(linker, "/export:dotemuRegOpenKeyExA=AF3DN_orig.dotemuRegOpenKeyExA")
#pragma comment(linker, "/export:dotemuRegQueryValueExA=AF3DN_orig.dotemuRegQueryValueExA")
#pragma comment(linker, "/export:dotemuRegSetValueExA=AF3DN_orig.dotemuRegSetValueExA")
