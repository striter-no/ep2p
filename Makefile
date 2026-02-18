all:
	gcc -g -o ./bin/cli ./code/np_client.c -Icode/ep2p/include -Lcode/ep2p/lib
	gcc -g -o ./bin/stun ./code/stun.c -Icode/ep2p/include -Lcode/ep2p/lib
client:
	./bin/cli
serv:
	./bin/serv
stun:
	./bin/stun
clean:
	rm -rf ./bin/*
