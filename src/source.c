#include	"file_subsystem.h"
#include	"cmd.h"

int	main ()
{
	int fd = 0;
	int iCmd = 0;

	int iCounter = 0;
	char szBuf[CMD_BUF_SIZE] = {0};
	
	struct LIST *lsFiles = NULL;

	//
	//	Buffer Cache (Freelist & HashQueue)
	//
	InitBuffers (&bufFreeList, 0);
	bufHashQueue[0] = bufFreeList;

	//
	//	IIT
	//
	InitIIT (&IITFreeList, 0);
	IITHashQueue[0] = IITFreeList;

	fsDevice[0] = fopen (DEVICE_DISK_PATH, "r+");
	if (NULL == fsDevice[0])
	{
		mkfs ();

		fsDevice[0] = fopen (DEVICE_DISK_PATH, "r+");
		if (NULL == fsDevice[0])
		{
			printf ("Something Went Wrong . . .");
			exit (1);
		}

		bufSuperBlockBuffer = bread (0, 1);
		MakeDirectory (0, "/", -1);			// Creating Root directory: In File System 0 and whose Parent -1 
	}
	else
	{
		//
		//	Get SuperBlock Buffer
		//
		bufSuperBlockBuffer = bread (0, 1);	// SuperBlock is at 1 index
	}

	UKernel.iINodeRootDirectory = iget (0, 1);
	UKernel.iINodeRootDirectory->bStatus -= INODE_LOCKED;
	UKernel.iINodeCurrentDirectory = iget (0, 1);
	UKernel.iINodeCurrentDirectory->bStatus -= INODE_LOCKED;

	printf ("\n*************************************************\n");
	printf ("Welcome To UNIX File Subsystem\n\t\t\t(Enter HELP Command)");
	printf ("\n*************************************************\n\n");

	while (1)
	{
		printf ("TANISA_$ ");
		gets (szBuf);
		GetWhitespaceEnds (szBuf);
		iCounter = 0;

		if (szBuf[iCounter] == '\0')
		{
			iCounter = GetNextComponent (szBuf, iCounter);
		}

		iCmd = GetCommand (&szBuf[iCounter]);
		if (-1 == iCmd)
		{
			if (FileExecute (&szBuf[iCounter]) == -1)
			{
				printf ("\nInvalid Command\n");
			}

			continue;
		}

		if (iCmd == EXIT)
		{
			iCounter = GetNextComponent (szBuf, iCounter);

			if (szBuf[iCounter] != '#')
			{
				printf ("\nInvalid Command\n");
				continue;
			}

			break;
		}

		if (iCmd == HELP)
		{
			iCounter = GetNextComponent (szBuf, iCounter);

			if (szBuf[iCounter] != '#')
			{
				printf ("\nInvalid Command\n");
				continue;
			}

			printf ("\n-------------------------------------------------\n");

			printf ("\nCommands > \n\n0 : EXIT\tTurn Off The Machine");
			printf ("\n1 : REN\t\tTo Rename Any File or Directory");
			printf ("\n2 : REM\t\tTo Remove Any File or Directory");
			printf ("\n3 : CREAT\tTo Create A File");
			printf ("\n4 : MKDIR\tTo Create A Directory");
			printf ("\n5 : LS\t\tTo List Down Current Directory");
			printf ("\n6 : CD\t\tTo Change Current Directory");
			printf ("\n\n* : FORMAT\tTo Format The Machine");
			//printf ("\n\n\n\t\t  - Dedicated To My Life Monalisa");

			printf ("\n\n-------------------------------------------------\n\n");

			continue;
		}

		iCounter = GetNextComponent (szBuf, iCounter);
		CommandExecute (iCmd, &szBuf[iCounter]);
		printf ("\n");
	}

	iput (UKernel.iINodeRootDirectory);
	iput (UKernel.iINodeCurrentDirectory);

	brelse (bufSuperBlockBuffer);
	FlushIIT ();
	FlushBufferCache ();

	fclose (fsDevice[0]);
	return 0;
}

