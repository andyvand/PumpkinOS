# For more information about using CMake with Android Studio, read the
# documentation: https://d.android.com/studio/projects/add-native-code.html

# Sets the minimum version of CMake required to build the native library.
# NDK 29 ships and is exercised against CMake 3.22.1+; bumping the floor
# unlocks modern policies and matches the version pinned in build.gradle.

cmake_minimum_required(VERSION 3.22.1)

# Declares and names the project.

project("pit" C CXX)

# Match NDK 29's defaults explicitly so older policies don't accidentally
# silence stricter Clang 19 diagnostics.
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 16 KB page size alignment is required for apps running on Android 15+
# (Pixel 8/9 and other devices already ship with 16 KB pages). NDK 28+
# defaults the 64-bit linker to 16 KB max-page-size, but stating it
# explicitly keeps the build correct on older toolchains and on 32-bit
# ABIs where the default is still 4 KB. The flag is a no-op when the
# linker already defaults to >= 16 KB.
add_link_options(-Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384)

if (CMAKE_ANDROID_ARCH_ABI STREQUAL "armeabi-v7a")
add_definitions(-DSYS_CPU=1 -DSYS_SIZE=1 -DSYS_ENDIAN=1)
elseif (CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
add_definitions(-DSYS_CPU=1 -DSYS_SIZE=2 -DSYS_ENDIAN=1)
elseif (CMAKE_ANDROID_ARCH_ABI STREQUAL "x86")
add_definitions(-DSYS_CPU=2 -DSYS_SIZE=1 -DSYS_ENDIAN=1)
elseif (CMAKE_ANDROID_ARCH_ABI STREQUAL "x86_64")
add_definitions(-DSYS_CPU=2 -DSYS_SIZE=2 -DSYS_ENDIAN=1)
elseif (CMAKE_ANDROID_ARCH_ABI STREQUAL "riscv64")
add_definitions(-DSYS_CPU=3 -DSYS_SIZE=2 -DSYS_ENDIAN=1)
else()
add_definitions(-DSYS_CPU=3 -DSYS_SIZE=1 -DSYS_ENDIAN=1)
endif()

add_definitions(-DSYSTEM_NAME=\"pit\" -DSYSTEM_VERSION=\"1.0\" -DSYS_OS=4 -DSOEXT=\".so\"
        -DLUAPLAT=linux -DSYSTEM_OS=\"Android\" -DANDROID -DLINUX -DGPSLIB=GPSLib68K
        -DOSNAME=\"Pumpkin\" -DAPPNAME=\"Launcher\" -DCRDATE=1632487228 -DARMEMU
        -DUSE_DL_PREFIX=1 -DHAVE_MMAP=0 -DMORECORE_CONTIGUOUS=0 -DMORECORE_CANNOT_TRIM=1 -DMORECORE_FAILURE=0 -DDL_DEBUG=1 -DMORECORE=heap_morecore
        -g
        )

# NDK 29 / Clang 19 promotes a handful of long-standing warnings to errors
# by default. The PumpkinOS tree pre-dates several of them (it relies on
# implicit-int, K&R-style declarations, and freely casts function pointer
# types via the trap dispatcher). Until those are cleaned up, demote the
# blockers back to warnings so the legacy code keeps compiling under
# NDK 29 without weakening real diagnostics on new code.
add_compile_options(
        -Wno-error=implicit-function-declaration
        -Wno-error=incompatible-function-pointer-types
        -Wno-error=int-conversion
        -Wno-error=deprecated-non-prototype
)

include_directories(PumpkinOS/src/libpit)
include_directories(PumpkinOS/src/libemulation)
include_directories(PumpkinOS/src/lua/src)
include_directories(PumpkinOS/src/font)
include_directories(PumpkinOS/src/libpumpkin)
include_directories(PumpkinOS/src/PalmOS)
include_directories(PumpkinOS/src/PalmOS/PalmOne)
include_directories(PumpkinOS/src/PalmOS/PalmOne/Common)
include_directories(PumpkinOS/src/PalmOS/PalmOne/Common/System)
include_directories(PumpkinOS/src/PalmOS/PalmOne/Common/Libraries/filebrowser)
include_directories(PumpkinOS/src/PalmOS/PalmOne/Common/Libraries/Camera)
include_directories(PumpkinOS/src/PalmOS/PalmOne/Common/Libraries/CameraMgr)
include_directories(PumpkinOS/src/PalmOS/PalmOne/Common/Libraries/Imaging)
include_directories(PumpkinOS/src/PalmOS/PalmOne/68K)
include_directories(PumpkinOS/src/PalmOS/PalmOne/68K/System)
include_directories(PumpkinOS/src/PalmOS/PalmOne/68K/Libraries)
include_directories(PumpkinOS/src/PalmOS/PalmOne/68K/Libraries/filebrowser)
include_directories(PumpkinOS/src/PalmOS/PalmOne/68K/Libraries/Camera)
include_directories(PumpkinOS/src/PalmOS/PalmOne/68K/Libraries/CameraMgr)
include_directories(PumpkinOS/src/PalmOS/PalmOne/68K/Libraries/Imaging)
include_directories(PumpkinOS/src/PalmOS/Core)
include_directories(PumpkinOS/src/PalmOS/Core/Hardware)
include_directories(PumpkinOS/src/PalmOS/Core/System)
include_directories(PumpkinOS/src/PalmOS/Core/UI)
include_directories(PumpkinOS/src/PalmOS/Sony)
include_directories(PumpkinOS/src/PalmOS/Sony/System)
include_directories(PumpkinOS/src/PalmOS/Sony/Libraries)
include_directories(PumpkinOS/src/PalmOS/Dynamic)
include_directories(PumpkinOS/src/PalmOS/Extensions/Bluetooth)
include_directories(PumpkinOS/src/PalmOS/Extensions/ExpansionMgr)
include_directories(PumpkinOS/src/PalmOS/Libraries)
include_directories(PumpkinOS/src/PalmOS/Libraries/CPMLib)
include_directories(PumpkinOS/src/PalmOS/Libraries/INet)
include_directories(PumpkinOS/src/PalmOS/Libraries/PalmOSGlue)
include_directories(PumpkinOS/src/PalmOS/Libraries/Pdi)
include_directories(PumpkinOS/src/PalmOS/Libraries/SSL)
include_directories(PumpkinOS/src/PalmOS/Garmin)

# Creates and names a library, sets it as either STATIC
# or SHARED, and provides the relative paths to its source code.
# You can define multiple libraries, and CMake builds them for you.
# Gradle automatically packages shared libraries with your APK.

add_library( # Sets the name of the library.
        pit

        # Sets the library as a shared library.
        SHARED

        PumpkinOS/src/libpit/main.c
        PumpkinOS/src/libpit/sig.c
        PumpkinOS/src/libpit/sys.c
        PumpkinOS/src/libpit/math.c
        PumpkinOS/src/libpit/malloc.c
        PumpkinOS/src/libpit/strtol.c
        PumpkinOS/src/libpit/strtoul.c
        PumpkinOS/src/libpit/ctype.c
        PumpkinOS/src/libpit/bsearch.c
        PumpkinOS/src/libpit/printf.c
        PumpkinOS/src/libpit/string.c
        PumpkinOS/src/libpit/ptr.c
        PumpkinOS/src/libpit/debug.c
        PumpkinOS/src/libpit/builtin.c
        PumpkinOS/src/libpit/list.c
        PumpkinOS/src/libpit/sock.c
        PumpkinOS/src/libpit/base64.c
        PumpkinOS/src/libpit/sha1.c
        PumpkinOS/src/libpit/websocket.c
        PumpkinOS/src/libpit/io.c
        PumpkinOS/src/libpit/loadfile.c
        PumpkinOS/src/libpit/util.c
        PumpkinOS/src/libpit/bytes.c
        PumpkinOS/src/libpit/ts.c
        PumpkinOS/src/libpit/yuv.c
        PumpkinOS/src/libpit/graphic.c
        PumpkinOS/src/libpit/vfont.c
        PumpkinOS/src/libpit/surface.c
        PumpkinOS/src/libpit/time.c
        PumpkinOS/src/libpit/timeutc.c
        PumpkinOS/src/libpit/media.c
        PumpkinOS/src/libpit/xalloc.c
        PumpkinOS/src/libpit/endianness.c
        PumpkinOS/src/libpit/gps.c
        PumpkinOS/src/libpit/vfs.c
        PumpkinOS/src/libpit/vfslocal.c
        PumpkinOS/src/libpit/filter.c
        PumpkinOS/src/libpit/telnet.c
        PumpkinOS/src/libpit/ctelnet.c
        PumpkinOS/src/libpit/login.c
        PumpkinOS/src/libpit/pterm.c
        PumpkinOS/src/libpit/bmp.c
        PumpkinOS/src/libpit/findargs.c
        PumpkinOS/src/libpit/rgb.c
        PumpkinOS/src/libpit/average.c
        PumpkinOS/src/libpit/custom_malloc.c
        PumpkinOS/src/libpit/script.c
        PumpkinOS/src/libpit/threadptr.c
        PumpkinOS/src/libpit/mutex.c
        PumpkinOS/src/libpit/httpc.c
        PumpkinOS/src/libpit/httpd.c
        PumpkinOS/src/libpit/template.c
        PumpkinOS/src/liblopenssl/liblopenssl.c
        )

add_library( # Sets the name of the library.
        scriptlua

        # Sets the library as a shared library.
        SHARED

        PumpkinOS/src/lua/lapi.c
        PumpkinOS/src/lua/lauxlib.c
        PumpkinOS/src/lua/lbaselib.c
        PumpkinOS/src/lua/lbitlib.c
        PumpkinOS/src/lua/lcode.c
        PumpkinOS/src/lua/lcorolib.c
        PumpkinOS/src/lua/lctype.c
        PumpkinOS/src/lua/ldblib.c
        PumpkinOS/src/lua/ldebug.c
        PumpkinOS/src/lua/ldo.c
        PumpkinOS/src/lua/ldump.c
        PumpkinOS/src/lua/lfunc.c
        PumpkinOS/src/lua/lgc.c
        PumpkinOS/src/lua/linit.c
        PumpkinOS/src/lua/liolib.c
        PumpkinOS/src/lua/llex.c
        PumpkinOS/src/lua/lmathlib.c
        PumpkinOS/src/lua/lmem.c
        PumpkinOS/src/lua/loadlib.c
        PumpkinOS/src/lua/lobject.c
        PumpkinOS/src/lua/lopcodes.c
        PumpkinOS/src/lua/loslib.c
        PumpkinOS/src/lua/lparser.c
        PumpkinOS/src/lua/lstate.c
        PumpkinOS/src/lua/lstring.c
        PumpkinOS/src/lua/lstrlib.c
        PumpkinOS/src/lua/ltable.c
        PumpkinOS/src/lua/ltablib.c
        PumpkinOS/src/lua/ltm.c
        PumpkinOS/src/lua/lundump.c
        PumpkinOS/src/lua/lutf8lib.c
        PumpkinOS/src/lua/lvm.c
        PumpkinOS/src/lua/lzio.c
        PumpkinOS/src/lua/script_lua.c
        )

add_library( # Sets the name of the library.
        pumpkin

        # Sets the library as a shared library.
        SHARED

        PumpkinOS/src/libpumpkin/launch_serde_wce.c
        PumpkinOS/src/libpumpkin/notif_serde_wce.c
        PumpkinOS/src/libpumpkin/build.c
        PumpkinOS/src/libpumpkin/pumpkin.c
        PumpkinOS/src/libpumpkin/WindowAccessor.c
        PumpkinOS/src/libpumpkin/pumpkin_syscall.c
        PumpkinOS/src/libpumpkin/deploy.c
        PumpkinOS/src/libpumpkin/storage.c
        PumpkinOS/src/libpumpkin/script.c
        PumpkinOS/src/libpumpkin/fill.c
        PumpkinOS/src/libpumpkin/AboutBox.c
        PumpkinOS/src/libpumpkin/AddressSortLib.c
        PumpkinOS/src/libpumpkin/AlarmMgr.c
        PumpkinOS/src/libpumpkin/AttentionMgr.c
        PumpkinOS/src/libpumpkin/Bitmap.c
        PumpkinOS/src/libpumpkin/CharAttr.c
        PumpkinOS/src/libpumpkin/ColorTable.c
        PumpkinOS/src/libpumpkin/BtLib.c
        PumpkinOS/src/libpumpkin/CamLib.c
        PumpkinOS/src/libpumpkin/PhotoLib.c
        PumpkinOS/src/libpumpkin/Category.c
        PumpkinOS/src/libpumpkin/Clipboard.c
        PumpkinOS/src/libpumpkin/ConnectionMgr.c
        PumpkinOS/src/libpumpkin/ConsoleMgr.c
        PumpkinOS/src/libpumpkin/Control.c
        PumpkinOS/src/libpumpkin/CPMLib68KInterface.c
        PumpkinOS/src/libpumpkin/Crc.c
        PumpkinOS/src/libpumpkin/DateTime.c
        PumpkinOS/src/libpumpkin/Day.c
        PumpkinOS/src/libpumpkin/DebugMgr.c
        PumpkinOS/src/libpumpkin/DLServer.c
        PumpkinOS/src/libpumpkin/Encrypt.c
        PumpkinOS/src/libpumpkin/md5.c
        PumpkinOS/src/libpumpkin/sha1.c
        PumpkinOS/src/libpumpkin/ErrorBase.c
        PumpkinOS/src/libpumpkin/Event.c
        PumpkinOS/src/libpumpkin/ExgLib.c
        PumpkinOS/src/libpumpkin/ExgMgr.c
        PumpkinOS/src/libpumpkin/ExpansionMgr.c
        PumpkinOS/src/libpumpkin/FatalAlert.c
        PumpkinOS/src/libpumpkin/FeatureMgr.c
        PumpkinOS/src/libpumpkin/Field.c
        PumpkinOS/src/libpumpkin/FileStream.c
        PumpkinOS/src/libpumpkin/Find.c
        PumpkinOS/src/libpumpkin/FixedMath.c
        PumpkinOS/src/libpumpkin/FloatMgr.c
        PumpkinOS/src/libpumpkin/Font.c
        PumpkinOS/src/libpumpkin/FontSelect.c
        PumpkinOS/src/libpumpkin/Form.c
        PumpkinOS/src/libpumpkin/FSLib.c
        PumpkinOS/src/libpumpkin/Graffiti.c
        PumpkinOS/src/libpumpkin/GraffitiReference.c
        PumpkinOS/src/libpumpkin/GraffitiShift.c
        PumpkinOS/src/libpumpkin/HAL.c
        PumpkinOS/src/libpumpkin/HostControl.c
        PumpkinOS/src/libpumpkin/IMCUtils.c
        PumpkinOS/src/libpumpkin/INetMgr.c
        PumpkinOS/src/libpumpkin/InsPoint.c
        PumpkinOS/src/libpumpkin/IntlMgr.c
        PumpkinOS/src/libpumpkin/IrLib.c
        PumpkinOS/src/libpumpkin/Keyboard.c
        PumpkinOS/src/libpumpkin/KeyMgr.c
        PumpkinOS/src/libpumpkin/Launcher.c
        PumpkinOS/src/libpumpkin/List.c
        PumpkinOS/src/libpumpkin/LocaleMgr.c
        PumpkinOS/src/libpumpkin/Localize.c
        PumpkinOS/src/libpumpkin/Lz77Mgr.c
        PumpkinOS/src/libpumpkin/Menu.c
        PumpkinOS/src/libpumpkin/ModemMgr.c
        PumpkinOS/src/libpumpkin/NetBitUtils.c
        PumpkinOS/src/libpumpkin/NetMgr.c
        PumpkinOS/src/libpumpkin/OverlayMgr.c
        PumpkinOS/src/libpumpkin/Password.c
        PumpkinOS/src/libpumpkin/PceNativeCall.c
        PumpkinOS/src/libpumpkin/PdiLib.c
        PumpkinOS/src/libpumpkin/PenInputMgr.c
        PumpkinOS/src/libpumpkin/PenMgr.c
        PumpkinOS/src/libpumpkin/PhoneLookup.c
        PumpkinOS/src/libpumpkin/Preferences.c
        PumpkinOS/src/libpumpkin/PrivateRecords.c
        PumpkinOS/src/libpumpkin/Progress.c
        PumpkinOS/src/libpumpkin/Rect.c
        PumpkinOS/src/libpumpkin/ScrollBar.c
        PumpkinOS/src/libpumpkin/SelTime.c
        PumpkinOS/src/libpumpkin/SelDay.c
        PumpkinOS/src/libpumpkin/SelTimeZone.c
        PumpkinOS/src/libpumpkin/SerialLinkMgr.c
        PumpkinOS/src/libpumpkin/SerialMgr.c
        PumpkinOS/src/libpumpkin/SerialMgrOld.c
        PumpkinOS/src/libpumpkin/SerialSdrv.c
        PumpkinOS/src/libpumpkin/SerialVdrv.c
        PumpkinOS/src/libpumpkin/SlotDrvrLib.c
        PumpkinOS/src/libpumpkin/SoundMgr.c
        PumpkinOS/src/libpumpkin/SslLib.c
        PumpkinOS/src/libpumpkin/StringMgr.c
        PumpkinOS/src/libpumpkin/SysEvtMgr.c
        PumpkinOS/src/libpumpkin/SystemMgr.c
        PumpkinOS/src/libpumpkin/SysUtils.c
        PumpkinOS/src/libpumpkin/Table.c
        PumpkinOS/src/libpumpkin/TelephonyMgr.c
        PumpkinOS/src/libpumpkin/TextMgr.c
        PumpkinOS/src/libpumpkin/TextServicesMgr.c
        PumpkinOS/src/libpumpkin/TimeMgr.c
        PumpkinOS/src/libpumpkin/UDAMgr.c
        PumpkinOS/src/libpumpkin/UIColor.c
        PumpkinOS/src/libpumpkin/UIControls.c
        PumpkinOS/src/libpumpkin/UIResources.c
        PumpkinOS/src/libpumpkin/VFSMgr.c
        PumpkinOS/src/libpumpkin/VFSExplorer.c
        PumpkinOS/src/libpumpkin/FileBrowser.c
        PumpkinOS/src/libpumpkin/Window.c
        PumpkinOS/src/libpumpkin/Chat.c
        PumpkinOS/src/libpumpkin/cmheap.c
        PumpkinOS/src/libpumpkin/grail.c
        PumpkinOS/src/libpumpkin/wav.c
        PumpkinOS/src/libpumpkin/dia.c
        PumpkinOS/src/libpumpkin/taskbar.c
        PumpkinOS/src/libpumpkin/wman.c
        PumpkinOS/src/libpumpkin/peditor.c
        PumpkinOS/src/libpumpkin/syntax.c
        PumpkinOS/src/libpumpkin/edit.c
        PumpkinOS/src/libpumpkin/RegistryMgr.c
        PumpkinOS/src/libpumpkin/language.c
        PumpkinOS/src/libpumpkin/calibrate.c
        PumpkinOS/src/libpumpkin/unzip.c
        PumpkinOS/src/libpumpkin/junzip.c
        PumpkinOS/src/libpumpkin/puff.c
        PumpkinOS/src/libpumpkin/plibc.c
        PumpkinOS/src/libpumpkin/dosbox.c
        PumpkinOS/src/libpumpkin/ssfn_font.c
        PumpkinOS/src/libpumpkin/logtrap.c
        PumpkinOS/src/libpumpkin/BmpGlue.c
        PumpkinOS/src/libpumpkin/CtlGlue.c
        PumpkinOS/src/libpumpkin/DateGlue.c
        PumpkinOS/src/libpumpkin/FldGlue.c
        PumpkinOS/src/libpumpkin/FntGlue.c
        PumpkinOS/src/libpumpkin/FrmGlue.c
        PumpkinOS/src/libpumpkin/LstGlue.c
        PumpkinOS/src/libpumpkin/MemGlue.c
        PumpkinOS/src/libpumpkin/TblGlue.c
        PumpkinOS/src/libpumpkin/TxtGlue.c
        PumpkinOS/src/libpumpkin/WinGlue.c
        PumpkinOS/src/libpumpkin/GPSLib68K.c
        PumpkinOS/src/libpumpkin/GPDLib.c
        PumpkinOS/src/libpumpkin/emupalmos.c
        PumpkinOS/src/libpumpkin/armsyscall.c
        PumpkinOS/src/libpumpkin/omtrap.c
        PumpkinOS/src/libpumpkin/pinstrap.c
        PumpkinOS/src/libpumpkin/hdtrap.c
        PumpkinOS/src/libpumpkin/serialtrap.c
        PumpkinOS/src/libpumpkin/fstrap.c
        PumpkinOS/src/libpumpkin/intltrap.c
        PumpkinOS/src/libpumpkin/flpemtrap.c
        PumpkinOS/src/libpumpkin/flptrap.c
        PumpkinOS/src/libpumpkin/accessortrap.c
        PumpkinOS/src/libpumpkin/expansiontrap.c
        PumpkinOS/src/libpumpkin/tsmtrap.c
        PumpkinOS/src/libpumpkin/lmtrap.c
        PumpkinOS/src/libpumpkin/navtrap.c
        PumpkinOS/src/libpumpkin/netlibtrap.c
        PumpkinOS/src/libpumpkin/gpdlibtrap.c
        PumpkinOS/src/libpumpkin/systrap.c
        PumpkinOS/src/libpumpkin/AbtSysTrap.c
        PumpkinOS/src/libpumpkin/AlmSysTrap.c
        PumpkinOS/src/libpumpkin/AttnSysTrap.c
        PumpkinOS/src/libpumpkin/BmpSysTrap.c
        PumpkinOS/src/libpumpkin/CategorySysTrap.c
        PumpkinOS/src/libpumpkin/ClipboardSysTrap.c
        PumpkinOS/src/libpumpkin/CrcSysTrap.c
        PumpkinOS/src/libpumpkin/CtlSysTrap.c
        PumpkinOS/src/libpumpkin/DateSysTrap.c
        PumpkinOS/src/libpumpkin/DaysSysTrap.c
        PumpkinOS/src/libpumpkin/DaySysTrap.c
        PumpkinOS/src/libpumpkin/DlkSysTrap.c
        PumpkinOS/src/libpumpkin/DmSysTrap.c
        PumpkinOS/src/libpumpkin/EncSysTrap.c
        PumpkinOS/src/libpumpkin/ErrSysTrap.c
        PumpkinOS/src/libpumpkin/EvtSysTrap.c
        PumpkinOS/src/libpumpkin/ExgSysTrap.c
        PumpkinOS/src/libpumpkin/FileSysTrap.c
        PumpkinOS/src/libpumpkin/FldSysTrap.c
        PumpkinOS/src/libpumpkin/FntSysTrap.c
        PumpkinOS/src/libpumpkin/FontSysTrap.c
        PumpkinOS/src/libpumpkin/FormAccessor.c
        PumpkinOS/src/libpumpkin/FplSysTrap.c
        PumpkinOS/src/libpumpkin/FrmSysTrap.c
        PumpkinOS/src/libpumpkin/FtrSysTrap.c
        PumpkinOS/src/libpumpkin/GetSysTrap.c
        PumpkinOS/src/libpumpkin/GrfSysTrap.c
        PumpkinOS/src/libpumpkin/GsiSysTrap.c
        PumpkinOS/src/libpumpkin/HostSysTrap.c
        PumpkinOS/src/libpumpkin/HsExt.c
        PumpkinOS/src/libpumpkin/HwrSysTrap.c
        PumpkinOS/src/libpumpkin/inetlibtrap.c
        PumpkinOS/src/libpumpkin/irlibtrap.c
        PumpkinOS/src/libpumpkin/btlibtrap.c
        PumpkinOS/src/libpumpkin/camlibtrap.c
        PumpkinOS/src/libpumpkin/photolibtrap.c
        PumpkinOS/src/libpumpkin/InsSysTrap.c
        PumpkinOS/src/libpumpkin/KeySysTrap.c
        PumpkinOS/src/libpumpkin/LocSysTrap.c
        PumpkinOS/src/libpumpkin/LstSysTrap.c
        PumpkinOS/src/libpumpkin/MemSysTrap.c
        PumpkinOS/src/libpumpkin/MenuSysTrap.c
        PumpkinOS/src/libpumpkin/oemtrap.c
        PumpkinOS/src/libpumpkin/PceSysTrap.c
        PumpkinOS/src/libpumpkin/PenSysTrap.c
        PumpkinOS/src/libpumpkin/PrefSysTrap.c
        PumpkinOS/src/libpumpkin/PrgSysTrap.c
        PumpkinOS/src/libpumpkin/PwdSysTrap.c
        PumpkinOS/src/libpumpkin/RctSysTrap.c
        PumpkinOS/src/libpumpkin/ResSysTrap.c
        PumpkinOS/src/libpumpkin/SclSysTrap.c
        PumpkinOS/src/libpumpkin/SecSysTrap.c
        PumpkinOS/src/libpumpkin/SelectSysTrap.c
        PumpkinOS/src/libpumpkin/SndSysTrap.c
        PumpkinOS/src/libpumpkin/sonyhrtrap.c
        PumpkinOS/src/libpumpkin/SonyLib.c
        PumpkinOS/src/libpumpkin/StrSysTrap.c
        PumpkinOS/src/libpumpkin/TblSysTrap.c
        PumpkinOS/src/libpumpkin/TimeSysTrap.c
        PumpkinOS/src/libpumpkin/TimSysTrap.c
        PumpkinOS/src/libpumpkin/UISysTrap.c
        PumpkinOS/src/libpumpkin/WinSysTrap.c
        PumpkinOS/src/libpumpkin/m68kcpu.c
        PumpkinOS/src/libpumpkin/softfloat.c
        PumpkinOS/src/libpumpkin/m68kops.c
        PumpkinOS/src/libpumpkin/disasm.c
        PumpkinOS/src/libpumpkin/emu_notif_serde.c
        PumpkinOS/src/libpumpkin/emu_launch_serde.c
        PumpkinOS/src/libpumpkin/armem.c
        PumpkinOS/src/libpumpkin/armemu.c
        PumpkinOS/src/libpumpkin/CPU.c
        PumpkinOS/src/libpumpkin/icache.c
        PumpkinOS/src/libpumpkin/MMU.c
        PumpkinOS/src/libpumpkin/RAM.c
        PumpkinOS/src/libpumpkin/pxa_IC.c
        PumpkinOS/src/libpumpkin/cp15.c
        PumpkinOS/src/libpumpkin/armv7.c
        PumpkinOS/src/libpumpkin/armv7-tbl.c
        PumpkinOS/src/libpumpkin/darm.c
        PumpkinOS/src/libpumpkin/darm-tbl.c
        PumpkinOS/src/libpumpkin/thumb.c
        PumpkinOS/src/libpumpkin/thumb2.c
        PumpkinOS/src/libpumpkin/thumb2-decoder.c
        PumpkinOS/src/libpumpkin/thumb2-tbl.c
        PumpkinOS/src/libpumpkin/thumb-tbl.c
        PumpkinOS/src/libpumpkin/emulator.c
        PumpkinOS/src/libpumpkin/tos.c
        PumpkinOS/src/libpumpkin/gemdos_impl.c
        PumpkinOS/src/libpumpkin/bios_impl.c
        PumpkinOS/src/libpumpkin/xbios_impl.c
        PumpkinOS/src/libpumpkin/vdi.c
        PumpkinOS/src/libpumpkin/aes.c
        PumpkinOS/src/libpumpkin/kdtree.c
        PumpkinOS/src/Launcher/editbin.c
        PumpkinOS/src/Launcher/editbmp.c
        PumpkinOS/src/Launcher/editform.c
        PumpkinOS/src/Launcher/editstr.c
        PumpkinOS/src/Launcher/editsurf.c
        PumpkinOS/src/Launcher/editreg.c
        PumpkinOS/src/Launcher/Launcher.c
)

add_library( # Sets the name of the library.
        native-lib

        # Sets the library as a shared library.
        SHARED

        # Provides a relative path to your source file(s).
        native-lib.cpp
        window.c
        aaudio.c
        amidi.c
        smf.c
        pitapp.c
        PumpkinOS/src/libos/libos.c
        )

# Searches for a specified prebuilt library and stores the path as a
# variable. Because CMake includes system libraries in the search path by
# default, you only need to specify the name of the public NDK library
# you want to add. CMake verifies that the library exists before
# completing its build.

find_library( # Sets the name of the path variable.
        log-lib

        # Specifies the name of the NDK library that
        # you want CMake to locate.
        log)

# Specifies libraries CMake should link to your target library. You
# can link multiple libraries, such as libraries you define in this
# build script, prebuilt third-party libraries, or system libraries.

target_link_libraries( # Specifies the target library.
        native-lib
        pit
        scriptlua
        pumpkin

        # ANativeWindow (direct rendering into the SurfaceView)
        -landroid

        # AAudio output (API 26+, matches minSdk). AMidi (API 29+) is loaded
        # with dlopen() in amidi.c so the .so still loads on API 26-28.
        -laaudio
        -ldl

        # Links the target library to the log library
        # included in the NDK.
        ${log-lib})

target_link_libraries(
        scriptlua
        pit
)

target_link_libraries(
        pit
        ${log-lib} -lssl -lcrypto
)

target_link_libraries(
        pumpkin
        pit
)

# To compile apps for Android using command line on WSL2:
# Install Android NDK somewhere and set the NDK variable:
# export NDK=/mnt/d/work/AndroidLinuxNDK/android-ndk-r26b/toolchains/llvm/prebuilt/linux-x86_64
# cd to app dir and:
# make MACHINE=arm OSNAME=Android BITS=32