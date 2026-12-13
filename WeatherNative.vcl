<html>
<body>
<pre>
<h1>Build Log</h1>
<h3>
--------------------Configuration: WeatherNative - Win32 (WCE ARMV4) Release--------------------
</h3>
<h3>Command Lines</h3>
Creating temporary file "C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP277.tmp" with contents
[
/nologo /W3 /D _WIN32_WCE=420 /D "WIN32_PLATFORM_WFSP=200" /D "ARM" /D "_ARM_" /D "ARMV4" /D UNDER_CE=420 /D "UNICODE" /D "_UNICODE" /D "NDEBUG" /Fp"ARMV4Rel/WeatherNative.pch" /YX /Fo"ARMV4Rel/" /O2 /MC /c 
"C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\main.cpp"
]
Creating command line "clarm.exe @C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP277.tmp" 
Creating temporary file "C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP278.tmp" with contents
[
ws2.lib commctrl.lib coredll.lib aygshell.lib /nologo /base:"0x00010000" /stack:0x10000,0x1000 /entry:"WinMainCRTStartup" /incremental:no /pdb:"ARMV4Rel/WeatherNative.pdb" /nodefaultlib:"libc.lib /nodefaultlib:libcd.lib /nodefaultlib:libcmt.lib /nodefaultlib:libcmtd.lib /nodefaultlib:msvcrt.lib /nodefaultlib:msvcrtd.lib" /out:"ARMV4Rel/WeatherNative.exe" /subsystem:windowsce,4.20 /align:"4096" /MACHINE:ARM 
".\ARMV4Rel\Json.obj"
".\ARMV4Rel\main.obj"
".\ARMV4Rel\Storage.obj"
".\ARMV4Rel\WeatherApi.obj"
]
Creating command line "link.exe @C:\DOCUME~1\Admin\LOCALS~1\Temp\RSP278.tmp"
<h3>Output Window</h3>
Compiling...
main.cpp
C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\native\main.cpp(618) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
c:\program files\windows ce tools\wce420\smartphone 2003\include\armv4\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        c:\program files\windows ce tools\wce420\smartphone 2003\include\armv4\xstring(720) : while compiling class-template member function 'void __cdecl std::basic_string<char,struct std::char_traits<char>,class std::allocator<char> >::_Copy(unsigned int)'
c:\program files\windows ce tools\wce420\smartphone 2003\include\armv4\xstring(724) : warning C4530: C++ exception handler used, but unwind semantics are not enabled. Specify -GX
        c:\program files\windows ce tools\wce420\smartphone 2003\include\armv4\xstring(720) : while compiling class-template member function 'void __cdecl std::basic_string<unsigned short,struct std::char_traits<unsigned short>,class std::allocator<unsigned short> >::_Copy(unsigned int)'
Linking...
Signing C:\Documents and Settings\Admin\My Documents\Palm OS Desktop\Weather-WM2003SE-Native-main\ARMV4Rel\WeatherNative.exe
Warning: This file is signed, but not timestamped.
Succeeded




<h3>Results</h3>
WeatherNative.exe - 0 error(s), 3 warning(s)
</pre>
</body>
</html>