void show_superblock ()
{
	int iCounter = 0;
	struct SuperBlock *sbBlock = NULL;

	sbBlock = (struct SuperBlock*)bufSuperBlockBuffer->BufData;

	printf ("\n");
	printf ("Next Block On Block Index : %d\n", sbBlock->dbBlocks[sbBlock->dbIndex]);
	printf ("Free Num Of Block : %d\n", sbBlock->dbNumOfFreeBlk);
	printf ("Block Size : %d\n", sbBlock->dbSize);
	printf ("\n");
	printf ("Next Inode On Inode Index : %d\n", sbBlock->ilbINodes[sbBlock->ilbIndex]);
	printf ("Free Num Of Inodes : %d\n", sbBlock->ilbNumOfFreeInodes);
	printf ("Inode Size : %d\n", sbBlock->ilbSize);
	printf ("\n");
}

void show_block (int iBlock)
{
	int iCounter = 0;
	struct Buffer *bufBuffer = NULL;

	bufBuffer = bread (0, iBlock);

	printf ("\n\n");
	for (iCounter = 0; iCounter < SIZE_BLOCK; iCounter ++)
	{
		printf ("%c", bufBuffer->BufData[iCounter]);
	}
	printf ("\n\n");
	brelse (bufBuffer);
}

void show_directory (int iBlock)
{
	int iCounter = 0;
	struct Buffer *bufBuffer = NULL;

	bufBuffer = bread (0, iBlock);

	printf ("\n\n");
	for (iCounter = 0; iCounter < SIZE_BLOCK; iCounter = iCounter + SIZE_DIRECTORY_ENTRY)
	{
		printf ("%14s%3d\n", &(bufBuffer->BufData[iCounter]), *((short int *)&(bufBuffer->BufData[iCounter+14])));
	}
	printf ("\n\n");
	brelse (bufBuffer);
}

void show_inode (int iInode)
{
	struct IncoreInode *iINode = NULL;

	iINode = iget (0, iInode);

	printf ("\n\n");
	printf ("INODE NO : %d\n", iINode->iInodeNo);
	printf ("DEVICE NO : %d\n", iINode->iDevice);
	printf ("STATUS : %d\n", iINode->bStatus);
	printf ("SIZE : %d\n", iINode->iFileSize);
	printf ("REF : %d\n", iINode->iRefCount);
	printf ("FileType : %d\n", iINode->iFileType);
	printf ("LINK Count : %d\n", iINode->iLinkCount);
	printf ("DATA[0] : %d\n", iINode->Data[0]);
	printf ("DATA[1] : %d\n", iINode->Data[1]);
	printf ("\n\n");

	iput (iINode);
}

