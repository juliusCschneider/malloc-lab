/*
 * mm-naive.c - The fastest, least memory-efficient malloc package.
 * 
 * In this naive approach, a block is allocated by simply incrementing
 * the brk pointer.  A block is pure payload. There are no headers or
 * footers.  Blocks are never coalesced or reused. Realloc is
 * implemented directly using mm_malloc and mm_free.
 *
 * NOTE TO STUDENTS: Replace this header comment with your own header
 * comment that gives a high level description of your solution.
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>

#include "mm.h"
#include "memlib.h"

/* single word (4) or double word (8) alignment */
#define ALIGNMENT 8

/* rounds up to the nearest multiple of ALIGNMENT */
#define ALIGN(size) (((size) + (ALIGNMENT-1)) & ~0x7)


#define SIZE_T_SIZE (ALIGN(sizeof(size_t)))

#define WSIZE 4
#define DSIZE 8
#define CHUNKSIZE (1<<12) //Extend heap by this amount


#define PACK(size, alloc) ((size) | (alloc)) //takes size and allocate bit and returns value that can be stored in header

#define GET(p) (*(unsigned int *) (p)) //returns word referenced by p | Casting is important because p is odften a (void *) pointer
#define PUT(p, val) (*(unsigned int *) (p) = (val)) //stores val in the word pointed at by p

#define GET_SIZE(p) (GET(p) & ~0x7)
#define GET_ALLOC(p) (GET(p) & 0x1) //reads if it is allocated or not from p, last bit of p

#define HDRP(bp) ((char *) (bp) - WSIZE) //compute address of header of block ptr bp
#define FTRP(bp) ((char *) (bp) + GET_SIZE(HDRP(bp)) - DSIZE) //same but for footer

#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE(((char *) (bp)-WSIZE))) //return blockpointer (bp) of next blocks
#define PREV_BLKP(bp) ((char *)(bp) - GET_SIZE(((char *) (bp)-DSIZE)))

#define MAX(x, y) ((x) > (y) ? (x) : (y))

static char *heap_listp = 0;

/* Function prototypes for internal helper routines */
static void *extend_heap(size_t words);
static void *coalesce(void *bp);
static void *find_fit(size_t asize);
static void place(void *bp, size_t asize);



/* 
 * mm_init - initialize the malloc package.
 */
int mm_init(void)
{
    /*Create the initial empty heap with a free block*/
    if((heap_listp = mem_sbrk(4*WSIZE)) == (void *) -1){
        return -1;
    } 
    PUT(heap_listp, 0);
    PUT(heap_listp + (1*WSIZE), PACK(DSIZE, 1));
    PUT(heap_listp + (2*WSIZE), PACK(DSIZE, 1));
    PUT(heap_listp + (3*WSIZE), PACK(0, 1));
    heap_listp += (2*WSIZE);
    
    //extend empty heap with a free block of CHUNKSIZE bytes
    if (extend_heap(CHUNKSIZE/WSIZE) == NULL){
        return (-1);
    }

    return 0;
}

static void *extend_heap(size_t words) //invoked during heap initialization and when malloc is unable to find suitable fir
{
    char *bp;
    size_t size;

    //allocate even number of words to maintain allignment
    size = (words%2) ? (words+1) * WSIZE : words * WSIZE; //rounding up for allignment
    if ((long)(bp = mem_sbrk(size)) == -1){                 //requesting additional size from memory system.
        return NULL;
    }

    //init free block head/footer and the epilogue header WHAT IS AN EPILOGUE HEADER? //Prologue and epilogue blocks are always marked as allocated to help avoid conditions where the requested block is the the beginning or ending fo the block. 
    PUT(HDRP(bp), PACK(size, 0));
    PUT(FTRP(bp), PACK(size, 0));
    PUT(HDRP(NEXT_BLKP(bp)), PACK(0, 1)); //epilogue header

    //colaesce if previous blokc was free
    return coalesce(bp);

}

/* 
 * mm_malloc - Allocate a block by incrementing the brk pointer.
 *     Always allocate a block whose size is a multiple of the alignment.
 */
void *mm_malloc2(size_t size)
{
    int newsize = ALIGN(size + SIZE_T_SIZE);
    void *p = mem_sbrk(newsize);
    if (p == (void *)-1)
	return NULL;
    else {
        *(size_t *)p = size;
        return (void *)((char *)p + SIZE_T_SIZE);
    }
}

void *mm_malloc(size_t size)
{
    size_t asize; //adjusted Blocksize
    size_t extendsize; //amount to extend heap if no fit
    char *bp;

    if(size == 0) return NULL; 

    //adjust blocksize to include overhead and alignment requirements
    if (size <= DSIZE){
        asize = 2*DSIZE;
    } else {
        asize = DSIZE * ((size + (DSIZE) + (DSIZE -1)) / DSIZE);
    }

    //seach free list for a fit
    if((bp = find_fit(asize)) != NULL){
        place(bp, asize);
        return bp;
    }

    //no fit found
    extendsize = MAX(asize, CHUNKSIZE);
    if((bp = extend_heap(extendsize / WSIZE)) == NULL){
        return NULL;
    }
    place(bp, asize);
    return bp;

}

