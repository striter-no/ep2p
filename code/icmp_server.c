#include <pwnat/pw_server.h>
#include <arpa/inet.h>
#include <stdio.h>

int main() {
    ep2p_pwnat_s_icmp server;
    struct sockaddr_storage client_addr;
    char client_ip[INET_ADDRSTRLEN];

    if (ep2p_pwnat_servinit(&server, "0.0.0.0", 0) != 0) {
        return 1;
    }

    printf("pinging %s\n", EP2P_PWNAT_FICTIP);

    while (1){
        if (ep2p_pwnat_ICMPECHO(&server) < 0) {
            return 1;
        }

        printf("sent icmpecho, listening...\n");
        if (ep2p_pwnat_listen(&server, &client_addr) == 0) {
            struct sockaddr_in *s = (struct sockaddr_in *)&client_addr;
            inet_ntop(AF_INET, &s->sin_addr, client_ip, sizeof(client_ip));
            printf("got client: %s\n", client_ip);
            break;
        }
    }

    ep2p_pwnat_servclose(&server);
    return 0;
}