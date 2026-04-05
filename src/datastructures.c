#include	"file_subsystem.h"

FILESYSTEM* fsDevice[MAX_DEVICES];

struct Buffer *bufFreeList;
struct Buffer *bufHashQueue[MAX_HASHQUEUES];

struct IncoreInode *IITFreeList;
struct IncoreInode *IITHashQueue[MAX_HASHQUEUE_INODE];

struct Buffer *bufSuperBlockBuffer;

struct FILETABLE FileTable[MAX_FT_FILE];
struct UAREA UKernel;
