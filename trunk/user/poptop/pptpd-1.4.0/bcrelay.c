// A broadcast packet repeater.  This packet repeater (currently designed for
// udp packets) will listen for broadcast packets.
// When it receives the packets, it will then re-broadcast the packet.
//
// Written by TheyCallMeLuc(at)yahoo.com.au
// I accept no responsiblity for the function of this program if you
// choose to use it.
// Modified for Poptop by Richard de Vroede <r.devroede@linvision.com>
// Ditto on the no responsibility.
//
// Rewritten by Norbert van Bolhuis <norbert@vanbolhuis.demon.nl> bcrelay (v1.0+)
// now supports/does:
// 1) Relaying from PPP (VPN tunnel) interfaces, hereby creating a virtual
//    LAN (w.r.t. UDP broadcasts) for VPN clients and ethernet PCs
//    belonging/matching the subnet portion of the VPN IP addresses.
//    So now broadcasting to/from all systems of the VPN has been implemented.
//    Note that bcrelay v0.5 only relayed from LAN to VPN clients.
//    It doesn't matter whether the systems on the VPN are on the LAN of the
//    VPN server or have a VPN/PPTP connection (over the internet) to the VPN
//    server. Broadcasts will always be relayed to/from all given interfaces. And
//    as long as the subnet portion of the IP addresses of the systems on the VPN
//    matches, the VPN server will be able to route properly. This means all
//    networking applications/games that rely on a UDP broadcast from one or
//    more PPP (VPN tunnel) interfaces will now see eachother and work over
//    the VPN.
//    Note that it depends on the networking application/game and whoever
//    acts as application/game server/host who is sending (UPD) broadcasts
//    and who is listening.
// 2) UDP broadcasts received on a PPP interface (VPN tunnel) sometimes
//    don't carry the VPN IP address which pptpd provisioned. I've seen
//    this happening on a WinXP SP1 box, especially when the application
//    responsible for the UDP broadcasts isn't aware of the PPP interface.
//    In this case it just uses the LAN IP src address for the IP src
//    address of the inner (GRE encapsulated) IP packet. This breaks
//    the "virtual LAN" and therefore bcrelay, as of this version, changes
//    the src IP address to the VPN IP address (which pptpd provisioned)
//    before relaying.
// 3) To avoid a UDP broadcast loop, bcrelay changes the IP TTL and the
//    UDP checksum (to 1 and 0 respectively) of the UDP broadcasts it relays.
//    No relaying will be done for UDP broadcasts with IP TTL=1 and UDP
//    checksum=0. Could also (mis)use IP identification for this, but IP TTL
//    and UDP chksum combination is expected to work fine.
// 4) bcrelay v0.5 forgot to update IP/UDP checksum when it changed the
//    dest. IP address (e.g. from 192.168.1.255 to 255.255.255.255).
//    Of course as of this version bcrelay always updates the IP/UDP
//    checksum since the IP TTL and src IP address will change also.
// 5) Enhanced the (syslog) debugging capabilities. By default bcrelay will
//    show what it is doing. Bcrelay will syslog the IP interfaces it tries
//    to read/relay UDP broadcasts from/to. These interfaces are called
//    the 'active interfaces', bcrelay will syslog the initial set of active
//    interfaces and whenever the set changes. Currently there is no difference
//    between an incoming interface (given with -i) and an outgoing interface
//    (given with -o), so bcrelay won't show this attribute. Also, bcrelay will
//    syslog a successfully relayed UDP broadcast, including the UDP port numbers,
//    the incoming interface and the interface(s) to which it was successfully
//    relayed. The (new) -n option allows to suppress syslog tracing.
//    If -n is given, bcrelay shows/syslogs nothing, except fatal error
//    messages.
//
// This software is completely free.  You can use and/or modify this
// software to your hearts content.  You are free to redistribute it as
// long as it is accompanied with the source and my credit is included.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef __linux__
#define _GNU_SOURCE 1           /* strdup() prototype, broken arpa/inet.h */
#endif

#ifdef __svr4__
#define __EXTENSIONS__ 1        /* strdup() prototype */
#endif

#ifdef __sgi__
#define _XOPEN_SOURCE 500       /* strdup() prototype */
#endif

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <netdb.h>
#include <unistd.h>
#include <string.h>
#include <libgen.h>
#include <time.h>
#include <sys/time.h>
#include <regex.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netpacket/packet.h>
#include <net/ethernet.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <netinet/tcp.h>
#include <dirent.h>

#include "defaults.h"
#include "our_syslog.h"
#include "our_getopt.h"
#include "pptpd_select_fd_policy.h"
#include "bcrelay_log_policy.h"
#include "bcrelay_daemon_policy.h"
#include "bcrelay_discovery_policy.h"

//#define VERSION "1.0"

/* uncomment if you compile this without poptop's configure script */
//#define HAVE_FORK

/*
 * Value-return macros to fields in the IP PDU header
 */
#define IP_IPPDU_IHL(ippdu)                (*(unsigned char *)(ippdu) & 0x0F)
#define IP_IPPDU_PROTO(ippdu)              (*((unsigned char *)(ippdu) + 9) & 0xFF)

/*
 * Pointer macros to fields in the IP PDU header
 */
#define IP_IPPDU_CHECKSUM_MSB_PTR(ippdu)   ((unsigned char *)(ippdu) + 10 )
#define IP_IPPDU_CHECKSUM_LSB_PTR(ippdu)   ((unsigned char *)(ippdu) + 11 )

#define MAXIF BCRELAY_DISCOVERY_MAX_INTERFACES
#define MAX_SELECT_WAIT 3       // Maximum time (in secs) to wait for input on the socket/interfaces
                                // A time-out triggers the discovery of new interfaces.
#define MAX_NODISCOVER_IFS 12   // Maximum time (in secs) to elaps before a discovery of new
                                // interfaces is triggered. Only when a packet keeps coming in
                                // (this prevents a select time-out) a variable initialized with
                                // this #define becomes 0 and a rediscovery of the interfaces is
                                // triggered.
#define MAX_IFLOGTOSTR 64

/* Local function prototypes */
static void showusage(char *prog);
static void showversion();
#ifndef HAVE_DAEMON
static void my_daemon(int argc, char **argv);
#endif
static void mainloop(int argc, char **argv);

/*
 * Validate an IPv4 UDP datagram before reading fields or changing checksums.
 * Packet sockets may also deliver non-IP traffic and short or fragmented IP
 * packets, so every offset must be checked against captured and declared sizes.
 */
