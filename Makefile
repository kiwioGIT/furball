all:
	gcc src/*.c -o target/furc -O3

clean:
	rm target/*
	