void mkfs ()
{
	int iBlock;

	int iCounter1;
	int iCounter2;

	FILESYSTEM *fs = NULL;
	struct DiskInode iInode;
	struct SuperBlock sbMasterBlock;

	int iarrSpecialBlock[SB_FREELIST_BLOCKS];

	fs = fopen (DEVICE_DISK_PATH, "w");
	if (NULL == fs)
	{
		printf ("Something Went Wrong . . .");
		exit (1);
	}
	//
	//	INODE
	//

	//
	//	Lets get byte offset where DILB starts (skip 2 Blocks size)
	//
	//fseek (fp, SIZE_BLOCK*2, SEEK_SET);		// this thing will be done in loop starting...

	//
	//	Initializing Free Inode
	//
	iInode.iFileType = 0;
	iInode.iLinkCount = 0;
	iInode.iFileSize = 0;

	for (iCounter1 = 0; iCounter1 < NUM_BLOCKS_IN_DILB; iCounter1 ++)		// block by block
	{
		fseek (fs, SIZE_BLOCK*2 + iCounter1*SIZE_BLOCK, SEEK_SET);

		for (iCounter2 = 0; iCounter2 < NumberOfInodesPerBlock; iCounter2 ++)
		{
			fwrite (&iInode, SIZE_DISKINODE, 1, fs);
		}
	}

	sbMasterBlock.ilbSize = SB_SIZE_INODES;
	sbMasterBlock.ilbNumOfFreeInodes = SB_SIZE_INODES;
	sbMasterBlock.ilbIndex = SB_FREELIST_INODES-1;

	for (iCounter1 = 1, iCounter2 = SB_FREELIST_INODES-1; iCounter2 >= 0; iCounter1 ++, iCounter2 --)
	{
		sbMasterBlock.ilbINodes[iCounter2] = iCounter1;
	}

	//
	//	lets get blocks now
	//

	sbMasterBlock.dbSize = SB_SIZE_BLOCKS;
	sbMasterBlock.dbIndex = SB_FREELIST_BLOCKS-1;
	sbMasterBlock.dbNumOfFreeBlk = SB_SIZE_BLOCKS;

	iBlock = 2 + NUM_BLOCKS_IN_DILB;

	iBlock = GetDataOnArray (sbMasterBlock.dbBlocks, iBlock, SB_FREELIST_BLOCKS-1);

	while (iBlock < SIZE_FILESYSTEM_BLK)
	{
		fseek (fs, iBlock * SIZE_BLOCK, SEEK_SET);

		iBlock ++;
		iBlock = GetDataOnArray (iarrSpecialBlock, iBlock, SB_FREELIST_BLOCKS-1);

		fwrite (iarrSpecialBlock, sizeof (iarrSpecialBlock), 1, fs);
	}

	sbMasterBlock.sbModified = 1;
	sbMasterBlock.sbLock = 0;

	fseek (fs, SIZE_BLOCK, SEEK_SET);
	fwrite (&sbMasterBlock, sizeof (struct SuperBlock), 1, fs);

	fclose (fs);

	SetFileAttributes ("./dev", FILE_ATTRIBUTE_HIDDEN);
}

int GetDataOnArray (int *iarrBuf, int iData, int iMaxCounter)
 {
	 while (iMaxCounter > 0)
	 {
		 iarrBuf[iMaxCounter --] = iData ++;
	 }

	 iarrBuf[0] = iData;
	 return iData;
 }

void MakeDirectory (int iDevice, char *szFileName, short int iParentInodeNo)
{
	//int iCounter = 0;
	struct Buffer *bufBuffer = NULL;
	struct IncoreInode *iiInode = NULL; 
	struct IncoreInode *iiParentInode = NULL;

	iiInode = ialloc (iDevice);
	
	if (iiInode == NULL)
	{
		return;
	}

	iiInode->iFileType = FILETYPE_DIR;
	iiInode->iPerm = PERM_READ|PERM_WRITE|PERM_EXEC;

	bufBuffer = alloc (iDevice);
	if (bufBuffer == NULL)
	{
		iput (iiInode);
		return;
	}

	iiInode->Data[0] = bufBuffer->iBlockNo;
	brelse (bufBuffer);

	SetDirEntry (iiInode, ".", iiInode->iInodeNo);
	SetDirEntry (iiInode, "..", iParentInodeNo);

	DiskWriteInode (iiInode);

	if (iParentInodeNo != -1)
	{
		iiParentInode = iget (iDevice, iParentInodeNo);
		SetDirEntry (iiParentInode, szFileName, iiInode->iInodeNo);
		DiskWriteInode (iiInode);
		iput (iiParentInode);
	}

	iiInode->iLinkCount = 1;

	if ((iiInode->bStatus&INODE_MODIFIED) == 0)
	{
		iiInode->bStatus |= INODE_MODIFIED;
	}

	iput (iiInode);
}

