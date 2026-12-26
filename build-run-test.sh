make

if [ $? -ne 0 ]; then
    exit 1
fi

./target/furc.exe test.fr -o target/out.exe
./target/out.exe
echo exitcode = $?
