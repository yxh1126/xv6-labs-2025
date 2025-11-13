// Buffer cache.
//
// The buffer cache is a linked list of buf structures holding
// cached copies of disk block contents.  Caching disk blocks
// in memory reduces the number of disk reads and also provides
// a synchronization point for disk blocks used by multiple processes.
//
// Interface:
// * To get a buffer for a particular disk block, call bread.
// * After changing buffer data, call bwrite to write it to disk.
// * When done with the buffer, call brelse.
// * Do not use the buffer after calling brelse.
// * Only one process at a time can use a buffer,
//     so do not keep them longer than necessary.

#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "riscv.h"
#include "defs.h"
#include "fs.h"
#include "buf.h"

#define NBUCKETS 13

struct
{
  struct spinlock lock;
  struct buf buf[NBUF];
} bcache;

struct bucket
{
  struct spinlock lock;
  struct buf *head;
};

struct bucket buckets[NBUCKETS];

static uint
hash(uint dev, uint blockno)
{
  return (dev * 31 + blockno) % NBUCKETS;
}

void binit(void)
{
  struct buf *b;

  // Locks for each bucket
  for (int i = 0; i < NBUCKETS; i++)
  {
    initlock(&buckets[i].lock, "bcache.bucket");
    buckets[i].head = 0;
  }

  // Initialize all buffers across buckets
  int bucket = 0;
  for (b = bcache.buf; b < bcache.buf + NBUF; b++)
  {
    initsleeplock(&b->lock, "buffer");
    b->refcnt = 0;
    b->next = buckets[bucket].head;
    buckets[bucket].head = b;
    bucket = (bucket + 1) % NBUCKETS;
  }
}

// Look through buffer cache for block on device dev.
// If not found, allocate a buffer.
// In either case, return locked buffer.
static struct buf *
bget(uint dev, uint blockno)
{
  struct buf *b;
  uint h = hash(dev, blockno);

  acquire(&buckets[h].lock);

  // Find matching buffer for dev and blockno
  for (b = buckets[h].head; b; b = b->next)
  {
    if (b->dev == dev && b->blockno == blockno)
    {
      b->refcnt++;
      release(&buckets[h].lock);
      acquiresleep(&b->lock);
      return b;
    }
  }

  // can't find in bucket...
  // recycle an unused buffer from bucket.
  for (b = buckets[h].head; b; b = b->next)
  {
    if (b->refcnt == 0)
    {
      b->dev = dev;
      b->blockno = blockno;
      b->valid = 0;
      b->refcnt = 1;
      release(&buckets[h].lock);
      acquiresleep(&b->lock);
      return b;
    }
  }

  // No unused buffer - steal from another bucket.
  release(&buckets[h].lock);

  for (int i = 0; i < NBUCKETS; i++)
  {
    if (i == h)
      continue;

    acquire(&buckets[i].lock);
    for (b = buckets[i].head; b; b = b->next)
    {
      if (b->refcnt == 0)
      {
        struct buf **pp = &buckets[i].head;
        while (*pp && *pp != b)
          pp = &(*pp)->next;
        if (*pp == b)
          *pp = b->next;

        release(&buckets[i].lock);

        b->dev = dev;
        b->blockno = blockno;
        b->valid = 0;
        b->refcnt = 1;

        acquire(&buckets[h].lock);
        b->next = buckets[h].head;
        buckets[h].head = b;
        release(&buckets[h].lock);

        acquiresleep(&b->lock);
        return b;
      }
    }
    release(&buckets[i].lock);
  }

  panic("bget: no buffers");
}

// Return a locked buf with the contents of the indicated block.
struct buf *
bread(uint dev, uint blockno)
{
  struct buf *b;
  b = bget(dev, blockno);
  if (!b->valid)
  {
    virtio_disk_rw(b, 0);
    b->valid = 1;
  }
  return b;
}

// Write b's contents to disk.  Must be locked.
void bwrite(struct buf *b)
{
  if (!holdingsleep(&b->lock))
    panic("bwrite");
  virtio_disk_rw(b, 1);
}

// Release a locked buffer.
void brelse(struct buf *b)
{
  uint h = hash(b->dev, b->blockno);

  if (!holdingsleep(&b->lock))
    panic("brelse");

  releasesleep(&b->lock);

  acquire(&buckets[h].lock);
  b->refcnt--;
  release(&buckets[h].lock);
}

void bpin(struct buf *b)
{
  uint h = hash(b->dev, b->blockno);
  acquire(&buckets[h].lock);
  b->refcnt++;
  release(&buckets[h].lock);
}

void bunpin(struct buf *b)
{
  uint h = hash(b->dev, b->blockno);
  acquire(&buckets[h].lock);
  b->refcnt--;
  release(&buckets[h].lock);
}