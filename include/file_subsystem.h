#include	<windows.h>
#include	<stdio.h>
#include	<conio.h>
#include	<stdlib.h>
#include	<process.h>
#include	<time.h>
#include	<math.h>

void show_block (int iBlock);
void show_inode (int iInode);
void show_directory (int iBlock);
void show_superblock ();

#define 	DEVICE_DISK_PATH		"..\\dev\\dev"		 
#define 	CMD_BUF_SIZE			500    

typedef		FILE					FILESYSTEM;

#define		MAX_DEVICES				1

#define		NOT_DONE				1
#define		NOT_FOUND				1
#define		FOUND					0
#define		DONE					0

#define		PERM_READ				1
#define		PERM_WRITE				2
#define		PERM_EXEC				4

#define		FILETYPE_DIR			1
#define		FILETYPE_REG			2
#define		FILETYPE_DEV			4
#define		FILETYPE_PIPE			8

char* MakeString (int iFileType);	//	Get String name from file_type code

/*****************************************************************************************/
//	System Calls
/*****************************************************************************************/

//	FLAGS
#define		O_RDONLY				PERM_READ
#define		O_WRONLY				PERM_WRITE
#define		O_RDWR					PERM_READ|PERM_WRITE
//	MODES
#define		O_TRUNC					4
#define		O_CREAT					8

//	PATH
#define		SIZE_COMPONENT_PATH		100

#define		PATH_END				'#'

#define		ERROR_PATH_INVALID		-1
#define		ERROR_PATH_PERMISSION	-2

int IsPathValid (const char *szPathName);
int IsPathOfDirectory(const char *szPathName);

char *GetFileNameFromPath (char *szPathName);
char* GetDirNameFromPath (char *szPathName);

void GetPathEnds (char *szPathName);
int SkipWhiteSpaces (char *szPathName, int iCounter);

int FileExecute (char szFile[]);
int open (char *szPathName, int iFlags, int iModes);
void close (int fd);

int creat (char *szPathName, int iFlags);
int read (int fd, char *szBuf, int iMax);
int write (int fd, char *szBuf, int iMax);

void lseek (int fd, int iByteOffset);
void chdir (char *szPath);
void chroot (char *szPath);

void mknod (char *szPathName, int iFileType, int iDevice);
int Rename (char *szOldNamePath, char *szNewName);

int GetMyFileSize (int fd);

int Unlink (char *szPath);
//
//	while unlinking any Inode(FILETYPE_DIR)...
//	Datastructure and functions for deleting all child inodes & blocks of that Inode
//
struct LINKEDLIST
{
	int iNum;
	struct LINKEDLIST* lNext;
};

#define		CHECK_DUPLICATE			1

void InsertNumber (struct LINKEDLIST **lHead, int iNum, int iDupFlag);
void FlushNumbers (struct LINKEDLIST *lHead);

void FreeAllBlocks (int iDeviceNo, struct LINKEDLIST *lHeadBlockNum);
void FreeAllInodes (int iDeviceNo, struct LINKEDLIST *lHeadInodeNum);
int GetAllChildNodesWithBlocks (struct IncoreInode *iDirINode, struct LINKEDLIST **lInodeNumList, struct LINKEDLIST **lBlockNumList);
void GetAllBlocks (struct IncoreInode *iINode, struct LINKEDLIST** lBlockNumList);

//
//	LIST strutcture has a File's Information
//	If We call list();
//	It scans current directory and all file namaes & their info give in the linked list.
//
void list (void);
void FreeList (struct LIST *lsHead);
void DisplayList (struct LIST *lsHead);

/*****************************************************************************************/

void GetWhitespaceEnds (char *szBuf);
int GetNextComponent (char *szPathName, int iCounter);

void MyStrCpy (char *szDest, char *szSrc);
void MyFileNameCpy (char *szDest, char *szSrc);

/*****************************************************************************************/
//	File System (INODE, BLOCK)
/*****************************************************************************************/

#define		SB_BLOCKLOCKED			1
#define		SB_INODELOCKED			2

#define		SB_FREELIST_INODES		8
#define		SB_FREELIST_BLOCKS		8

#define		MAX_DIRECT_BLOCKS				3
#define		MAX_INDIRECT_BLOCKS				2
#define		MAX_MEMBER_ARRAY				(MAX_DIRECT_BLOCKS+MAX_INDIRECT_BLOCKS)

#define		MAX_INDIRECT_BLK_ENTRY_IN_BLOCK	(SIZE_BLOCK/sizeof(int))

#define		TIME_MODIFIED_FILE		0
#define		TIME_CREATED_INODE		1
#define		TIME_FILE_ACCESS		2

