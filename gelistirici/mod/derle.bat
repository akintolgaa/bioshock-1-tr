@echo off
rem ============================================================================
rem derle.bat - Turkce dublaj geri bildirim modu (DINPUT8.dll vekili, 32 bit)
rem Gerekenler: Visual Studio 2019 ya da 2022 Build Tools ("C++ ile masaustu gelistirme", x86 araclari)
rem             Dear ImGui 1.91.9b -> ucuncu\imgui (bkz. BENIOKU.md)
rem Cikti:      derleme\DINPUT8.dll
rem ============================================================================
setlocal
set "KOK=%~dp0"
set "IG=%KOK%ucuncu\imgui"
if not exist "%IG%\imgui.h" (
    echo HATA: ImGui bulunamadi: %IG%\imgui.h  ^(BENIOKU.md: "ImGui'yi yerlestir"^)
    exit /b 1
)

rem Derleyici ortami: cl zaten yoldaysa (Developer Command Prompt) dokunma; yoksa Visual Studio'yu bul.
rem vcvarsamd64_x86.bat = 64 bit Windows'ta 32 bit (x86) hedefi icin derleyici ortami.
where cl >nul 2>nul && goto ortam_hazir
set "VCVARS="
set "PF86=%ProgramFiles(x86)%"
rem 1) vswhere (-all: kurulumu "tamamlanmamis" gorunen ornekleri de listeler)
set "VSWHERE=%PF86%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -all -products * -property installationPath`) do if exist "%%i\VC\Auxiliary\Build\vcvarsamd64_x86.bat" set "VCVARS=%%i\VC\Auxiliary\Build\vcvarsamd64_x86.bat"
rem 2) bilinen kurulum yollari (2022 / 2019; Build Tools, Community, Professional, Enterprise)
if not defined VCVARS for %%y in (2022 2019) do for %%e in (BuildTools Community Professional Enterprise) do for %%p in ("%ProgramFiles%" "%PF86%") do if exist "%%~p\Microsoft Visual Studio\%%y\%%e\VC\Auxiliary\Build\vcvarsamd64_x86.bat" if not defined VCVARS set "VCVARS=%%~p\Microsoft Visual Studio\%%y\%%e\VC\Auxiliary\Build\vcvarsamd64_x86.bat"
if not defined VCVARS (
    echo HATA: C++ derleme araclari kurulu bir Visual Studio 2019/2022 bulunamadi.
    exit /b 1
)
call "%VCVARS%" >nul || exit /b 1
:ortam_hazir

if not exist "%KOK%derleme" mkdir "%KOK%derleme"
cd /d "%KOK%derleme"
set O=/nologo /c /O2 /MT /EHa /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /DIMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS /DIMGUI_DISABLE_OBSOLETE_FUNCTIONS /I"%IG%" /I"%IG%\backends"
rem ImGui bir kez derlenir (nesne dosyalari varsa atlanir; ImGui'yi degistirdiysen derleme klasorunu sil)
if not exist imgui_impl_dx11.obj cl %O% "%IG%\imgui.cpp" "%IG%\imgui_draw.cpp" "%IG%\imgui_tables.cpp" "%IG%\imgui_widgets.cpp" "%IG%\backends\imgui_impl_dx11.cpp" || exit /b 1
cl %O% "%KOK%turkce_dublaj_mod.cpp" || exit /b 1
set L=imgui.obj imgui_draw.obj imgui_tables.obj imgui_widgets.obj imgui_impl_dx11.obj kernel32.lib user32.lib gdi32.lib winmm.lib d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib winhttp.lib bcrypt.lib
link /nologo /DLL /DEF:"%KOK%dinput8.def" /OUT:DINPUT8.dll turkce_dublaj_mod.obj %L% || exit /b 1
echo DERLEME TAMAM: %KOK%derleme\DINPUT8.dll
