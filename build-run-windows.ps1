gcc *.c -o frblc.exe -O3

if ($LASTEXITCODE -ne 0) {
    exit 1
}

.\frblc.exe m.fr -pl