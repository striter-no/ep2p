#include "pw_core.h"
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#ifndef EP2P_PWNAT_CLIENT

typedef struct {
    int fd;
    struct sockaddr_in serv_addr;
} ep2p_pwnat_c_icmp;

int ep2p_pwnat_cliinit(
    ep2p_pwnat_c_icmp *cli,
    const char *known_serv_ip
){
    cli->fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (cli->fd < 0) return -1;

    int one = 1;
    if (setsockopt(cli->fd, IPPROTO_IP, IP_HDRINCL, &one, sizeof(one)) < 0) return -1;

    cli->serv_addr.sin_family = AF_INET;
    inet_pton(AF_INET, known_serv_ip, &cli->serv_addr.sin_addr);
    return 0;
}

void ep2p_pwnat_cliend(
    ep2p_pwnat_c_icmp *cli
){
    close(cli->fd);
}

int ep2p_pwnat_ICMPEXCEEDED(
    ep2p_pwnat_c_icmp *cli
){
    u_char packet[sizeof(struct iphdr) * 2 + sizeof(struct icmphdr) * 2];
    memset(packet, 0, sizeof(packet));

    struct iphdr *ip = (struct iphdr *)packet;
    ip->version = 4;
    ip->ihl = 5;
    ip->protocol = IPPROTO_ICMP;
    ip->saddr = INADDR_ANY;
    ip->daddr = cli->serv_addr.sin_addr.s_addr;
    ip->tot_len = htons(sizeof(packet));
    ip->ttl = 1;

    struct icmphdr *icmp = (struct icmphdr *)(packet + sizeof(struct iphdr));
    icmp->type = ICMP_TIME_EXCEEDED;
    icmp->code = 0;

    // immitate packet from server to 3.3.3.3
    struct iphdr *inner_ip = (struct iphdr *)(packet + sizeof(struct iphdr) + sizeof(struct icmphdr));
    inner_ip->version  = 4;
    inner_ip->ihl      = 5; // Длина заголовка (5 слов по 4 байта = 20 байт)
    inner_ip->tos      = 0;
    inner_ip->tot_len  = htons(sizeof(struct iphdr) + sizeof(struct icmphdr)); 
    inner_ip->id       = htons(1234);
    inner_ip->frag_off = 0;
    inner_ip->ttl      = 1; 
    inner_ip->protocol = IPPROTO_ICMP;
    inner_ip->saddr    = cli->serv_addr.sin_addr.s_addr;
    inner_ip->daddr    = inet_addr(EP2P_PWNAT_FICTIP);

    inner_ip->check    = 0; 
    inner_ip->check    = ep2p_chsum((unsigned short *)inner_ip, sizeof(struct iphdr));

    // inner icmp echo request
    struct icmphdr *inner_icmp = (struct icmphdr *)((u_char *)inner_ip + sizeof(struct iphdr));
    inner_icmp->type = ICMP_ECHO;
    inner_icmp->un.echo.id = htons(1234);

    icmp->checksum = ep2p_chsum((unsigned short *)icmp, sizeof(struct icmphdr) + sizeof(struct iphdr) + sizeof(struct icmphdr));

    return sendto(
        cli->fd, packet, 
        sizeof(packet), 0, 
        (struct sockaddr *)&cli->serv_addr, sizeof(cli->serv_addr)
    );
}

#endif
#define EP2P_PWNAT_CLIENT