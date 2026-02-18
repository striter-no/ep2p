#include <natpunch/clients.h>
#include <netinet/in.h>

int main(void){
    esock_ev_system evsys;
    if (0 > esock_ev_sysinit(&evsys)){
        perror("esock_ev_sysinit");
        return -1;
    }

    ep2p_np_client client;
    if (0 > ep2p_np_cli_init(&client)){
        perror("init");
        return -1;
    }
    
    eaddr_t stunserv;
    eaddr_resolve_domain("stun.l.google.com", &stunserv);
    stunserv.ip.v4.port = 19302;

    printf("stun ip: %s\n", stunserv.ip.v4.ip);
    if (0 > ep2p_np_stunpub(&client, stunserv)){
        printf("failed to get data from stun\n");
        return -1;
    }
    printf("successfully got info from stun: %s:%u\n", client.my_ip.ip.v4.ip, client.my_ip.ip.v4.port);

    char ip[INET_ADDRSTRLEN]; unsigned port;
    printf("other's ip:port > "); scanf("%[^:]:%u", ip, &port);

    eaddr_t other_ip = eaddr_make4(eipv4(ip, port));
    if (0 > ep2p_np_punch(&client, other_ip)){
        perror("punch");
        return -1;
    }
    
    ep2p_np_cli_end(&client);
    esock_ev_sysend(&evsys);
}