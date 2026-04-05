#include	"file_subsystem.h"

void InitIIT (struct IncoreInode **pHead, int iDevice)
{
	int iCounter = 0;
	struct IncoreInode *NewNode = NULL;

	while  (iCounter < MAX_INCORE_INODE)
	{
		NewNode = (struct IncoreInode *) malloc (sizeof (struct IncoreInode));
		if (NULL == NewNode)
		{
			printf ("malloc FAILED");
			exit (-1);
		}

		NewNode->iDevice = iDevice;
		NewNode->iInodeNo = 0;
		NewNode->bStatus = 0;
		NewNode->iFileSize = 0;
		NewNode->iFileType = 0;
		NewNode->iLinkCount = 0;
		NewNode->iPerm = 0;
		NewNode->iRefCount = 0;

		if (*pHead == NULL)
		{
			*pHead = NewNode;

			NewNode->flPrev = NewNode;
			NewNode->flNext = NewNode;

			NewNode->hqNext = NULL;
			NewNode->hqPrev = NULL;
		}
		else
		{
			NewNode->flNext = *pHead;
			NewNode->flPrev = (*pHead)->flPrev;
			(*pHead)->flPrev->flNext = NewNode;
			(*pHead)->flPrev = NewNode;

			NewNode->hqNext = (*pHead);
			NewNode->hqPrev = NULL;

			(*pHead)->hqPrev = NewNode;
			*pHead = NewNode;
		}

		iCounter ++;
	}

}

int namei (const char *cszPathName, int *ipINodeNoParent)
{
	int iCounter = 0;
	int iInodeNo = 0;

	struct IncoreInode *iWorkingInode = NULL;
	char szPathName[SIZE_COMPONENT_PATH] = {0};

	MyStrCpy (szPathName, (char *)cszPathName);

	if (szPathName[0] == '/')
	{
		iWorkingInode = UKernel.iINodeRootDirectory;
		(UKernel.iINodeRootDirectory)->iRefCount ++;
	}
	else
	{
		iWorkingInode = UKernel.iINodeCurrentDirectory;
		(UKernel.iINodeCurrentDirectory)->iRefCount ++;
	}

	*ipINodeNoParent = 0;

	GetPathEnds (szPathName);

	if (szPathName[iCounter] == '\0')
	{
		iCounter = GetNextComponent (szPathName, iCounter);
	}

	if (szPathName[iCounter] == PATH_END)
	{
		*ipINodeNoParent = -1;
		iInodeNo = iWorkingInode->iInodeNo;

		iput (iWorkingInode);
		return iInodeNo;
	}

	while (szPathName[iCounter] != PATH_END)
	{
		if ((iWorkingInode->iFileType) != FILETYPE_DIR)
		{
			iput (iWorkingInode);
			return ERROR_PATH_INVALID;
		}

		if (((iWorkingInode->iPerm)&PERM_READ) == 0 || ((iWorkingInode->iPerm)&PERM_EXEC) == 0)
		{
			iput (iWorkingInode);
			return ERROR_PATH_PERMISSION;
		}

		iInodeNo = SearchComponent (iWorkingInode, &szPathName[iCounter]);
		
		if (iInodeNo == 0)
		{
			iCounter = GetNextComponent(szPathName, iCounter);

			if (szPathName[iCounter] != '#')
			{
				*ipINodeNoParent = 0;
				iput (iWorkingInode);
				return ERROR_PATH_INVALID;
			}
			else
			{
				*ipINodeNoParent = iWorkingInode->iInodeNo;

				iput (iWorkingInode);
				iWorkingInode = NULL;

				return 0;
			}
		}
		
		if (iInodeNo == -1)
		{
			*ipINodeNoParent = 0;
			iput (iWorkingInode);

			return ERROR_PATH_INVALID; 
		}

		*ipINodeNoParent = (iWorkingInode->iInodeNo);

		iput (iWorkingInode);
		iWorkingInode = iget (UKernel.iINodeRootDirectory->iDevice, iInodeNo);

		iCounter = GetNextComponent (szPathName, iCounter);
	}

	if (iWorkingInode->iFileType == FILETYPE_DIR)
	{
		*ipINodeNoParent = SearchComponent (iWorkingInode, "..");
	}
	iInodeNo = iWorkingInode->iInodeNo;

	iput (iWorkingInode);
	return iInodeNo;
}

