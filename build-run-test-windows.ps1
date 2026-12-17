make

./target/frblc.exe test.fr -o target/out.exe -f
./target/out.exe
Write-Host exitcode = $LASTEXITCODE -NoNewLine