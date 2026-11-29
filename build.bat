@echo off
rem ---------------------------------------------------------------------------
rem ChronoSort のビルド。
rem   build.bat            … Debug をビルド
rem   build.bat Release    … Release をビルド
rem
rem 成功時の出力は 0 行、失敗時はエラー行だけになる。
rem MSBuild の探し方はエンジンの Tools\premake\find-msbuild.cmd にまとめてある（エンジンの build.bat も同じものを呼ぶ）。
rem ---------------------------------------------------------------------------
setlocal

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Debug"

set "ROOT=%~dp0"
set "SLN=%ROOT%.build\ChronoSort.sln"
set "PREMAKE=%ROOT%External\TsukinoEngine\vendor\premake5.exe"

call "%ROOT%External\TsukinoEngine\Tools\premake\find-msbuild.cmd"

if not exist "%MSBUILD%" (
    echo build.bat: MSBuild not found. Install Visual Studio 2022 with the "Desktop development with C++" workload.
    exit /b 1
)

rem ソースファイルを追加したときも再生成が要るため、毎回 premake を通す
rem （中身が同じならプロジェクトファイルは書き換わらず、再ビルドも起きない）
rem エンジン側 premake5.lua の非推奨警告が毎回出るため、成功時は出力を捨てる
rem premake はカレントの premake5.lua を読むため、どこから呼ばれてもワークスペースのルートで回す
pushd "%ROOT%"
"%PREMAKE%" vs2022 >nul 2>&1
set "PREMAKE_RESULT=%ERRORLEVEL%"
popd
if not "%PREMAKE_RESULT%"=="0" (
    echo build.bat: premake failed. Run open.bat to see the details.
    exit /b 1
)

rem NuGet の復元。premake が吐くのは旧形式の packages.config なので
rem -p:RestorePackagesConfig=true が要る
if not exist "%ROOT%.build\packages" if not exist "%ROOT%packages" (
    "%MSBUILD%" "%SLN%" -t:restore -p:RestorePackagesConfig=true -p:Configuration=%CONFIG% -p:Platform=x64 -nologo -v:q -clp:"ErrorsOnly;NoSummary"
    if errorlevel 1 exit /b 1
)

"%MSBUILD%" "%SLN%" /p:Configuration=%CONFIG% /p:Platform=x64 /m /nologo /v:q /clp:"ErrorsOnly;NoSummary"
exit /b %ERRORLEVEL%

