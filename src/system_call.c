#include "file_subsystem.h"

int open (char *szPathName, int iFlags, int iModes)
{
	int iInodeNo = 0;
	int iInodeNoParent = 0;

	struct IncoreInode *iINode = NULL;
	//struct IncoreInode *iINodeParent = NULL;

	if (! IsPathValid (szPathName))
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}

	if (IsPathOfDirectory(szPathName))
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}

	iInodeNo = namei (szPathName, &iInodeNoParent);

	if (iInodeNo == ERROR_PATH_INVALID)
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}
	if(iInodeNo == ERROR_PATH_PERMISSION)
	{
		printf ("\nINVALID ACCESS\n");
		return -1;
	}

	if (iInodeNo == 0)
	{
		if (iModes&O_CREAT)
		{
			iINode = CreateRegularFile (UKernel.iINodeRootDirectory->iDevice, iInodeNoParent, (char *)GetFileNameFromPath (szPathName));
		}
		else
		{
			printf ("\nNOT FOUND\n");
			return -1;
		}
	}
	else
	{
		iINode = iget (UKernel.iINodeRootDirectory->iDevice, iInodeNo);
		iINode->tTime[TIME_FILE_ACCESS] = time (NULL);

		if (iModes&O_TRUNC)
		{
			//FreeFileData (iINode);
		}
	}

	iINode->bStatus -= INODE_LOCKED;
	return GetUFDTEntry (GetFileTableEntry (iFlags, 0, iINode));
}

void close (int fd)
{
	if (NULL != UKernel.UFDT[fd])
	{
		RemoveFileTableEntry (UKernel.UFDT[fd]);
		UKernel.UFDT[fd] = NULL;

		UKernel.iIndexUFDT --;
	}
}

int creat (char *szPathName, int iFlags)
{
	int iInodeNo = 0;
	int iInodeNoParent = 0;

	struct IncoreInode *iINode = NULL;

	if (! IsPathValid (szPathName))
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}

	if (IsPathOfDirectory(szPathName))
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}

	iInodeNo = namei (szPathName, &iInodeNoParent);

	if (iInodeNo == ERROR_PATH_INVALID)
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}
	if(iInodeNo == ERROR_PATH_PERMISSION)
	{
		printf ("\nINVALID ACCESS\n");
		return -1;
	}

	if (iInodeNo == 0)
	{
		iINode = CreateRegularFile (UKernel.iINodeRootDirectory->iDevice, iInodeNoParent, (char *)GetFileNameFromPath (szPathName));
		if (NULL == iINode)
		{
			return -1;
		}
	}
	else
	{
		printf ("\nFile Already Exists\n");
		return -1;
	}

	iINode->iPerm = iFlags;

	iput (iINode);
	return 0;
}

int read (int fd, char *szBuf, int iMax)
{
	int iCounter = SIZE_BLOCK;

	struct Buffer *bufBuffer = NULL;
	struct IncoreInode *iINode = NULL;
	struct FILETABLE *ftFilTabEnt = NULL;

	if (fd < 0 || fd > MAX_UFDT_FILE || (UKernel.UFDT[fd]) == NULL)
	{
		return -1;
	}

	ftFilTabEnt = UKernel.UFDT[fd];

	if (((ftFilTabEnt->iPerm_RDWR)&PERM_READ) == 0)
	{
		return 0;
	}

	UKernel.ioPara.iByteCount = 0;
	UKernel.ioPara.ioMode = IO_KERNEL_TO_USER;
	UKernel.ioPara.pBuf = szBuf;

	iINode = ftFilTabEnt->IIT_INode;
	iINode->bStatus |= INODE_LOCKED;

	UKernel.ioPara.iByteOffset = ftFilTabEnt->iByteOffset;
	UKernel.ioPara.iFILESize = iINode->iFileSize;
	UKernel.ioPara.iDeviceNo = iINode->iDevice;

	while (NOT_DONE)
	{
		if (iMax == UKernel.ioPara.iByteCount)
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			break;
		}

		if ((UKernel.ioPara.iByteOffset) == (UKernel.ioPara.iFILESize))
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			break;
		}

		if (SIZE_BLOCK == iCounter)
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			bufBuffer = bread (UKernel.ioPara.iDeviceNo, bmap (iINode, (UKernel.ioPara.iByteOffset), &iCounter));
			iCounter = (UKernel.ioPara.iByteOffset)%SIZE_BLOCK;
		}

		UKernel.ioPara.pBuf[UKernel.ioPara.iByteCount] = bufBuffer->BufData[iCounter];

		iCounter ++;
		UKernel.ioPara.iByteCount ++;

		UKernel.ioPara.iByteOffset ++;
	}

	ftFilTabEnt->iByteOffset = UKernel.ioPara.iByteOffset;

	iINode->bStatus -= INODE_LOCKED;
	return UKernel.ioPara.iByteCount;
}