void SetDirEntry (struct IncoreInode *iINode, char *szFileName, int iInodeNo)
{
	int iBlockNo = 0;
	int iBlockNoA = 0;
	int iByteOffset = 0;
	register int iEntryCounter = 0;
	int iCountOfDirEntryInBlock = COUNT_DIRECTORY_ENTRY_IN_BLOCK;
	
	struct Buffer *bufBuffer = NULL;
	byte bszDirEnt[SIZE_DIRECTORY_ENTRY];

	MyFileNameCpy ((char *)bszDirEnt, szFileName);
	memcpy (&(bszDirEnt[14]), &iInodeNo, sizeof (short int));

	while (iEntryCounter < (iINode->iFileSize))
	{
		if ((iEntryCounter % iCountOfDirEntryInBlock) == 0)
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			iByteOffset = iEntryCounter * SIZE_DIRECTORY_ENTRY;

			iBlockNo = bmap (iINode, iByteOffset, &iBlockNoA);

			if ((iBlockNoA == -1) || ((iByteOffset+SIZE_BLOCK) >= (iINode->iFileSize)))
			{
				bufBuffer = bread (iINode->iDevice, iBlockNo);
			}
			else
			{
				iBlockNoA = bmap (iINode, iByteOffset+SIZE_BLOCK, &iBlockNoA);
				bufBuffer = breada (iINode->iDevice, iBlockNo, iBlockNoA);
			}

			iByteOffset = 0;
		}

		if (*((short int *) &(bufBuffer->BufData[iByteOffset+14])) == 0)
		{
			memcpy ( &(bufBuffer->BufData[iByteOffset]), bszDirEnt, SIZE_DIRECTORY_ENTRY);
			brelse (bufBuffer);

			iINode->iFileSize ++;
			return;
		}

		iByteOffset = iByteOffset + SIZE_DIRECTORY_ENTRY;
		iEntryCounter ++;
	}

	if ((iEntryCounter % iCountOfDirEntryInBlock) == 0)
	{
		if (NULL != bufBuffer)
		{
			brelse (bufBuffer);
		}

		if (iEntryCounter == 0)
		{
			bufBuffer = bread (iINode->iDevice, iINode->Data[0]);
		}
		else
		{
			bufBuffer = alloc (iINode->iDevice);
			BlockAllocInInode (iINode, bufBuffer->iBlockNo, iEntryCounter*SIZE_DIRECTORY_ENTRY);
		}

		iByteOffset = 0;
	}

	memcpy ( &(bufBuffer->BufData[iByteOffset]), bszDirEnt, SIZE_DIRECTORY_ENTRY);
	brelse (bufBuffer);

	iINode->iFileSize ++;

	if ((iINode->bStatus&INODE_MODIFIED) == 0)
	{
		iINode->bStatus |= INODE_MODIFIED;
	}
}

int GetDirEntry (struct IncoreInode *iINodeDir, int iINodeNo, int *ipDirEnt, struct Buffer **pbufBuffer)
{
	int iBlockNo = 0;
	int iBlockNoA = 0;
	int iByteOffset = 0;
	int iEntryCounter = 0;

	struct Buffer *bufBuffer = NULL;

	while (iEntryCounter < (iINodeDir->iFileSize))
	{
		if ((iEntryCounter % COUNT_DIRECTORY_ENTRY_IN_BLOCK) == 0)
		{
			if (NULL != bufBuffer)
			{
				brelse (bufBuffer);
			}

			iByteOffset = iEntryCounter * SIZE_DIRECTORY_ENTRY;

			iBlockNo = bmap (iINodeDir, iByteOffset, &iBlockNoA);

			if ((iBlockNoA == -1) || ((iByteOffset+SIZE_BLOCK) >= (iINodeDir->iFileSize)))
			{
				bufBuffer = bread (iINodeDir->iDevice, iBlockNo);
			}
			else
			{
				iBlockNoA = bmap (iINodeDir, iByteOffset+SIZE_BLOCK, &iBlockNoA);
				bufBuffer = breada (iINodeDir->iDevice, iBlockNo, iBlockNoA);
			}

			iByteOffset = iByteOffset%(SIZE_BLOCK);
		}

		if (*((short int *) &(bufBuffer->BufData[iByteOffset+14])) != 0)
		{
			if (*((short int *) &(bufBuffer->BufData[iByteOffset+14])) == iINodeNo)
			{
				*pbufBuffer = bufBuffer;
				*ipDirEnt = iByteOffset;
				return 0;
			}
			iEntryCounter ++;
		}

		iByteOffset = iByteOffset + SIZE_DIRECTORY_ENTRY;
	}

	if (NULL != bufBuffer)
	{
		brelse (bufBuffer);
	}

	*pbufBuffer = NULL;
	*ipDirEnt = 0;
	return -1;
}