struct	SuperBlock
{
	int		dbSize;
	int		dbNumOfFreeBlk;
	int		dbBlocks[SB_FREELIST_BLOCKS];
	int		dbIndex;
	int		ilbSize;
	int		ilbNumOfFreeInodes;
	int		ilbINodes[SB_FREELIST_INODES];
	int		ilbIndex;
	char 	sbLock;
	char 	sbModified;
};

struct DiskInode
{
	char	iPerm;
	time_t	tTime[3];
	int		iLinkCount;
	int		iFileType;
	int		iFileSize;
	int		Data[MAX_MEMBER_ARRAY];
};

#define		NumberOfInodesPerBlock			4	// inodes

#define		SIZE_DISKINODE					sizeof(struct DiskInode)
#define		SIZE_BLOCK						((sizeof(struct DiskInode))*(NumberOfInodesPerBlock))

#define		NUM_BLOCKS_IN_DILB				5	// blocks
#define		NUM_BLOCKS_IN_DB				32	// blocks

#define		SIZE_FILESYSTEM_BLK				(2 + NUM_BLOCKS_IN_DILB + NUM_BLOCKS_IN_DB)

#define		SIZE_FILESYSTEM_INODES			(NUM_BLOCKS_IN_DILB * NumberOfInodesPerBlock)

#define		SB_SIZE_BLOCKS					NUM_BLOCKS_IN_DB
#define		SB_SIZE_INODES					SIZE_FILESYSTEM_INODES

#define		SIZE_DIRECTORY_ENTRY			16
#define		COUNT_DIRECTORY_ENTRY_IN_BLOCK	(SIZE_BLOCK/SIZE_DIRECTORY_ENTRY)

struct IncoreInode;

void mkfs ();
//
//	All those work which is done before System is first time get booted.
//	FileSystem Is Getting Made (SB, DILB, DB in A File)
//

int GetDataOnArray (int *iarrBuf, int iData, int iMaxCounter);
//
//	Block Numbers, ek ek, SuerBlock array aani nanter Special Block madhyech
//	taaknya karita, ha function.
//	'iData' == Block_NUM, aata paryant taaklelya blocks, chya pudhcha block number ahe.
//	hyache pudhchya block numbers taakle jaatil, 'iMaxCounter' evdhe.
//	Return : iData ++ karat karat (iMaxCounter paryant) jithe aalo to Block.
//

void MakeDirectory (int iDevice, char *szFileName, short int iParentInodeNo);
void SetDirEntry (struct IncoreInode *iINode, char *szFileName, int iInodeNo);
int GetDirEntry (struct IncoreInode *iINodeDir, int iINodeNo, int *ipDirEnt, struct Buffer **pbufBuffer);
void RemoveDirEntry (struct IncoreInode *iINodeParent, int iInodeNo);

struct IncoreInode* CreateRegularFile (int iDevice, int iInodeNoParent, char *szFileName);

struct IncoreInode* ialloc (int iDevice);
int IsInodeInCurrentBlock (int iInodeNo, int iBlockNo);
int GetInodeFromFreeInodeList (struct SuperBlock *sbBlock);
int GetFreeInodesFromDILB (int iDevice, struct SuperBlock *sbBlock);

void BlockAllocInInode (struct IncoreInode *iINode, int iBlockNo, int iByteOffset);
void ifree (int iDevice, int iInodeNo);

struct Buffer* alloc (int iDevice);
int GetBlockFromFreeBlockList (struct SuperBlock *sbBlock);

void Free (int iDevice, int iBlockNo);

int bmap (struct IncoreInode *iINode, int iByteOffset, int *ipBlockAhead);
int* Map (int iDevice, int iBlockNo, int iLevel, int iLogicalBlockCounter, int iTargetLogicalBlock, struct Buffer **pbufBuffer);

void RemoveCountBlocksOfFile (int fd, int iBlockCount);
void ChangeFileSize (int fd, int iFileNewSize);

/*****************************************************************************************/
//	Buffer Cache
/*****************************************************************************************/

#define		READ				0
#define		WRITE				1

#define		STATUS_LOCKED		1
#define		STATUS_RD_WR		2
#define		STATUS_DEMAND		4
#define		STATUS_DELAYED		8
#define		STATUS_VALID		16

#define		MAX_BUFFER			10
#define		MAX_HASHQUEUES		03

struct	Buffer
{
	int		iDevice;
	int		iBlockNo;
	char	bStatus;
	char	BufData[SIZE_BLOCK];
	struct Buffer* flNext;
	struct Buffer* flPrev;
	struct Buffer* hqNext;
	struct Buffer* hqPrev;
};

void InitBuffers (struct Buffer **, int iDevice);
void FlushBufferCache ();

struct Buffer* getblk (int iDevice, int iBlockNo);
void brelse (struct Buffer* bufBuffer);

