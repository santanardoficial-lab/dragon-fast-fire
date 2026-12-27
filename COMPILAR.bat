cmake -B build -A x64 || goto fin
cmake --build build --config Release --target DMP_VST3 || goto fin
echo Listo en build\DMP_artefacts\Release\VST3
:fin
pause