static int
bcrelay_send_error_is_transient(int error_number)
{
  return error_number == EINTR || error_number == ENETDOWN ||
         error_number == ENXIO || error_number == ENOBUFS ||
         error_number == EAGAIN || error_number == EWOULDBLOCK;
}
static int
bcrelay_send_succeeded(ssize_t send_result, size_t packet_len)
{
  return packet_len != 0 && send_result >= 0 &&
         (size_t)send_result == packet_len;
}
static int bcrelay_parse_ipv4_udp_packet(unsigned char *buf, size_t buf_len,
                                         struct iphdr **ip_out,
                                         struct udphdr **udp_out,
                                         size_t *packet_len_out)
{
  struct iphdr *ip;
  struct udphdr *udp;
  size_t ip_header_len;
  size_t ip_packet_len;
  size_t udp_len;

  if (!buf || !ip_out || !udp_out || !packet_len_out ||
      buf_len < sizeof(struct iphdr))
    return 0;

  ip = (struct iphdr *)buf;
  if (ip->version != 4 || ip->protocol != IPPROTO_UDP)
    return 0;

  ip_header_len = (size_t)ip->ihl * 4;
  if (ip_header_len < sizeof(struct iphdr) || ip_header_len > buf_len)
    return 0;

  ip_packet_len = ntohs(ip->tot_len);
  if (ip_packet_len < ip_header_len + sizeof(struct udphdr) ||
      ip_packet_len > buf_len)
    return 0;

  /* Do not interpret a fragment as a complete UDP datagram. */
  if (ntohs(ip->frag_off) & (IP_MF | IP_OFFMASK))
    return 0;

  udp = (struct udphdr *)(buf + ip_header_len);
  udp_len = ntohs(udp->len);
  if (udp_len < sizeof(struct udphdr) ||
      udp_len != ip_packet_len - ip_header_len)
    return 0;

  *ip_out = ip;
  *udp_out = udp;
  *packet_len_out = ip_packet_len;
  return 1;
}


/*
 * struct that keeps track of the interfaces of the system
 * selected upon usage by bcrelay (with -i and -o option).
 * An array of this struct is returned by discoverActiveInterfaces.
 * This array is reset (filled from scratch) each time
 * discoverActiveInterfaces is called.
 */
struct iflist {
//Fix 3mar2003
  //char index;
  int index;
  u_int32_t bcast;
  char ifname[16+1];
  unsigned long ifaddr;
  unsigned long ifdstaddr;
  unsigned long flags1;
};

#define IFLIST_FLAGS1_IF_IS_ETH            0x00000001
#define IFLIST_FLAGS1_IF_IS_PPP            0x00000002
#define IFLIST_FLAGS1_IF_IS_UNKNOWN        0x00000004
#define IFLIST_FLAGS1_CHANGED_INNER_SADDR  0x00010000


/*
 * struct that keeps track of the socket fd's for every interface
 * that is in use (and thus present in iflist).
 * Two permanent arrays of this struct are used, one for the
 * previous/old list and one for the current list.
 */
struct ifsnr {
  int sock_nr;
  int ifindex;
};

static void copy_ifsnr(struct ifsnr *from, struct ifsnr *to);
static int find_sock_nr(struct ifsnr *l, int ifidx);
static int
bcrelay_discovery_ioctl_retry(int socket_fd, unsigned long request,
                              void *argument)
{
  unsigned int retries = 0;
  int result;

  for (;;) {
    result = ioctl(socket_fd, request, argument);
    if (result >= 0)
      return result;
    if (!bcrelay_discovery_should_retry_eintr(errno, retries))
      return result;
    ++retries;
  }
}

struct iflist *discoverActiveInterfaces(int s);
static void bcrelay_discovery_fatal(const char *operation, regex_t *preg,
                                    int regex_ready, struct ifreq *requests);
void ip_update_checksum(unsigned char *ippdu);
static char *IpProtToString( unsigned char prot );
static char *iflistToString( struct iflist *ifp );
static char *iflistLogIToString( struct iflist *ifp, int idx, struct ifsnr *ifnr );
static char *iflistLogRToString( struct iflist *ifp, int idx, struct ifsnr *ifnr );
static int bind_to_iface(int fd, int ifindex);
static int bcrelay_bind_interface_socket(int *socket_fd, int ifindex);

/*
 * This global variable determines whether NVBCR_PRINTF actually
 * displays something. While developping v1.0, NVBCR_PRINTF were
 * printf and a lot of tracing/logging/debugging was done with these.
 * Of course, by default these 'info' messages have been turned off
 * now. Enable by setting variable to 1. Note that output will only
 * appear in non-daemon mode (see also NVBCR_PRINTF).
 */
static int do_org_info_printfs = 0;

static int vnologging = 0;
static int vdaemon = 0;

#define NVBCR_PRINTF( args ) \
 if ((vdaemon == 0) && (do_org_info_printfs == 1)) printf args

static char empty[1] = "";
static char *interfaces;
static char log_interfaces[MAX_IFLOGTOSTR*MAXIF];
static char log_relayed[(MAX_IFLOGTOSTR-1)*MAXIF+81];
static char *ipsec = empty;
static char ipsec_ifname[IFNAMSIZ];
static struct in_addr ipsec_broadcast;

static void showusage(char *prog)
{
        printf("\nBCrelay v%s\n\n", VERSION);
        printf("A broadcast packet repeater. This packet repeater (currently designed for udp packets) will listen\n");
        printf(" for broadcast packets. When it receives the packets, it will then re-broadcast the packet.\n\n");
        printf("Usage: %s [options], where options are:\n\n", prog);
        printf(" [-d] [--daemon]           Run as daemon.\n");
        printf(" [-h] [--help]             Displays this help message.\n");
        printf(" [-i] [--incoming <ifin>]  Defines from which interface broadcasts will be relayed.\n");
        printf(" [-n] [--nolog]            No logging/tracing to /var/log/messages.\n");
        printf(" [-o] [--outgoing <ifout>] Defines to which interface broadcasts will be relayed.\n");
        printf(" [-s] [--ipsec <arg>]      Defines an ipsec tunnel to be relayed to.\n");
        printf("                           Since ipsec tunnels terminate on the same interface, we need to define the broadcast\n");
        printf("                           address of the other end-point of the tunnel.  This is done as ipsec0:x.x.x.255\n");
        printf(" [-v] [--version]          Displays the BCrelay version number.\n");
        printf("\nLog messages and debugging go to syslog as DAEMON.\n\n");
        printf("\nInterfaces can be specified as regexpressions, ie. ppp[0-9]+\n\n");
}

static void showversion()
{
        printf("BCrelay v%s\n", VERSION);
}

