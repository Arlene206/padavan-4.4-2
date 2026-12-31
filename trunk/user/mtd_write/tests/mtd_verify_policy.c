#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "../src/mtd_verify_policy.h"
#define IMAGE_FD 3
#define MTD_FD 4
static char image[64],flash[64],ibuf[4],fbuf[4];
static size_t ilen,ipos,flen,fpos,maxread;
static int ieintr,feintr,ierror,flash_error,baderror,badblock,seekrel;
static int ireads,freads,seeks,badqueries;
static void reset(void)
{
 memset(image,0,sizeof(image));memset(flash,0,sizeof(flash));
 memset(ibuf,0,sizeof(ibuf));memset(fbuf,0,sizeof(fbuf));
 ilen=ipos=flen=fpos=maxread=0;ieintr=feintr=ierror=flash_error=baderror=0;
 badblock=-1;seekrel=0;ireads=freads=seeks=badqueries=0;
}
static int bad(void *ctx,size_t off)
{
 (void)ctx;badqueries++;if(baderror){errno=baderror;return -1;}
 return (int)off==badblock;
}
static off_t seekfn(int fd,off_t off,int whence)
{
 (void)fd;seeks++;
 if(whence==SEEK_SET)fpos=(size_t)off;
 else if(whence==SEEK_CUR){if(seekrel){errno=seekrel;return (off_t)-1;}fpos+=(size_t)off;}
 else {errno=EINVAL;return (off_t)-1;}
 return (off_t)fpos;
}
static ssize_t readfn(int fd,void *buf,size_t len)
{
 size_t n,avail;
 if(fd==IMAGE_FD){
  ireads++;if(ieintr>0){ieintr--;errno=EINTR;return -1;}
  if(ierror){errno=ierror;return -1;}if(ipos>=ilen)return 0;
  avail=ilen-ipos;n=len<avail?len:avail;if(maxread&&n>maxread)n=maxread;
  memcpy(buf,image+ipos,n);ipos+=n;return (ssize_t)n;
 }
 if(fd==MTD_FD){
  freads++;if(feintr>0){feintr--;errno=EINTR;return -1;}
  if(flash_error){errno=flash_error;return -1;}if(fpos>=flen)return 0;
  avail=flen-fpos;n=len<avail?len:avail;if(maxread&&n>maxread)n=maxread;
  memcpy(buf,flash+fpos,n);fpos+=n;return (ssize_t)n;
 }
 errno=EBADF;return -1;
}
static int verify(size_t part,size_t erase,size_t start)
{
 return mtd_verify_compare(bad,seekfn,readfn,NULL,IMAGE_FD,MTD_FD,
                           part,erase,start,ibuf,fbuf,sizeof(ibuf));
}
static int fail(const char *s)
{
 fprintf(stderr,"MTD image verification regression: FAIL: %s\n",s);return 1;
}
int main(void)
{
 int r;
 reset();memcpy(image,"ABCDEFGH",8);memcpy(flash,"ABCDEFGH",8);ilen=flen=8;
 r=verify(8,4,0);if(r||ipos!=8||fpos!=8)return fail("matching stream");

 reset();memcpy(image,"ABCD",4);memcpy(flash,"ABCE",4);ilen=flen=4;errno=0;
 r=verify(4,4,0);if(r!=-1||errno!=EBADMSG)return fail("mismatch accepted");

 reset();memcpy(image,"GOOD",4);memcpy(flash,"BAD!GOOD",8);ilen=4;flen=8;badblock=0;
 r=verify(8,4,0);if(r||fpos!=8||seeks!=2)return fail("bad block not skipped");

 reset();memcpy(image,"OK",2);memcpy(flash,"xx??OK",6);ilen=2;flen=6;badblock=0;
 r=verify(8,4,2);if(r||fpos!=6)return fail("unaligned bad block start");

 reset();memcpy(image,"ABCD",4);memcpy(flash,"ABCD",4);ilen=flen=4;
 maxread=2;ieintr=feintr=1;r=verify(4,4,0);
 if(r||ireads<4||freads<3)return fail("short/EINTR retry");

 reset();memcpy(image,"ABCD",4);ilen=4;ieintr=(int)MTD_IO_MAX_INTERRUPTS+1;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=EINTR||ireads!=(int)MTD_IO_MAX_INTERRUPTS+1||freads)return fail("persistent image verify EINTR loop was not bounded");

 reset();memcpy(image,"ABCD",4);memcpy(flash,"ABCD",4);ilen=flen=4;feintr=(int)MTD_IO_MAX_INTERRUPTS+1;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=EINTR||freads!=(int)MTD_IO_MAX_INTERRUPTS+1)return fail("persistent flash verify EINTR loop was not bounded");

 reset();memcpy(image,"ABCD",4);ilen=4;ierror=EIO;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=EIO||freads)return fail("image read error");

 reset();memcpy(image,"ABCD",4);ilen=4;flash_error=EIO;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=EIO)return fail("MTD read error");

 reset();memcpy(image,"ABCD",4);memcpy(flash,"AB",2);ilen=4;flen=2;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=EIO)return fail("early MTD EOF");

 reset();memcpy(image,"A",1);ilen=1;baderror=EIO;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=EIO)return fail("bad query error");

 reset();memcpy(image,"A",1);ilen=1;badblock=0;seekrel=ESPIPE;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=ESPIPE)return fail("bad block seek failure");

 reset();memcpy(image,"ABCDE",5);memcpy(flash,"ABCD",4);ilen=5;flen=4;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=ENOSPC)return fail("oversize image");

 reset();memcpy(image,"A",1);ilen=1;badblock=0;errno=0;r=verify(4,4,0);
 if(r!=-1||errno!=ENOSPC)return fail("all-bad partition");

 reset();errno=0;r=verify(8,4,9);
 if(r!=-1||errno!=EINVAL)return fail("out-of-range offset");

 reset();r=verify(8,4,0);
 if(r||freads)return fail("empty stream");

 puts("MTD image verification regression: PASS");return 0;
}
