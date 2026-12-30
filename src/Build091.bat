@echo off
setlocal
cd /d "%~dp0"
if not exist build_temp mkdir build_temp
set "TEMP=%~dp0build_temp"
set "TMP=%~dp0build_temp"
set "SDK=%~dp0..\Dependencies\ViceHookSDK"
where cl >nul 2>nul || call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not "%errorlevel%"=="0" exit /b 1
lib /nologo /def:"%SDK%\ViceHook.def" /machine:x64 /out:ViceHook.lib
if not "%errorlevel%"=="0" exit /b 1
set "SH=%~dp0..\Dependencies\AudioHook27"
if not exist "%SH%\Zydis.obj" (
  cl /nologo /TC /O2 /MT /w /c /I"%SH%" /Fo"%SH%\Zydis.obj" "%SH%\Zydis.c"
  if errorlevel 1 exit /b 1
)
if not exist "%SH%\safetyhook.obj" (
  cl /nologo /std:c++latest /O2 /EHsc /MT /c /D_CRT_SECURE_NO_WARNINGS /I"%SH%" /Fo"%SH%\safetyhook.obj" "%SH%\safetyhook.cpp"
  if errorlevel 1 exit /b 1
)
cl /nologo /std:c++latest /O2 /EHsc /MT /W4 /I"%SH%" /c RevAudio27.cpp /Fo:RevAudio27.obj
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++latest /O2 /EHsc /MT /W4 /I"%SH%" /c NativeClutch091.cpp /Fo:NativeClutch091.obj
if errorlevel 1 exit /b 1
rc /nologo /fo UDI_Mod091.res UDI_Mod091.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /D_CRT_SECURE_NO_WARNINGS /I"%SDK%\inc" /LD UDI_ManualTransmission.cpp UDI_Mod091.res RevAudio27.obj NativeClutch091.obj "%SH%\safetyhook.obj" "%SH%\Zydis.obj" ViceHook.lib user32.lib /link /OUT:UDI_WheelMod_v0.9.1.asi
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestNativeClutch091.cpp /Fe:TestNativeClutch091.exe
if errorlevel 1 exit /b 1
TestNativeClutch091.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++latest /O2 /EHsc /MT /W4 /I"%SH%" TestNativeClutchHooks091.cpp "%SH%\safetyhook.obj" "%SH%\Zydis.obj" /Fe:TestNativeClutchHooks091.exe
if errorlevel 1 exit /b 1
TestNativeClutchHooks091.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestFfb14.cpp /Fe:TestFfb14.exe
if not "%errorlevel%"=="0" exit /b 1
TestFfb14.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestDirectSteering.cpp /Fe:TestDirectSteering.exe
if not "%errorlevel%"=="0" exit /b 1
TestDirectSteering.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /I"%SDK%\inc" TestExclusiveSteering.cpp /Fe:TestExclusiveSteering.exe
if not "%errorlevel%"=="0" exit /b 1
TestExclusiveSteering.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestTransmission11.cpp /Fe:TestTransmission11.exe
if not "%errorlevel%"=="0" exit /b 1
TestTransmission11.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestButtons11.cpp /Fe:TestButtons11.exe
if not "%errorlevel%"=="0" exit /b 1
TestButtons11.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestSteering15.cpp /Fe:TestSteering15.exe
if not "%errorlevel%"=="0" exit /b 1
TestSteering15.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestCenter16.cpp /Fe:TestCenter16.exe
if not "%errorlevel%"=="0" exit /b 1
TestCenter16.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestLiveTuning16.cpp /Fe:TestLiveTuning16.exe
if not "%errorlevel%"=="0" exit /b 1
TestLiveTuning16.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestHandling17.cpp /Fe:TestHandling17.exe
if not "%errorlevel%"=="0" exit /b 1
TestHandling17.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestStraightLine18.cpp /Fe:TestStraightLine18.exe
if not "%errorlevel%"=="0" exit /b 1
TestStraightLine18.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestRoad19.cpp /Fe:TestRoad19.exe
if not "%errorlevel%"=="0" exit /b 1
TestRoad19.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestCockpit20.cpp /Fe:TestCockpit20.exe
if not "%errorlevel%"=="0" exit /b 1
TestCockpit20.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestHeadTracking21.cpp /Fe:TestHeadTracking21.exe
if not "%errorlevel%"=="0" exit /b 1
TestHeadTracking21.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestCamera22.cpp /Fe:TestCamera22.exe
if not "%errorlevel%"=="0" exit /b 1
TestCamera22.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestMouseLook23.cpp /Fe:TestMouseLook23.exe
if not "%errorlevel%"=="0" exit /b 1
TestMouseLook23.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 UDI_CameraMouse23.cpp user32.lib /Fe:UDI_CameraMouse23.exe
if not "%errorlevel%"=="0" exit /b 1
TestMouseLook23.exe --probe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestStockLook24.cpp /Fe:TestStockLook24.exe
if not "%errorlevel%"=="0" exit /b 1
TestStockLook24.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestStockLook25.cpp /Fe:TestStockLook25.exe
if not "%errorlevel%"=="0" exit /b 1
TestStockLook25.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestUi26.cpp user32.lib /Fe:TestUi26.exe
if not "%errorlevel%"=="0" exit /b 1
TestUi26.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestRevAudio27.cpp /Fe:TestRevAudio27.exe
if not "%errorlevel%"=="0" exit /b 1
TestRevAudio27.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++latest /O2 /EHsc /MT /W4 /I"%SH%" TestAudioMid27.cpp "%SH%\safetyhook.obj" "%SH%\Zydis.obj" /Fe:TestAudioMid27.exe
if not "%errorlevel%"=="0" exit /b 1
TestAudioMid27.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestPersistence28.cpp /Fe:TestPersistence28.exe
if not "%errorlevel%"=="0" exit /b 1
TestPersistence28.exe
if not "%errorlevel%"=="0" exit /b 1
rc /nologo /fo UDI_Reader091.res UDI_Reader091.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 /D_CRT_SECURE_NO_WARNINGS UDI_WheelReader.cpp UDI_Reader091.res /Fe:UDI_WheelReader_v0.9.1.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestProfiles29.cpp /Fe:TestProfiles29.exe
if errorlevel 1 exit /b 1
TestProfiles29.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestVehicle30.cpp /Fe:TestVehicle30.exe
if errorlevel 1 exit /b 1
TestVehicle30.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestRawShared30.cpp /Fe:TestRawShared30.exe
if errorlevel 1 exit /b 1
TestRawShared30.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestAutoStart31.cpp /Fe:TestAutoStart31.exe
if errorlevel 1 exit /b 1
TestAutoStart31.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestPaths31.cpp /Fe:TestPaths31.exe
if errorlevel 1 exit /b 1
TestPaths31.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestSetup32.cpp /Fe:TestSetup32.exe
if errorlevel 1 exit /b 1
TestSetup32.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestSetup32Hardware.cpp /Fe:TestSetup32Hardware.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestFfbGate33.cpp /Fe:TestFfbGate33.exe
if errorlevel 1 exit /b 1
TestFfbGate33.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestAlpha34.cpp user32.lib ole32.lib /Fe:TestAlpha34.exe
if errorlevel 1 exit /b 1
TestAlpha34.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 TestAlpha35.cpp user32.lib /Fe:TestAlpha35.exe
if errorlevel 1 exit /b 1
TestAlpha35.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /W4 Test091.cpp user32.lib /Fe:Test091.exe
if errorlevel 1 exit /b 1
Test091.exe
if errorlevel 1 exit /b 1
echo v0.9.1 BUILD AND TEST SUCCESS









