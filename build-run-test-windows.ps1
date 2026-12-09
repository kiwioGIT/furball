gcc src/*.c -o target/frblc.exe -O3

if ($LASTEXITCODE -ne 0) {
    exit 1
}

./target/frblc.exe test.fr -pl -o target/out.exe
./target/out.exe
Write-Host exitcode = $LASTEXITCODE -NoNewLine