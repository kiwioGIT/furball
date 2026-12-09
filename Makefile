all:
	gcc src/*.c -o target/frblc -O3

clean:
	rm target/*
	