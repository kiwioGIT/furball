make
Write-Host Furball build complete! -NoNewLine
./target/furc.exe test.fr -o target/out.exe -f
./target/out.exe
Write-Host exitcode = $LASTEXITCODE -NoNewLine
Write-Host    