int write (int fd, char *szBuf, int iMax)
{
	int iCounter = SIZE_BLOCK;
	int iByteCount = 0;

	struct Buffer *bufBuffer = NULL;
	struct IncoreInode *iINode = NULL;
	struct FILETABLE *ftFilTabEnt = NULL;

	if (fd < 0 || fd > MAX_UFDT_FILE || (UKernel.UFDT[fd]) == NULL)
	{
		printf ("Invalid File Discriptor");

		return -1;
	}

	ftFilTabEnt = UKernel.UFDT[fd];

	if (((ftFilTabEnt->iPerm_RDWR)&PERM_WRITE) == 0)
	{
		return 0;
	}

	UKernel.ioPara.ioMode = IO_USER_TO_KERNEL;
	UKernel.ioPara.pBuf = szBuf;

	iINode = ftFilTabEnt->IIT_INode;
	iINode->bStatus |= INODE_LOCKED;

	UKernel.ioPara.iByteOffset = ftFilTabEnt->iByteOffset;
	UKernel.ioPara.iFILESize = iINode->iFileSize;
	UKernel.ioPara.iDeviceNo = iINode->iDevice;

	while (NOT_DONE)
	{
		if (iMax == iByteCount)
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			break;
		}

		if ((UKernel.ioPara.iByteOffset) == (UKernel.ioPara.iFILESize))
		{
			if (0 == ((UKernel.ioPara.iByteOffset) % SIZE_BLOCK))
			{
				if (NULL != bufBuffer)
				{
					brelse (bufBuffer);
				}

				bufBuffer = alloc (UKernel.ioPara.iDeviceNo);
				BlockAllocInInode (iINode, bufBuffer->iBlockNo, UKernel.ioPara.iByteOffset);

				iCounter = 0;
			}

			(UKernel.ioPara.iFILESize) ++;
		}
		
		if (SIZE_BLOCK == iCounter)
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			bufBuffer = bread (UKernel.ioPara.iDeviceNo, bmap (iINode, (UKernel.ioPara.iByteOffset), &iCounter));
			iCounter = (UKernel.ioPara.iByteOffset)%(SIZE_BLOCK);
		}

		bufBuffer->BufData[iCounter] = UKernel.ioPara.pBuf[iByteCount];

		iCounter ++;
		iByteCount ++;

		UKernel.ioPara.iByteOffset ++;
	}

	ftFilTabEnt->iByteOffset = UKernel.ioPara.iByteOffset;
	iINode->iFileSize = (UKernel.ioPara.iFILESize);

	iINode->bStatus -= INODE_LOCKED;
	return iByteCount;
}

void lseek (int fd, int iByteOffset)
{
	if (fd < 0 || fd > MAX_UFDT_FILE || (UKernel.UFDT[fd]) == NULL)
	{
		return;
	}

	UKernel.UFDT[fd]->iByteOffset = iByteOffset;
}