#ifndef HAVE_DAEMON
static void my_daemon(int argc, char **argv)
{
        pid_t pid;
#ifndef BCRELAY_BIN
/* Need a smart way to locate the binary -rdv */
#define BCRELAY_BIN argv[0]
#endif
#ifndef HAVE_FORK
        /* uClinux has no fork(); rebuild argv without relying on -d's spelling. */
        char **new_argv;
        extern char **environ;
        int fdr;
        int saved_errno;
        int status_pipe[2];
        int status_flags;
        int child_errno;
        int status_result;

        if (bcrelay_build_daemon_child_argv(argc, argv, BCRELAY_BIN,
                                            &new_argv) != 0) {
                saved_errno = errno;
                syslog(LOG_ERR, "Unable to prepare daemon arguments (errno=%d)",
                       saved_errno);
                exit(1);
        }

        fdr = open("/dev/null", O_RDONLY);
        if (fdr < 0) {
                saved_errno = errno;
                free(new_argv);
                syslog(LOG_ERR, "Unable to open /dev/null (errno=%d)",
                       saved_errno);
                exit(1);
        }
        if (fdr != 0) {
                if (dup2(fdr, 0) < 0) {
                        saved_errno = errno;
                        close(fdr);
                        free(new_argv);
                        syslog(LOG_ERR, "Unable to redirect stdin (errno=%d)",
                               saved_errno);
                        exit(1);
                }
                close(fdr);
        }

        if (pipe(status_pipe) < 0) {
                saved_errno = errno;
                free(new_argv);
                syslog(LOG_ERR, "Unable to create daemon status pipe (errno=%d)",
                       saved_errno);
                exit(1);
        }
        status_flags = fcntl(status_pipe[1], F_GETFD);
        if (status_flags < 0 ||
            fcntl(status_pipe[1], F_SETFD, status_flags | FD_CLOEXEC) < 0) {
                saved_errno = errno;
                close(status_pipe[0]);
                close(status_pipe[1]);
                free(new_argv);
                syslog(LOG_ERR, "Unable to protect daemon status pipe (errno=%d)",
                       saved_errno);
                exit(1);
        }

        syslog(LOG_DEBUG, "Option parse OK, re-execing as daemon");
        fflush(stderr);
        if ((pid = vfork()) == 0) {
                close(status_pipe[0]);
                if (setsid() < 0) {
                        child_errno = errno;
                        bcrelay_daemon_write_child_status(status_pipe[1],
                                                          child_errno);
                        _exit(1);
                }
                if (chdir("/") < 0) {
                        child_errno = errno;
                        bcrelay_daemon_write_child_status(status_pipe[1],
                                                          child_errno);
                        _exit(1);
                }
                umask(0);
                /* FD_CLOEXEC makes EOF on the status pipe mean exec succeeded. */
                execve(BCRELAY_BIN, new_argv, environ);
                child_errno = errno;
                bcrelay_daemon_write_child_status(status_pipe[1], child_errno);
                _exit(127);
        } else if (pid > 0) {
                close(status_pipe[1]);
                status_result = bcrelay_daemon_read_fork_status(status_pipe[0],
                                                                &child_errno);
                saved_errno = errno;
                close(status_pipe[0]);
                free(new_argv);
                if (status_result == 0) {
                        syslog(LOG_DEBUG, "Re-executed daemon child");
                        exit(0);
                }
                if (status_result > 0) {
                        syslog(LOG_ERR,
                               "Daemon child failed before exec (errno=%d)",
                               child_errno);
                } else {
                        syslog(LOG_ERR,
                               "Unable to confirm daemon child exec (errno=%d)",
                               saved_errno);
                }
                exit(1);
        } else {
                saved_errno = errno;
                close(status_pipe[0]);
                close(status_pipe[1]);
                free(new_argv);
                syslog(LOG_ERR, "Error vforking (errno=%d)", saved_errno);
                exit(1);
        }
#else
        int status_pipe[2];
        int child_errno;
        int status_result;
        int saved_errno;

        /*
         * Do not report daemon startup success merely because fork() worked.
         * The parent waits until the child has completed setsid() and chdir(),
         * or receives the exact setup errno from the child.
         */
        if (pipe(status_pipe) < 0) {
                saved_errno = errno;
                syslog(LOG_ERR, "Unable to create daemon status pipe (errno=%d)",
                       saved_errno);
                _exit(1);
        }

        pid = fork();
        if (pid < 0) {
                saved_errno = errno;
                close(status_pipe[0]);
                close(status_pipe[1]);
                syslog(LOG_ERR, "Error forking (errno=%d)", saved_errno);
                _exit(1);
        }
        if (pid > 0) {
                close(status_pipe[1]);
                status_result = bcrelay_daemon_read_child_status(status_pipe[0],
                                                                 &child_errno);
                saved_errno = errno;
                close(status_pipe[0]);
                if (status_result == 0) {
                        syslog(LOG_DEBUG, "Daemon child completed setup");
                        _exit(0);
                }
                if (status_result > 0) {
                        syslog(LOG_ERR,
                               "Daemon child setup failed (errno=%d)",
                               child_errno);
                } else {
                        syslog(LOG_ERR,
                               "Unable to confirm daemon child setup (errno=%d)",
                               saved_errno);
                }
                _exit(1);
        }

        close(status_pipe[0]);
        syslog(LOG_DEBUG, "Running as child");
        if (setsid() < 0) {
                child_errno = errno;
                bcrelay_daemon_write_child_status(status_pipe[1], child_errno);
                _exit(1);
        }
        if (chdir("/") < 0) {
                child_errno = errno;
                bcrelay_daemon_write_child_status(status_pipe[1], child_errno);
                _exit(1);
        }
        umask(0);
        if (bcrelay_daemon_write_child_status(status_pipe[1], 0) != 0) {
                _exit(1);
        }
        close(status_pipe[1]);
#endif
}
#endif

int main(int argc, char **argv) {
  /* command line options */
  int c;
  int daemon_child = 0;
  char *ifout = empty;
  char *ifin = empty;

#ifndef BCRELAY
  fprintf(stderr,
          "bcrelay: pptpd was compiled without support for bcrelay, exiting.\n"
          "         run configure --with-bcrelay, make, and install.\n");
  exit(1);
#endif

        /* open a connection to the syslog daemon */
        openlog("bcrelay", LOG_PID, PPTP_FACILITY);

  while (1) {
                int option_index = 0;

                static struct option long_options[] =
                {
                        {"nolog", 0, 0, 0},
                        {"daemon", 0, 0, 0},
                        {"help", 0, 0, 0},
                        {"incoming", 1, 0, 0},
                        {"outgoing", 1, 0, 0},
                        {"ipsec", 1, 0, 0},
                        {"version", 0, 0, 0},
                        {"bcrelay-daemon-child", 0, 0, 'D'},
                        {0, 0, 0, 0}
                };

                c = getopt_long(argc, argv, "ndhi:o:s:v", long_options, &option_index);
                if (c == -1)
                        break;
                /* convert long options to short form */
                if (c == 0)
                        c = "ndhiosv"[option_index];
                switch (c) {
                case 'n':
                        vnologging = 1;
                        break;
                case 'd':
                        vdaemon = 1;
                        break;
                case 'D':
                        daemon_child = 1;
                        break;
                case 'h':
                        showusage(argv[0]);
                        return 0;
                case 'i': {
                        char *value = strdup(optarg);
                        if (value == NULL) {
                                syslog(LOG_ERR, "Unable to allocate incoming interface filter");
                                return 1;
                        }
                        if (ifin != empty)
                                free(ifin);
                        ifin = value;
                        break;
                }
                case 'o': {
                        char *value = strdup(optarg);
                        if (value == NULL) {
                                syslog(LOG_ERR, "Unable to allocate outgoing interface filter");
                                return 1;
                        }
                        if (ifout != empty)
                                free(ifout);
                        ifout = value;
                        break;
                }
                case 's': {
                        char *value = strdup(optarg);
                        if (value == NULL) {
                                syslog(LOG_ERR, "Unable to allocate IPsec endpoint");
                                return 1;
                        }
                        if (!bcrelay_parse_ipsec_option(value, ipsec_ifname,
                                                        sizeof(ipsec_ifname),
                                                        &ipsec_broadcast)) {
                                syslog(LOG_ERR, "Bad IPsec endpoint syntax: %s", value);
                                fprintf(stderr, "\nBad IPsec endpoint syntax: %s\n", value);
                                free(value);
                                return 1;
                        }
                        if (ipsec != empty)
                                free(ipsec);
                        ipsec = value;
                        break;
                }
                case 'v':
                        showversion();
                        return 0;
                default:
                        showusage(argv[0]);
                        return 1;
                }
  }
  if (ifin == empty || ifin[0] == '\0') {
       syslog(LOG_INFO,"Incoming interface required!");
       showusage(argv[0]);
       _exit(1);
  }
  if (ifout[0] == '\0' && ipsec == empty) {
       syslog(LOG_INFO,"Listen-mode or outgoing or IPsec interface required!");
       showusage(argv[0]);
       _exit(1);
  } else {
        if (bcrelay_create_interface_filter(ifin, ifout, &interfaces) != 0) {
                syslog(LOG_ERR, "Unable to allocate interface filter (errno=%d)", errno);
                return 1;
        }
  }

  // If specified, become Daemon.
  if (vdaemon) {
#if HAVE_DAEMON
    int daemon_error;
    int daemon_status;

    closelog();
    if (freopen("/dev/null", "r", stdin) == NULL) {
      syslog(LOG_ERR, "failed to reopen stdin");
    }
    /* set noclose, we want stdout/stderr still attached if we can */
    daemon_status = bcrelay_daemonize_checked(daemon, &daemon_error);
    /* Re-open syslog in both the detached child and the failure path. */
    openlog("bcrelay", LOG_PID, PPTP_FACILITY);
    if (daemon_status != 0) {
      errno = daemon_error;
      syslog_perror("daemon");
      closelog();
      return 1;
    }
    /* returns to child only */
    /* pid will have changed */
#else   /* !HAVE_DAEMON */
    if (!daemon_child)
      my_daemon(argc, argv);
    /* The uClinux re-exec marks its child to avoid recursive daemonization. */
#endif
  } else {
    syslog(LOG_INFO, "Running as child\n");
  }
  mainloop(argc,argv);
  _exit(0);
}

