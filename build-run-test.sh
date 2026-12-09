gcc src/*.c -o target/frblc.exe -O3

if [ $? -ne 0 ]; then
    exit 1
fi

./target/frblc.exe test.fr -o target/out.exe
./target/out.exe
echo exitcode = $?