// First-fit search TODO: TRY BEST FIT
static void *find_fit2(size_t asize)
{
    char *bp;
    for (bp = heap_listp; GET_SIZE(HDRP(bp)) > 0; bp = NEXT_BLKP(bp)) { //skip allocated blocks (GET_ALLOC(HDRP(bp)) == 1)
        if (!GET_ALLOC(HDRP(bp)) && (asize <= GET_SIZE(HDRP(bp)))) { //looking for block that not allocated and  big enough
            return bp;                                                  //return pointer to found block
        }
    }
    return NULL; // No fit found
}

static void *find_fit(size_t asize)
{
    char *bp;
    char *best_bp = NULL;  // Pointer to the bestfit block found so far
    size_t best_size = (size_t)-1; // initialize to a very large number

    // Scan entire heap
    for (bp = heap_listp; GET_SIZE(HDRP(bp)) > 0; bp = NEXT_BLKP(bp)) {

        if (!GET_ALLOC(HDRP(bp))) { // Only look at free blocks
            size_t block_size = GET_SIZE(HDRP(bp));

            if (block_size == asize) {
                return bp; // perfect fit, stop searching
            }

            if (block_size >= asize && block_size < best_size) {
                // This block fits and is smaller than any previous fit
                best_size = block_size;
                best_bp = bp;
            }
        }
    }

    return best_bp; // Will be NULL if no suitable block found
}

// Place block of asize bytes at start of free block bp and split if remainder >= minimum block size
static void place(void *bp, size_t asize)
{
    size_t csize = GET_SIZE(HDRP(bp));

    if ((csize - asize) >= (2 * DSIZE)) { //we can split the block because the rest is larrger than minsize
        PUT(HDRP(bp), PACK(asize, 1));
        PUT(FTRP(bp), PACK(asize, 1));
        bp = NEXT_BLKP(bp);
        PUT(HDRP(bp), PACK(csize - asize, 0));
        PUT(FTRP(bp), PACK(csize - asize, 0));
    } else {
        PUT(HDRP(bp), PACK(csize, 1)); //use entire block
        PUT(FTRP(bp), PACK(csize, 1));
    }
}


/*
 * mm_free - Freeing a block does nothing.
 */
void mm_free(void *bp)
{
    size_t size = GET_SIZE(HDRP(bp));

    PUT(HDRP(bp), PACK(size, 0));
    PUT(FTRP(bp), PACK(size, 0));
    coalesce(bp);
}

static void *coalesce(void *bp)
{
    size_t prev_alloc = GET_ALLOC(FTRP(PREV_BLKP(bp)));
    size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));
    size_t size = GET_SIZE(HDRP(bp));

    if(prev_alloc && next_alloc) {      //Case 1
        return bp;
    } else if (prev_alloc && !next_alloc) { //Case 2
        size += GET_SIZE(HDRP(NEXT_BLKP(bp))); //new size if the curr size + size of next block
        PUT(HDRP(bp), PACK(size, 0));
        PUT(FTRP(bp), PACK(size, 0));
    } else if(!prev_alloc && next_alloc){ //Case 3
        size += GET_SIZE(HDRP(PREV_BLKP(bp)));
        PUT(FTRP(bp), PACK(size, 0));
        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
        bp = PREV_BLKP(bp);
    } else {                                //Case 4
        size += GET_SIZE(HDRP(PREV_BLKP(bp))) + GET_SIZE(FTRP(NEXT_BLKP(bp)));
        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
        PUT(FTRP(NEXT_BLKP(bp)), PACK(size, 0));
        bp = PREV_BLKP(bp);
    }

    return bp;
}

/*
 * mm_realloc - Implemented simply in terms of mm_malloc and mm_free
 */
void *mm_realloc(void *ptr, size_t size)
{
    if (ptr == NULL) {
        // Equivalent to malloc
        return mm_malloc(size);
    }

    if (size == 0) {
        // Equivalent to free
        mm_free(ptr);
        return NULL;
    }

    size_t oldsize = GET_SIZE(HDRP(ptr));
    size_t newsize;

    // Adjust block size to include overhead and alignment
    if (size <= DSIZE)
        newsize = 2 * DSIZE;
    else
        newsize = DSIZE * ((size + (DSIZE) + (DSIZE - 1)) / DSIZE);

    // Case 1: If new size <= old size → keep same block
    if (newsize <= oldsize) {
        return ptr;
    }

    // Case 2: Try to expand into next free block if possible
    size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(ptr)));
    size_t combined_size = oldsize + GET_SIZE(HDRP(NEXT_BLKP(ptr)));

    if (!next_alloc && combined_size >= newsize) {
        // Merge with next free block
        PUT(HDRP(ptr), PACK(combined_size, 1));
        PUT(FTRP(ptr), PACK(combined_size, 1));
        return ptr;
    }

    // Case 3: Otherwise, need to allocate new block and copy data
    void *newptr = mm_malloc(size);
    if (newptr == NULL)
        return NULL;

    // Copy the old data
    size_t copySize = oldsize - DSIZE; // subtract header/footer overhead
    if (size < copySize)
        copySize = size;
    memcpy(newptr, ptr, copySize);

    // Free old block
    mm_free(ptr);

    return newptr;
}