void RemoveDirEntry (struct IncoreInode *iINodeDir, int iInodeNo)
{
	int iByteOffset = 0;
	struct Buffer *bufBuffer = NULL;

	GetDirEntry (iINodeDir, iInodeNo, &iByteOffset, &bufBuffer);
	*((short int *)&(bufBuffer->BufData[iByteOffset+14])) = 0;

	brelse (bufBuffer);
	iINodeDir->iFileSize --;
}

struct IncoreInode* CreateRegularFile (int iDevice, int iInodeNoParent, char *szFileName)
{
	struct IncoreInode *iINode = NULL;
	struct IncoreInode *iINodeParent = NULL;

	iINode = ialloc (iDevice);
	if (NULL == iINode)
	{
		return NULL;
	}

	iINode->iFileType = FILETYPE_REG;
	iINode->iPerm = PERM_READ|PERM_WRITE|PERM_EXEC;

	iINodeParent = iget (iDevice, iInodeNoParent);

	SetDirEntry (iINodeParent, szFileName, iINode->iInodeNo);
	iINode->iLinkCount = 1;

	iput (iINodeParent);

	return iINode;
}

void BlockAllocInInode (struct IncoreInode *iINode, int iBlockNo, int iByteOffset)
{
	int iLevel = 0;

	int iMemberIndex = 0;
	int iTargetLogicalBlock = 0;
	int iLogicalBlockCounter = 0;

	int *ipLogicalBlockNoPos =  NULL;
	struct Buffer *bufBuffer = NULL;

	iTargetLogicalBlock = iByteOffset/SIZE_BLOCK;

	if (iTargetLogicalBlock < MAX_DIRECT_BLOCKS)
	{
		iINode->Data[iTargetLogicalBlock] = iBlockNo;
		return;
	}

	iLevel = 1;
	iMemberIndex = MAX_DIRECT_BLOCKS;
	iLogicalBlockCounter = MAX_DIRECT_BLOCKS;

	//
	//	Getting Member Index . . .
	//
	while (1)
	{
		iLogicalBlockCounter = iLogicalBlockCounter + (int) pow(MAX_INDIRECT_BLK_ENTRY_IN_BLOCK, (float)iLevel);

		if (iLogicalBlockCounter > iTargetLogicalBlock)
		{
			iLogicalBlockCounter = iLogicalBlockCounter - (int) pow(MAX_INDIRECT_BLK_ENTRY_IN_BLOCK, (float)iLevel);
			break;
		}

		iLevel ++;
		iMemberIndex ++;
	}

	ipLogicalBlockNoPos = Map (iINode->iDevice, iINode->Data[iMemberIndex], iLevel, iLogicalBlockCounter, iTargetLogicalBlock, &bufBuffer);

	*ipLogicalBlockNoPos = iBlockNo;
	brelse (bufBuffer);
}

int* Map (int iDevice, int iBlockNo, int iLevel, int iLogicalBlockCounter, int iTargetLogicalBlock, struct Buffer **pbufBuffer)
{
	int iByteOffet = 0;

	int *ipLogicalBlockPos = NULL;
	struct Buffer *bufBuffer = NULL;

	while (1)
	{
		bufBuffer = bread (iDevice, iBlockNo);
		iLevel --;

		iByteOffet = (iTargetLogicalBlock - iLogicalBlockCounter)/(int) pow(MAX_INDIRECT_BLK_ENTRY_IN_BLOCK, (float)iLevel);

		iLogicalBlockCounter = iLogicalBlockCounter + iByteOffet*(int) pow(MAX_INDIRECT_BLK_ENTRY_IN_BLOCK, (float)iLevel);
		iByteOffet *= sizeof (int);

		ipLogicalBlockPos = (int *) &(bufBuffer->BufData[iByteOffet]);

		if (iLevel == 0)
		{
			*pbufBuffer = bufBuffer;
			return ipLogicalBlockPos;
		}

		iBlockNo = *ipLogicalBlockPos;
		brelse (bufBuffer);

		if (iBlockNo == 0)
		{
			bufBuffer = alloc (iDevice);
			iBlockNo = bufBuffer->iBlockNo;

			*ipLogicalBlockPos = iBlockNo;
			brelse (bufBuffer);
		}
	}
}

