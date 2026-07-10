$ErrorActionPreference = 'Stop'

New-Item -ItemType Directory -Force -Path 'bin' | Out-Null

gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Werror `
    -mwindows -Iinclude src/gui.c src/editor.c src/ttf.c `
    -lcomdlg32 -lgdi32 -o bin/THSarabunPrankUI.exe

if ($LASTEXITCODE -ne 0) {
    throw "GUI compilation failed with exit code $LASTEXITCODE"
}

Write-Host "Built: bin/THSarabunPrankUI.exe"
