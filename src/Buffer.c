#include	"file_subsystem.h"

void InitBuffers (struct Buffer **pHead, int iDevice)
{
	int iCounter = 0;
	struct Buffer *NewBuf = NULL;

	while  (iCounter < MAX_BUFFER)
	{
		NewBuf = (struct Buffer *) malloc (sizeof (struct Buffer));
		if (NULL == NewBuf)
		{
			printf ("malloc FAILED");
			exit (-1);
		}

		NewBuf->iDevice = iDevice;
		NewBuf->iBlockNo = 0;
		NewBuf->bStatus = 0;
		
		if (*pHead == NULL)
		{
			*pHead = NewBuf;

			NewBuf->flPrev = NewBuf;
			NewBuf->flNext = NewBuf;

			NewBuf->hqNext = NULL;
			NewBuf->hqPrev = NULL;
		}
		else
		{
			NewBuf->flNext = *pHead;
			NewBuf->flPrev = (*pHead)->flPrev;
			(*pHead)->flPrev->flNext = NewBuf;
			(*pHead)->flPrev = NewBuf;

			NewBuf->hqNext = (*pHead);
			(*pHead)->hqPrev = NewBuf;

			*pHead = NewBuf;
		}

		iCounter ++;
	}
}

struct Buffer* getblk (int iDevice, int iBlockNo)
{
	struct Buffer *bufBuffer = NULL;

	while (NOT_FOUND)
	{
		if ((bufBuffer = BlockInHashQueue (iBlockNo)) != NULL)
		{
			if ((bufBuffer->bStatus) & STATUS_LOCKED)
			{
				Sleep (200);
				continue;
			}

			bufBuffer->bStatus |= STATUS_LOCKED;
			RemoveBufferFromFreeList (bufBuffer);

			return bufBuffer;
		}
		else
		{
			if (NULL == bufFreeList)
			{
				Sleep (100);
				continue;
			}

			bufBuffer = bufFreeList;
			RemoveBufferFromFreeList (bufBuffer);

			bufBuffer->bStatus |= STATUS_LOCKED;
			if ((bufBuffer->bStatus) & STATUS_DELAYED)
			{
				//
				//	Async Write
				//
				_beginthread (AsyncDiskWriteBuffer, NULL, bufBuffer);
				continue;
			}
			else
			{
				DiskWriteBuffer (bufBuffer);
			}

			RemoveBufferFromOldHashQeueue (bufBuffer);
			
			bufBuffer->iBlockNo = iBlockNo;
			bufBuffer->iDevice = iDevice;

			PutBufferInHashQueue (bufBuffer);

			bufBuffer->bStatus |= STATUS_VALID;
			return bufBuffer;
		}
	}
}

struct Buffer* BlockInHashQueue (int iBlockNo)
{
	struct Buffer *bufBuffer = NULL;

	bufBuffer = bufHashQueue[iBlockNo % MAX_HASHQUEUES];

	while (bufBuffer)
	{
		if (iBlockNo == bufBuffer->iBlockNo)
		{
			break;
		}
		bufBuffer = bufBuffer->hqNext;
	}

	return bufBuffer;
}

void RemoveBufferFromFreeList (struct Buffer* bufBuffer)
{
	if (bufFreeList == bufBuffer)
	{
		bufFreeList = bufFreeList->flNext;
		if (bufFreeList == bufBuffer)
		{
			bufFreeList = NULL;
		}
	}

	bufBuffer->flNext->flPrev = bufBuffer->flPrev;
	bufBuffer->flPrev->flNext = bufBuffer->flNext;

	bufBuffer->flPrev = NULL;
	bufBuffer->flNext = NULL;
}

void RemoveBufferFromOldHashQeueue (struct Buffer* bufBuffer)
{
	int iHash = (bufBuffer->iBlockNo) % MAX_HASHQUEUES;

	if (bufHashQueue[iHash] == bufBuffer)
	{
		bufHashQueue[iHash] = bufHashQueue[iHash]->hqNext;
	}
	else
	{
		bufBuffer->hqPrev->hqNext = bufBuffer->hqNext;
		if (bufBuffer->hqNext)
		{
			bufBuffer->hqNext->hqPrev = bufBuffer->hqPrev;
		}
	}

	bufBuffer->hqNext = NULL;
	bufBuffer->hqPrev = NULL;
}

void PutBufferInHashQueue (struct Buffer* bufBuffer)
{
	int iHash = (bufBuffer->iBlockNo) % MAX_HASHQUEUES;

	if (bufHashQueue[iHash] != NULL)
	{
		bufBuffer->hqNext = bufHashQueue[iHash];
		bufHashQueue[iHash]->hqPrev = bufBuffer;
	}

	bufHashQueue[iHash] = bufBuffer;
}