static void mainloop(int argc, char **argv)
{
  socklen_t salen = sizeof(struct sockaddr_ll);
  int i, s, rcg, j, no_discifs_cntr, ifs_change, max_nfds;
  int logstr_cntr;
  struct iflist *iflist = NULL;         // Initialised after the 1st packet
  struct sockaddr_ll sa;
  fd_set sock_set;
  struct timeval time_2_wait;
  static struct ifsnr old_ifsnr[MAXIF+1]; // Old iflist to socket fd's mapping list
  static struct ifsnr cur_ifsnr[MAXIF+1]; // Current iflist to socket fd's mapping list
  union {
    struct iphdr ip_header_alignment;
    struct udphdr udp_header_alignment;
    unsigned char bytes[1518];
  } packet_buf;
  char *logstr = empty;

  no_discifs_cntr = MAX_NODISCOVER_IFS;
  ifs_change = 0;

  /*
   * Open general ethernet socket, only used to discover interfaces.
   */
  if ((s = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_ALL))) < 0) {
    syslog(LOG_ERR, "%s: Error creating interface-discovery socket (errno=%d)",
           *argv, errno);
    exit(1);
  }


  /*
   * Discover interfaces (initial set) and create a dedicated socket bound to the interface
   */
  memset(old_ifsnr, -1, sizeof(old_ifsnr));
  memset(cur_ifsnr, -1, sizeof(cur_ifsnr));
  iflist = discoverActiveInterfaces(s);
  for (i=0; iflist[i].index; ++i) {
    int bind_status;

    if ((cur_ifsnr[i].sock_nr = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_ALL))) < 0) {
      syslog(LOG_ERR, "mainloop: Error, socket error! (rv=%d, errno=%d)", cur_ifsnr[i].sock_nr, errno);
      exit(1);
    }
    bind_status = bcrelay_bind_interface_socket(&cur_ifsnr[i].sock_nr,
                                                 iflist[i].index);
    if (bind_status < 0)
      exit(1);
    if (bind_status > 0)
      continue;
    cur_ifsnr[i].ifindex = iflist[i].index;
  }
  NVBCR_PRINTF(("Displaying INITIAL active interfaces..\n"));
  if (vnologging == 0) {
    logstr = log_interfaces;
    logstr_cntr = sprintf(logstr, "Initial active interfaces: ");
    logstr += logstr_cntr;
  }
  for (i = 0; iflist[i].index; i++)
  {
    if (cur_ifsnr[i].sock_nr < 0)
      continue;
    NVBCR_PRINTF(("\t\tactive interface number: %d, if=(%s), sock_nr=%d\n", i, iflistToString(&(iflist[i])), cur_ifsnr[i].sock_nr));
    if (vnologging == 0) {
      logstr_cntr = sprintf(logstr, "%s ", iflistLogIToString(&(iflist[i]), i, &(cur_ifsnr[i])));
      logstr += logstr_cntr;
    }
  }
  if (vnologging == 0) syslog(LOG_INFO, "%s", log_interfaces);

  // Main loop
  while (1)
  {

    /* 
     * Check all (interface) sockets for incoming packets
     */
    FD_ZERO(&sock_set);
    max_nfds = 0;
    for (i=0; iflist[i].index; ++i)
    {
      if (cur_ifsnr[i].sock_nr >= 0) {
        if (pptpd_select_add_fd(&sock_set,
                                cur_ifsnr[i].sock_nr, &max_nfds) != 0) {
          syslog(LOG_ERR,
                 "mainloop: socket descriptor %d exceeds select fd_set capacity %d",
                 cur_ifsnr[i].sock_nr, FD_SETSIZE);
          exit(1);
        }
      }
    }

    /*
     * Don't wait more than MAX_SELECT_WAIT seconds
     */
    time_2_wait.tv_sec = MAX_SELECT_WAIT;
    time_2_wait.tv_usec = 0L;

    /* select on sockets */
    rcg = select(max_nfds, &sock_set, (fd_set *) NULL,(fd_set *) NULL, &time_2_wait);

    if (rcg < 0)
    {
      syslog(LOG_ERR, "Error, select error! (rv=%d, errno=%d)", rcg, errno);
      exit(1);
    }

    if (rcg == 0)
    {
      /* TimeOut, rediscover interfaces */
      NVBCR_PRINTF(("Select timeout, rediscover interfaces\n"));
      copy_ifsnr(cur_ifsnr, old_ifsnr);
      memset(cur_ifsnr, -1, sizeof(cur_ifsnr));
      iflist = discoverActiveInterfaces(s);
      /*
       * Build new cur_ifsnr list.
       * Make iflist[i] correspond with cur_ifsnr[i], so iflist[i].index == cur_ifsnr[i].ifindex
       * The old list (old_ifsnr) is used to compare.
       */
      for (i=0; iflist[i].index; ++i) {
        /* check to see if it is a NEW interface */
        int fsnr = find_sock_nr(old_ifsnr, iflist[i].index);
          int bind_status;
        if (fsnr == -1) {
          /* found new interface, open dedicated socket and bind it to the interface */
          if ((cur_ifsnr[i].sock_nr = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_ALL))) < 0) {
            syslog(LOG_ERR, "mainloop: Error, socket error! (rv=%d, errno=%d)", cur_ifsnr[i].sock_nr, errno);
            exit(1);
          }
          bind_status = bcrelay_bind_interface_socket(&cur_ifsnr[i].sock_nr,
                                                       iflist[i].index);
          ifs_change = 1;
          if (bind_status < 0)
            exit(1);
          if (bind_status > 0)
            continue;
        }
        else
        {
          /*
           * not a new interface, socket already openen, interface already
           * bound. Update cur_ifsnr.
           */
          cur_ifsnr[i].sock_nr = fsnr;
        }
        cur_ifsnr[i].ifindex = iflist[i].index;
      }
      /* Close disappeared interfaces */
      for (i=0; i<MAXIF; ++i)
      {
        if ((old_ifsnr[i].sock_nr != -1) && (old_ifsnr[i].ifindex != -1) &&
            (find_sock_nr(cur_ifsnr, old_ifsnr[i].ifindex) == -1)) {
          NVBCR_PRINTF(("Closing an interface (it disappeared), namely: (s_nr=%d, ifidx=%d)\n", old_ifsnr[i].sock_nr, old_ifsnr[i].ifindex));
          close(old_ifsnr[i].sock_nr);
          old_ifsnr[i].sock_nr = -1;
          old_ifsnr[i].ifindex = -1;
          ifs_change = 1;
        }
      }
      if (ifs_change == 1)
      {
        NVBCR_PRINTF(("Active interface set changed --> displaying current active interfaces..\n"));
        if (vnologging == 0) {
          logstr = log_interfaces;
          logstr_cntr = sprintf(logstr, "Active interface set changed to: ");
          logstr += logstr_cntr;
        }
        for (i = 0; iflist[i].index; i++)
        {
          if (cur_ifsnr[i].sock_nr < 0)
            continue;
          NVBCR_PRINTF(("\t\tactive interface number: %d, if=(%s), sock_nr=%d\n", i, iflistToString(&(iflist[i])), cur_ifsnr[i].sock_nr));
          if (vnologging == 0) {
            logstr_cntr = sprintf(logstr, "%s ", iflistLogIToString(&(iflist[i]), i, &(cur_ifsnr[i])));
            logstr += logstr_cntr;
          }
        }
        if (vnologging == 0) syslog(LOG_INFO, "%s", log_interfaces);
        ifs_change = 0;
      }
      continue;
    }

    if (rcg > 0)
    {
      /* rcg interfaces have pending input */
      for (i=0; ((iflist[i].index != 0) && (rcg > 0)); ++i)
      {
        if ((cur_ifsnr[i].sock_nr != -1) && (FD_ISSET(cur_ifsnr[i].sock_nr,&sock_set)))
        {
          /* Valid socket number and pending input, let's read */
          int rlen;
          struct iphdr *ip;
          struct udphdr *udp;
          size_t packet_len;

          rlen = read(cur_ifsnr[i].sock_nr, packet_buf.bytes, sizeof(packet_buf.bytes));
          rcg -= 1;
          if (rlen <= 0 ||
              !bcrelay_parse_ipv4_udp_packet(packet_buf.bytes, (size_t)rlen,
                                             &ip, &udp, &packet_len)) {
            NVBCR_PRINTF(("Ignoring malformed or non-IPv4 UDP packet\n"));
            continue;
          }

          NVBCR_PRINTF(("IP_Packet=(tot_len=%d, id=%02x%02x, ttl=%d, prot=%s, src_ip=%d.%d.%d.%d, dst_ip=%d.%d.%d.%d) (on if: %d/%d) ",
                        ntohs(ip->tot_len), (ntohs(ip->id))>>8,
                        (ntohs(ip->id))&0x00ff, ip->ttl,
                        IpProtToString(ip->protocol),
                        (ntohl(ip->saddr))>>24, ((ntohl(ip->saddr))&0x00ff0000)>>16,
                        ((ntohl(ip->saddr))&0x0000ff00)>>8, (ntohl(ip->saddr))&0x000000ff,
                        (ntohl(ip->daddr))>>24, ((ntohl(ip->daddr))&0x00ff0000)>>16,
                        ((ntohl(ip->daddr))&0x0000ff00)>>8, (ntohl(ip->daddr))&0x000000ff,
                        i, iflist[i].index));

          if (((ntohl(ip->daddr) & 0x000000ff) == 0x000000ff) &&
              (ip->ttl != 1) && (udp->check != 0))
          {
            int nrsent;
            int ifindex_to_exclude = iflist[i].index;
            int relayed_any = 0;

            NVBCR_PRINTF(("is an UDP BROADCAST (dstPort=%d, srcPort=%d) (with TTL!=1 and UDP_CHKSUM!=0)\n\n",
                           ntohs(udp->dest), ntohs(udp->source)));
            if (vnologging == 0) {
              logstr = log_relayed;
              logstr_cntr = sprintf(logstr, "UDP_BroadCast(sp=%d,dp=%d) from: %s relayed to: ", ntohs(udp->source),
                                    ntohs(udp->dest), iflistLogRToString(&(iflist[i]), i, &(cur_ifsnr[i])));
              logstr += logstr_cntr;
            }

            /* going to relay a broadcast packet on all the other interfaces */
            for (j=0; iflist[j].index; ++j)
            {
              int prepare_ipp = 0; // Changing the incoming UDP broadcast needs to be done once

              /* A bind race can leave a discovered slot without a socket. */
              if (!bcrelay_packet_socket_is_active(cur_ifsnr[j].sock_nr))
                continue;

              if (iflist[j].index != ifindex_to_exclude)
              {
                NVBCR_PRINTF(("Going to sent UDP Broadcast on interface: %s, sock_nr=%d\n", iflistToString(&(iflist[j])), cur_ifsnr[j].sock_nr));

                memset(&sa, 0, salen);

                sa.sll_family          = AF_PACKET;
                sa.sll_ifindex = iflist[j].index; /* Must be the SIOCGIFINDEX number */
                // Set the outgoing hardware address to 1's.  True Broadcast
                sa.sll_addr[0] = sa.sll_addr[1] = sa.sll_addr[2] = sa.sll_addr[3] = 0xff;
                sa.sll_addr[4] = sa.sll_addr[5] = sa.sll_addr[6] = sa.sll_addr[7] = 0xff;
                sa.sll_halen = 6;

                /*
                 * htons(ETH_P_IP) is necessary otherwise sendto will
                 * succeed but no packet is actually sent on the wire (this
                 * was the case for PPP interfaces, for ETH interfaces an unknown
                 * LAN frame is sent if htons(ETH_P_IP) is not set as protocol).
                 */
                sa.sll_protocol = htons(ETH_P_IP); /* ETH_P_PPP_MP */

                if (prepare_ipp == 0) {
                  // change TimeToLive to 1, This is to avoid loops, bcrelay will *NOT* relay
                  // anything with TTL==1.
                  ip->ttl = 1;
  
                  // The CRC gets broken here when sending over ipsec tunnels but that
                  // should not matter as we reassemble the packet at the other end.
                  ip->daddr = iflist[j].bcast;
  
                  // check IP srcAddr (on some winXP boxes it is found to be
                  // different from the configured ppp address).
                  // Only do this for PPP interfaces.
                  if ((iflist[i].flags1 & IFLIST_FLAGS1_IF_IS_PPP) &&
                      (ntohl(ip->saddr) != iflist[i].ifdstaddr))
                  {
                    ip->saddr = htonl(iflist[i].ifdstaddr);
                    iflist[i].flags1 |= IFLIST_FLAGS1_CHANGED_INNER_SADDR;
                  }
  
                  // Update IP checkSum (TTL and src/dest IP Address might have changed)
                  ip_update_checksum((unsigned char *)ip);
                  /* Disable upper layer checksum. */
                  udp->check = 0;

                  prepare_ipp = 1;
                }

                /*
                 * The beauty of sending IP packets on a PACKET socket of type SOCK_DGRAM is that
                 * there is no need to concern about the physical/link layer header because it is
                 * filled in automatically (based on the contents of sa).
                 */
                nrsent = sendto(cur_ifsnr[j].sock_nr, ip, packet_len, MSG_DONTWAIT|MSG_DONTROUTE, (struct sockaddr *)&sa, salen);
                if (nrsent < 0)
                {
                  int send_errno = errno;
                  if (!bcrelay_send_error_is_transient(send_errno)) {
                    syslog(LOG_ERR, "mainloop: Error, sendto failed! (rv=%d, errno=%d)",
                           nrsent, send_errno);
                    exit(1);
                  }
                  if (send_errno == ENETDOWN) {
                    syslog(LOG_NOTICE, "ignored ENETDOWN from sendto(), a network interface was going down?");
                  } else if (send_errno == ENXIO) {
                    syslog(LOG_NOTICE, "ignored ENXIO from sendto(), a network interface went down?");
                  } else if (send_errno == ENOBUFS) {
                    syslog(LOG_NOTICE, "ignored ENOBUFS from sendto(), temporary shortage of buffer memory");
                  } else {
                    syslog(LOG_NOTICE, "ignored transient sendto error (errno=%d)", send_errno);
                  }
                  continue;
                }
                if (!bcrelay_send_succeeded((ssize_t)nrsent, packet_len)) {
                  syslog(LOG_ERR, "mainloop: incomplete sendto result (rv=%d, expected=%u)",
                         nrsent, (unsigned int)packet_len);
                  continue;
                }
                NVBCR_PRINTF(("Successfully relayed %d bytes \n", nrsent));
                if (vnologging == 0) {
                  logstr_cntr = sprintf(logstr, "%s ", iflistLogRToString(&(iflist[j]), j, &(cur_ifsnr[j])));
                  logstr += logstr_cntr;
                }
                relayed_any = 1;
              }
            }
            if (vnologging == 0 && relayed_any)
              syslog(LOG_INFO, "%s", log_relayed);
          } else {
            NVBCR_PRINTF(("is NOT an UDP BROADCAST (with TTL!=1 and UDP_CHKSUM!=0)\n\n"));
          }
        }
      }
      /*
       * Don't forget to discover new interfaces if we keep getting
       * incoming packets (on an already discovered interface).
       */
      if (no_discifs_cntr == 0)
      {
        no_discifs_cntr = MAX_NODISCOVER_IFS;

        /* no_discifs_cntr became 0, rediscover interfaces */
        NVBCR_PRINTF(("no_discifs_cntr became 0, rediscover interfaces\n"));
        copy_ifsnr(cur_ifsnr, old_ifsnr);
        memset(cur_ifsnr, -1, sizeof(cur_ifsnr));
        iflist = discoverActiveInterfaces(s);
        /*
         * Build new cur_ifsnr list.
         * Make iflist[i] correspond with cur_ifsnr[i], so iflist[i].index == cur_ifsnr[i].ifindex
         * The old list (old_ifsnr) is used to compare.
         */
        for (i=0; iflist[i].index; ++i) {
          /* check to see if it is a NEW interface */
          int fsnr = find_sock_nr(old_ifsnr, iflist[i].index);
          int bind_status;
          if (fsnr == -1) {
            /* found new interface, open dedicated socket and bind it to the interface */
            if ((cur_ifsnr[i].sock_nr = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_ALL))) < 0) {
              syslog(LOG_ERR, "mainloop: Error, socket error! (rv=%d, errno=%d)", cur_ifsnr[i].sock_nr, errno);
              exit(1);
            }
            bind_status = bcrelay_bind_interface_socket(&cur_ifsnr[i].sock_nr,
                                                         iflist[i].index);
            ifs_change = 1;
            if (bind_status < 0)
              exit(1);
            if (bind_status > 0)
              continue;
          }
          else
          {
            /*
             * not a new interface, socket already openen, interface already
             * bound. Update cur_ifsnr.
             */
            cur_ifsnr[i].sock_nr = fsnr;
          }
          cur_ifsnr[i].ifindex = iflist[i].index;
        }
        /* Close disappeared interfaces */
        for (i=0; i<MAXIF; ++i)
        {
          if ((old_ifsnr[i].sock_nr != -1) && (old_ifsnr[i].ifindex != -1) &&
              (find_sock_nr(cur_ifsnr, old_ifsnr[i].ifindex) == -1)) {
            NVBCR_PRINTF(("Closing an interface (it disappeared), namely: (s_nr=%d, ifidx=%d)\n", old_ifsnr[i].sock_nr, old_ifsnr[i].ifindex));
            close(old_ifsnr[i].sock_nr);
            old_ifsnr[i].sock_nr = -1;
            old_ifsnr[i].ifindex = -1;
            ifs_change = 1;
          }
        }
        if (ifs_change == 1)
        {
          NVBCR_PRINTF(("Active interface set changed --> displaying current active interfaces..\n"));
          if (vnologging == 0) {
            logstr = log_interfaces;
            logstr_cntr = sprintf(logstr, "Active interface set changed to: ");
            logstr += logstr_cntr;
          }
          for (i = 0; iflist[i].index; i++)
          {
            if (cur_ifsnr[i].sock_nr < 0)
              continue;
            NVBCR_PRINTF(("\t\tactive interface number: %d, if=(%s), sock_nr=%d\n", i, iflistToString(&(iflist[i])), cur_ifsnr[i].sock_nr));
            if (vnologging == 0) {
              logstr_cntr = sprintf(logstr, "%s ", iflistLogIToString(&(iflist[i]), i, &(cur_ifsnr[i])));
              logstr += logstr_cntr;
            }
          }
          if (vnologging == 0) syslog(LOG_INFO, "%s", log_interfaces);
          ifs_change = 0;
        }
      }
      else
      {
        no_discifs_cntr -= MAX_SELECT_WAIT;
      }
    }
  }
}

