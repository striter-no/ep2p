#include <esocks/abs_layer.h>
#include <ebinds/udp_binds.h>
#include <netinet/in.h>

#ifndef EP2P_NAT_PUNCH

typedef struct {
    esock_ev_system *evsys;
    esock_abs abs;
    eaddr_t   other_ip;
    eaddr_t   stun_ip;
    eaddr_t   my_ip;
} ep2p_np_client;

int ep2p_np_cli_init(
    ep2p_np_client *cli,
    esock_ev_system *evsys
){
    const esock_vtable UDP_OPT = {
        .create    = udp_create,
        .s_bind    = udp_bind,
        .s_newcli  = udp_newcli,
        .s_recv    = udp_srecv,
        .s_send    = udp_ssend,
        .c_connect = udp_connect,
        .c_recv    = udp_crecv,
        .c_send    = udp_csend
    };

    cli->evsys = evsys;
    esock_abs_init(&cli->abs, evsys, ESOCK_CLIENT);

    // just placeholder address
    esock_abs_set_opts(&cli->abs, UDP_OPT, eaddr_make4(eipv4("127.0.0.1", 9000)));

    return 0;
}

void ep2p_np_cli_end(
    ep2p_np_client *cli
){
    esock_abs_end(&cli->abs);
}

static int wait_imfd(im_fd fd, int events, int timeout){
    struct pollfd fds[1]={{
        .fd = events == POLLIN ? fd.pollin_ev: fd.pollout_ev, .events = POLLIN
    }};
    return poll(fds, 1, timeout);
}

void ep2p_reconnect(
    ep2p_np_client *cli,
    eaddr_t ip
){
    eaddr_netfd(ip, &cli->abs.nfd);
    esock_abs_connect(&cli->abs);
}

void ep2p_np_stun(
    ep2p_np_client *cli,
    eaddr_t stun_ip
){
    
    cli->stun_ip  = stun_ip;

    // 1. Get my own IP, connect to stun
    ep2p_reconnect(cli, stun_ip);
    
    esock_abs_run(&cli->abs);
    esock_wait_events(cli->evsys, -1);

    im_fd *rx_fd = cli->abs.dests[0].rx_fd;
    im_fd *tx_fd = cli->abs.dests[0].tx_fd;

    char addr_buf[INET_ADDRSTRLEN + 6] = {0};
    mfd_write(tx_fd, "", 1);
    wait_imfd(*rx_fd, POLLIN, -1);
    int r = mfd_read(rx_fd, addr_buf, INET_ADDRSTRLEN);

    char ip[INET_ADDRSTRLEN]; unsigned port;
    sscanf(addr_buf, "%[^:]:%u", ip, &port);

    printf("got my addr %s:%u\n", ip, port);
    cli->my_ip = eaddr_make4(
        eipv4(ip, port)
    );
}

int ep2p_np_punch(
    ep2p_np_client *cli,
    eaddr_t other_ip
){
    ep2p_reconnect(cli, other_ip);
    im_fd *rx_fd = cli->abs.dests[0].rx_fd;
    im_fd *tx_fd = cli->abs.dests[0].tx_fd;

    char *punch_msg = "PUNCH";
    char  buf[1024];

    for (int i = 0; i < 10; i++){
        printf("punch attempt %i\n", i);
        mfd_write(tx_fd, punch_msg, strlen(punch_msg));

        if (wait_imfd(*rx_fd, POLLIN, 500) > 0){
            ssize_t n = mfd_read(rx_fd, buf, sizeof(buf) - 1);

            if (n > 0){
                buf[n] = '\0';
                printf("SUCCESS! Got response, message: %s\n", buf);
                mfd_write(tx_fd, "ACK", 3);
                return 0;
            }
        }
    }
    printf("punch failed\n");
    return -1;
}

#endif
#define EP2P_NAT_PUNCH