int SearchComponent (struct IncoreInode *iDirINode, char *szFile)
{
	int iBlockNo = 0;
	int iBlockNoA = 0;
	int iEntryCounter = 0;

	int iByteOffset = SIZE_BLOCK;

	struct Buffer *bufBuffer = NULL;

	while (iEntryCounter < (iDirINode->iFileSize))
	{
		if (iByteOffset == SIZE_BLOCK)
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			iByteOffset = iEntryCounter * SIZE_DIRECTORY_ENTRY;
			
			// Most Dangerous 
			iBlockNo = bmap (iDirINode, iByteOffset, &iBlockNoA);  // Iska kaata hua, hava nahi maagega!!!
			//
			if ((iBlockNoA == -1) || ((iByteOffset+SIZE_BLOCK) >= (iDirINode->iFileSize)))
			{
				bufBuffer = bread (iDirINode->iDevice, iBlockNo);
			}
			else
			{
				iBlockNoA = bmap (iDirINode, iByteOffset+SIZE_BLOCK, &iBlockNoA);
				bufBuffer = breada (iDirINode->iDevice, iBlockNo, iBlockNoA);
			}

			iByteOffset = iByteOffset%SIZE_BLOCK;
		}

		if ((*((short int *)&(bufBuffer->BufData[iByteOffset+14]))) != 0)
		{
			if (strcmp ((char *)&(bufBuffer->BufData[iByteOffset]), szFile) == 0)
			{
				brelse (bufBuffer);
				return *((short int *) &(bufBuffer->BufData[iByteOffset+14]));
			}
			iEntryCounter ++;
		}

		iByteOffset = iByteOffset + SIZE_DIRECTORY_ENTRY;
	}

	if (NULL != bufBuffer)
	{
		brelse (bufBuffer);
	}

	return 0;
}

struct IncoreInode* iget (int iDevice, int iInodeNo)
{
	struct IncoreInode *INode = NULL;

	while (NOT_DONE)
	{
		if ((INode = InodeInHashQueue(iInodeNo)) != NULL)
		{
			if ((INode->bStatus)&STATUS_LOCKED)
			{
				//
				//	This INODE becomes unlocked
				//
				Sleep (200);
				continue;
			}

			INode->bStatus |= STATUS_LOCKED;

			if (INode->iRefCount == 0)
			{
				RemoveInodeFromFreeList (INode);
			}

			INode->iRefCount ++;

			return INode;
		}
		
		if (NULL == IITFreeList)
		{
			return NULL;
		}

		INode = IITFreeList;
		RemoveInodeFromFreeList (INode);
		INode->bStatus |= STATUS_LOCKED;

		RemoveInodeFromOldHashQeueue (INode);

		INode->iDevice = iDevice;
		INode->iInodeNo = iInodeNo;

		PutInodeInHashQueue (INode);
		INode->bStatus |= STATUS_LOCKED;

		DiskReadInode (INode);
		INode->iRefCount = 1;

		return INode;
	}
}

void iput (struct IncoreInode *INode)
{
	int iBlockCount = 0;

	if ((INode->bStatus&INODE_LOCKED) == 0)
	{
		INode->bStatus |= INODE_LOCKED;
	}

	INode->iRefCount --;

	if (INode->iRefCount == 0)
	{
		if (INode->iLinkCount == 0)
		{
			INode->iFileType = 0;
			ifree (INode->iDevice, INode->iInodeNo);

			if (((INode->bStatus)&INODE_MODIFIED) == 0)
			{
				(INode->bStatus) |= INODE_MODIFIED;
			}
		}

		if (INode->bStatus&INODE_MODIFIED)
		{
			DiskWriteInode (INode);
			INode->bStatus -= INODE_MODIFIED;
		}
		
		PutInodeInFreeList (INode);
	}

	INode->bStatus -= INODE_LOCKED;
}

struct IncoreInode* InodeInHashQueue (int iInodeNo)
{
	struct IncoreInode *INode = NULL;

	INode = IITHashQueue[iInodeNo % MAX_HASHQUEUE_INODE];

	while (INode)
	{
		if (iInodeNo == INode->iInodeNo)
		{
			break;
		}
		INode = INode->hqNext;
	}

	return INode;
}