int bmap (struct IncoreInode *iINode, int iByteOffset, int *ipBlockAhead)
{
	int iLevel = 0;
	int iBlockNo = 0;

	int iMemberIndex = 0;
	int iTargetLogicalBlock = 0;
	int iLogicalBlockCounter = 0;

	int *ipLogicalBlockNoPos =  NULL;
	struct Buffer *bufBuffer = NULL;

	static int iPrevByteOffset = 0;

	if (iPrevByteOffset == (iByteOffset-SIZE_BLOCK))
	{
		*ipBlockAhead = 0;
	}
	else
	{
		*ipBlockAhead = -1;
	}
	iPrevByteOffset = iByteOffset;

	iTargetLogicalBlock = iByteOffset/SIZE_BLOCK;

	if (iTargetLogicalBlock < MAX_DIRECT_BLOCKS)
	{
		return iINode->Data[iTargetLogicalBlock];
	}

	iLevel = 1;
	iMemberIndex = MAX_DIRECT_BLOCKS;
	iLogicalBlockCounter = MAX_DIRECT_BLOCKS;

	//
	//	Getting Member Index . . .
	//
	while (1)
	{
		iLogicalBlockCounter = iLogicalBlockCounter + (int) pow(MAX_INDIRECT_BLK_ENTRY_IN_BLOCK, (float)iLevel);

		if (iLogicalBlockCounter > iTargetLogicalBlock)
		{
			iLogicalBlockCounter = iLogicalBlockCounter - (int) pow(MAX_INDIRECT_BLK_ENTRY_IN_BLOCK, (float)iLevel);
			break;
		}

		iLevel ++;
		iMemberIndex ++;
	}

	ipLogicalBlockNoPos = Map (iINode->iDevice, iINode->Data[iMemberIndex], iLevel, iLogicalBlockCounter, iTargetLogicalBlock, &bufBuffer);
	iBlockNo = *ipLogicalBlockNoPos;
	brelse (bufBuffer);

	return iBlockNo;
}

void GetPathEnds (char *szPathName)
{
	int iCounter = 0;

	for (iCounter = 0; szPathName[iCounter] != '\0'; iCounter ++)
	{
		if (szPathName[iCounter] == '/')
		{
			szPathName[iCounter] = '\0';
		}
	}

	iCounter ++;
	szPathName[iCounter] = '#';
}

void GetWhitespaceEnds (char *szBuf)
{
	int iCounter = 0;

	for (iCounter = 0; szBuf[iCounter] != '\0'; iCounter ++)
	{
		if (szBuf[iCounter] == ' ' || szBuf[iCounter] == '\t')
		{
			szBuf[iCounter] = '\0';
		}
	}

	iCounter ++;
	szBuf[iCounter] = '#';
}

int GetNextComponent (char *szPathName, int iCounter)
{
	while (szPathName[iCounter] != '\0')
	{
		iCounter ++;
	}

	while (szPathName[iCounter] == '\0')
	{
		iCounter ++;
	}

	return iCounter;
}

int SkipWhiteSpaces (char *szPathName, int iCounter)
{
	if (szPathName[iCounter] == ' ' || szPathName[iCounter] == '\t')
	{
		iCounter ++;
	}

	return iCounter;
}