void chdir (char *szPath)
{
	int iInodeNo = 0;
	int iInodeNoParent = 0;

	struct IncoreInode *iINode = NULL;

	if (! IsPathValid (szPath))
	{
		printf ("\nINVALID PATH\n");
		return;
	}

	iInodeNo = namei (szPath, &iInodeNoParent);

	if (iInodeNo <= 0)
	{
		printf ("\nInvalid Path\n");
		return;
	}

	iINode = iget (UKernel.iINodeCurrentDirectory->iDevice, iInodeNo);

	if ((iINode->iFileType) != FILETYPE_DIR)
	{
		printf ("\nInvalid Path\n");
		iput (iINode);

		return;
	}

	iput (UKernel.iINodeCurrentDirectory);
	UKernel.iINodeCurrentDirectory = iINode;

	if ((UKernel.iINodeCurrentDirectory->bStatus) & INODE_LOCKED)
	{
		(UKernel.iINodeCurrentDirectory->bStatus) -= INODE_LOCKED;
	}
}

void chroot (char *szPath)
{
	int iInodeNo = 0;
	int iInodeNoParent = 0;

	struct IncoreInode *iINode = NULL;

	if (! IsPathValid (szPath))
	{
		printf ("\nINVALID PATH\n");
		return;
	}

	if (! IsPathOfDirectory(szPath))
	{
		printf ("\nINVALID PATH\n");
		return;
	}

	iInodeNo = namei (szPath, &iInodeNoParent);

	iINode = iget (UKernel.iINodeRootDirectory->iDevice, iInodeNo);

	iput (UKernel.iINodeRootDirectory);
	UKernel.iINodeRootDirectory = iINode;

	if ((UKernel.iINodeRootDirectory->bStatus) & INODE_LOCKED)
	{
		UKernel.iINodeRootDirectory -= INODE_LOCKED;
	}
}

void mknod (char *szPathName, int iFileType, int iDevice)
{
	int iInodeNo = 0;
	int iInodeNoParent = 0;

	struct IncoreInode *iINode = NULL;
	
	if (! IsPathValid (szPathName))
	{
		printf ("\nINVALID PATH\n");
		return;
	}

	if ((iFileType == FILETYPE_DIR) && (! IsPathOfDirectory(szPathName)))
	{
		printf ("\nINVALID PATH\n");
		return;
	}

	iInodeNo = namei (szPathName, &iInodeNoParent);

	if (iInodeNo == ERROR_PATH_INVALID)
	{
		printf ("\nINVALID PATH\n");
		return;
	}
	if(iInodeNo == ERROR_PATH_PERMISSION)
	{
		printf ("\nINVALID ACCESS\n");
		return;
	}

	if (iInodeNo == 0)
	{
		switch (iFileType)
		{
			case FILETYPE_DIR:
			{
				MakeDirectory (UKernel.iINodeRootDirectory->iDevice, (char *)GetDirNameFromPath(szPathName), iInodeNoParent);

				break;
			}
			case FILETYPE_DEV:
			{
				break;
			}
			default:
			{
				printf ("\nFile Type INVALID\n");
			}
		}
	}
	else
	{
		printf ("\nSame Name Of File Already Present\n");
		return;
	}
}

int Rename (char *szOldNamePath, char *szNewName)
{
	int iINodeNo = 0;
	int iINodeParentNo = 0;

	int iByteOffset = 0;

	struct Buffer *bufBuffer = NULL;
	struct IncoreInode *iINodeParent = NULL;

	iINodeNo = namei (szOldNamePath, &iINodeParentNo);
	if (iINodeNo == 0)
	{
		printf ("Invalid Path");
		return -1;
	}

	iINodeParent = iget (UKernel.iINodeCurrentDirectory->iDevice, iINodeParentNo);
	GetDirEntry (iINodeParent, iINodeNo, &iByteOffset, &bufBuffer);

	MyFileNameCpy (&(bufBuffer->BufData[iByteOffset]), szNewName);
	brelse (bufBuffer);

	iput (iINodeParent);

	return 0;
}