void RemoveInodeFromFreeList (struct IncoreInode* INode)
{
	if (IITFreeList == INode)
	{
		IITFreeList = IITFreeList->flNext;
		if (IITFreeList == INode)
		{
			IITFreeList = NULL;
		}
	}

	INode->flPrev->flNext = INode->flNext;
	INode->flNext->flPrev = INode->flPrev;

	INode->flPrev = NULL;
	INode->flNext = NULL;
}

int InodeInFreeList(struct IncoreInode *INode)
{
	return (INode->flNext != NULL) && (INode->flPrev != NULL);
}

void RemoveInodeFromOldHashQeueue (struct IncoreInode* INode)
{
	int iHash = (INode->iInodeNo) % MAX_HASHQUEUE_INODE;

	if (IITHashQueue[iHash] == INode)
	{
		IITHashQueue[iHash] = IITHashQueue[iHash]->hqNext;

		if (IITHashQueue[iHash])
		{
			IITHashQueue[iHash]->hqPrev = NULL;
		}
	}
	else
	{
		if (INode->hqPrev)
		{
			INode->hqPrev->hqNext = INode->hqNext;
		}
		if (INode->hqNext)
		{
			INode->hqNext->hqPrev = INode->hqPrev;
		}
	}

	INode->hqNext = NULL;
	INode->hqPrev = NULL;
}

void PutInodeInHashQueue (struct IncoreInode* INode)
{
	int iHash = (INode->iInodeNo) % MAX_HASHQUEUE_INODE;

	if (IITHashQueue[iHash] != NULL)
	{
		INode->hqNext = IITHashQueue[iHash];
		IITHashQueue[iHash]->hqPrev = INode;
	}

	IITHashQueue[iHash] = INode;
}

void PutInodeInFreeList (struct IncoreInode* INode)
{
	if (NULL == IITFreeList)
	{
		INode->flNext = INode;
		INode->flPrev = INode;
		IITFreeList = INode;
	}
	else
	{
		INode->flPrev = IITFreeList->flPrev;
		IITFreeList->flPrev->flNext = INode;

		INode->flNext = IITFreeList;
		IITFreeList->flPrev = INode;
	}
}

void DiskReadInode (struct IncoreInode* INode)
{
	int iBlockNo = 0;
	int iCounter = 0;
	int iByteOffset = 0;
	
	struct Buffer *bufBuffer = NULL;
	struct DiskInode *dInode = NULL;

	iBlockNo = (INode->iInodeNo - 1)/NumberOfInodesPerBlock + 2;

	iByteOffset = ((INode->iInodeNo - 1)%NumberOfInodesPerBlock) * SIZE_DISKINODE;

	bufBuffer = bread (INode->iDevice, iBlockNo);
	dInode = (struct DiskInode *) &(bufBuffer->BufData[iByteOffset]);

	for (iCounter = 0; iCounter < MAX_MEMBER_ARRAY; iCounter ++)
	{
		INode->Data[iCounter] = dInode->Data[iCounter];
	}
	
	INode->iFileSize = dInode->iFileSize;
	INode->iFileType = dInode->iFileType;
	INode->iLinkCount = dInode->iLinkCount;
	INode->iPerm = dInode->iPerm;

	INode->tTime[TIME_MODIFIED_FILE] = dInode->tTime[TIME_MODIFIED_FILE];
	INode->tTime[TIME_CREATED_INODE] = dInode->tTime[TIME_CREATED_INODE];
	INode->tTime[TIME_FILE_ACCESS] = dInode->tTime[TIME_FILE_ACCESS];

	brelse (bufBuffer);
}

void DiskWriteInode (struct IncoreInode* INode)
{
	int iBlockNo = 0;
	int iCounter = 0;
	int iByteOffset = 0;
	
	struct Buffer *bufBuffer = NULL;
	struct DiskInode *dInode = NULL;

	iBlockNo = (INode->iInodeNo - 1)/NumberOfInodesPerBlock + 2;
	iByteOffset = ((INode->iInodeNo - 1)%NumberOfInodesPerBlock) * SIZE_DISKINODE;

	bufBuffer = bread (INode->iDevice, iBlockNo);

	dInode = (struct DiskInode *) &(bufBuffer->BufData[iByteOffset]);

	for (iCounter = 0; iCounter < MAX_MEMBER_ARRAY; iCounter ++)
	{
		dInode->Data[iCounter] = INode->Data[iCounter];
	}

	dInode->iFileSize = INode->iFileSize;
	dInode->iFileType = INode->iFileType;
	dInode->iLinkCount = INode->iLinkCount;
	dInode->iPerm = INode->iPerm;
	dInode->tTime[TIME_MODIFIED_FILE] = INode->tTime[TIME_MODIFIED_FILE];
	dInode->tTime[TIME_CREATED_INODE] = INode->tTime[TIME_CREATED_INODE];
	dInode->tTime[TIME_FILE_ACCESS] = INode->tTime[TIME_FILE_ACCESS];

	bwrite (bufBuffer);
}

