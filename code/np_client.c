#include <natpunch/clients.h>
#include <netinet/in.h>

void conn(eaddr_t addr){
    printf("[conn] connected: %s:%u\n", addr.ip.v4.ip, addr.ip.v4.port);
}

int main(void){
    esock_ev_system evsys;
    if (0 > esock_ev_sysinit(&evsys)){
        perror("esock_ev_sysinit");
        return -1;
    }

    ep2p_np_client client;
    ep2p_np_cli_init(&client, &evsys);
    printf("inited...\n");
    ep2p_np_stun(&client, eaddr_make4(eipv4("89.19.215.10", 64900)));
    printf("successfully got info from stun\n");

    char ip[INET_ADDRSTRLEN]; unsigned port;
    printf("other's ip:port > \n"); scanf("%[^:]:%u", ip, &port);

    eaddr_t other_ip = eaddr_make4(eipv4(ip, port));
    ep2p_np_punch(&client, other_ip);
    
    ep2p_np_cli_end(&client);

    esock_ev_sysend(&evsys);
}