int Unlink (char *szPathName)
{
	int iInodeNo = 0;
	int iInodeNoParent = 0;

	struct IncoreInode *iINode = NULL;
	struct IncoreInode *iINodeParent = NULL;

	int iByteOffset = 0;
	struct Buffer *bufBuffer = NULL;

	struct LINKEDLIST *lBlockNumList = NULL;
	struct LINKEDLIST *lInodeNumList = NULL;

	if (! IsPathValid (szPathName))
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}

	if (IsPathOfDirectory(szPathName))
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}

	iInodeNo = namei (szPathName, &iInodeNoParent);

	if (iInodeNo == ERROR_PATH_INVALID)
	{
		printf ("\nINVALID PATH\n");
		return -1;
	}
	if(iInodeNo == ERROR_PATH_PERMISSION)
	{
		printf ("\nINVALID ACCESS\n");
		return -1;
	}

	if (iInodeNo == 0)
	{
		printf ("\nNOT FOUND\n");
		return -1;
	}

	iINode = iget (UKernel.iINodeRootDirectory->iDevice, iInodeNo);
	
	if (1 != iINode->iRefCount)
	{
		printf ("\nFile Is Opened By Another Process\n");
		iput (iINode);

		return -1;
	}

	if ((iINode->iLinkCount) == 1)
	{
		if ((iINode->iFileType) == FILETYPE_DIR)
		{
			if (-1 == GetAllChildNodesWithBlocks (iINode, &lInodeNumList, &lBlockNumList))
			{
				printf ("\nAnother File Is Opened By Another Process\n");
				FlushNumbers (lBlockNumList);
				FlushNumbers (lInodeNumList);
				
				iput (iINode);
				return -1;
			}
		}
		else
		{
			//
			//	FILE TYPE REG/PIPE
			//
			GetAllBlocks (iINode, &lBlockNumList);
		}
	}

	iINodeParent = iget (UKernel.iINodeRootDirectory->iDevice, iInodeNoParent);
	RemoveDirEntry (iINodeParent, iInodeNo);
	iput (iINodeParent);

	iINode->iLinkCount --;
	iput (iINode);

	if (0 == iINode->iLinkCount)
	{
		// Clearing Dangling blocks and (if present) inodes also...
		FreeAllBlocks (iINode->iDevice, lBlockNumList);
		FreeAllInodes (iINode->iDevice, lInodeNumList);
	}

	FlushNumbers (lBlockNumList);
	FlushNumbers (lInodeNumList);

	return 0;
}

void FreeAllBlocks (int iDeviceNo, struct LINKEDLIST *lHeadBlockNum)
{
	while (lHeadBlockNum)
	{
		Free (iDeviceNo, lHeadBlockNum->iNum);
		lHeadBlockNum = lHeadBlockNum->lNext;
	}
}

void FreeAllInodes (int iDeviceNo, struct LINKEDLIST *lHeadInodeNum)
{
	struct IncoreInode *iINode = NULL;

	while (lHeadInodeNum)
	{
		iINode = iget (iDeviceNo, lHeadInodeNum->iNum);
		(iINode->iLinkCount) --;
		iput (iINode);

		lHeadInodeNum = lHeadInodeNum->lNext;
	}
}