struct IncoreInode* ialloc (int iDevice)
{
	int iInodeNo;
	struct SuperBlock *sbBlock = NULL;
	struct IncoreInode *iINode = NULL;

	sbBlock = (struct SuperBlock *)bufSuperBlockBuffer->BufData;

	while (NOT_DONE)
	{
		if ((sbBlock->sbLock)&SB_INODELOCKED)
		{
			// SuperBlock INODE locked
			Sleep (100);
			
			continue;
		}

		if ((sbBlock->ilbIndex) == -1)
		{
			sbBlock->sbLock |= SB_INODELOCKED;
			sbBlock->ilbIndex = GetFreeInodesFromDILB (bufSuperBlockBuffer->iDevice, sbBlock);
			sbBlock->sbLock -= SB_INODELOCKED;

			(sbBlock->ilbIndex) --;
			if ((sbBlock->ilbIndex) == -1)
			{
				printf ("\nNo More Inodes Remaining...\n");
				return NULL;
			}
		}

		iInodeNo = GetInodeFromFreeInodeList (sbBlock);
		if (iInodeNo == -1)
		{
			printf ("\nNo More Inodes Remaining...\n");
			return NULL;
		}

		iINode = iget (iDevice, iInodeNo);

		if (iINode->iFileType != 0)			/*	!!!	 */
		{
			iput (iINode);
			continue;
		}

		iINode->iFileSize = 0;
		iINode->iPerm = PERM_READ|PERM_WRITE|PERM_EXEC;
		iINode->tTime[TIME_CREATED_INODE] = time (NULL);
		iINode->tTime[TIME_FILE_ACCESS] = time (NULL);
		iINode->tTime[TIME_MODIFIED_FILE] = time (NULL);

		DiskWriteInode (iINode);
		return iINode;
	}
}

int GetInodeFromFreeInodeList (struct SuperBlock *sbBlock)
{
	if ((sbBlock->ilbNumOfFreeInodes) == 0)
	{
		return -1;
	}

	sbBlock->ilbNumOfFreeInodes --;
	return sbBlock->ilbINodes[(sbBlock->ilbIndex)--];
}

int GetFreeInodesFromDILB (int iDevice, struct SuperBlock *sbBlock)
{
	int iCounter = 0;
	int iInodeNo = 0;
	int iBlockNo = 0;
	int iByteOffset = 0;

	int iGotInodeCount = 0;

	struct DiskInode *dInode = NULL;
	struct Buffer *bufBuffer = NULL;

	iInodeNo = (sbBlock->ilbINodes[0]) + 1;

	iBlockNo = (iInodeNo - 1)/NumberOfInodesPerBlock + 2;
	bufBuffer = bread (iDevice, iBlockNo);

	iByteOffset = ((iInodeNo - 1)%NumberOfInodesPerBlock) * SIZE_DISKINODE;
	iCounter = SB_FREELIST_INODES - 1;

	while (((sbBlock->ilbNumOfFreeInodes) - iGotInodeCount) > 0)
	{
		if (! IsInodeInCurrentBlock (iInodeNo, iBlockNo))
		{
			if (iInodeNo > SIZE_FILESYSTEM_INODES)
			{
				iInodeNo = 1;
				iBlockNo = 2;
			}
			else	
			{
				iBlockNo ++;
			}

			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			bufBuffer = bread (iDevice, iBlockNo);
			iByteOffset = 0;
		}

		dInode = (struct DiskInode *) &(bufBuffer->BufData[iByteOffset]);

		if (dInode->iFileType == 0)
		{
			sbBlock->ilbINodes[iCounter --] = iInodeNo;
			iGotInodeCount ++;

			if (iCounter < 0)
			{
				break;
			}
		}

		iInodeNo ++;
		iByteOffset += SIZE_DISKINODE;
	}

	if (NULL != bufBuffer)
	{
		brelse (bufBuffer);
	}

	return iGotInodeCount;	// Total Number of free inodes got
}

