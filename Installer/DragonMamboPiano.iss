[Setup]
AppName=Dragon Mambo Piano PRO
AppVersion=1.0
DefaultDirName={autopf}\Dragon Mambo Piano
OutputBaseFilename=Dragon Mambo Piano PRO Setup
ArchitecturesInstallIn64BitMode=x64compatible
[Files]
Source: "..\build\DMP_artefacts\Release\VST3\DragonMamboPiano.vst3\*"; DestDir: "{commoncf64}\VST3\DragonMamboPiano.vst3"; Flags: recursesubdirs
