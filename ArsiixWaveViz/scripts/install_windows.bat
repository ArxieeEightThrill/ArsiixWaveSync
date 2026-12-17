@echo off
REM Jalankan sebagai Administrator setelah build.
xcopy /E /I /Y "build\ArsiixWaveViz_artefacts\Release\VST3\Arsiix Wave Viz.vst3" "C:\Program Files\Common Files\VST3\Arsiix Wave Viz.vst3\"
echo Terpasang. Di FL Studio: Options > Manage plugins > Find installed plugins.