struct Buffer* BlockInHashQueue (int iBlockNo);

void RemoveBufferFromFreeList (struct Buffer* bufBuffer);
void PutBufferInFreeList (struct Buffer* bufBuffer);

void RemoveBufferFromOldHashQeueue (struct Buffer* bufBuffer);
void PutBufferInHashQueue (struct Buffer* bufBuffer);

void AsyncDiskWriteBuffer (void *arg);
void DiskWriteBuffer (struct Buffer* bufBuffer);
void AsyncDiskReadBuffer (void *arg);
void DiskReadBuffer (struct Buffer* bufBuffer);

struct Buffer* bread (int iDevice, int iBlockNo);
struct Buffer* breada (int iDevice, int iBlockNo, int iBlockNoA);	// read block "ahead"

void bwrite (struct Buffer *bufBuffer);

/*****************************************************************************************/
//	Incore Inode Table
/*****************************************************************************************/

#define		INODE_LOCKED			1
#define		INODE_DEMAND			2
#define		INODE_MODIFIED			4
#define		INODE_DATA_MODIFIED		8
#define		INODE_MOUNTPOINT		16

#define		MAX_INCORE_INODE		10
#define		MAX_HASHQUEUE_INODE		03

struct	IncoreInode
{
	int			iDevice;
	short int	iInodeNo;
	char		bStatus;
	char		iPerm;
	time_t		tTime[3];
	int			iLinkCount;
	int			iFileType;
	int			iFileSize;
	int			Data[MAX_MEMBER_ARRAY];
	int			iRefCount;
	struct IncoreInode* flNext;
	struct IncoreInode* flPrev;
	struct IncoreInode* hqNext;
	struct IncoreInode* hqPrev;
};

//
//	Same like buffer cache
//
void InitIIT (struct IncoreInode **pHead, int iDevice);
void FlushIIT (void);

struct IncoreInode* iget (int iDevice, int iInodeNo);

struct IncoreInode* InodeInHashQueue (int iInodeNo);
void PutInodeInFreeList (struct IncoreInode* INode);
void RemoveInodeFromFreeList (struct IncoreInode* INode);
void PutInodeInHashQueue (struct IncoreInode* INode);
void RemoveInodeFromOldHashQeueue (struct IncoreInode* INode);

void DiskReadInode (struct IncoreInode* INode);
void DiskWriteInode (struct IncoreInode* INode);

void iput (struct IncoreInode *INode);

int namei (const char *cszPathName, int *ipINodeNoParent);
int SearchComponent (struct IncoreInode *iINode, char *szFile);

/*****************************************************************************************/
//	File Subsystem Table
/*****************************************************************************************/

#define		MAX_FT_FILE				MAX_INCORE_INODE*2
#define		MAX_UFDT_FILE			MAX_FT_FILE

struct	FILETABLE
{
	int		iRefCount;
	int		iPerm_RDWR;
	int		iByteOffset;
	struct IncoreInode *IIT_INode;
};

#define		IO_USER_TO_KERNEL		1
#define		IO_KERNEL_TO_USER		2

struct IOPARA
{
	int iDeviceNo;
	int iByteOffset;
	int iByteCount;
	char *pBuf;
	int iFILESize;
	int ioMode;
};

struct UAREA
{
	struct IncoreInode *iINodeCurrentDirectory;
	struct IncoreInode *iINodeRootDirectory;

	struct FILETABLE* UFDT[MAX_UFDT_FILE];
	int iIndexUFDT;

	struct IOPARA ioPara;
};

int GetUFDTEntry (struct FILETABLE *fpFileTableEntry);
void RemoveFileTableEntry (struct FILETABLE *ftFileTableEntry);
struct FILETABLE* GetFileTableEntry (int iPerm, int iByteOffset, struct IncoreInode *iINode);

/*****************************************************************************************/
//	Data Storage For Display
/*****************************************************************************************/

struct LIST
{
	char szFileName[SIZE_DIRECTORY_ENTRY];
	time_t iTimeFileCreated;
	int iFileType;
	int iFileSize;

	struct LIST *lsNext;
};

/*****************************************************************************************/
//	Data Structures / Tables
/*****************************************************************************************/

extern FILESYSTEM *fsDevice[MAX_DEVICES];

extern struct Buffer *bufFreeList;
extern struct Buffer *bufHashQueue[MAX_HASHQUEUES];

extern struct IncoreInode *IITFreeList;
extern struct IncoreInode *IITHashQueue[MAX_HASHQUEUE_INODE];

extern struct Buffer *bufSuperBlockBuffer;

extern struct FILETABLE FileTable[MAX_FT_FILE];

extern struct UAREA UKernel;
