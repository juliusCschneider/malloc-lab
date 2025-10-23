# malloc-lab
Implementation of malloc(), free() and realloc() in C using an implicit Free List, coalescing and best fit.

This implementation reaches about 50 points in the CS:APP Malloc Lab. 

I tried to comment as much as possible. The complex part for me was to understand the macros which are the heart of this implementation. 

It is possible to use a *first fit* approach for the find fit method (implemented in find_fit2()), which simply chooses the first box big enough for our current reqeusted memory. This however performs a little worse and leads to more memory fragmentation. 

Additionally, it is possible to use a simpler realloc() function which does not rely on our macros. 
