#include "pwnat/pw_client.h"
#include <stdio.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("usage: %s <server's ip>\n", argv[0]);
        return 1;
    }

    ep2p_pwnat_c_icmp client;

    if (ep2p_pwnat_cliinit(&client, argv[1]) != 0) {
        perror("client init");
        return 1;
    }

    for (int i = 0; i < 100; i++){
        if (ep2p_pwnat_ICMPEXCEEDED(&client) < 0) {
            perror("icmp send error");
            return 1;
        }
        printf("just sent %i packet\n", i);
    }

    ep2p_pwnat_cliend(&client);
    return 0;
}