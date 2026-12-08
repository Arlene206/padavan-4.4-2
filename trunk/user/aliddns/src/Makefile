EXEC = aliddns-hmac-sha1 aliddns-session
OBJS = aliddns-hmac-sha1.o aliddns-session.o

all: $(EXEC)

aliddns-hmac-sha1: aliddns-hmac-sha1.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< -lcrypto

aliddns-session: aliddns-session.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(EXEC) $(OBJS) core
