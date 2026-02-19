#include <natpunch/clients.h>
#include <sys/socket.h>

int stun_init(ep2p_np_client *client, const char *stun_domain, unsigned stun_port){
    if (0 > ep2p_np_cli_init(client)){
        perror("init");
        return -1;
    }

    eaddr_t stunserv;
    eaddr_resolve_domain(stun_domain, &stunserv);
    stunserv.ip.v4.port = stun_port;

    printf("stun ip: %s\n", stunserv.ip.v4.ip);
    if (0 > ep2p_np_stunpub(client, stunserv)){
        printf("failed to get data from stun\n");
        return -1;
    }

    return 0;
}

int punch_nat(ep2p_np_client *client, eaddr_t other_addr, enet_fd *ofd, enet_fd *remote, int *my_state){
    if (0 > ep2p_np_punch(client, other_addr, remote, my_state)){
        perror("punch");
        return -1;
    }

    ofd->rfd = dup(client->fd.rfd);
    ofd->addr = client->fd.addr;
    ofd->addr_len = client->fd.addr_len;
    return 0;
}

int main(void){
    ep2p_np_client client;
    if (0 > stun_init(&client, "stun.l.google.com", 19302))
        return 1;

    printf("successfully got info from stun: %s:%u\n", client.my_ip.ip.v4.ip, client.my_ip.ip.v4.port);

    char ip[INET_ADDRSTRLEN]; 
    unsigned port;
    printf("other's ip:port > "); 
    scanf("%[^:]:%u", ip, &port);

    int state;
    enet_fd punched_fd, remote_fd;
    eaddr_t other_ip = eaddr_make4(eipv4(ip, port));
    if (0 > punch_nat(&client, other_ip, &punched_fd, &remote_fd, &state)){
        return 1;
    }

    ep2p_np_cli_end(&client);
    // if (0 > connect(punched_fd.rfd, (struct sockaddr*)&remote_fd.addr, remote_fd.addr_len)){
    //     perror("connect");
    //     return 1;
    // }

    // punched_fd - binded() to random local port on 0.0.0.0

    wait_nfd(punched_fd, -1);
    printf("state: %d\n", state);
    char buf[1024];
    ssize_t r = recvfrom(punched_fd.rfd, buf, 1023, 0, (struct sockaddr*)&remote_fd.addr, &remote_fd.addr_len);
    buf[r] = '\0';
    printf("%zd %s\n", r, buf);
}