void AsyncDiskWriteBuffer (void *arg)
{
	struct Buffer *bufBuffer = (struct Buffer *) arg;
	
	DiskWriteBuffer (bufBuffer);
	brelse (bufBuffer);

	_endthread ();
}

void DiskWriteBuffer (struct Buffer* bufBuffer)
{
	FILESYSTEM *fs = fsDevice[bufBuffer->iDevice];

	fseek (fs, (bufBuffer->iBlockNo)*sizeof(bufBuffer->BufData), SEEK_SET);
	fwrite (bufBuffer->BufData, SIZE_BLOCK, 1, fs);
	fflush (fs);
}

void brelse (struct Buffer* bufBuffer)
{
	//
	//	Wake Up processes, waiting for Any buffer then to those, waiting for this buffer...
	//

	// Critical Section Starts
	if (((bufBuffer->bStatus&STATUS_VALID) == 0) && ((bufBuffer->bStatus&STATUS_DELAYED) == 0))
	{
		//
		//	Put Buffer At the End in Free List, for caching...
		//
		PutBufferInFreeList (bufBuffer);
	}
	else
	{
		PutBufferInFreeList (bufBuffer);
		bufFreeList = bufFreeList->flPrev;
	}
	// Critical Section Ends

	bufBuffer->bStatus -= STATUS_LOCKED;
}

void PutBufferInFreeList (struct Buffer* bufBuffer)
{
	if (NULL == bufFreeList)
	{
		bufBuffer->flNext = bufBuffer;
		bufBuffer->flPrev = bufBuffer;
		bufFreeList = bufBuffer;
	}
	else
	{
		bufBuffer->flPrev = bufFreeList->flPrev;
		bufFreeList->flPrev->flNext = bufBuffer;

		bufBuffer->flNext = bufFreeList;
		bufFreeList->flPrev = bufBuffer;
	}
}

void DiskReadBuffer (struct Buffer* bufBuffer)
{
	FILESYSTEM *fs = fsDevice[bufBuffer->iDevice];

	fseek (fs, (bufBuffer->iBlockNo)*sizeof(bufBuffer->BufData), SEEK_SET);
	fread (bufBuffer->BufData, SIZE_BLOCK, 1, fs);
}

void AsyncDiskReadBuffer (void *arg)
{
	struct Buffer *bufBuffer = (struct Buffer *) arg;

	DiskReadBuffer (bufBuffer);

	if ((bufBuffer->bStatus)&STATUS_VALID)
	{
		bufBuffer->bStatus -= STATUS_VALID;
	}

	brelse (bufBuffer);

	_endthread ();
}

struct Buffer* bread (int iDevice, int iBlockNo)
{
	struct Buffer *bufBuffer = NULL;

	bufBuffer = getblk (iDevice, iBlockNo);

	if ((bufBuffer->bStatus) & STATUS_VALID)
	{
		DiskReadBuffer (bufBuffer);
		bufBuffer->bStatus -= STATUS_VALID;
	}

	return bufBuffer;
}

struct Buffer* breada (int iDevice, int iBlockNo, int iBlockNoA)
{
	struct Buffer *bufBuffer = NULL;
	struct Buffer *bufBufferA = NULL;

	bufBuffer = bread (iDevice, iBlockNo);

	bufBufferA = getblk (iDevice, iBlockNoA);
	if (bufBufferA->bStatus&STATUS_VALID)
	{
		_beginthread (AsyncDiskReadBuffer, NULL, (void *)bufBufferA);
	}
	else
	{
		brelse (bufBufferA);
	}

	return bufBuffer;
}

void bwrite (struct Buffer *bufBuffer)
{
	DiskWriteBuffer (bufBuffer);

	//
	//	If it will be Delayed Write, brelse will put this buffer
	//	at header of FreeList...
	//
	brelse (bufBuffer);
}

void FlushBufferCache (void)
{
	int iHashCounter = 0;
	struct Buffer *bufBuffer = NULL;

	while (iHashCounter < MAX_HASHQUEUE_INODE)
	{
		bufBuffer = bufHashQueue[iHashCounter];

		while (bufBuffer)
		{
			if (0 != (bufBuffer->iBlockNo))
			{
				DiskWriteBuffer (bufBuffer);
			}
			bufBuffer = bufBuffer->hqNext;
		}
		iHashCounter ++;
	}
}