int IsInodeInCurrentBlock (int iInodeNo, int iBlockNo)
{
	return ((iInodeNo - 1)/NumberOfInodesPerBlock + 2) == (iBlockNo);
}

void ifree (int iDevice, int iInodeNo)
{
	struct IncoreInode*iINode = NULL;
	struct SuperBlock *sbBlock = NULL;

	sbBlock = (struct SuperBlock*)bufSuperBlockBuffer->BufData;

	(sbBlock->ilbNumOfFreeInodes) ++;

	if ((sbBlock->sbLock)&SB_INODELOCKED)
	{
		return;
	}

	if ((sbBlock->dbIndex) == (SB_FREELIST_INODES-1))		// Full
	{
		if (iInodeNo < (sbBlock->ilbINodes[0]))
		{
			sbBlock->ilbINodes[0] = iInodeNo;
		}
	}
	else
	{
		sbBlock->ilbIndex ++;
		sbBlock->ilbINodes[sbBlock->ilbIndex] = iInodeNo;
	}
}

struct Buffer* alloc (int iDevice)
{
	int iBlockNo = 0;

	struct Buffer *bufBuffer = NULL;
	struct SuperBlock *sbBlock = NULL;

	sbBlock = (struct SuperBlock *)bufSuperBlockBuffer->BufData;

	while (sbBlock->sbLock&SB_BLOCKLOCKED)
	{
		Sleep (100);
	}

	sbBlock->sbLock |= SB_BLOCKLOCKED;

	iBlockNo = GetBlockFromFreeBlockList (sbBlock);
	if (iBlockNo == -1)
	{
		printf ("\nNo More Block Remaining...\n");
		return NULL;
	}

	if ((sbBlock->dbIndex) == -1)		// Recently removed block was Last Block in SB_BlockFreeList
	{
		bufBuffer = bread (iDevice, iBlockNo);
		memcpy (sbBlock->dbBlocks, bufBuffer->BufData, sizeof(int) * SB_FREELIST_BLOCKS);
		brelse (bufBuffer);

		sbBlock->dbIndex = SB_FREELIST_BLOCKS-1;
	}

	bufBuffer = getblk (iDevice, iBlockNo);
	//
	//	Initialize Block to Zero Out
	//
	memset (bufBuffer->BufData, 0, SIZE_BLOCK);
	bufBuffer->bStatus -= STATUS_VALID;

	sbBlock->sbLock -= SB_BLOCKLOCKED;
	return bufBuffer;
}

int GetBlockFromFreeBlockList (struct SuperBlock *sbBlock)
{
	if ((sbBlock->dbNumOfFreeBlk) == 0)
	{
		return -1;
	}

	sbBlock->dbNumOfFreeBlk --;
	return sbBlock->dbBlocks[sbBlock->dbIndex --];
}

void Free (int iDevice, int iBlockNo)
{
	struct Buffer *bufBuffer = NULL;
	struct SuperBlock *sbBlock = NULL;

	sbBlock = (struct SuperBlock *)bufSuperBlockBuffer->BufData;
	while ((sbBlock->sbLock)&SB_BLOCKLOCKED)
	{
		Sleep (100);
	}

	(sbBlock->sbLock) |= SB_BLOCKLOCKED;

	if ((sbBlock->dbIndex) == (SB_FREELIST_BLOCKS-1))
	{
		bufBuffer = bread (iDevice, iBlockNo);
		memcpy (bufBuffer->BufData, sbBlock->dbBlocks, SIZE_BLOCK);
		brelse (bufBuffer);

		sbBlock->dbBlocks[0] = iBlockNo;
		sbBlock->dbIndex = 0;
	}
	else
	{
		(sbBlock->dbIndex) ++;
		sbBlock->dbBlocks[sbBlock->dbIndex] = iBlockNo;
	}

	(sbBlock->dbNumOfFreeBlk) ++;

	(sbBlock->sbLock) -= SB_BLOCKLOCKED;
}

void FlushIIT ()
{
	int iHashCounter = 0;
	struct IncoreInode *iINode = NULL;

	while (iHashCounter < MAX_HASHQUEUE_INODE)
	{
		iINode = IITHashQueue[iHashCounter];

		while (iINode)
		{
			if (0 != (iINode->iInodeNo))
			{
				DiskWriteInode (iINode);
			}
			iINode = iINode->hqNext;
		}
		iHashCounter ++;
	}
}
