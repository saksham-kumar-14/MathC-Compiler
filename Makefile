all: parser.y lex.l main.c symTable.c arrayTable.c quad.c list.c cfg.c interpret.c llvm.c def.h
	yacc -d parser.y
	lex lex.l
	gcc -Wall -Wno-unused-function y.tab.c lex.yy.c symTable.c arrayTable.c main.c quad.c list.c cfg.c interpret.c llvm.c -lm
run: all
	./a.out input.txt
interpret: all
	./a.out -run input.txt
llvm: all
	./a.out -llvm input.txt > out.ll
native: llvm
	clang -w -O2 out.ll rt.c -o prog
clean:
	-rm -rf a.out lex.yy.c y.tab.c y.tab.h cfg.dot out.ll prog
cfg: all
	./a.out -cfg input.txt > cfg.dot
	dot -Tpng cfg.dot -o ./assets/cfg.png
test: all
	./tests/run_tests.sh
