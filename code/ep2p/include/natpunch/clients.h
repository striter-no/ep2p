#include <esocks/abs_layer.h>
#include <ebinds/udp_binds.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include "stun_proto.h"

#ifndef EP2P_NAT_PUNCH

typedef struct {
    enet_fd fd;

    eaddr_t   other_ip;
    eaddr_t   stun_ip;
    eaddr_t   my_ip;
} ep2p_np_client;

int ep2p_np_cli_init(
    ep2p_np_client *cli
){
    cli->fd.rfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (cli->fd.rfd < 0) return -1;

    int opt = 1;
    setsockopt(cli->fd.rfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    setsockopt(cli->fd.rfd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
    fcntl(cli->fd.rfd, F_SETFL, O_NONBLOCK);
    
    srand(time(NULL));
    unsigned port = rand()%9000 + 1030;
    eaddr_netfd(
        eaddr_make4(eipv4("0.0.0.0", port)
    ), &cli->fd);

    printf("binding on port: %u\n", port);
    return bind(cli->fd.rfd, (struct sockaddr*)&cli->fd.addr, cli->fd.addr_len);
}

void ep2p_np_cli_end(
    ep2p_np_client *cli
){
    close(cli->fd.rfd);
}

int wait_nfd(enet_fd fd, int timeout){
    struct pollfd fds[1] = {{.fd = fd.rfd, .events = POLLIN}}; 
    return poll(fds, 1, timeout);
}

void ep2p_np_stun(
    ep2p_np_client *cli,
    eaddr_t stun_ip
){    
    cli->stun_ip  = stun_ip;

    enet_fd stun_fd; eaddr_netfd(stun_ip, &stun_fd);
    sendto(cli->fd.rfd, "", 1, 0, (struct sockaddr*)&stun_fd.addr, stun_fd.addr_len);

    char addr_buf[INET_ADDRSTRLEN + 7] = {0};

    wait_nfd(cli->fd, -1);
    int r = recvfrom(cli->fd.rfd, addr_buf, INET_ADDRSTRLEN + 7, 0, (struct sockaddr*)&stun_fd.addr, &stun_fd.addr_len);
    if (r < 0){
        perror("recvfrom");
        return;
    }
    
    char ip[INET_ADDRSTRLEN]; unsigned port;
    sscanf(addr_buf, "%[^:]:%u", ip, &port);

    cli->my_ip = eaddr_make4(
        eipv4(ip, port)
    );
}

int ep2p_np_stunpub(ep2p_np_client *cli, eaddr_t stun_addr) {
    struct stun_header req;
    req.type   = htons(STUN_BINDING_REQUEST);
    req.length = htons(0);
    req.magic  = htonl(STUN_MAGIC_COOKIE);
    
    for(int i=0; i<12; i++) req.id[i] = rand();

    enet_fd stun_fd; 
    eaddr_netfd(stun_addr, &stun_fd);
    
    sendto(cli->fd.rfd, &req, sizeof(req), 0, (struct sockaddr*)&stun_fd.addr, stun_fd.addr_len);

    uint8_t buf[1024];
    struct sockaddr_storage from;
    socklen_t from_len = sizeof(from);
    
    wait_nfd(cli->fd, -1);
    int r = recvfrom(cli->fd.rfd, buf, sizeof(buf), 0, (struct sockaddr*)&from, &from_len);
    if (r < (int)sizeof(struct stun_header)) {
        perror("recvfrom");
        return -1;
    }

    struct stun_header *res = (struct stun_header *)buf;
    
    if (ntohs(res->type) != STUN_BINDING_RESPONSE || ntohl(res->magic) != STUN_MAGIC_COOKIE) {
        perror("invalid STUN response\n");
        return -1;
    }

    int msg_len = ntohs(res->length);
    int pos = sizeof(struct stun_header);

    while (pos < pos + msg_len && pos + 4 <= r) {
        struct stun_attr *attr = (struct stun_attr *)&buf[pos];
        uint16_t type = ntohs(attr->type);
        uint16_t len  = ntohs(attr->length);

        if (type == ATTR_XOR_MAPPED_ADDR) {
            uint16_t x_port = *(uint16_t *)&buf[pos + 6];
            uint32_t x_ip   = *(uint32_t *)&buf[pos + 8];

            uint16_t port = ntohs(x_port) ^ (STUN_MAGIC_COOKIE >> 16);
            uint32_t ip   = ntohl(x_ip) ^ STUN_MAGIC_COOKIE;

            struct in_addr in;
            in.s_addr = htonl(ip);
            char *ip_str = inet_ntoa(in);

            cli->my_ip = eaddr_make4(eipv4(ip_str, port));
            return 0;
        }

        pos += 4 + ((len + 3) & ~3);
    }
    return -1;
}


// * if my_state will be 0, than firstly you need to read() ACK
// * otherwise you can write to socket
int ep2p_np_punch(
    ep2p_np_client *cli,
    eaddr_t other_ip,
    enet_fd *remote_fd,
    int *my_state
){
    
    char *punch_msg = "PUNCH";
    char  buf[1024];

    enet_fd other_fd; eaddr_netfd(other_ip, &other_fd);

    for (int i = 0; i < 10; i++){
        sendto(cli->fd.rfd, punch_msg, strlen(punch_msg), 0, (struct sockaddr*)&other_fd.addr, other_fd.addr_len);

        if (wait_nfd(cli->fd, 500) > 0){
            struct sockaddr_storage remote_addr;
            socklen_t addr_len = sizeof(remote_addr);
            ssize_t r = recvfrom(cli->fd.rfd, buf, sizeof(buf) - 1, 0, (struct sockaddr*)&remote_addr, &addr_len);

            remote_fd->addr = remote_addr;
            remote_fd->addr_len = addr_len;
            if (r > 0){
                buf[r] = '\0';
                sendto(cli->fd.rfd, "ACK", 3, 0, (struct sockaddr*)&other_fd.addr, other_fd.addr_len);
                if (strcmp("PUNCH", buf) == 0) *my_state = 0;
                else *my_state = 1;

                printf("got from remote: %s\n", buf);
                return 0;
            }
        }
        usleep(100000);
    }
    return -1;
}


#endif
#define EP2P_NAT_PUNCH