// Discover active interfaces
struct iflist *
discoverActiveInterfaces(int s) {
  static struct iflist iflist[MAXIF+1];         // Allow for MAXIF interfaces.
  static struct ifconf ifs;
  size_t ifconf_capacity = (MAXIF + 1U) * sizeof(struct ifreq);
  int i, cntr = 0;
  int regex_status;
  int is_ipsec_interface;
  regex_t preg;
  struct ifreq ifrflags, ifr;
  struct sockaddr_in *sin;

  memset(iflist, 0, sizeof(iflist));
  memset(&ifs, 0, sizeof(ifs));

  if (s < 0 || interfaces == NULL) {
    errno = EINVAL;
    syslog(LOG_ERR, "discoverActiveInterfaces: invalid socket or interface filter");
    exit(1);
  }

  if (regcomp(&preg, interfaces, REG_ICASE|REG_EXTENDED) != 0) {
    errno = EINVAL;
    syslog(LOG_ERR, "discoverActiveInterfaces: unable to compile interface filter");
    exit(1);
  }

  ifs.ifc_len = (int)ifconf_capacity;
  ifs.ifc_req = malloc(ifconf_capacity);
  if (ifs.ifc_req == NULL)
    bcrelay_discovery_fatal("malloc(SIOCGIFCONF)", &preg, 1, NULL);

  if (bcrelay_discovery_ioctl_retry(s, SIOCGIFCONF, &ifs) < 0)
    bcrelay_discovery_fatal("SIOCGIFCONF", &preg, 1, ifs.ifc_req);
  if (!bcrelay_ifconf_result_valid(0, ifs.ifc_len, ifconf_capacity,
                                   sizeof(struct ifreq))) {
    errno = EIO;
    bcrelay_discovery_fatal("invalid SIOCGIFCONF result", &preg, 1,
                            ifs.ifc_req);
  }
  if (!bcrelay_ifconf_result_within_limit(ifs.ifc_len, sizeof(struct ifreq))) {
    errno = EOVERFLOW;
    bcrelay_discovery_fatal("interface count exceeds relay capacity", &preg,
                            1, ifs.ifc_req);
  }

  for (i = 0; (size_t)i * sizeof(struct ifreq) < (size_t)ifs.ifc_len &&
              cntr < MAXIF; i++) {
    is_ipsec_interface = bcrelay_is_explicit_ipsec_interface(
        ifs.ifc_req[i].ifr_name, ipsec != empty ? ipsec_ifname : NULL);
    regex_status = regexec(&preg, ifs.ifc_req[i].ifr_name, 0, NULL, 0);
    if (regex_status == 0 && !is_ipsec_interface) {
      /*
       * Get interface flags and check status and type.
       */
      memset(&ifrflags, 0, sizeof(ifrflags));
      memcpy(ifrflags.ifr_name, ifs.ifc_req[i].ifr_name,
             sizeof(ifrflags.ifr_name));
      if (bcrelay_discovery_ioctl_retry(s, SIOCGIFFLAGS, &ifrflags) < 0) {
        int saved_errno = errno;
        if (bcrelay_discovery_ioctl_error_is_transient(saved_errno)) {
          syslog(LOG_DEBUG, "SIOCGIFFLAGS skipped for changing interface %s (errno=%d)",
                 ifs.ifc_req[i].ifr_name, saved_errno);
          memset(&iflist[cntr], 0, sizeof(iflist[cntr]));
          continue;
        }
        errno = saved_errno;
        bcrelay_discovery_fatal("SIOCGIFFLAGS", &preg, 1, ifs.ifc_req);
      }

      if (ifrflags.ifr_flags & IFF_UP) {
        /* Resolve the interface index before publishing the entry. */
        memset(&ifr, 0, sizeof(ifr));
        memcpy(ifr.ifr_name, ifs.ifc_req[i].ifr_name, sizeof(ifr.ifr_name));
      if (bcrelay_discovery_ioctl_retry(s, SIOCGIFINDEX, &ifr) < 0) {
        int saved_errno = errno;
        if (bcrelay_discovery_ioctl_error_is_transient(saved_errno)) {
          syslog(LOG_DEBUG, "SIOCGIFINDEX skipped for changing interface %s (errno=%d)",
                 ifs.ifc_req[i].ifr_name, saved_errno);
          memset(&iflist[cntr], 0, sizeof(iflist[cntr]));
          continue;
        }
        errno = saved_errno;
        bcrelay_discovery_fatal("SIOCGIFINDEX", &preg, 1, ifs.ifc_req);
      }
        if (ifr.ifr_ifindex <= 0) {
          memset(&iflist[cntr], 0, sizeof(iflist[cntr]));
          continue;
        }
        iflist[cntr].index = ifr.ifr_ifindex;

        memcpy(iflist[cntr].ifname, ifs.ifc_req[i].ifr_name,
               sizeof(iflist[cntr].ifname) - 1);
        iflist[cntr].ifname[sizeof(iflist[cntr].ifname)-1] = 0;

        memset(&ifr, 0, sizeof(ifr));
        ifr.ifr_addr.sa_family = AF_INET;
        strncpy(ifr.ifr_name, iflist[cntr].ifname,
                sizeof(ifr.ifr_name) - 1);
      if (bcrelay_discovery_ioctl_retry(s, SIOCGIFADDR, (char *)&ifr) < 0) {
        int saved_errno = errno;
        if (bcrelay_discovery_ioctl_error_is_transient(saved_errno)) {
          syslog(LOG_DEBUG, "SIOCGIFADDR skipped for changing interface %s (errno=%d)",
                 iflist[cntr].ifname, saved_errno);
          memset(&iflist[cntr], 0, sizeof(iflist[cntr]));
          continue;
        }
        errno = saved_errno;
        bcrelay_discovery_fatal("SIOCGIFADDR", &preg, 1, ifs.ifc_req);
      }
        sin = (struct sockaddr_in *)&ifr.ifr_addr;
        iflist[cntr].ifaddr = ntohl(sin->sin_addr.s_addr);

        iflist[cntr].flags1 = 0;
        if (ifrflags.ifr_flags & IFF_POINTOPOINT) {
          memset(&ifr, 0, sizeof(ifr));
          ifr.ifr_addr.sa_family = AF_INET;
          strncpy(ifr.ifr_name, iflist[cntr].ifname,
                  sizeof(ifr.ifr_name) - 1);
          if (bcrelay_discovery_ioctl_retry(s, SIOCGIFDSTADDR, (char *)&ifr) < 0) {
            int saved_errno = errno;
            if (bcrelay_discovery_ioctl_error_is_transient(saved_errno)) {
              syslog(LOG_DEBUG,
                     "SIOCGIFDSTADDR skipped for changing interface %s (errno=%d)",
                     iflist[cntr].ifname, saved_errno);
              memset(&iflist[cntr], 0, sizeof(iflist[cntr]));
              continue;
            }
            errno = saved_errno;
            bcrelay_discovery_fatal("SIOCGIFDSTADDR", &preg, 1,
                                    ifs.ifc_req);
          }
          sin = (struct sockaddr_in *)&ifr.ifr_addr;
          iflist[cntr].ifdstaddr = ntohl(sin->sin_addr.s_addr);

          iflist[cntr].flags1 |= IFLIST_FLAGS1_IF_IS_PPP;
          iflist[cntr].bcast = INADDR_BROADCAST;
        } else if (ifrflags.ifr_flags & IFF_BROADCAST) {
          iflist[cntr].ifdstaddr = 0;
          iflist[cntr].flags1 |= IFLIST_FLAGS1_IF_IS_ETH;
          iflist[cntr].bcast = INADDR_BROADCAST;
        } else {
          iflist[cntr].ifdstaddr = 0;
          iflist[cntr].flags1 |= IFLIST_FLAGS1_IF_IS_UNKNOWN;
          iflist[cntr].bcast = INADDR_BROADCAST;
        }

        cntr++;
      }
    } else {
      if (regex_status != 0 && regex_status != REG_NOMATCH) {
        errno = EINVAL;
        bcrelay_discovery_fatal("regexec", &preg, 1, ifs.ifc_req);
      }

      /*
       * IPsec interfaces use an explicit, already validated IPv4 broadcast.
       */
      if (is_ipsec_interface) {
        memset(&ifr, 0, sizeof(ifr));
        strncpy(ifr.ifr_name, ipsec_ifname, sizeof(ifr.ifr_name) - 1);
        if (bcrelay_discovery_ioctl_retry(s, SIOCGIFINDEX, &ifr) < 0) {
          int saved_errno = errno;
          if (bcrelay_discovery_ioctl_error_is_transient(saved_errno)) {
            syslog(LOG_DEBUG,
                   "SIOCGIFINDEX(IPsec) skipped for changing interface %s (errno=%d)",
                   ipsec_ifname, saved_errno);
            memset(&iflist[cntr], 0, sizeof(iflist[cntr]));
            continue;
          }
          errno = saved_errno;
          bcrelay_discovery_fatal("SIOCGIFINDEX(IPsec)", &preg, 1,
                                  ifs.ifc_req);
        }
        if (ifr.ifr_ifindex <= 0) {
          memset(&iflist[cntr], 0, sizeof(iflist[cntr]));
          continue;
        }
        iflist[cntr].index = ifr.ifr_ifindex;
        memcpy(iflist[cntr].ifname, ipsec_ifname,
               sizeof(iflist[cntr].ifname) - 1);
        iflist[cntr].ifname[sizeof(iflist[cntr].ifname) - 1] = '\0';
        iflist[cntr].bcast = ipsec_broadcast.s_addr;
        cntr++;
      }
    }
  }

  iflist[cntr].index = 0;
  free(ifs.ifc_req);
  regfree(&preg);

  return iflist;
}


