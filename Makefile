CC=gcc
CFLAGS=-O2 -Wall
all: bench_io bench_proc
bench_io: bench_io.c
	$(CC) $(CFLAGS) -o $@ $<
bench_proc: bench_proc.c
	$(CC) $(CFLAGS) -o $@ $<
run: all
	./bench_io 10 > io_results.csv
	./bench_proc 200 > proc_results.csv
	python3 analyze.py
clean:
	rm -f bench_io bench_proc *.csv *.png bench_*.dat
