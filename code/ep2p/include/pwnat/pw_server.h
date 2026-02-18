#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <sys/socket.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include "pw_core.h"

#ifndef EP2P_PWNAT_SERVER

typedef struct {
    int fd;
} ep2p_pwnat_s_icmp; // ???

int ep2p_pwnat_servinit(
    ep2p_pwnat_s_icmp *serv,
    const char        *binding_ip,
    unsigned short     binding_port
){

    serv->fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (serv->fd < 0) {
        perror("socket");
        return -1;
    }

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port   = 0;
    inet_pton(AF_INET, binding_ip, &addr.sin_addr);
    if (bind(serv->fd, (struct sockaddr*)&addr, sizeof(addr)) < 0){
        perror("bind");
        return -1;
    }

    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;
    setsockopt(serv->fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    return 0;
}

void ep2p_pwnat_servclose(
    ep2p_pwnat_s_icmp *serv
){
    close(serv->fd);
}

int ep2p_pwnat_ICMPECHO(
    ep2p_pwnat_s_icmp *serv
){
    struct icmphdr     icmp;
    struct sockaddr_in dest;

    dest.sin_family = AF_INET;
    inet_pton(AF_INET, EP2P_PWNAT_FICTIP, &dest.sin_addr);

    icmp.type = ICMP_ECHO;
    icmp.code = 0;
    icmp.un.echo.id = htons(1234);
    icmp.un.echo.sequence = htons(1);
    icmp.checksum = 0;

    icmp.checksum = ep2p_chsum((unsigned short *)&icmp, sizeof(icmp));

    if (sendto(
        serv->fd, 
        &icmp, sizeof(icmp), 0, 
        (struct sockaddr*)&dest, sizeof(dest)
    ) < 0){
        perror("sendto");
        return -1;
    }

    return 0;
}

int ep2p_pwnat_listen(
    ep2p_pwnat_s_icmp       *serv,
    struct sockaddr_storage *out_client
){
    struct sockaddr_in from;
    socklen_t          from_len = sizeof(from);
    u_char             buffer[1024];
    
    ssize_t n = recvfrom(
        serv->fd, 
        buffer, sizeof(buffer), 0, 
        (struct sockaddr *)&from, &from_len
    );
    if (n < 0) return -1;

    struct iphdr *ip = (struct iphdr *)buffer;
    struct icmphdr *icmp = (struct icmphdr *)(buffer + (ip->ihl * 4));

    if (icmp->type != ICMP_TIME_EXCEEDED) return -1;

    memcpy(out_client, &from, sizeof(from));
    return 0;
}

#endif
#define EP2P_PWNAT_SERVER