static void bcrelay_discovery_fatal(const char *operation, regex_t *preg,
                                    int regex_ready, struct ifreq *requests)
{
  int saved_errno = errno;

  free(requests);
  if (regex_ready)
    regfree(preg);
  errno = saved_errno;
  syslog(LOG_ERR, "discoverActiveInterfaces: %s failed (errno=%d)",
         operation, saved_errno);
  exit(1);
}

unsigned int ip_compute_checksum(unsigned char *ippdu, int hlen)
{
  unsigned int sum = 0, temp;
  unsigned char *p;
  unsigned char cs_msb;
  unsigned char cs_lsb;

  /* Save original checksum */
  cs_msb = *IP_IPPDU_CHECKSUM_MSB_PTR(ippdu);
  cs_lsb = *IP_IPPDU_CHECKSUM_LSB_PTR(ippdu);

  *IP_IPPDU_CHECKSUM_MSB_PTR(ippdu) = 0;
  *IP_IPPDU_CHECKSUM_LSB_PTR(ippdu) = 0;

  p = ippdu;
  hlen /= 2; /* We'll compute taking two bytes a a time */
  while(hlen--) { sum += ((*p * 256) + *(p + 1)); p += 2; }
  while ((temp = (sum >> 16))) { sum = (temp + (sum & 0xFFFF)); }

  /* Restore original checksum */
  *IP_IPPDU_CHECKSUM_MSB_PTR(ippdu) = cs_msb;
  *IP_IPPDU_CHECKSUM_LSB_PTR(ippdu) = cs_lsb;

  return(~sum & 0xFFFF);
}