int IsPathOfDirectory(const char *szPathName)
{
	int iCounter = 0;

	if (szPathName[0] == '.')
	{
		if (szPathName[1] == '.')
		{
			if (szPathName[2] == '\0')
			{
				return 1;
			}
		}
		else if (szPathName[1] == '\0')
		{
			return 1;
		}
	}

	while (szPathName[iCounter] != '\0')
	{
		iCounter ++;
	}
	iCounter --;

	if (szPathName[iCounter] == '/')
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

int IsPathValid (const char *szPathName)
{
	int iCounter = 0;

	while (szPathName[iCounter])
	{
		if ((szPathName[iCounter] >= 'A' && szPathName[iCounter] <= 'Z') ||
			(szPathName[iCounter] >= 'a' && szPathName[iCounter] <= 'z') ||
			(szPathName[iCounter] >= '0' && szPathName[iCounter] <= '9') ||
			(szPathName[iCounter] == '_' || szPathName[iCounter] == '/') ||
			(szPathName[iCounter] == '.'))
		{
			iCounter ++;
		}
		else
		{
			return 0;
		}
	}

	return 1;
}

char* GetFileNameFromPath (char *szPathName)
{
	int iCounter = 0;

	while (szPathName[iCounter] != '\0')
	{
		iCounter ++;
	}

	while ((szPathName[iCounter] != '/') && iCounter != 0)
	{
		iCounter --;
	}

	if (szPathName[iCounter] == '/')
	{
		iCounter ++;
	}

	return &szPathName[iCounter];
}

char* GetDirNameFromPath (char *szPathName)
{
	int iCounter = 0;

	while (szPathName[iCounter] != '\0')
	{
		iCounter ++;
	}

	while (szPathName[iCounter --] != '/');
	while ((szPathName[iCounter] != '/') && iCounter != 0)
	{
		iCounter --;
	}

	if (szPathName[iCounter] == '/')
	{
		iCounter ++;
	}

	return &szPathName[iCounter];
}

void MyStrCpy (char *szDest, char *szSrc)
{
	int iCounter = 0;

	for (iCounter = 0; szSrc[iCounter] != '\0'; iCounter ++)
	{
		szDest[iCounter] = szSrc[iCounter];
	}

	szDest[iCounter] = '\0';
}

void MyFileNameCpy (char *szDest, char *szSrc)
{
	int iCounter = 0;

	for (iCounter = 0; (szSrc[iCounter] != '\0') && (szSrc[iCounter] != '/') && (iCounter < (SIZE_DIRECTORY_ENTRY-3)); iCounter ++)
	{
		szDest[iCounter] = szSrc[iCounter];
	}

	szDest[iCounter] = '\0';
}

struct FILETABLE* GetFileTableEntry (int iPerm, int iByteOffset, struct IncoreInode *iINode)
{
	int iCounter = 0;

	while (iCounter < MAX_FT_FILE)
	{
		if (FileTable[iCounter].IIT_INode == NULL)
		{
			break;
		}

		iCounter ++;
	}

	if (iCounter == MAX_FT_FILE)
	{
		printf ("\nFile Table Entry Full\n");
		return NULL;
	}

	FileTable[iCounter].iByteOffset = iByteOffset;
	FileTable[iCounter].iPerm_RDWR = iPerm;
	FileTable[iCounter].iRefCount = 0;
	FileTable[iCounter].IIT_INode = iINode;

	return &FileTable[iCounter];
}

void RemoveFileTableEntry (struct FILETABLE *ftFileTableEntry)
{
	iput (ftFileTableEntry->IIT_INode);
	ftFileTableEntry->IIT_INode = NULL;
}

int GetUFDTEntry (struct FILETABLE *fpFileTableEntry)
{
	if (UKernel.iIndexUFDT == MAX_UFDT_FILE)
	{
		printf ("\nUser File Discriptor Table Entry Full\n");
		return -1;
	}

	UKernel.UFDT[UKernel.iIndexUFDT] = fpFileTableEntry;
	return UKernel.iIndexUFDT ++;
}
