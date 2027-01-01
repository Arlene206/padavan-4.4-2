
EXEC = networkmap
OBJS = function.o networkmap.o

LDFLAGS += -lshared

all: $(EXEC)

networkmap.o: networkmap_lease_file_policy.h networkmap_arp_nvram_snapshot_policy.h

$(EXEC): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS) $(CFLAGS)

clean: 
	rm -rf *.o $(EXEC) *~