void ip_update_checksum(unsigned char *ippdu)
{
  unsigned int cs;

  cs = ip_compute_checksum(ippdu, 4 * IP_IPPDU_IHL(ippdu));

  *IP_IPPDU_CHECKSUM_MSB_PTR(ippdu) = (unsigned char)((cs >> 8) & 0xFF);
  *IP_IPPDU_CHECKSUM_LSB_PTR(ippdu) = (unsigned char)(cs & 0xFF);
}


static char *IpProtToString( unsigned char prot )
{
  switch( prot )
  {
  case 0x11:
    return "UDP";
  case 0x6:
    return "TCP";
  case 0x2f:
    return "GRE";
  case 0x1:
    return "ICMP";
  default:
    return "???";
  }
}

static char *iflistToString( struct iflist *ifp )
{
  static char str_tr[160];

  snprintf(str_tr, sizeof(str_tr), "index=%d, ifname=%s, ifaddr=%ld.%ld.%ld.%ld, ifdstaddr=%ld.%ld.%ld.%ld, flags1=0x%04lx",
          ifp->index, ifp->ifname,
          (ifp->ifaddr)>>24, ((ifp->ifaddr)&0x00ff0000)>>16, ((ifp->ifaddr)&0x0000ff00)>>8, (ifp->ifaddr)&0x000000ff,
          (ifp->ifdstaddr)>>24, ((ifp->ifdstaddr)&0x00ff0000)>>16, ((ifp->ifdstaddr)&0x0000ff00)>>8, 
          (ifp->ifdstaddr)&0x000000ff, ifp->flags1);

  return str_tr;
}