int GetAllChildNodesWithBlocks (struct IncoreInode *iDirINode, struct LINKEDLIST **lInodeNumList, struct LINKEDLIST **lBlockNumList)
{
	int iInodeNo = 0;
	int iBlockNo = 0;
	int iBlockNoA = 0;
	int iEntryCounter = 0;

	struct IncoreInode *iINode = NULL;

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
			else
			{
				iEntryCounter = 2; // current & parent directory entry

				if (iEntryCounter == (iDirINode->iFileSize))
				{
					iByteOffset = iEntryCounter * SIZE_DIRECTORY_ENTRY;
					iBlockNo = bmap (iDirINode, iByteOffset, &iBlockNoA);

					InsertNumber (lBlockNumList, iBlockNo, 0);

					break;
				}
			}

			iByteOffset = iEntryCounter * SIZE_DIRECTORY_ENTRY;
			iBlockNo = bmap (iDirINode, iByteOffset, &iBlockNoA);

			InsertNumber (lBlockNumList, iBlockNo, 0);

			if ((iBlockNoA == -1) || ((iByteOffset+SIZE_BLOCK) >= (iDirINode->iFileSize)))
			{
				bufBuffer = bread (iDirINode->iDevice, iBlockNo);
			}
			else
			{
				iBlockNoA = bmap (iDirINode, iByteOffset+SIZE_BLOCK, &iBlockNoA);
				bufBuffer = breada (iDirINode->iDevice, iBlockNo, iBlockNoA);
			}

			iByteOffset = iByteOffset % SIZE_BLOCK;
		}

		iInodeNo = *(short int *)(&(bufBuffer->BufData[iByteOffset + 14]));

		if (iInodeNo > 0)
		{
			iINode = iget (iDirINode->iDevice, iInodeNo);

			if ((iINode->iRefCount) > 1)
			{
				iput (iINode);
				brelse (bufBuffer);

				return -1;

			}

			InsertNumber (lInodeNumList, iInodeNo, 0);

			if ((iINode->iFileType) == FILETYPE_DIR)
			{
				if (-1 == GetAllChildNodesWithBlocks (iINode, lInodeNumList, lBlockNumList))
				{
					iput (iINode);
					brelse (bufBuffer);

					return -1;
				}
			}
			else
			{
				// FILETYPE REG/PIPE
				GetAllBlocks (iINode, lBlockNumList);
			}

			iput (iINode);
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

void GetAllBlocks (struct IncoreInode *iINode, struct LINKEDLIST **lBlockNumList)
{
	int iBlockNo = 0;
	int iByteOffset = 0;

	while (iByteOffset < (iINode->iFileSize))
	{
		iBlockNo = bmap (iINode, iByteOffset, &iBlockNo);
		InsertNumber (lBlockNumList, iBlockNo, 0);

		iByteOffset += SIZE_BLOCK;
	}
}

void InsertNumber (struct LINKEDLIST **lHead, int iNum, int iDupFlag)
{
	struct LINKEDLIST *lNewNode = NULL;

	if (iDupFlag)
	{
		//Checking If Duplicate Num is already present ?
		//
		lNewNode = *lHead;
		while (lNewNode)
		{
			if ((lNewNode->iNum) == iNum)
			{
				return;
			}

			lNewNode = lNewNode->lNext;
		}
	}

	lNewNode = (struct LINKEDLIST *) malloc (sizeof (struct LINKEDLIST));
	if (NULL == lNewNode)
	{
		printf ("malloc FAILED");
		exit (1);
	}

	lNewNode->iNum = iNum;
	
	lNewNode->lNext = *lHead;
	*lHead = lNewNode;
}

void FlushNumbers (struct LINKEDLIST *lHead)
{
	struct LINKEDLIST *lDeletedNum = NULL;

	while (lHead)
	{
		lDeletedNum = lHead;
		lHead = lHead->lNext;

		free (lDeletedNum);
	}
}

void list (void)
{
	struct Buffer *bufBuffer = NULL;
	struct IncoreInode *iINode = NULL;
	
	struct LIST *lsHead = NULL;
	struct LIST *lsTemp = NULL;
	struct LIST *lsNewNode = NULL;

	int iInodeNo = 0;
	int iCount = SIZE_BLOCK;
	int iByteOffset = 0;
	int iSize = UKernel.iINodeCurrentDirectory->iFileSize;
	int iDevice = (UKernel.iINodeCurrentDirectory)->iDevice;

	if ((UKernel.iINodeCurrentDirectory->bStatus)&INODE_LOCKED)
	{
		(UKernel.iINodeCurrentDirectory->bStatus) -= INODE_LOCKED;
	}

	iSize = iSize - 2;		// Current Directory & Parent Directory Entry

	while (iSize > 0)
	{
		if (iCount == SIZE_BLOCK)
		{
			iCount = bmap (UKernel.iINodeCurrentDirectory, iByteOffset, &iCount);

			if (NULL == bufBuffer)
			{
				bufBuffer = bread (iDevice, iCount);

				iCount = SIZE_DIRECTORY_ENTRY * 2;
			}
			else
			{
				brelse (bufBuffer);
				bufBuffer = bread (iDevice, iCount);

				iCount = 0;
			}
		}

		lsNewNode = (struct LIST *) malloc (sizeof (struct LIST));
		if (NULL == lsNewNode)
		{
			printf ("malloc FAILED");
			exit (-1);
		}

		if (*((short int *)&(bufBuffer->BufData[iCount + 14])) > 0)
		{
			iInodeNo = *((short int *)&(bufBuffer->BufData[iCount + 14]));
			iINode = iget (iDevice, iInodeNo);

			lsNewNode->lsNext = NULL;
			lsNewNode->iFileSize = iINode->iFileSize;
			lsNewNode->iFileType = iINode->iFileType;
			lsNewNode->iTimeFileCreated = (iINode->tTime[TIME_CREATED_INODE]);

			MyFileNameCpy (lsNewNode->szFileName, &(bufBuffer->BufData[iCount]));

			iput (iINode);

			if (NULL == lsHead)
			{
				lsHead = lsNewNode;
				lsTemp = lsHead;
			}
			else
			{
				lsTemp->lsNext = lsNewNode;
				lsTemp = lsTemp->lsNext;
			}

			iSize --;
		}

		iCount += SIZE_DIRECTORY_ENTRY;
		iByteOffset += SIZE_DIRECTORY_ENTRY;
	}

	if (NULL != bufBuffer)
	{
		brelse (bufBuffer);
	}

	DisplayList (lsHead);
	FreeList (lsHead);
}

void FreeList (struct LIST *lsHead)
{
	struct LIST *lsDel = lsHead;

	while (lsHead)
	{
		lsHead = lsHead->lsNext;
		free (lsDel);

		lsDel = lsHead;
	}
}

void DisplayList (struct LIST *lsHead)
{
	printf ("\n%14s | %9s | %4s \n\n", "FILE NAME", "File Type", "SIZE");
	
	while (lsHead)
	{
		printf ("%14s | %9s | %4d \n", lsHead->szFileName, MakeString (lsHead->iFileType), lsHead->iFileSize);
		lsHead = lsHead->lsNext;
	}
	printf ("\n");
}

int GetMyFileSize (int fd)
{
	return UKernel.UFDT[fd]->IIT_INode->iFileSize;
}

char* MakeString (int iFileType)
{
	switch (iFileType)
	{
		case FILETYPE_DIR:
		{
			return "Dir ";
		}

		case FILETYPE_REG:
		{
			return "Txt ";
		}

		case FILETYPE_PIPE:
		{
			return "PIPE";
		}

		case FILETYPE_DEV:
		{
			return "Dev ";
		}
	}
}

void RemoveCountBlocksOfFile (int fd, int iBlockCount)
{
	int iBlockNo = 0;
	int iByteOffset = 0;
	struct IncoreInode *iINode = NULL;

	iINode = UKernel.UFDT[fd]->IIT_INode;
	iByteOffset = (iINode->iFileSize) - 1;

	iByteOffset = iByteOffset - (iByteOffset%SIZE_BLOCK);

	while (iBlockCount)
	{
		iBlockNo = bmap (iINode, iByteOffset, &iBlockNo);
		Free (iINode->iDevice, iBlockNo);

		iByteOffset = iByteOffset - SIZE_BLOCK;
		iBlockCount --;
	}
}

void ChangeFileSize (int fd, int iFileNewSize)
{
	struct IncoreInode *iINode = NULL;

	iINode = UKernel.UFDT[fd]->IIT_INode;
	iINode->iFileSize = iFileNewSize;
}
