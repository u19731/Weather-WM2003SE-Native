<html>
<body>
<pre>
<h1>Build Log</h1>
<h3>
--------------------Configuration: WeatherNative - Win32 (WCE emulator) Release--------------------
</h3>
<h3>Command Lines</h3>
Creating temporary file "C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP42D.tmp" with contents
[
/nologo /W3 /D "WIN32_PLATFORM_WFSP=200" /D "_i386_" /D UNDER_CE=420 /D "i_386_" /D "UNICODE" /D "_UNICODE" /D "_X86_" /D "x86" /D "NDEBUG" /D _WIN32_WCE=420 /Fp"emulatorRel/WeatherNative.pch" /YX /Fo"emulatorRel/" /Gs8192 /O2 /GF /c 
"C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\Json.cpp"
"C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\main.cpp"
"C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\Storage.cpp"
"C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\WeatherApi.cpp"
]
Creating command line "cl.exe @C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP42D.tmp" 
Creating temporary file "C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP42E.tmp" with contents
[
corelibc.lib commctrl.lib coredll.lib aygshell.lib ws2.lib /nologo /base:"0x00010000" /stack:0x10000,0x1000 /entry:"WinMainCRTStartup" /incremental:no /pdb:"emulatorRel/WeatherNative.pdb" /nodefaultlib:"OLDNAMES.lib" /nodefaultlib:libc.lib /nodefaultlib:libcd.lib /nodefaultlib:libcmt.lib /nodefaultlib:libcmtd.lib /nodefaultlib:msvcrt.lib /nodefaultlib:msvcrtd.lib /out:"emulatorRel/WeatherNative.exe" /subsystem:windowsce,4.20 /MACHINE:IX86 
".\emulatorRel\Json.obj"
".\emulatorRel\main.obj"
".\emulatorRel\Storage.obj"
".\emulatorRel\WeatherApi.obj"
]
Creating command line "link.exe @C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP42E.tmp"
<h3>Output Window</h3>
Compiling...
Json.cpp
C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(720) : while compiling class-template member function 'void __thiscall std::basic_string<char,struct std::char_traits<char>,class std::allocator<char> >::_Copy(unsigned int)'
main.cpp
C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\main.cpp(104) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(720) : while compiling class-template member function 'void __thiscall std::basic_string<char,struct std::char_traits<char>,class std::allocator<char> >::_Copy(unsigned int)'
C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(720) : while compiling class-template member function 'void __thiscall std::basic_string<unsigned short,struct std::char_traits<unsigned short>,class std::allocator<unsigned short> >::_Copy(unsigned int)'
Storage.cpp
C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(720) : while compiling class-template member function 'void __thiscall std::basic_string<char,struct std::char_traits<char>,class std::allocator<char> >::_Copy(unsigned int)'
C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(720) : while compiling class-template member function 'void __thiscall std::basic_string<unsigned short,struct std::char_traits<unsigned short>,class std::allocator<unsigned short> >::_Copy(unsigned int)'
WeatherApi.cpp
C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\WeatherApi.cpp(114) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        C:\Program Files\Windows CE Tools\wce420\SMARTPHONE 2003\Include\emulator\xstring(720) : while compiling class-template member function 'void __thiscall std::basic_string<char,struct std::char_traits<char>,class std::allocator<char> >::_Copy(unsigned int)'
Linking...
Signing C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\emulatorRel\WeatherNative.exe
Warning: This file is signed, but not timestamped.
Succeeded




<h3>Results</h3>
WeatherNative.exe - 0 error(s), 8 warning(s)
</pre>
</body>
</html>
