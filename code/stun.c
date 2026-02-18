#include <natpunch/stun.h>

void conn(eaddr_t addr){
    printf("[conn] connected: %s:%u\n", addr.ip.v4.ip, addr.ip.v4.port);
}

int main(int argc, char *argv[]){
    esock_ev_system evsys;
    if (0 > esock_ev_sysinit(&evsys)){
        perror("esock_ev_sysinit");
        return -1;
    }

    ep2p_stun_server stun;
    printf("%s:%u <- binded port\n", argv[1], atoi(argv[2]));
    ep2p_stun_init(&stun, &evsys, eaddr_make4(eipv4(
        argv[1], 
        atoi(argv[2])
    )));
    ep2p_stun_run(&stun, conn);
    ep2p_stun_end(&stun);

    esock_ev_sysend(&evsys);
}