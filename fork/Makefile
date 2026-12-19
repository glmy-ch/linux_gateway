cc := gcc

other : 02_other.c 
	$(cc) $^ -o $@ 


fork_execve : 02fork.c
	$(cc) $^ -o $@ 
	./$@
	rm -rf $@