static char *iflistLogRToString( struct iflist *ifp, int idx, struct ifsnr *ifnr )
{
  static char str_tr[MAX_IFLOGTOSTR]; /*
                                       * This makes function: 1) non-reentrant (doesn't matter).
                                       *                      2) not useable multiple times by (s)printf.
                                       */
  snprintf(str_tr, sizeof(str_tr), "%s", ifp->ifname);
  return str_tr;
}

static char *iflistLogIToString( struct iflist *ifp, int idx, struct ifsnr *ifnr )
{
  static char str_tr[MAX_IFLOGTOSTR]; /*
                                       * This makes function: 1) non-reentrant (doesn't matter).
                                       *                      2) not useable multiple times by (s)printf.
                                       */
  if (bcrelay_format_interface_log(str_tr, sizeof(str_tr), ifp->ifname,
                                   idx, ifp->index, ifnr->sock_nr) < 0)
    str_tr[0] = '\0';
  return str_tr;
}

static int bind_to_iface(int fd, int ifindex)
{
  struct sockaddr_ll sll;
  unsigned int retries = 0;

  memset(&sll, 0, sizeof(sll));
  sll.sll_family = AF_PACKET;
  sll.sll_ifindex = ifindex;
  sll.sll_protocol = htons(ETH_P_ALL);

  for (;;) {
    if (bind(fd, (struct sockaddr *)&sll, sizeof(sll)) != -1)
      return 0;

    {
      int saved_errno = errno;

      if (bcrelay_discovery_should_retry_eintr(saved_errno, retries)) {
        ++retries;
        continue;
      }
      if (bcrelay_discovery_ioctl_error_is_transient(saved_errno)) {
        syslog(LOG_NOTICE,
               "bind_to_iface: interface %d disappeared before binding (errno=%d)",
               ifindex, saved_errno);
        errno = saved_errno;
        return 1;
      }
      syslog(LOG_ERR,
             "bind_to_iface: Error, bind failed! (rv=-1, errno=%d)",
             saved_errno);
      errno = saved_errno;
      return -1;
    }
  }
}

static int
bcrelay_bind_interface_socket(int *socket_fd, int ifindex)
{
  int result;
  int saved_errno;

  if (socket_fd == NULL || *socket_fd < 0) {
    errno = EINVAL;
    return -1;
  }
  result = bind_to_iface(*socket_fd, ifindex);
  if (result == 0)
    return 0;

  saved_errno = errno;
  close(*socket_fd);
  *socket_fd = -1;
  errno = saved_errno;
  return result;
}

static void copy_ifsnr(struct ifsnr *from, struct ifsnr *to)
{
  int i;

  for (i=0; i<MAXIF; ++i)
  {
    to[i].sock_nr = from[i].sock_nr;
    to[i].ifindex = from[i].ifindex;
  }
}

static int find_sock_nr(struct ifsnr *l, int ifidx)
{
  int i;

  for (i=0; i<MAXIF; ++i)
    if (l[i].ifindex == ifidx) return l[i].sock_nr;
  /* not found */
  return -1;
}

